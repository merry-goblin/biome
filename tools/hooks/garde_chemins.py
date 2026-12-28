# SPDX-License-Identifier: MIT
"""Blocage des chemins interdits aux agents : hook « PreToolUse » de Claude Code (T0.3, T0.14, T0.15).

Ligne de commande ::

    python tools/hooks/garde_chemins.py --role {implementeur,redacteur-tests} [--racine DOSSIER]

Racine du dépôt : un chemin est dans le dépôt s'il l'est sous **l'une** des
formes de la racine (``racines_du_depot``) : le dossier deux niveaux au-dessus
du script, tel quel (``absolute``) et résolu (``resolve``) ; la variable
d'environnement ``CLAUDE_PROJECT_DIR`` si elle est définie, telle quelle et
résolue ; ``--racine`` si elle est donnée, telle quelle et résolue. Un dépôt
ouvert par un lien symbolique, une jonction, un lecteur ``subst`` ou un
chemin réseau est ainsi reconnu sous son alias comme sous son chemin réel.

Entrée standard : un objet JSON, encodé en UTF-8, qui décrit l'appel d'outil,
au moins ``{"tool_name": <chaîne>, "tool_input": <objet>}``, et ``"cwd":
<chaîne>`` (dossier courant de l'agent, traité comme facultatif). Format
confirmé par ``conception/08 Références/Hooks de Claude Code.md`` ; les autres
champs fournis par Claude Code (``session_id``, ``hook_event_name``,
``agent_type``…) sont sans effet.

Codes de sortie : 0 l'appel est autorisé, rien n'est écrit ; 2 l'appel est
refusé. Le script sort avec 2 dans **tous** ses cas d'erreur (entrée, rôle ou
arguments invalides, échec de l'import de ``check_porte2``, exception
imprévue) : pour Claude Code, tout autre code non nul laisse passer l'appel.
En cas de refus, une ligne commençant par ``BLOQUE`` est écrite en UTF-8 sur
la sortie d'erreur ; elle cite le rôle, l'outil et le chemin (ou le jeton de
commande) en cause. Rien n'est jamais écrit sur la sortie standard.

L'entrée est lue en octets et décodée en UTF-8 strict, la sortie d'erreur
écrite en octets UTF-8, quels que soient la plateforme et les réglages
d'encodage de Python.

Le cas où ce script ne démarre pas (Python introuvable) est couvert par
``onFailure: block`` dans l'en-tête de l'agent (Claude Code 2.1.295 ou plus).

Le traitement est purement textuel (aucun accès au disque, aucun appel à git,
hormis la résolution des formes de la racine par ``racines_du_depot``)
et identique sur toutes les plateformes : un chemin Windows est compris sous
Linux et inversement, sans tenir compte de la casse. Les formes détournées
d'un chemin Windows (préfixes ``\\\\?\\`` et ``\\\\.\\``, partages
administratifs ``\\\\<hôte>\\c$``, noms courts ``BIOME~1``) sont reconnues
sans lire le disque, au prix de rares refus en trop (T0.14, règles W1 à W3).

Contrat complet : ``conception/07 Tranches/T0.3 - Garde-fous.md``, section 1,
interface E et section J, complété par ``conception/07 Tranches/T0.14 -
Ajustements des agents.md``, section 1, interface E2 (règles R1 à R3 du
rédacteur de tests, I1 de l'implémenteur, W1 à W3 des deux rôles), puis par
``conception/07 Tranches/T0.15 - Dette des garde-fous.md``, section 1 (A5 :
option « noms seuls » avec une option de contenu ; S10 : mots nus terminés par
une fin de segment Windows ; S12 : noms courts derrière un segment coupé par
``:`` ; S13 : conseil du refus lié à ``--full-diff``).
Bibliothèque standard seulement ; Python 3.10 ou plus.
"""

from __future__ import annotations

import json
import os
import re
import sys
from collections.abc import Mapping, Sequence
from dataclasses import dataclass
from pathlib import Path
from types import ModuleType
from typing import Any

# Le périmètre gelé n'est défini qu'à un endroit : tools/check_porte2.py.
# L'import est protégé : s'il échoue, le module se charge quand même et
# ``main`` refuse tout appel (code 2), au lieu d'un code 1 qui laisserait
# passer l'appel.
# Pas de __pycache__ dans le dépôt à chaque appel d'outil (ni course entre hooks simultanés).
sys.dont_write_bytecode = True
# Forme résolue : sert seulement à importer check_porte2, pas à reconnaître le dépôt.
_TOOLS_DIRECTORY = Path(__file__).resolve().parent.parent
if str(_TOOLS_DIRECTORY) not in sys.path:
    sys.path.insert(0, str(_TOOLS_DIRECTORY))

check_porte2: ModuleType | None
_IMPORT_ERROR: Exception | None
try:
    import check_porte2  # noqa: E402
    _IMPORT_ERROR = None
except Exception as _exc:  # noqa: BLE001 - refus par défaut
    check_porte2 = None
    _IMPORT_ERROR = _exc

#: Rôles reconnus (nom des définitions d'agents dans ``.claude/agents/``).
ROLES: tuple[str, ...] = ("implementeur", "redacteur-tests")

#: Sources privées des briques et des applications, illisibles pour le
#: rédacteur de tests (même syntaxe que ``check_porte2.MOTIFS_PROTEGES``).
SOURCE_PATTERNS: tuple[str, ...] = ("libs/*/src/**", "apps/*/src/**")

#: Outils d'écriture et nom du champ de ``tool_input`` qui porte le chemin.
#: MultiEdit n'existe plus dans Claude Code ; il reste traité comme Edit par
#: prudence, sans critère d'acceptation qui le vise.
WRITE_TOOLS: Mapping[str, str] = {
    "Write": "file_path",
    "Edit": "file_path",
    "MultiEdit": "file_path",
    "NotebookEdit": "notebook_path",
}

#: Outils qui exécutent une commande portée par le champ ``command`` :
#: même traitement pour tous.
COMMAND_TOOLS: tuple[str, ...] = ("Bash", "PowerShell")

#: Outils toujours refusés aux deux rôles, quelle que soit leur entrée
#: (Monitor : champ de commande non documenté).
REJECTED_TOOLS: tuple[str, ...] = ("Monitor",)

#: Noms de fichiers protégés qui font examiner un jeton de commande même
#: sans séparateur de dossier (comparaison insensible à la casse, sur la fin
#: du jeton).
EXAMINED_NAMES: tuple[str, ...] = (
    "CMakeLists.txt",
    "CMakePresets.json",
    "vcpkg.json",
    "vcpkg-configuration.json",
    ".clang-format",
    ".clang-tidy",
    ".cmake",
)

#: Interpréteurs dont l'argument suivant (le script lancé) n'est pas examiné.
#: Sont reconnus aussi les noms avec version (``_INTERPRETEUR_AVEC_VERSION``).
INTERPRETERS: tuple[str, ...] = ("python", "python3", "py")

CODE_ALLOWED = 0
CODE_REJECTED = 2


@dataclass(frozen=True)
class Decision:
    """Décision du blocage pour un appel d'outil.

    ``message`` est vide si l'appel est autorisé ; sinon c'est une seule
    ligne qui commence par ``BLOQUE``.
    """

    allowed: bool
    message: str = ""


#: Séparateurs des jetons d'une commande (interface E) : blancs et ; | & < > ( ) ` ' " =.
_COMMAND_SEPARATORS = re.compile(r"[\s;|&<>()`'\"=]+")
#: Un jeton : suite maximale de caractères qui ne sont pas des séparateurs (même découpage).
_COMMAND_TOKEN = re.compile(r"[^\s;|&<>()`'\"=]+")
#: Segments d'une commande pour la recherche récursive implicite (T0.14, R3).
_SEGMENT_SEPARATORS = re.compile(r"[;|&()`\r\n]")
_LOWERCASE_EXAMINED_NAMES: tuple[str, ...] = tuple(n.lower() for n in EXAMINED_NAMES)
_ALLOWED = Decision(True, "")

# Options de l'interpréteur Python (T0.14, règle I1).
#: Options simples, sautées sans être examinées : -B, -u, -I, -OO, -Bu…
_SIMPLE_OPTION = re.compile(r"-[bBdEiIOPqRsSuv]+")
#: Option de version du lanceur Windows ``py`` : -3, -3.12, -3.12-64.
_PY_VERSION_OPTION = re.compile(r"-[0-9]+(?:\.[0-9]+)?(?:-(?:32|64))?")
#: Options -W et -X, éventuellement précédées d'options simples, argument collé (-Wignore) ou non (-W ignore).
_OPTION_WITH_ARGUMENT = re.compile(r"-[bBdEiIOPqRsSuv]*[WX](.*)")

#: Nom d'interpréteur avec version (consigne R5 après la revue de T0.14) : python3.12, pythonw3.12, python3…
_VERSIONED_INTERPRETER = re.compile(r"pythonw?[0-9]+(?:\.[0-9]+)?")

#: Forme d'un nom court Windows (8.3) : 1 à 6 caractères, ~, chiffres, extension facultative de 0 à 3 caractères.
_SHORT_NAME = re.compile(r"[^~./\\]{1,6}~[0-9]+(?:\.[^.]{0,3})?")


# ---------------------------------------------------------------------------
# Auxiliaires (purement textuels)
# ---------------------------------------------------------------------------


def _is_absolute(path: str) -> bool:
    """Chemin absolu Linux (``/…``), Windows (``X:…``) ou réseau (``\\\\serveur\\…``)."""
    return path.startswith(("/", "\\")) or re.match(r"[A-Za-z]:", path) is not None


def _split_absolute(path: str, root: tuple[str, tuple[str, ...]] | None = None
                    ) -> tuple[str, tuple[str, ...]] | None:
    """Décompose un chemin absolu en (préfixe, segments normalisés) ; ``None`` s'il est relatif.

    Préfixe : ``/``, lettre de lecteur en minuscule suivie de ``:``, ou ``//serveur/partage``.
    Si la racine est un chemin Windows, ``/c/…`` (écriture de Git Bash) désigne ``c:/…``.
    Un ``..`` qui remonterait au-dessus du préfixe est sans effet, comme sur le disque.
    """
    text = path.replace("\\", "/")
    drive = re.match(r"([A-Za-z]):", text)
    if drive:
        prefix, rest = drive.group(1).lower() + ":", text[2:]
    elif text.startswith("//"):
        pieces = [m for m in text[2:].split("/") if m]
        prefix, rest = "//" + "/".join(pieces[:2]), "/".join(pieces[2:])
    elif text.startswith("/"):
        git_bash = re.match(r"/([A-Za-z])(?:/|$)", text)
        if git_bash and root is not None and root[0].endswith(":"):
            prefix, rest = git_bash.group(1).lower() + ":", text[2:]
        else:
            prefix, rest = "/", text
    else:
        return None
    assert check_porte2 is not None
    segments = [s for s in check_porte2.normalize_path(rest).split("/") if s]
    while segments and segments[0] == "..":
        segments.pop(0)
    return prefix, tuple(segments)


def _join(base: str, path: str) -> str:
    return base.rstrip("/\\") + "/" + path


def _printable(text: Any) -> str:
    """Texte cité sur une seule ligne : caractères non imprimables échappés (``\\n``, surrogats…)."""
    if not isinstance(text, str):
        return "?"
    pieces = []
    for character in text:
        if character == " " or character.isprintable():
            pieces.append(character)
        elif ord(character) < 0x100:
            pieces.append(f"\\x{ord(character):02x}")
        elif ord(character) < 0x10000:
            pieces.append(f"\\u{ord(character):04x}")
        else:
            pieces.append(f"\\U{ord(character):08x}")
    return "".join(pieces)


def _rejection(role: Any, tool: Any, quoted: Any, reason: str) -> Decision:
    """Décision de refus. Le chemin ou le jeton est cité tel que l'agent l'a écrit."""
    role_text = _printable(role) if isinstance(role, str) and role else "?"
    tool_text = _printable(tool) if isinstance(tool, str) and tool else "?"
    quoted_text = _printable(quoted) if isinstance(quoted, str) and quoted else "-"
    return Decision(False, f"BLOQUE [{role_text}] {tool_text} {quoted_text} : {reason}")


def _write_rejection(message: str) -> None:
    """Écrit la ligne de refus en octets UTF-8 sur la sortie d'erreur ; ne lève jamais."""
    try:
        data = (message.rstrip("\n") + "\n").encode("utf-8", errors="backslashreplace")
        stream = getattr(sys.stderr, "buffer", None)
        if stream is not None:
            sys.stderr.flush()
            stream.write(data)
            stream.flush()
        elif sys.stderr is not None:
            sys.stderr.write(data.decode("utf-8"))
            sys.stderr.flush()
    except BaseException:  # noqa: BLE001 - le code 2 suffit à refuser
        pass


def _is_frozen(path: str) -> bool:
    """Chemin relatif à la racine dans le périmètre gelé, casse ignorée (Windows)."""
    if check_porte2 is None:
        raise RuntimeError("check_porte2 indisponible")
    return check_porte2.is_frozen(path, ignore_case=True)


def _decide(role: str, hook_input: Any, root: str | Sequence[str]) -> Decision:
    """Corps de ``decider`` ; peut lever (``decider`` rattrape)."""
    if role not in ROLES:
        return _rejection(role, None, None, f"rôle inconnu (attendu : {', '.join(ROLES)})")
    if not isinstance(hook_input, dict):
        return _rejection(role, None, None, "entrée illisible : ce n'est pas un objet JSON")
    tool = hook_input.get("tool_name")
    if not isinstance(tool, str):
        return _rejection(role, None, None, "entrée illisible : tool_name absent ou non textuel")
    tool_input = hook_input.get("tool_input")
    if not isinstance(tool_input, dict):
        return _rejection(role, tool, None, "entrée illisible : tool_input absent ou qui n'est pas un objet")
    cwd = hook_input.get("cwd")
    cwd = cwd if isinstance(cwd, str) and cwd else None

    if tool in REJECTED_TOOLS:
        return _rejection(role, tool, None, f"outil toujours refusé à l'agent {role}")

    if role == "implementeur":
        frozen_text = "chemin du périmètre gelé après la porte (ADR-0041) ; la CI le vérifie"
        if tool in WRITE_TOOLS:
            return _examine_path(role, tool, tool_input, WRITE_TOOLS[tool], root, cwd,
                                 _is_frozen, frozen_text)
        if tool in COMMAND_TOOLS:
            return _examine_implementer_command(role, tool, tool_input, root, cwd, _is_frozen,
                                                "la commande cite un " + frozen_text)
        return _ALLOWED

    # redacteur-tests
    private_text = "sources privées d'une brique ou d'une application (libs/*/src, apps/*/src)"
    if tool == "Read" or tool in WRITE_TOOLS:
        field = "file_path" if tool == "Read" else WRITE_TOOLS[tool]
        return _examine_path(role, tool, tool_input, field, root, cwd, is_source, private_text)
    if tool == "Grep":
        path = tool_input.get("path")
        if path is not None and not isinstance(path, str):
            return _rejection(role, tool, None, "entrée illisible : path non textuel")
        if path:
            quoted, relative_paths = path, _relative_paths(path, root, cwd)
        elif cwd is not None:
            quoted, relative_paths = cwd, _relative_paths(cwd, root)
        else:
            quoted, relative_paths = _root_list(root)[0], [""]
        if any(_is_source_or_ancestor(r) for r in relative_paths):
            return _rejection(role, tool, quoted,
                              f"recherche qui atteint des {private_text} ; viser un dossier précis (include/, tests/)")
        # W3 (b) : seulement pour le champ path (interface E2).
        if path and _has_short_name(relative_paths):
            return _rejection(role, tool, quoted, _SHORT_NAME_REASON)
        return _ALLOWED
    if tool in COMMAND_TOOLS:
        return _examine_test_writer_command(role, tool, tool_input, root, cwd, private_text)
    return _ALLOWED


#: Raison d'un refus dû à un nom court Windows dans le dépôt (T0.14, règle W3 b).
_SHORT_NAME_REASON = "nom court Windows dans le dépôt : écrire le chemin en entier"


def _is_source_or_ancestor(relative_path: str) -> bool:
    """Dossier ``src`` d'une brique ou d'une application, son contenu, ou l'un de ses ancêtres."""
    return is_source(relative_path) or is_source_ancestor(relative_path)


def _has_short_name(relative_paths: Sequence[str]) -> bool:
    """Un des chemins ramenés au dépôt contient-il un segment en forme de nom court (règle W3 b) ?"""
    return any(is_short_name(segment)
               for relative_path in relative_paths for segment in relative_path.split("/") if segment)


def _cut_suffixes(path: str) -> list[str]:
    """Suffixes (depuis le ``:``) que le retrait des fins de segments couperait dans ``chemin`` (consigne R3).

    Même découpage que ``_sans_fins_de_segments``, après les préfixes et le
    partage administratif (W1, W2) : lettre de lecteur ``X:`` du début mise
    à part, segments autres que ``.`` et ``..`` dont la partie avant le
    premier ``:`` n'est pas vide.
    """
    path = _simple_form(path, False)
    drive = path[:2] if re.match(r"[A-Za-z]:", path) else ""
    suffixes: list[str] = []
    for segment in re.split(r"[\\/]", path[len(drive):]):
        if segment in ("", ".", ".."):
            continue
        name, colon, rest = segment.partition(":")
        if colon and name:
            suffixes.append(":" + rest)
    return suffixes


def _short_name_paths(token: str, root: str | Sequence[str], cwd: str | None = None) -> list[str]:
    """Chemins ramenés au dépôt que la règle W3 (b) juge pour un jeton de commande (consigne R8, règle S12).

    Deux formes sont jugées (règle S12 de T0.15) : (1) la forme sans retrait
    des fins de segments ; (2) la forme avec ce retrait, dans laquelle chaque
    segment coupé par un ``:`` dont le suffixe ne contient pas de ``$`` est
    gardé tel qu'écrit. Ainsi ``HEAD~1:tools/tests/commun.py`` garde son
    premier segment ``HEAD~1:tools``, et la révision ``HEAD~1`` n'est pas
    prise pour un nom court (consigne R8 de T0.14) ; mais dans
    ``C:\\depot\\biome\\a:b\\..\\VCPKG~1.JSO.``, le point final de
    ``VCPKG~1.JSO.`` est retiré et le nom court reconnu. La partie qui suit
    ``<révision>:`` reste jugée à part (rédacteur, ``jetons_du_redacteur`` ;
    ``HEAD:libs/X~1/a`` reste refusé).

    Refus par défaut : si l'un des suffixes coupés contient un ``$`` (flux
    NTFS typé : ``::$DATA``, ``:$DATA``, ``:<nom>:$DATA``,
    ``:$I30:$INDEX_ALLOCATION``), la forme avec retrait de toutes les fins
    est jugée en plus, comme en T0.14 (``VCPKG~1.JSO::$DATA`` reste refusé).
    Sans segment coupé, les formes (2) et complète sont les mêmes.
    """
    forms: tuple[tuple[bool, bool], ...] = ((False, False), (True, True))
    if any("$" in suffix for suffix in _cut_suffixes(token)):
        forms += ((True, False),)
    return _relative_paths(token, root, cwd, forms=forms)


def _examine_path(role: str, tool: str, tool_input: dict, field: str, root: str | Sequence[str],
                  cwd: str | None, is_forbidden, reason: str) -> Decision:
    path = tool_input.get(field)
    if not isinstance(path, str):
        return _rejection(role, tool, None, f"entrée illisible : {field} absent ou non textuel")
    relative_paths = _relative_paths(path, root, cwd)
    if any(is_forbidden(relative_path) for relative_path in relative_paths):
        return _rejection(role, tool, path, reason)
    if _has_short_name(relative_paths):
        return _rejection(role, tool, path, _SHORT_NAME_REASON)
    return _ALLOWED


def _examine_implementer_command(role: str, tool: str, tool_input: dict, root: str | Sequence[str],
                                 cwd: str | None,
                                 is_forbidden, reason: str) -> Decision:
    """Commande de l'implémenteur : jetons de ``jetons_de_chemin`` (règles de T0.3, I1 et W3 b)."""
    command = tool_input.get("command")
    if not isinstance(command, str):
        return _rejection(role, tool, None, "entrée illisible : command absent ou non textuel")
    for token in path_tokens(command):
        relative_paths = _relative_paths(token, root, cwd)
        if any(is_forbidden(relative_path) for relative_path in relative_paths):
            return _rejection(role, tool, token, reason)
        # W3 (b) : seulement pour un jeton qui contient un séparateur (pas pour un jeton nu comme HEAD~1),
        # sans la forme dont le retrait des fins de segments a coupé un « : » (consigne R8).
        if ("/" in token or "\\" in token) and _has_short_name(_short_name_paths(token, root, cwd)):
            return _rejection(role, tool, token, _SHORT_NAME_REASON)
    return _ALLOWED


def _examine_test_writer_command(role: str, tool: str, tool_input: dict, root: str | Sequence[str],
                                 cwd: str | None, private_text: str) -> Decision:
    """Commande du rédacteur de tests : règles R1, R2, W3 (b), puis R3 (T0.14, interface E2).

    Ordre d'évaluation (consigne 2 de la fiche) : les jetons dans l'ordre de la
    commande, chacun avec sa partie ``<révision>:<chemin>`` juste après lui
    (R1, R2, puis W3 b), puis la recherche récursive implicite (R3). La ligne
    ``BLOQUE`` cite le premier jeton en cause (pour R2, le jeton entier), à
    défaut le nom de la recherche.
    """
    command = tool_input.get("command")
    if not isinstance(command, str):
        return _rejection(role, tool, None, "entrée illisible : command absent ou non textuel")
    whole_token = ""
    for token, both_bases in test_writer_tokens(command):
        if both_bases:
            # R2 : partie qui suit « <révision>: », ramenée depuis la racine ET depuis le cwd ;
            # le jeton entier est cité.
            quoted = whole_token
            relative_paths = _relative_paths(token, root)
            relative_paths += [r for r in _relative_paths(token, root, cwd) if r not in relative_paths]
            short_name_paths = _short_name_paths(token, root)
            short_name_paths += [r for r in _short_name_paths(token, root, cwd) if r not in short_name_paths]
            reason = (f"ancienne version (<révision>:<chemin>) de {private_text} ou d'un dossier qui les contient ; "
                      "viser un fichier précis hors de src/")
        else:
            # R1 : chaque jeton, ramené comme en T0.3 (cwd, à défaut la racine).
            whole_token = quoted = token
            relative_paths = _relative_paths(token, root, cwd)
            short_name_paths = _short_name_paths(token, root, cwd)
            if "" in relative_paths:
                # Consigne R11 : la racine elle-même est en cause (cd <racine>, git -C <racine>, « . »).
                reason = (f"la commande cite la racine du dépôt, qui contient des {private_text} ; "
                          "ne pas écrire la racine (cd <racine>, git -C <racine>, Set-Location <racine>) : "
                          "utiliser des chemins relatifs au dossier courant (libs/<brique>/include, ./tests)")
            else:
                reason = (f"la commande vise des {private_text} ou un dossier qui les contient ; "
                          "viser un dossier précis écrit avec un « / » (libs/<brique>/include, ./tests)")
        if any(_is_source_or_ancestor(r) for r in relative_paths):
            return _rejection(role, tool, quoted, reason)
        # W3 (b) : jeton qui contient un séparateur, et partie <révision>:<chemin> (consigne 8) ; sans la
        # forme dont le retrait des fins de segments a coupé un « : » (consigne R8).
        if (both_bases or "/" in token or "\\" in token) and _has_short_name(short_name_paths):
            return _rejection(role, tool, quoted, _SHORT_NAME_REASON)
    # R3 : recherche récursive sans dossier précis, jugée sur le dossier courant (à défaut la racine) ;
    # git show, git diff et git log, qui ne se limitent pas au dossier courant, sont jugés depuis la racine.
    found = _recursive_search(command)
    if found is not None:
        search, from_root, full_diff = found
        relative_paths = _relative_paths(cwd, root) if cwd is not None and not from_root else [""]
        if any(_is_source_or_ancestor(r) for r in relative_paths):
            # S13 (T0.15) : ce conseil seulement si --full-diff suit la sous-commande en cause et qu'elle serait
            # explicite sans lui ; sinon, conseil général des sous-commandes de git.
            if full_diff:
                advice = "retirer --full-diff, qui affiche le diff entier des commits malgré « -- »"
            elif search.startswith("git "):
                advice = ("écrire le dossier précis après « -- » (git diff origin/main -- libs/<brique>/tests/) "
                          "ou viser un fichier par <révision>:<chemin>")
            else:
                advice = "viser un dossier précis écrit avec un « / » (libs/<brique>/include, ./tests)"
            return _rejection(role, tool, search,
                              f"recherche récursive sans dossier précis, qui peut atteindre des {private_text} ; "
                              f"{advice}")
    return _ALLOWED


def _parse_arguments(argv: Sequence[str]) -> tuple[str | None, str | None, str | None]:
    """(rôle, racine, erreur) ; pas d'aide en ligne : ``-h`` et ``--help`` sont inconnus."""
    values: dict[str, str] = {}
    arguments = list(argv)
    index = 0
    while index < len(arguments):
        argument = arguments[index]
        if not isinstance(argument, str):
            return None, None, "argument non textuel"
        name, equals, value = argument.partition("=")
        if name not in ("--role", "--racine"):
            return None, None, f"argument inconnu « {argument} »"
        if not equals:
            if index + 1 >= len(arguments):
                return None, None, f"{name} sans valeur"
            value = arguments[index + 1]
            index += 1
        if name in values:
            return None, None, f"{name} donné deux fois"
        values[name] = value
        index += 1
    if "--role" not in values:
        return None, None, "--role absent"
    return values["--role"], values.get("--racine"), None


def _main(argv: Sequence[str] | None, raw_input: bytes | None) -> int:
    role, root, error = _parse_arguments(sys.argv[1:] if argv is None else argv)
    if error is not None or role is None:
        _write_rejection(f"BLOQUE [?] ? - : arguments invalides du blocage : {_printable(error)}")
        return CODE_REJECTED
    if role not in ROLES:
        _write_rejection(_rejection(role, None, None, f"rôle inconnu (attendu : {', '.join(ROLES)})").message)
        return CODE_REJECTED
    if check_porte2 is None or _IMPORT_ERROR is not None:
        _write_rejection(_rejection(role, None, None, "tools/check_porte2.py introuvable ou illisible "
                                                      f"({type(_IMPORT_ERROR).__name__})").message)
        return CODE_REJECTED

    if raw_input is None:
        stream = getattr(sys.stdin, "buffer", None)
        raw_input = stream.read() if stream is not None else b""
    try:
        text = bytes(raw_input).decode("utf-8")
    except UnicodeDecodeError:
        _write_rejection(_rejection(role, None, None, "entrée illisible : pas de l'UTF-8 valide").message)
        return CODE_REJECTED
    try:
        value = json.loads(text)
    except (ValueError, RecursionError):
        _write_rejection(_rejection(role, None, None, "entrée illisible : pas du JSON").message)
        return CODE_REJECTED

    decision = decide(role, value, repository_roots(root))
    if decision.allowed:
        return CODE_ALLOWED
    _write_rejection(decision.message)
    return CODE_REJECTED


def default_root() -> str:
    """Racine du dépôt déduite de l'emplacement du script (deux dossiers au-dessus)."""
    return str(Path(__file__).resolve().parent.parent.parent)


def _path_forms(path: Path) -> list[str]:
    """Forme telle quelle (rendue absolue) et forme résolue d'un chemin de la plateforme.

    Un chemin qui n'est pas absolu pour la plateforme (``C:\\…`` sous Linux) est
    gardé tel quel, sans résolution. Une erreur de résolution remonte : ``main``
    refuse alors l'appel.
    """
    if not path.is_absolute():
        return [str(path)]
    return [str(path), str(path.resolve())]


def repository_roots(root: str | None = None, environ: Mapping[str, str] | None = None) -> list[str]:
    """Toutes les formes sous lesquelles la racine du dépôt est reconnue, sans doublon.

    - le dossier deux niveaux au-dessus du script, tel quel (``Path.absolute``,
      liens conservés) et résolu (``Path.resolve``) ;
    - ``CLAUDE_PROJECT_DIR`` (lu dans ``environ``, défaut ``os.environ``) si
      elle est définie et non vide, telle quelle et résolue ;
    - ``racine`` (option ``--racine``) si elle est donnée, telle quelle et résolue.

    Un chemin est dans le dépôt s'il commence par l'une de ces formes ; un
    appel est refusé si l'un des chemins relatifs ainsi obtenus est interdit.
    """
    environ = os.environ if environ is None else environ
    script = Path(__file__)
    candidates = _path_forms(script.absolute().parent.parent.parent)
    candidates += _path_forms(script.resolve().parent.parent.parent)
    project_directory = environ.get("CLAUDE_PROJECT_DIR")
    if project_directory:
        candidates += _path_forms(Path(project_directory))
    if root:
        candidates = _path_forms(Path(root)) + candidates
    roots: list[str] = []
    for candidate in candidates:
        if candidate not in roots:
            roots.append(candidate)
    return roots


def _root_list(root: str | Sequence[str]) -> list[str]:
    roots = [root] if isinstance(root, str) else [r for r in root if isinstance(r, str)]
    if not roots:
        raise ValueError("aucune racine")
    return roots


def _relative_paths(path: str, root: str | Sequence[str], cwd: str | None = None,
                    forms: tuple[tuple[bool, bool], ...] = ((True, False), (False, False))) -> list[str]:
    """Chemins relatifs obtenus en ramenant ``chemin`` à chacune des racines (sans doublon).

    Chaque racine est essayée avec la forme simple complète (fins de segments
    retirées, consigne R3), puis sans ce retrait : sous Linux, ``x.`` et
    ``x`` sont deux fichiers, et un refus de l'une des formes suffit.
    ``formes`` choisit les formes essayées : couples ``(fins, garder_coupes)``
    de ``_forme_simple``.
    """
    results: list[str] = []
    for one_root in _root_list(root):
        for strip_endings, keep_cut in forms:
            relative_path = _path_in_root(path, one_root, cwd, strip_endings, keep_cut)
            if relative_path is not None and relative_path not in results:
                results.append(relative_path)
    return results


def path_in_repository(path: str, root: str | Sequence[str], cwd: str | None = None) -> str | None:
    """Ramène un chemin à un chemin relatif à la racine du dépôt, normalisé.

    ``racine`` est une racine ou une suite de formes de la racine
    (``racines_du_depot``) : le premier résultat non ``None`` est renvoyé.

    - Chemin absolu (``/…``, ``X:\\…``, ``X:/…`` ou ``\\\\serveur\\…``) : s'il
      commence par la racine (comparaison insensible à la casse, ``\\`` et
      ``/`` équivalents), renvoie la suite ; sinon ``None``.
    - Chemin relatif : résolu par rapport à ``cwd`` s'il est donné (``cwd``
      absolu, lui-même ramené à la racine ; hors du dépôt, le chemin l'est
      aussi), sinon par rapport à la racine.
    - Le résultat est normalisé par ``check_porte2.normaliser_chemin`` ; s'il
      sort de la racine (commence par ``..``), renvoie ``None``. La racine
      elle-même donne ``""``.
    - Formes Windows (T0.14) : le chemin, le ``cwd`` et la racine passent
      d'abord par ``forme_simple_windows`` (préfixes ``\\\\?\\``, ``\\\\.\\``,
      ``\\\\?\\UNC\\`` retirés, partage administratif ``\\\\<hôte>\\<lettre>$``
      lu comme le lecteur ``<lettre>:``, règles W1 et W2 ; suffixe de flux
      NTFS et points et espaces finaux de chaque segment retirés, consigne R3
      après la revue). Deux segments se
      correspondent s'ils sont égaux (casse ignorée) ou si l'un est un nom
      court qui abrège l'autre (``abrege``, dans un sens ou dans l'autre,
      règle W3 a), y compris dans le serveur et le partage d'un chemin réseau.
    """
    relative_paths = _relative_paths(path, root, cwd)
    return relative_paths[0] if relative_paths else None


def _segment_matches(segment: str, root_segment: str) -> bool:
    """Égaux (casse ignorée), ou l'un est un nom court qui abrège l'autre (règle W3 a)."""
    return (segment.lower() == root_segment.lower() or abbreviates(segment, root_segment)
            or abbreviates(root_segment, segment))


def _prefixes_match(prefix: str, root_prefix: str) -> bool:
    """Préfixes de ``_absolu`` : ``/``, lecteur ``x:`` ou ``//serveur/partage`` (segments comparés un à un)."""
    if prefix.startswith("//") and root_prefix.startswith("//"):
        pieces, root_pieces = prefix[2:].split("/"), root_prefix[2:].split("/")
        return len(pieces) == len(root_pieces) and all(
            _segment_matches(a, b) for a, b in zip(pieces, root_pieces))
    return prefix.lower() == root_prefix.lower()


def _path_in_root(path: str, root: str, cwd: str | None = None, strip_endings: bool = True,
                  keep_cut: bool = False) -> str | None:
    """``chemin_dans_depot`` pour une seule forme de la racine (``fins``, ``garder_coupes`` : voir ``_forme_simple``)."""
    if check_porte2 is None:
        raise RuntimeError("check_porte2 indisponible")
    # W1 et W2 : préfixes et partages administratifs ramenés à la forme simple, partout ;
    # fins de segments (flux NTFS, points et espaces finaux) retirées si « fins » (consigne R3),
    # sauf pour les segments coupés sans « $ » si « garder_coupes » (règle S12 de T0.15).
    path = _simple_form(path, strip_endings, keep_cut)
    root = _simple_form(root, strip_endings, keep_cut)
    cwd = _simple_form(cwd, strip_endings, keep_cut) if cwd is not None else None
    absolute_root = _split_absolute(root)
    if _is_absolute(path):
        absolute = _split_absolute(path, absolute_root)
    elif cwd is not None and _is_absolute(cwd):
        # Chemin relatif au dossier courant de l'agent : on le rend absolu avant de le
        # comparer à la racine, ce qui couvre aussi un dossier courant hors du dépôt.
        absolute = _split_absolute(_join(cwd, path), absolute_root)
    else:
        base = check_porte2.normalize_path(cwd) if cwd else ""
        relative_path = check_porte2.normalize_path(_join(base, path) if base else path)
        return None if relative_path == ".." or relative_path.startswith("../") else relative_path
    if absolute_root is None or absolute is None:
        return None
    prefix, segments = absolute
    root_prefix, root_segments = absolute_root
    if not _prefixes_match(prefix, root_prefix) or len(segments) < len(root_segments):
        return None
    # W3 (a) : un nom court peut correspondre au segment de la racine qu'il abrège, et inversement.
    if not all(_segment_matches(a, b) for a, b in zip(segments, root_segments)):
        return None
    return "/".join(segments[len(root_segments):])


def path_tokens(command: str) -> list[str]:
    """Jetons d'une commande shell qui sont examinés comme des chemins, dans l'ordre.

    1. La commande est découpée aux blancs et aux caractères
       ``; | & < > ( ) ` ' " =`` (le ``\\`` n'est pas un séparateur).
    2. Après un interpréteur de ``INTERPRETEURS`` (nom de base sans ``.exe``,
       casse ignorée), ou un nom avec version (``python3.12``,
       ``python3.12.exe``, ``pythonw3.12`` : forme ``pythonw?<n>[.<n>]``,
       consigne R5 après la revue), règle I1 de T0.14 : sont sautées, sans être examinées,
       les options simples (``-[bBdEiIOPqRsSuv]+`` : ``-B``, ``-u``, ``-OO``,
       ``-Bu``…), les options de version du lanceur ``py`` (``-3``,
       ``-3.12``, ``-3.12-64``) et les options ``-W`` et ``-X``, argument
       collé (``-Wignore``, ``-Xutf8``) ou dans le jeton suivant. Le premier
       jeton qui suit l'interpréteur et ces options (le script, ou bien
       ``-c``, ``-m``, ``-Bc``…) n'est pas examiné ; les suivants le sont.
       Refus par défaut : l'argument de ``-W`` ou ``-X`` (et ce qui lui est
       collé par ``=``, comme ``-X pycache_prefix=<dossier>``) n'est pas pris
       pour le script ; il est examiné comme un jeton ordinaire.
    3. Un jeton est examiné s'il contient ``/`` ou ``\\``, ou si lui-même ou
       sa forme sans fins se termine par l'un des ``NOMS_EXAMINES`` (casse
       ignorée ; règle S10 de T0.15). Forme sans fins : la règle des fins de
       segments (consigne R3 de T0.14) appliquée au jeton comme à un seul
       segment, c'est-à-dire suffixe retiré à partir du premier ``:`` si ce
       qui le précède n'est pas vide, puis points et espaces finaux retirés
       (``vcpkg.json.``, ``vcpkg.json::$DATA``, ``X.CMAKE:zone``). Le jeton
       renvoyé est le jeton tel qu'écrit.

    Même découpage pour Bash et PowerShell.
    """
    tokens = _linked_tokens(command)
    examined: list[str] = []

    def examine(token: str) -> None:
        if ("/" in token or "\\" in token or token.lower().endswith(_LOWERCASE_EXAMINED_NAMES)
                or _segment_without_ending(token).lower().endswith(_LOWERCASE_EXAMINED_NAMES)):
            examined.append(token)

    index = 0
    while index < len(tokens):
        token = tokens[index][0]
        examine(token)
        index += 1
        name = _base_name(token)
        if name not in INTERPRETERS and not _VERSIONED_INTERPRETER.fullmatch(name):
            continue
        # I1 : options de l'interpréteur, sautées.
        while index < len(tokens):
            option = tokens[index][0]
            if _SIMPLE_OPTION.fullmatch(option) or (name == "py" and _PY_VERSION_OPTION.fullmatch(option)):
                index += 1
                continue
            with_argument = _OPTION_WITH_ARGUMENT.fullmatch(option)
            if with_argument is None:
                break
            index += 1
            if not with_argument.group(1) and index < len(tokens):
                examine(tokens[index][0])  # argument de -W ou -X dans le jeton suivant
                index += 1
            while index < len(tokens) and tokens[index][1]:
                examine(tokens[index][0])  # suite de l'argument, collée par « = »
                index += 1
        # Le script (ou -c, -m, -Bc…) : ignoré, comme en T0.3.
        index += 1
    return examined


def _linked_tokens(command: str) -> list[tuple[str, bool]]:
    """Jetons de la commande (découpage de ``jetons_de_chemin``), chacun avec un drapeau
    « collé au jeton précédent par un seul ``=`` »."""
    tokens: list[tuple[str, bool]] = []
    previous_end: int | None = None
    for found in _COMMAND_TOKEN.finditer(command):
        linked = previous_end is not None and command[previous_end:found.start()] == "="
        tokens.append((found.group(), linked))
        previous_end = found.end()
    return tokens


def _base_name(token: str) -> str:
    """Nom de programme : après le dernier ``/`` ou ``\\``, sans ``.exe``, en minuscules."""
    name = re.split(r"[\\/]", token)[-1].lower()
    return name[: -len(".exe")] if name.endswith(".exe") else name


def is_source(path: str) -> bool:
    """Indique si un chemin relatif à la racine est dans des sources privées.

    Vrai si le chemin correspond à un motif de ``MOTIFS_SOURCES`` (casse
    ignorée), y compris le dossier ``src`` lui-même.
    """
    if check_porte2 is None:
        raise RuntimeError("check_porte2 indisponible")
    return any(check_porte2.matches(path, pattern, ignore_case=True) for pattern in SOURCE_PATTERNS)


def is_source_ancestor(path: str) -> bool:
    """Indique si un dossier relatif à la racine contient, par motif, des sources privées.

    Vrai pour ``""`` (la racine), ``libs``, ``apps``, ``libs/<x>`` et
    ``apps/<x>`` (casse ignorée) ; faux sinon.
    """
    if check_porte2 is None:
        raise RuntimeError("check_porte2 indisponible")
    normalized = check_porte2.normalize_path(path)
    segments = normalized.split("/") if normalized else []
    if not segments:
        return True
    return len(segments) <= 2 and segments[0].lower() in ("libs", "apps")


# ---------------------------------------------------------------------------
# T0.14 (contrat dans « conception/07 Tranches/T0.14 - Ajustements des
# agents.md », section 1, interface E2) : jetons du rédacteur (R1, R2),
# recherche récursive implicite (R3), formes de chemin Windows (W1 à W3).
# ---------------------------------------------------------------------------

#: Programmes de recherche toujours récursifs (nom de base, casse ignorée, sans ``.exe``).
RECURSIVE_PROGRAMS: tuple[str, ...] = ("rg", "ag", "ack", "ack-grep")

#: Programmes de recherche récursifs seulement avec une option récursive.
GREP_PROGRAMS: tuple[str, ...] = ("grep", "egrep", "fgrep")

#: Sous-commandes de git qui affichent le contenu de fichiers (``log`` seulement
#: avec ``-p``, ``--patch`` ou ``-u``).
GIT_CONTENT_SUBCOMMANDS: tuple[str, ...] = ("grep", "show", "diff", "log")

#: Options de git qui n'affichent que des noms ou des nombres : ``show``,
#: ``diff`` et ``log`` ne sont alors pas des lectures de contenu, sauf si une
#: option de contenu les accompagne (``_option_log_contenu``, règle A5 de T0.15).
GIT_NAME_ONLY_OPTIONS: tuple[str, ...] = ("--stat", "--shortstat", "--numstat", "--name-only", "--name-status")


def test_writer_tokens(command: str) -> list[tuple[str, bool]]:
    """Chemins examinés dans une commande du rédacteur de tests, dans l'ordre.

    1. La commande est découpée comme dans ``jetons_de_chemin`` (blancs et
       ``; | & < > ( ) ` ' " =``, pas au ``\\``).
    2. **Chaque** jeton est examiné, quel qu'il soit (y compris le jeton qui
       suit un interpréteur) : couple ``(jeton, False)``.
    3. Si le jeton contient ``:``, la partie qui suit le premier ``:`` est
       examinée en plus si elle n'est pas vide (forme ``<révision>:<chemin>``
       de git) : couple ``(partie, True)``, placé juste après le jeton.

    ``True`` signale une partie à ramener au dépôt à la fois depuis la racine
    et depuis le ``cwd`` (refus si l'un des deux est interdit) ; ``False``, un
    jeton ramené comme aujourd'hui (``cwd``, à défaut la racine). Commande
    vide : liste vide. Fonction pure, ne lève pas pour une chaîne.
    """
    tokens: list[tuple[str, bool]] = []
    for token in _COMMAND_TOKEN.findall(command):
        tokens.append((token, False))
        _, colon, part = token.partition(":")
        if colon and part:
            tokens.append((part, True))
    return tokens


def implicit_recursive_search(command: str) -> str | None:
    """Nom de la recherche récursive qui vise implicitement le dossier courant, sinon ``None``.

    La commande est coupée en segments aux caractères ``;``, ``|``, ``&``,
    ``(``, ``)``, accent grave et fins de ligne ; chaque segment est découpé
    en jetons comme dans ``jetons_de_chemin``. Noms de programmes comparés
    sur leur nom de base (après le dernier ``/`` ou ``\\``, sans ``.exe``,
    casse ignorée). Un segment est une **recherche récursive** si :

    - il contient un jeton de ``PROGRAMMES_RECURSIFS`` ;
    - ou il contient un jeton de ``PROGRAMMES_GREP`` et une option
      récursive : ``--recursive``, ``--dereference-recursive``, ``recurse``,
      ou un jeton qui commence par un seul ``-`` (pas ``--``) et contient
      ``r`` ou ``R`` ;
    - ou il contient le jeton ``git`` suivi, comme premier jeton qui ne
      commence pas par ``-``, de ``grep``, ``show``, ``diff``, ou ``log``
      avec ``-p``, ``--patch`` ou ``-u`` dans le segment ; pour ``show``,
      ``diff`` et ``log``, seulement si aucun jeton de
      ``OPTIONS_GIT_NOMS_SEULS`` n'est dans le segment, ou si une option
      de contenu y est aussi (règle A5 de T0.15 : ``git log -p --stat``
      affiche le contenu). Option de contenu : ``-p``, ``-u``, ``--cc``, ou
      un jeton qui commence par ``--patch``, ``-U``, ``--unified``,
      ``--word-diff``, ``--color-words`` ou ``-L`` (les variantes de ``-p``
      de ``log`` décrites plus bas).

    Pour ``rg``, ``grep`` et les autres programmes, elle est **implicite**
    si aucun jeton du segment ne contient ``/`` ou ``\\``. Renvoie, pour le
    premier segment qui est une recherche récursive implicite, ``"rg"``,
    ``"ag"``, ``"ack"``, ``"ack-grep"``, ``"grep"``, ``"egrep"``,
    ``"fgrep"``, ``"git grep"``, ``"git show"``, ``"git diff"`` ou
    ``"git log"`` ; ``None`` sinon. Fonction pure.

    Sous-commandes de git (consigne R1 transmise après la revue de T0.14) :
    un jeton qui contient ``/`` ne suffit plus, car une révision en contient
    souvent (``origin/main``, ``tranche/T0.3-garde-fous``). Seuls les jetons
    qui suivent la sous-commande comptent ; la recherche est **explicite**
    seulement si :

    - un jeton ``--`` est présent, suivi d'au moins un chemin, et **chaque**
      chemin qui le suit contient ``/`` ou ``\\``, sans caractère de motif
      (``*``, ``?``, ``[``) et sans commencer par ``:`` (chemin « magique »
      de git : ``:/``, ``:(top)``, ``:!``…) ;
    - ou, sans ``--``, chaque argument (jeton qui ne commence pas par ``-``
      et n'est pas collé au précédent par ``=``, le premier étant laissé de
      côté pour ``grep``, car c'est le motif) est de la forme
      ``<révision>:<chemin>`` avec un chemin non vide, sans commencer par
      ``:`` ; il en faut au moins un.

    Avec ``--full-diff`` (consigne R9 après la contre-revue), la recherche
    n'est jamais explicite : git affiche alors le diff entier des commits
    retenus, au-delà des chemins écrits après ``--``.

    Refus par défaut (consigne 6 de la fiche) : la sous-commande de git est
    le **premier** jeton qui suit ``git`` parmi ``grep``, ``show``, ``diff``
    et ``log``, même précédé d'options ou d'autres mots (``git -c a=b grep
    x``, ``git --no-pager diff``, ``git stash show``) ; un tel mot employé
    comme argument (``git commit -m diff``) donne un refus en trop. Pour
    ``log``, les variantes de ``-p`` comptent aussi : ``--patch…``
    (``--patch-with-stat``), ``-U<n>``, ``--unified``, ``--word-diff``,
    ``--color-words``, ``--cc``, ainsi que ``-L`` (historique d'un
    intervalle de lignes, qui affiche le contenu). Un programme désigné par
    un chemin (``/usr/bin/grep -r x``, ``C:\\Git\\cmd\\git.exe grep x``) est
    reconnu par son nom de base, et ce jeton-là ne compte pas pour juger la
    recherche explicite : seuls les **autres** jetons du segment sont
    cherchés pour un ``/`` ou un ``\\``.
    """
    found = _recursive_search(command)
    return found[0] if found is not None else None


def _recursive_search(command: str) -> tuple[str, bool, bool] | None:
    """``(nom, depuis_racine, full_diff)`` de la première recherche récursive implicite, sinon ``None``.

    ``depuis_racine`` est vrai pour ``git show``, ``git diff`` et ``git log``,
    qui ne se limitent pas au dossier courant, et pour ``git grep`` quand un
    chemin « magique » (jeton qui commence par ``:``, comme ``:/``) peut
    viser la racine : la recherche est alors jugée comme lancée depuis la
    racine, quel que soit le ``cwd`` (consigne R1 après la revue de T0.14).

    ``full_diff`` est vrai si ``--full-diff`` suit la sous-commande de git en
    cause, dans son segment, et qu'elle serait explicite sans lui : c'est
    alors la seule cause du refus (règle S13 de T0.15, qui choisit le conseil).
    """
    for segment in _SEGMENT_SEPARATORS.split(command):
        found = _recursive_search_in_segment(_linked_tokens(segment))
        if found is not None:
            return found
    return None


def _is_content_option(token: str) -> bool:
    """Option de git qui affiche le contenu des fichiers (``-p``, ``--patch``, ``-u``, ``-L`` et variantes).

    Fait de ``git log`` une lecture de contenu, et annule l'effet d'une option
    « noms seuls » pour ``show``, ``diff`` et ``log`` (règle A5 de T0.15).
    """
    return token in ("-p", "-u", "--cc") or token.startswith(
        ("--patch", "-U", "--unified", "--word-diff", "--color-words", "-L"))


def _is_precise_git_path(token: str) -> bool:
    """Chemin écrit après ``--`` qui borne une sous-commande de git : avec ``/`` ou ``\\``, sans motif ni magie."""
    return (("/" in token or "\\" in token) and not token.startswith(":")
            and not any(character in token for character in "*?["))


def _is_revision_path(token: str) -> bool:
    """Jeton de la forme ``<révision>:<chemin>``, chemin non vide, qui ne commence pas par ``:``."""
    _, colon, part = token.partition(":")
    return bool(colon and part) and not token.startswith(":")


def _is_explicit_git(subcommand: str, following: list[tuple[str, bool]]) -> bool:
    """La sous-commande de git (jetons ``suite`` qui la suivent) vise-t-elle un chemin précis (consigne R1) ?"""
    words = [token for token, _ in following]
    if any(token.startswith(":") for token in words):
        return False  # chemin « magique » (:/, :(top), :!…) ou :<chemin> de l'index : jamais précis
    if "--full-diff" in words:
        return False  # consigne R9 : le diff entier des commits retenus est affiché, la borne -- ne limite rien
    if "--" in words:
        paths = words[words.index("--") + 1:]
        return bool(paths) and all(_is_precise_git_path(token) for token in paths)
    arguments = [token for token, linked in following if not linked and not token.startswith("-")]
    if subcommand == "grep":
        arguments = arguments[1:]  # le motif
    return bool(arguments) and all(_is_revision_path(token) for token in arguments)


def _full_diff_is_cause(subcommand: str, following: list[tuple[str, bool]]) -> bool:
    """``--full-diff`` suit-il la sous-commande de git (jetons ``suite``), qui serait explicite sans lui (S13) ?"""
    return (any(token == "--full-diff" for token, _ in following)
            and _is_explicit_git(subcommand, [(token, linked) for token, linked in following
                                              if token != "--full-diff"]))


def _recursive_search_in_segment(linked_tokens: list[tuple[str, bool]]) -> tuple[str, bool, bool] | None:
    """``(nom, depuis_racine, full_diff)`` de la recherche récursive implicite d'un segment déjà découpé, sinon
    ``None`` (voir ``_recherche_recursive``)."""
    tokens = [token for token, _ in linked_tokens]

    def is_implicit(program: int) -> bool:
        # Dossier ou fichier explicite (jugé par la règle R1) : un jeton autre que le programme
        # lui-même contient un séparateur. Le chemin du programme (/usr/bin/grep) ne compte pas.
        return not any("/" in token or "\\" in token for k, token in enumerate(tokens) if k != program)

    names = [_base_name(token) for token in tokens]
    for index, name in enumerate(names):
        if name != "git":
            continue
        position = next((k for k in range(index + 1, len(tokens)) if tokens[k].lower() in GIT_CONTENT_SUBCOMMANDS),
                        None)
        if position is None:
            continue
        subcommand = tokens[position].lower()
        following = linked_tokens[position + 1:]
        if _is_explicit_git(subcommand, following):
            continue
        if subcommand == "grep":
            # git grep se limite au dossier courant, sauf chemin « magique » (:/…) qui vise la racine.
            magic = any(token.startswith(":") for token, _ in following)
            return "git grep", magic, _full_diff_is_cause(subcommand, following)
        shows_content = any(_is_content_option(token) for token in tokens)
        # A5 (T0.15) : une option « noms seuls » ne protège plus si une option de contenu l'accompagne.
        if any(token in GIT_NAME_ONLY_OPTIONS for token in tokens) and not shows_content:
            continue
        if subcommand != "log" or shows_content:
            return f"git {subcommand}", True, _full_diff_is_cause(subcommand, following)
    for index, name in enumerate(names):
        if name in RECURSIVE_PROGRAMS and is_implicit(index):
            return name, False, False
    has_recursive_option = any(
        token in ("--recursive", "--dereference-recursive", "recurse")
        or (token.startswith("-") and not token.startswith("--") and ("r" in token or "R" in token))
        for token in tokens)
    if has_recursive_option:
        for index, name in enumerate(names):
            if name in GREP_PROGRAMS and is_implicit(index):
                return name, False, False
    return None


def is_short_name(segment: str) -> bool:
    """Indique si un segment de chemin a la forme d'un nom court Windows (8.3).

    Forme : 1 à 6 caractères autres que ``~``, ``.``, ``/`` et ``\\``, puis
    ``~``, puis un ou plusieurs chiffres, puis éventuellement ``.`` et 0 à 3
    caractères autres que ``.`` (casse ignorée). Exemples vrais : ``BIOME~1``,
    ``PROGRA~1``, ``VERSIO~1.CPP`` ; faux : ``biome``, ``~1``, ``ABCDEFG~1``,
    ``x~``, ``x~1.long``. Fonction pure.

    Un espace avant ``~`` est admis (consigne 7 de la fiche : refus en cas de
    doute) : ``A B~1`` a la forme d'un nom court, même si Windows n'en
    produit pas de tel.
    """
    return isinstance(segment, str) and _SHORT_NAME.fullmatch(segment) is not None


def abbreviates(short: str, long: str) -> bool:
    """Indique si ``court`` (nom court) peut abréger le segment ``long``.

    Vrai si ``est_nom_court(court)`` et si ``long``, mis en majuscules et
    privé de ses espaces et de ses points, commence par la partie de
    ``court`` qui précède ``~``, mise en majuscules. Approximation
    volontairement large (elle ne lit pas le disque) : elle peut reconnaître
    une abréviation que Windows n'aurait pas produite, ce qui ne donne que
    des refus en trop. Fonction pure.
    """
    if not is_short_name(short) or not isinstance(long, str):
        return False
    stem = short.split("~", 1)[0].upper()
    return long.upper().replace(" ", "").replace(".", "").startswith(stem)


#: ``\\?\UNC\`` (ou ``\\.\UNC\``), avec ``\`` ou ``/`` : remplacé par les deux premiers séparateurs (W1).
_UNC_PREFIX = re.compile(r"([\\/])([\\/])[?.][\\/]UNC[\\/]", re.IGNORECASE)
#: ``\\?\`` ou ``\\.\`` suivi d'une lettre de lecteur : préfixe retiré (W1).
_DRIVE_PREFIX = re.compile(r"[\\/]{2}[?.][\\/](?=[A-Za-z]:)")
#: Partage administratif ``\\<hôte>\<lettre>$`` (fin du chemin ou séparateur ensuite), quel que soit l'hôte (W2).
_ADMINISTRATIVE_SHARE = re.compile(r"[\\/]{2}[^\\/]+[\\/]([A-Za-z])\$(?=[\\/]|$)")


def _segment_without_ending(segment: str, keep_cut: bool = False) -> str:
    """Un segment sans son suffixe de flux NTFS, puis sans ses points et espaces finaux (consigne R3 de T0.14).

    Suffixe : tout ce qui suit le premier ``:``, si ce qui le précède n'est pas
    vide. ``.``, ``..`` et un segment fait seulement de points et d'espaces
    restent tels quels. Avec ``garder_coupes`` (règle S12 de T0.15), un
    segment coupé par un ``:`` dont le suffixe ne contient pas de ``$`` est
    gardé tel qu'écrit (ni suffixe ni points ou espaces finaux retirés).
    Sert aussi à la forme sans fins d'un mot nu (règle S10 de T0.15).
    """
    if segment in ("", ".", ".."):
        return segment
    name, colon, rest = segment.partition(":")
    if colon and name and keep_cut and "$" not in rest:
        return segment
    simple = name if colon and name else segment
    if simple not in (".", ".."):
        simple = simple.rstrip(" .")
    return simple or segment


def _without_segment_endings(path: str, keep_cut: bool = False) -> str:
    """Retire de chaque segment le suffixe de flux NTFS, puis les points et espaces finaux (consigne R3).

    ``garder_coupes`` : voir ``_segment_sans_fins`` (règle S12 de T0.15).
    """
    drive = path[:2] if re.match(r"[A-Za-z]:", path) else ""
    pieces = re.split(r"([\\/])", path[len(drive):])
    for index in range(0, len(pieces), 2):  # indices pairs : segments ; impairs : séparateurs
        pieces[index] = _segment_without_ending(pieces[index], keep_cut)
    return drive + "".join(pieces)


def simple_windows_form(path: str) -> str:
    """Retire d'un chemin Windows les préfixes et les fins qui ne changent pas sa cible.

    - ``\\\\?\\`` ou ``\\\\.\\`` suivi d'une lettre de lecteur : préfixe retiré
      (``\\\\?\\C:\\x`` → ``C:\\x``) ;
    - ``\\\\?\\UNC\\`` : remplacé par ``\\\\`` (``\\\\?\\UNC\\srv\\p\\x`` →
      ``\\\\srv\\p\\x``), puis la règle suivante s'applique ;
    - partage administratif ``\\\\<hôte>\\<lettre>$\\reste``, **quel que soit
      l'hôte** : ``<lettre>:\\reste`` (refus par défaut : un tel chemin sur
      une autre machine est traité comme local) ;
    - les mêmes formes écrites avec ``/`` sont reconnues ; le reste du chemin
      garde ses séparateurs ; tout autre chemin est renvoyé tel quel, aux
      fins de segments près (point suivant).

    Fins de segments (consigne R3 transmise après la revue de T0.14), après
    le retrait des préfixes et avant la lecture du partage administratif :
    dans chaque segment autre que ``.`` et ``..`` (la lettre de lecteur
    ``X:`` du début mise à part), le suffixe de flux NTFS est retiré
    (``::$DATA``, ``:$DATA``, ``:<nom>:<type>``, ``:<nom>`` : tout ce qui
    suit le premier ``:``, si ce qui le précède n'est pas vide), puis les
    points et espaces finaux. Windows retire de même le point final d'un
    segment et les points et espaces finaux du dernier ; la règle, plus
    large, ne donne que des refus en trop. Un segment fait seulement de
    points et d'espaces (``...``) est laissé tel quel, pour qu'un chemin
    relatif ne devienne jamais absolu.

    Fonction pure, sans accès au disque.

    Refus par défaut : ``\\\\.\\UNC\\`` est traité comme ``\\\\?\\UNC\\``, et
    ``UNC`` est reconnu quelle que soit sa casse. Les blocages jugent aussi
    le chemin sans ce retrait des fins de segments (``_relatifs``) : un
    chemin est refusé si l'une des deux formes est interdite.
    """
    return _simple_form(path, strip_endings=True)


def _simple_form(path: str, strip_endings: bool, keep_cut: bool = False) -> str:
    """``forme_simple_windows`` ; avec ``fins`` faux, sans le retrait des fins de segments ; avec
    ``garder_coupes``, sans ce retrait pour les segments coupés par un ``:`` sans ``$`` (règle S12)."""
    unc = _UNC_PREFIX.match(path)
    if unc:
        path = unc.group(1) + unc.group(2) + path[unc.end():]
    else:
        drive = _DRIVE_PREFIX.match(path)
        if drive:
            path = path[drive.end():]
    if strip_endings:
        path = _without_segment_endings(path, keep_cut)
    share = _ADMINISTRATIVE_SHARE.match(path)
    if share:
        return share.group(1) + ":" + path[share.end():]
    return path


def decide(role: str, hook_input: Any, root: str | Sequence[str]) -> Decision:
    """Décide si l'appel d'outil décrit par ``entree`` est autorisé pour ``role``.

    Règles (``p`` désigne le chemin ramené par ``chemin_dans_depot`` ; un
    chemin hors du dépôt est toujours autorisé ; si ``racine`` est une suite
    de formes de la racine, le chemin est ramené à chacune et l'appel est
    refusé si l'un des résultats est interdit) :

    implementeur
      - outils de ``OUTILS_ECRITURE`` (Write, Edit, NotebookEdit ; MultiEdit
        par prudence) : refus si ``check_porte2.est_protege(p, ignorer_casse=True)`` ;
      - outils de ``OUTILS_COMMANDE`` (Bash, PowerShell) : refus si un jeton
        de ``jetons_de_chemin`` (options de l'interpréteur sautées, règle
        I1) désigne un chemin protégé ;
      - outils de ``OUTILS_REFUSES`` (Monitor) : refus ;
      - tout autre outil : autorisé.

    redacteur-tests
      - Read et outils de ``OUTILS_ECRITURE`` : refus si ``est_source(p)`` ;
      - Grep : chemin ``path`` de ``tool_input``, à défaut ``cwd`` de
        l'entrée, à défaut la racine ; refus si ``est_source(p)`` ou
        ``est_ancetre_de_sources(p)`` ;
      - outils de ``OUTILS_COMMANDE`` (T0.14) : refus si l'une des règles
        refuse, évaluées dans cet ordre : jetons de ``jetons_du_redacteur``
        dans l'ordre de la commande, chacun ramené au dépôt (R1 : jeton
        ramené par rapport au ``cwd``, à défaut la racine ; R2 : partie
        ``<révision>:<chemin>`` ramenée depuis la racine et depuis le
        ``cwd``) et refusé s'il désigne un chemin ``q`` avec
        ``est_source(q)`` ou ``est_ancetre_de_sources(q)`` ; puis R3 : si
        ``recherche_recursive_implicite`` trouve une recherche, refus si le
        ``cwd`` (à défaut la racine) est un tel dossier ; ``git show``,
        ``git diff`` et ``git log``, et ``git grep`` avec un chemin
        « magique » (``:/``), sont jugés depuis la racine quel que soit le
        ``cwd``, donc toujours refusés (consigne R1 après la revue). Citation : le jeton
        tel qu'écrit (pour R2, le jeton entier), ou le nom de la recherche ;
        quand un jeton R1 désigne la racine elle-même (``cd <racine>``,
        ``git -C <racine>``, ``.``), la raison conseille des chemins relatifs
        au dossier courant (consigne R11 après la contre-revue) ;
      - outils de ``OUTILS_REFUSES`` : refus ;
      - tout autre outil (Glob…) : autorisé.

    Deux rôles, règle W3 (b) : un chemin ramené au dépôt qui contient un
    segment en forme de nom court (``est_nom_court``) est refusé (« nom
    court Windows dans le dépôt ») pour Write, Edit, NotebookEdit, pour le
    rédacteur aussi Read et le ``path`` de Grep, pour les jetons de commande
    examinés qui contiennent ``/`` ou ``\\`` et pour la partie
    ``<révision>:<chemin>`` d'un jeton du rédacteur ; jamais pour un jeton nu
    (``HEAD~1``). Ce contrôle vient après celui du périmètre gelé ou des
    sources, pour chaque chemin ou jeton. Pour un jeton de commande, W3 (b)
    juge la forme sans retrait des fins de segments et la forme avec ce
    retrait dans laquelle chaque segment coupé par un ``:`` sans ``$`` dans
    son suffixe est gardé tel qu'écrit (règle S12 de T0.15) ; si un suffixe
    coupé contient ``$`` (flux NTFS typé), la forme avec retrait de toutes
    les fins est jugée en plus : ``HEAD~1:tools/tests/commun.py`` passe
    (consigne R8 après la contre-revue de T0.14), ``VCPKG~1.JSO::$DATA`` et
    ``C:\\depot\\biome\\a:b\\..\\VCPKG~1.JSO.`` sont refusés.

    Entrée illisible (pas un objet, ``tool_name`` absent ou non textuel,
    ``tool_input`` absent ou qui n'est pas un objet, champ de chemin ou
    ``command`` absent ou non textuel pour un outil concerné, le ``path`` de
    Grep étant facultatif) ou rôle hors de ``ROLES`` : refus. Les clés
    inconnues et l'ordre des clés sont sans effet. Ne lit pas le disque et
    ne lève jamais : toute valeur JSON donne une ``Decision``.
    """
    try:
        return _decide(role, hook_input, root)
    except Exception as exc:  # noqa: BLE001 - refus par défaut, decider ne lève jamais
        tool = hook_input.get("tool_name") if isinstance(hook_input, dict) else None
        return _rejection(role, tool, "-", f"erreur interne du blocage ({type(exc).__name__})")


def main(argv: Sequence[str] | None = None, raw_input: bytes | None = None) -> int:
    """Point d'entrée : lit l'entrée, décide, renvoie 0 ou 2. Ne lève jamais.

    Options : ``--role`` (obligatoire), ``--racine`` (facultative) ; la
    décision porte sur toutes les formes de ``racines_du_depot(--racine)``,
    dont celles de ``racine_par_defaut()`` et de ``CLAUDE_PROJECT_DIR`` ; aucune option d'aide (``-h`` et ``--help``
    sont des options inconnues). ``entree`` : octets qui remplacent l'entrée
    standard (tests) ; sinon ``sys.stdin.buffer`` est lu en entier.

    Refus (message ``BLOQUE`` sur la sortie d'erreur, code 2) : arguments
    invalides ou inconnus, rôle inconnu, entrée qui n'est pas de l'UTF-8
    valide ou pas du JSON, échec de l'import de ``check_porte2``
    (``_ERREUR_IMPORT``), décision de refus, et toute exception imprévue,
    rattrapée ici. Le message est écrit en octets UTF-8 sur
    ``sys.stderr.buffer`` si ce tampon existe, sinon en texte sur
    ``sys.stderr``. Rien n'est écrit sur la sortie standard.
    """
    try:
        return _main(argv, raw_input)
    except BaseException as exc:  # noqa: BLE001 - refus par défaut : jamais de code 1
        _write_rejection(f"BLOQUE [?] ? - : erreur interne du blocage ({type(exc).__name__})")
        return CODE_REJECTED


if __name__ == "__main__":
    # Dernier filet : même ici, aucune sortie avec un code autre que 0 ou 2.
    try:
        _code = main()
    except BaseException:  # noqa: BLE001 - refus par défaut
        _code = CODE_REJECTED
        try:
            sys.stderr.buffer.write("BLOQUE [?] ? - : erreur interne du blocage\n".encode("utf-8"))
            sys.stderr.buffer.flush()
        except BaseException:  # noqa: BLE001
            pass
    sys.exit(_code if _code in (CODE_ALLOWED, CODE_REJECTED) else CODE_REJECTED)
