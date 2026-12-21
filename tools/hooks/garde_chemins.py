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
_DOSSIER_OUTILS = Path(__file__).resolve().parent.parent
if str(_DOSSIER_OUTILS) not in sys.path:
    sys.path.insert(0, str(_DOSSIER_OUTILS))

check_porte2: ModuleType | None
_ERREUR_IMPORT: Exception | None
try:
    import check_porte2  # noqa: E402
    _ERREUR_IMPORT = None
except Exception as _exc:  # noqa: BLE001 - refus par défaut
    check_porte2 = None
    _ERREUR_IMPORT = _exc

#: Rôles reconnus (nom des définitions d'agents dans ``.claude/agents/``).
ROLES: tuple[str, ...] = ("implementeur", "redacteur-tests")

#: Sources privées des briques et des applications, illisibles pour le
#: rédacteur de tests (même syntaxe que ``check_porte2.MOTIFS_PROTEGES``).
MOTIFS_SOURCES: tuple[str, ...] = ("libs/*/src/**", "apps/*/src/**")

#: Outils d'écriture et nom du champ de ``tool_input`` qui porte le chemin.
#: MultiEdit n'existe plus dans Claude Code ; il reste traité comme Edit par
#: prudence, sans critère d'acceptation qui le vise.
OUTILS_ECRITURE: Mapping[str, str] = {
    "Write": "file_path",
    "Edit": "file_path",
    "MultiEdit": "file_path",
    "NotebookEdit": "notebook_path",
}

#: Outils qui exécutent une commande portée par le champ ``command`` :
#: même traitement pour tous.
OUTILS_COMMANDE: tuple[str, ...] = ("Bash", "PowerShell")

#: Outils toujours refusés aux deux rôles, quelle que soit leur entrée
#: (Monitor : champ de commande non documenté).
OUTILS_REFUSES: tuple[str, ...] = ("Monitor",)

#: Noms de fichiers protégés qui font examiner un jeton de commande même
#: sans séparateur de dossier (comparaison insensible à la casse, sur la fin
#: du jeton).
NOMS_EXAMINES: tuple[str, ...] = (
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
INTERPRETEURS: tuple[str, ...] = ("python", "python3", "py")

CODE_AUTORISE = 0
CODE_REFUSE = 2


@dataclass(frozen=True)
class Decision:
    """Décision du blocage pour un appel d'outil.

    ``message`` est vide si l'appel est autorisé ; sinon c'est une seule
    ligne qui commence par ``BLOQUE``.
    """

    autorise: bool
    message: str = ""


#: Séparateurs des jetons d'une commande (interface E) : blancs et ; | & < > ( ) ` ' " =.
_SEPARATEURS_COMMANDE = re.compile(r"[\s;|&<>()`'\"=]+")
#: Un jeton : suite maximale de caractères qui ne sont pas des séparateurs (même découpage).
_JETON_COMMANDE = re.compile(r"[^\s;|&<>()`'\"=]+")
#: Segments d'une commande pour la recherche récursive implicite (T0.14, R3).
_SEPARATEURS_SEGMENTS = re.compile(r"[;|&()`\r\n]")
_NOMS_EXAMINES_MINUSCULES: tuple[str, ...] = tuple(n.lower() for n in NOMS_EXAMINES)
_AUTORISE = Decision(True, "")

# Options de l'interpréteur Python (T0.14, règle I1).
#: Options simples, sautées sans être examinées : -B, -u, -I, -OO, -Bu…
_OPTION_SIMPLE = re.compile(r"-[bBdEiIOPqRsSuv]+")
#: Option de version du lanceur Windows ``py`` : -3, -3.12, -3.12-64.
_OPTION_VERSION_PY = re.compile(r"-[0-9]+(?:\.[0-9]+)?(?:-(?:32|64))?")
#: Options -W et -X, éventuellement précédées d'options simples, argument collé (-Wignore) ou non (-W ignore).
_OPTION_AVEC_ARGUMENT = re.compile(r"-[bBdEiIOPqRsSuv]*[WX](.*)")

#: Nom d'interpréteur avec version (consigne R5 après la revue de T0.14) : python3.12, pythonw3.12, python3…
_INTERPRETEUR_AVEC_VERSION = re.compile(r"pythonw?[0-9]+(?:\.[0-9]+)?")

#: Forme d'un nom court Windows (8.3) : 1 à 6 caractères, ~, chiffres, extension facultative de 0 à 3 caractères.
_NOM_COURT = re.compile(r"[^~./\\]{1,6}~[0-9]+(?:\.[^.]{0,3})?")


# ---------------------------------------------------------------------------
# Auxiliaires (purement textuels)
# ---------------------------------------------------------------------------


def _est_absolu(chemin: str) -> bool:
    """Chemin absolu Linux (``/…``), Windows (``X:…``) ou réseau (``\\\\serveur\\…``)."""
    return chemin.startswith(("/", "\\")) or re.match(r"[A-Za-z]:", chemin) is not None


def _absolu(chemin: str, racine: tuple[str, tuple[str, ...]] | None = None
            ) -> tuple[str, tuple[str, ...]] | None:
    """Décompose un chemin absolu en (préfixe, segments normalisés) ; ``None`` s'il est relatif.

    Préfixe : ``/``, lettre de lecteur en minuscule suivie de ``:``, ou ``//serveur/partage``.
    Si la racine est un chemin Windows, ``/c/…`` (écriture de Git Bash) désigne ``c:/…``.
    Un ``..`` qui remonterait au-dessus du préfixe est sans effet, comme sur le disque.
    """
    texte = chemin.replace("\\", "/")
    lecteur = re.match(r"([A-Za-z]):", texte)
    if lecteur:
        prefixe, reste = lecteur.group(1).lower() + ":", texte[2:]
    elif texte.startswith("//"):
        morceaux = [m for m in texte[2:].split("/") if m]
        prefixe, reste = "//" + "/".join(morceaux[:2]), "/".join(morceaux[2:])
    elif texte.startswith("/"):
        git_bash = re.match(r"/([A-Za-z])(?:/|$)", texte)
        if git_bash and racine is not None and racine[0].endswith(":"):
            prefixe, reste = git_bash.group(1).lower() + ":", texte[2:]
        else:
            prefixe, reste = "/", texte
    else:
        return None
    assert check_porte2 is not None
    segments = [s for s in check_porte2.normaliser_chemin(reste).split("/") if s]
    while segments and segments[0] == "..":
        segments.pop(0)
    return prefixe, tuple(segments)


def _joindre(base: str, chemin: str) -> str:
    return base.rstrip("/\\") + "/" + chemin


def _propre(texte: Any) -> str:
    """Texte cité sur une seule ligne : caractères non imprimables échappés (``\\n``, surrogats…)."""
    if not isinstance(texte, str):
        return "?"
    morceaux = []
    for caractere in texte:
        if caractere == " " or caractere.isprintable():
            morceaux.append(caractere)
        elif ord(caractere) < 0x100:
            morceaux.append(f"\\x{ord(caractere):02x}")
        elif ord(caractere) < 0x10000:
            morceaux.append(f"\\u{ord(caractere):04x}")
        else:
            morceaux.append(f"\\U{ord(caractere):08x}")
    return "".join(morceaux)


def _refus(role: Any, outil: Any, cite: Any, raison: str) -> Decision:
    """Décision de refus. Le chemin ou le jeton est cité tel que l'agent l'a écrit."""
    role_texte = _propre(role) if isinstance(role, str) and role else "?"
    outil_texte = _propre(outil) if isinstance(outil, str) and outil else "?"
    cite_texte = _propre(cite) if isinstance(cite, str) and cite else "-"
    return Decision(False, f"BLOQUE [{role_texte}] {outil_texte} {cite_texte} : {raison}")


def _ecrire_refus(message: str) -> None:
    """Écrit la ligne de refus en octets UTF-8 sur la sortie d'erreur ; ne lève jamais."""
    try:
        octets = (message.rstrip("\n") + "\n").encode("utf-8", errors="backslashreplace")
        flux = getattr(sys.stderr, "buffer", None)
        if flux is not None:
            sys.stderr.flush()
            flux.write(octets)
            flux.flush()
        elif sys.stderr is not None:
            sys.stderr.write(octets.decode("utf-8"))
            sys.stderr.flush()
    except BaseException:  # noqa: BLE001 - le code 2 suffit à refuser
        pass


def _est_gele(chemin: str) -> bool:
    """Chemin relatif à la racine dans le périmètre gelé, casse ignorée (Windows)."""
    if check_porte2 is None:
        raise RuntimeError("check_porte2 indisponible")
    return check_porte2.est_protege(chemin, ignorer_casse=True)


def _decider(role: str, entree: Any, racine: str | Sequence[str]) -> Decision:
    """Corps de ``decider`` ; peut lever (``decider`` rattrape)."""
    if role not in ROLES:
        return _refus(role, None, None, f"rôle inconnu (attendu : {', '.join(ROLES)})")
    if not isinstance(entree, dict):
        return _refus(role, None, None, "entrée illisible : ce n'est pas un objet JSON")
    outil = entree.get("tool_name")
    if not isinstance(outil, str):
        return _refus(role, None, None, "entrée illisible : tool_name absent ou non textuel")
    entree_outil = entree.get("tool_input")
    if not isinstance(entree_outil, dict):
        return _refus(role, outil, None, "entrée illisible : tool_input absent ou qui n'est pas un objet")
    cwd = entree.get("cwd")
    cwd = cwd if isinstance(cwd, str) and cwd else None

    if outil in OUTILS_REFUSES:
        return _refus(role, outil, None, f"outil toujours refusé à l'agent {role}")

    if role == "implementeur":
        gele = "chemin du périmètre gelé après la porte (ADR-0041) ; la CI le vérifie"
        if outil in OUTILS_ECRITURE:
            return _examiner_chemin(role, outil, entree_outil, OUTILS_ECRITURE[outil], racine, cwd,
                                    _est_gele, gele)
        if outil in OUTILS_COMMANDE:
            return _examiner_commande(role, outil, entree_outil, racine, cwd, _est_gele,
                                      "la commande cite un " + gele)
        return _AUTORISE

    # redacteur-tests
    prive = "sources privées d'une brique ou d'une application (libs/*/src, apps/*/src)"
    if outil == "Read" or outil in OUTILS_ECRITURE:
        champ = "file_path" if outil == "Read" else OUTILS_ECRITURE[outil]
        return _examiner_chemin(role, outil, entree_outil, champ, racine, cwd, est_source, prive)
    if outil == "Grep":
        chemin = entree_outil.get("path")
        if chemin is not None and not isinstance(chemin, str):
            return _refus(role, outil, None, "entrée illisible : path non textuel")
        if chemin:
            cite, relatifs = chemin, _relatifs(chemin, racine, cwd)
        elif cwd is not None:
            cite, relatifs = cwd, _relatifs(cwd, racine)
        else:
            cite, relatifs = _liste_racines(racine)[0], [""]
        if any(_source_ou_ancetre(r) for r in relatifs):
            return _refus(role, outil, cite,
                          f"recherche qui atteint des {prive} ; viser un dossier précis (include/, tests/)")
        # W3 (b) : seulement pour le champ path (interface E2).
        if chemin and _nom_court_dans(relatifs):
            return _refus(role, outil, cite, _RAISON_NOM_COURT)
        return _AUTORISE
    if outil in OUTILS_COMMANDE:
        return _examiner_commande_redacteur(role, outil, entree_outil, racine, cwd, prive)
    return _AUTORISE


#: Raison d'un refus dû à un nom court Windows dans le dépôt (T0.14, règle W3 b).
_RAISON_NOM_COURT = "nom court Windows dans le dépôt : écrire le chemin en entier"


def _source_ou_ancetre(relatif: str) -> bool:
    """Dossier ``src`` d'une brique ou d'une application, son contenu, ou l'un de ses ancêtres."""
    return est_source(relatif) or est_ancetre_de_sources(relatif)


def _nom_court_dans(relatifs: Sequence[str]) -> bool:
    """Un des chemins ramenés au dépôt contient-il un segment en forme de nom court (règle W3 b) ?"""
    return any(est_nom_court(segment) for relatif in relatifs for segment in relatif.split("/") if segment)


def _suffixes_coupes(chemin: str) -> list[str]:
    """Suffixes (depuis le ``:``) que le retrait des fins de segments couperait dans ``chemin`` (consigne R3).

    Même découpage que ``_sans_fins_de_segments``, après les préfixes et le
    partage administratif (W1, W2) : lettre de lecteur ``X:`` du début mise
    à part, segments autres que ``.`` et ``..`` dont la partie avant le
    premier ``:`` n'est pas vide.
    """
    chemin = _forme_simple(chemin, False)
    tete = chemin[:2] if re.match(r"[A-Za-z]:", chemin) else ""
    suffixes: list[str] = []
    for segment in re.split(r"[\\/]", chemin[len(tete):]):
        if segment in ("", ".", ".."):
            continue
        nom, deux_points, reste = segment.partition(":")
        if deux_points and nom:
            suffixes.append(":" + reste)
    return suffixes


def _relatifs_nom_court(jeton: str, racine: str | Sequence[str], cwd: str | None = None) -> list[str]:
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
    formes: tuple[tuple[bool, bool], ...] = ((False, False), (True, True))
    if any("$" in suffixe for suffixe in _suffixes_coupes(jeton)):
        formes += ((True, False),)
    return _relatifs(jeton, racine, cwd, formes=formes)


def _examiner_chemin(role: str, outil: str, entree_outil: dict, champ: str, racine: str | Sequence[str],
                     cwd: str | None, interdit, raison: str) -> Decision:
    chemin = entree_outil.get(champ)
    if not isinstance(chemin, str):
        return _refus(role, outil, None, f"entrée illisible : {champ} absent ou non textuel")
    relatifs = _relatifs(chemin, racine, cwd)
    if any(interdit(relatif) for relatif in relatifs):
        return _refus(role, outil, chemin, raison)
    if _nom_court_dans(relatifs):
        return _refus(role, outil, chemin, _RAISON_NOM_COURT)
    return _AUTORISE


def _examiner_commande(role: str, outil: str, entree_outil: dict, racine: str | Sequence[str],
                       cwd: str | None,
                       interdit, raison: str) -> Decision:
    """Commande de l'implémenteur : jetons de ``jetons_de_chemin`` (règles de T0.3, I1 et W3 b)."""
    commande = entree_outil.get("command")
    if not isinstance(commande, str):
        return _refus(role, outil, None, "entrée illisible : command absent ou non textuel")
    for jeton in jetons_de_chemin(commande):
        relatifs = _relatifs(jeton, racine, cwd)
        if any(interdit(relatif) for relatif in relatifs):
            return _refus(role, outil, jeton, raison)
        # W3 (b) : seulement pour un jeton qui contient un séparateur (pas pour un jeton nu comme HEAD~1),
        # sans la forme dont le retrait des fins de segments a coupé un « : » (consigne R8).
        if ("/" in jeton or "\\" in jeton) and _nom_court_dans(_relatifs_nom_court(jeton, racine, cwd)):
            return _refus(role, outil, jeton, _RAISON_NOM_COURT)
    return _AUTORISE


def _examiner_commande_redacteur(role: str, outil: str, entree_outil: dict, racine: str | Sequence[str],
                                 cwd: str | None, prive: str) -> Decision:
    """Commande du rédacteur de tests : règles R1, R2, W3 (b), puis R3 (T0.14, interface E2).

    Ordre d'évaluation (consigne 2 de la fiche) : les jetons dans l'ordre de la
    commande, chacun avec sa partie ``<révision>:<chemin>`` juste après lui
    (R1, R2, puis W3 b), puis la recherche récursive implicite (R3). La ligne
    ``BLOQUE`` cite le premier jeton en cause (pour R2, le jeton entier), à
    défaut le nom de la recherche.
    """
    commande = entree_outil.get("command")
    if not isinstance(commande, str):
        return _refus(role, outil, None, "entrée illisible : command absent ou non textuel")
    jeton_entier = ""
    for jeton, deux_sens in jetons_du_redacteur(commande):
        if deux_sens:
            # R2 : partie qui suit « <révision>: », ramenée depuis la racine ET depuis le cwd ;
            # le jeton entier est cité.
            cite = jeton_entier
            relatifs = _relatifs(jeton, racine)
            relatifs += [r for r in _relatifs(jeton, racine, cwd) if r not in relatifs]
            courts = _relatifs_nom_court(jeton, racine)
            courts += [r for r in _relatifs_nom_court(jeton, racine, cwd) if r not in courts]
            raison = (f"ancienne version (<révision>:<chemin>) de {prive} ou d'un dossier qui les contient ; "
                      "viser un fichier précis hors de src/")
        else:
            # R1 : chaque jeton, ramené comme en T0.3 (cwd, à défaut la racine).
            jeton_entier = cite = jeton
            relatifs = _relatifs(jeton, racine, cwd)
            courts = _relatifs_nom_court(jeton, racine, cwd)
            if "" in relatifs:
                # Consigne R11 : la racine elle-même est en cause (cd <racine>, git -C <racine>, « . »).
                raison = (f"la commande cite la racine du dépôt, qui contient des {prive} ; "
                          "ne pas écrire la racine (cd <racine>, git -C <racine>, Set-Location <racine>) : "
                          "utiliser des chemins relatifs au dossier courant (libs/<brique>/include, ./tests)")
            else:
                raison = (f"la commande vise des {prive} ou un dossier qui les contient ; "
                          "viser un dossier précis écrit avec un « / » (libs/<brique>/include, ./tests)")
        if any(_source_ou_ancetre(r) for r in relatifs):
            return _refus(role, outil, cite, raison)
        # W3 (b) : jeton qui contient un séparateur, et partie <révision>:<chemin> (consigne 8) ; sans la
        # forme dont le retrait des fins de segments a coupé un « : » (consigne R8).
        if (deux_sens or "/" in jeton or "\\" in jeton) and _nom_court_dans(courts):
            return _refus(role, outil, cite, _RAISON_NOM_COURT)
    # R3 : recherche récursive sans dossier précis, jugée sur le dossier courant (à défaut la racine) ;
    # git show, git diff et git log, qui ne se limitent pas au dossier courant, sont jugés depuis la racine.
    trouve = _recherche_recursive(commande)
    if trouve is not None:
        recherche, depuis_racine, full_diff = trouve
        relatifs = _relatifs(cwd, racine) if cwd is not None and not depuis_racine else [""]
        if any(_source_ou_ancetre(r) for r in relatifs):
            # S13 (T0.15) : ce conseil seulement si --full-diff suit la sous-commande en cause et qu'elle serait
            # explicite sans lui ; sinon, conseil général des sous-commandes de git.
            if full_diff:
                conseil = "retirer --full-diff, qui affiche le diff entier des commits malgré « -- »"
            elif recherche.startswith("git "):
                conseil = ("écrire le dossier précis après « -- » (git diff origin/main -- libs/<brique>/tests/) "
                           "ou viser un fichier par <révision>:<chemin>")
            else:
                conseil = "viser un dossier précis écrit avec un « / » (libs/<brique>/include, ./tests)"
            return _refus(role, outil, recherche,
                          f"recherche récursive sans dossier précis, qui peut atteindre des {prive} ; {conseil}")
    return _AUTORISE


def _analyser_arguments(argv: Sequence[str]) -> tuple[str | None, str | None, str | None]:
    """(rôle, racine, erreur) ; pas d'aide en ligne : ``-h`` et ``--help`` sont inconnus."""
    valeurs: dict[str, str] = {}
    arguments = list(argv)
    indice = 0
    while indice < len(arguments):
        argument = arguments[indice]
        if not isinstance(argument, str):
            return None, None, "argument non textuel"
        nom, egal, valeur = argument.partition("=")
        if nom not in ("--role", "--racine"):
            return None, None, f"argument inconnu « {argument} »"
        if not egal:
            if indice + 1 >= len(arguments):
                return None, None, f"{nom} sans valeur"
            valeur = arguments[indice + 1]
            indice += 1
        if nom in valeurs:
            return None, None, f"{nom} donné deux fois"
        valeurs[nom] = valeur
        indice += 1
    if "--role" not in valeurs:
        return None, None, "--role absent"
    return valeurs["--role"], valeurs.get("--racine"), None


def _main(argv: Sequence[str] | None, entree: bytes | None) -> int:
    role, racine, erreur = _analyser_arguments(sys.argv[1:] if argv is None else argv)
    if erreur is not None or role is None:
        _ecrire_refus(f"BLOQUE [?] ? - : arguments invalides du blocage : {_propre(erreur)}")
        return CODE_REFUSE
    if role not in ROLES:
        _ecrire_refus(_refus(role, None, None, f"rôle inconnu (attendu : {', '.join(ROLES)})").message)
        return CODE_REFUSE
    if check_porte2 is None or _ERREUR_IMPORT is not None:
        _ecrire_refus(_refus(role, None, None, "tools/check_porte2.py introuvable ou illisible "
                                               f"({type(_ERREUR_IMPORT).__name__})").message)
        return CODE_REFUSE

    if entree is None:
        flux = getattr(sys.stdin, "buffer", None)
        entree = flux.read() if flux is not None else b""
    try:
        texte = bytes(entree).decode("utf-8")
    except UnicodeDecodeError:
        _ecrire_refus(_refus(role, None, None, "entrée illisible : pas de l'UTF-8 valide").message)
        return CODE_REFUSE
    try:
        valeur = json.loads(texte)
    except (ValueError, RecursionError):
        _ecrire_refus(_refus(role, None, None, "entrée illisible : pas du JSON").message)
        return CODE_REFUSE

    decision = decider(role, valeur, racines_du_depot(racine))
    if decision.autorise:
        return CODE_AUTORISE
    _ecrire_refus(decision.message)
    return CODE_REFUSE


def racine_par_defaut() -> str:
    """Racine du dépôt déduite de l'emplacement du script (deux dossiers au-dessus)."""
    return str(Path(__file__).resolve().parent.parent.parent)


def _formes(chemin: Path) -> list[str]:
    """Forme telle quelle (rendue absolue) et forme résolue d'un chemin de la plateforme.

    Un chemin qui n'est pas absolu pour la plateforme (``C:\\…`` sous Linux) est
    gardé tel quel, sans résolution. Une erreur de résolution remonte : ``main``
    refuse alors l'appel.
    """
    if not chemin.is_absolute():
        return [str(chemin)]
    return [str(chemin), str(chemin.resolve())]


def racines_du_depot(racine: str | None = None, environ: Mapping[str, str] | None = None) -> list[str]:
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
    candidats = _formes(script.absolute().parent.parent.parent)
    candidats += _formes(script.resolve().parent.parent.parent)
    projet = environ.get("CLAUDE_PROJECT_DIR")
    if projet:
        candidats += _formes(Path(projet))
    if racine:
        candidats = _formes(Path(racine)) + candidats
    racines: list[str] = []
    for candidat in candidats:
        if candidat not in racines:
            racines.append(candidat)
    return racines


def _liste_racines(racine: str | Sequence[str]) -> list[str]:
    racines = [racine] if isinstance(racine, str) else [r for r in racine if isinstance(r, str)]
    if not racines:
        raise ValueError("aucune racine")
    return racines


def _relatifs(chemin: str, racine: str | Sequence[str], cwd: str | None = None,
              formes: tuple[tuple[bool, bool], ...] = ((True, False), (False, False))) -> list[str]:
    """Chemins relatifs obtenus en ramenant ``chemin`` à chacune des racines (sans doublon).

    Chaque racine est essayée avec la forme simple complète (fins de segments
    retirées, consigne R3), puis sans ce retrait : sous Linux, ``x.`` et
    ``x`` sont deux fichiers, et un refus de l'une des formes suffit.
    ``formes`` choisit les formes essayées : couples ``(fins, garder_coupes)``
    de ``_forme_simple``.
    """
    resultats: list[str] = []
    for une_racine in _liste_racines(racine):
        for fins, garder_coupes in formes:
            relatif = _chemin_dans_une_racine(chemin, une_racine, cwd, fins, garder_coupes)
            if relatif is not None and relatif not in resultats:
                resultats.append(relatif)
    return resultats


def chemin_dans_depot(chemin: str, racine: str | Sequence[str], cwd: str | None = None) -> str | None:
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
    relatifs = _relatifs(chemin, racine, cwd)
    return relatifs[0] if relatifs else None


def _segments_correspondent(segment: str, segment_racine: str) -> bool:
    """Égaux (casse ignorée), ou l'un est un nom court qui abrège l'autre (règle W3 a)."""
    return (segment.lower() == segment_racine.lower() or abrege(segment, segment_racine)
            or abrege(segment_racine, segment))


def _prefixes_correspondent(prefixe: str, prefixe_racine: str) -> bool:
    """Préfixes de ``_absolu`` : ``/``, lecteur ``x:`` ou ``//serveur/partage`` (segments comparés un à un)."""
    if prefixe.startswith("//") and prefixe_racine.startswith("//"):
        morceaux, morceaux_racine = prefixe[2:].split("/"), prefixe_racine[2:].split("/")
        return len(morceaux) == len(morceaux_racine) and all(
            _segments_correspondent(a, b) for a, b in zip(morceaux, morceaux_racine))
    return prefixe.lower() == prefixe_racine.lower()


def _chemin_dans_une_racine(chemin: str, racine: str, cwd: str | None = None, fins: bool = True,
                            garder_coupes: bool = False) -> str | None:
    """``chemin_dans_depot`` pour une seule forme de la racine (``fins``, ``garder_coupes`` : voir ``_forme_simple``)."""
    if check_porte2 is None:
        raise RuntimeError("check_porte2 indisponible")
    # W1 et W2 : préfixes et partages administratifs ramenés à la forme simple, partout ;
    # fins de segments (flux NTFS, points et espaces finaux) retirées si « fins » (consigne R3),
    # sauf pour les segments coupés sans « $ » si « garder_coupes » (règle S12 de T0.15).
    chemin = _forme_simple(chemin, fins, garder_coupes)
    racine = _forme_simple(racine, fins, garder_coupes)
    cwd = _forme_simple(cwd, fins, garder_coupes) if cwd is not None else None
    racine_abs = _absolu(racine)
    if _est_absolu(chemin):
        absolu = _absolu(chemin, racine_abs)
    elif cwd is not None and _est_absolu(cwd):
        # Chemin relatif au dossier courant de l'agent : on le rend absolu avant de le
        # comparer à la racine, ce qui couvre aussi un dossier courant hors du dépôt.
        absolu = _absolu(_joindre(cwd, chemin), racine_abs)
    else:
        base = check_porte2.normaliser_chemin(cwd) if cwd else ""
        relatif = check_porte2.normaliser_chemin(_joindre(base, chemin) if base else chemin)
        return None if relatif == ".." or relatif.startswith("../") else relatif
    if racine_abs is None or absolu is None:
        return None
    prefixe, segments = absolu
    prefixe_racine, segments_racine = racine_abs
    if not _prefixes_correspondent(prefixe, prefixe_racine) or len(segments) < len(segments_racine):
        return None
    # W3 (a) : un nom court peut correspondre au segment de la racine qu'il abrège, et inversement.
    if not all(_segments_correspondent(a, b) for a, b in zip(segments, segments_racine)):
        return None
    return "/".join(segments[len(segments_racine):])


def jetons_de_chemin(commande: str) -> list[str]:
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
    jetons = _jetons_lies(commande)
    examines: list[str] = []

    def examiner(jeton: str) -> None:
        if ("/" in jeton or "\\" in jeton or jeton.lower().endswith(_NOMS_EXAMINES_MINUSCULES)
                or _segment_sans_fins(jeton).lower().endswith(_NOMS_EXAMINES_MINUSCULES)):
            examines.append(jeton)

    indice = 0
    while indice < len(jetons):
        jeton = jetons[indice][0]
        examiner(jeton)
        indice += 1
        nom = _nom_de_base(jeton)
        if nom not in INTERPRETEURS and not _INTERPRETEUR_AVEC_VERSION.fullmatch(nom):
            continue
        # I1 : options de l'interpréteur, sautées.
        while indice < len(jetons):
            option = jetons[indice][0]
            if _OPTION_SIMPLE.fullmatch(option) or (nom == "py" and _OPTION_VERSION_PY.fullmatch(option)):
                indice += 1
                continue
            avec_argument = _OPTION_AVEC_ARGUMENT.fullmatch(option)
            if avec_argument is None:
                break
            indice += 1
            if not avec_argument.group(1) and indice < len(jetons):
                examiner(jetons[indice][0])  # argument de -W ou -X dans le jeton suivant
                indice += 1
            while indice < len(jetons) and jetons[indice][1]:
                examiner(jetons[indice][0])  # suite de l'argument, collée par « = »
                indice += 1
        # Le script (ou -c, -m, -Bc…) : ignoré, comme en T0.3.
        indice += 1
    return examines


def _jetons_lies(commande: str) -> list[tuple[str, bool]]:
    """Jetons de la commande (découpage de ``jetons_de_chemin``), chacun avec un drapeau
    « collé au jeton précédent par un seul ``=`` »."""
    jetons: list[tuple[str, bool]] = []
    fin_precedente: int | None = None
    for trouve in _JETON_COMMANDE.finditer(commande):
        lie = fin_precedente is not None and commande[fin_precedente:trouve.start()] == "="
        jetons.append((trouve.group(), lie))
        fin_precedente = trouve.end()
    return jetons


def _nom_de_base(jeton: str) -> str:
    """Nom de programme : après le dernier ``/`` ou ``\\``, sans ``.exe``, en minuscules."""
    nom = re.split(r"[\\/]", jeton)[-1].lower()
    return nom[: -len(".exe")] if nom.endswith(".exe") else nom


def est_source(chemin: str) -> bool:
    """Indique si un chemin relatif à la racine est dans des sources privées.

    Vrai si le chemin correspond à un motif de ``MOTIFS_SOURCES`` (casse
    ignorée), y compris le dossier ``src`` lui-même.
    """
    if check_porte2 is None:
        raise RuntimeError("check_porte2 indisponible")
    return any(check_porte2.correspond(chemin, motif, ignorer_casse=True) for motif in MOTIFS_SOURCES)


def est_ancetre_de_sources(chemin: str) -> bool:
    """Indique si un dossier relatif à la racine contient, par motif, des sources privées.

    Vrai pour ``""`` (la racine), ``libs``, ``apps``, ``libs/<x>`` et
    ``apps/<x>`` (casse ignorée) ; faux sinon.
    """
    if check_porte2 is None:
        raise RuntimeError("check_porte2 indisponible")
    normalise = check_porte2.normaliser_chemin(chemin)
    segments = normalise.split("/") if normalise else []
    if not segments:
        return True
    return len(segments) <= 2 and segments[0].lower() in ("libs", "apps")


# ---------------------------------------------------------------------------
# T0.14 (contrat dans « conception/07 Tranches/T0.14 - Ajustements des
# agents.md », section 1, interface E2) : jetons du rédacteur (R1, R2),
# recherche récursive implicite (R3), formes de chemin Windows (W1 à W3).
# ---------------------------------------------------------------------------

#: Programmes de recherche toujours récursifs (nom de base, casse ignorée, sans ``.exe``).
PROGRAMMES_RECURSIFS: tuple[str, ...] = ("rg", "ag", "ack", "ack-grep")

#: Programmes de recherche récursifs seulement avec une option récursive.
PROGRAMMES_GREP: tuple[str, ...] = ("grep", "egrep", "fgrep")

#: Sous-commandes de git qui affichent le contenu de fichiers (``log`` seulement
#: avec ``-p``, ``--patch`` ou ``-u``).
SOUS_COMMANDES_GIT_CONTENU: tuple[str, ...] = ("grep", "show", "diff", "log")

#: Options de git qui n'affichent que des noms ou des nombres : ``show``,
#: ``diff`` et ``log`` ne sont alors pas des lectures de contenu, sauf si une
#: option de contenu les accompagne (``_option_log_contenu``, règle A5 de T0.15).
OPTIONS_GIT_NOMS_SEULS: tuple[str, ...] = ("--stat", "--shortstat", "--numstat", "--name-only", "--name-status")


def jetons_du_redacteur(commande: str) -> list[tuple[str, bool]]:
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
    jetons: list[tuple[str, bool]] = []
    for jeton in _JETON_COMMANDE.findall(commande):
        jetons.append((jeton, False))
        _, deux_points, partie = jeton.partition(":")
        if deux_points and partie:
            jetons.append((partie, True))
    return jetons


def recherche_recursive_implicite(commande: str) -> str | None:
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
    trouve = _recherche_recursive(commande)
    return trouve[0] if trouve is not None else None


def _recherche_recursive(commande: str) -> tuple[str, bool, bool] | None:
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
    for segment in _SEPARATEURS_SEGMENTS.split(commande):
        trouve = _recherche_recursive_du_segment(_jetons_lies(segment))
        if trouve is not None:
            return trouve
    return None


def _option_log_contenu(jeton: str) -> bool:
    """Option de git qui affiche le contenu des fichiers (``-p``, ``--patch``, ``-u``, ``-L`` et variantes).

    Fait de ``git log`` une lecture de contenu, et annule l'effet d'une option
    « noms seuls » pour ``show``, ``diff`` et ``log`` (règle A5 de T0.15).
    """
    return jeton in ("-p", "-u", "--cc") or jeton.startswith(
        ("--patch", "-U", "--unified", "--word-diff", "--color-words", "-L"))


def _chemin_git_precis(jeton: str) -> bool:
    """Chemin écrit après ``--`` qui borne une sous-commande de git : avec ``/`` ou ``\\``, sans motif ni magie."""
    return (("/" in jeton or "\\" in jeton) and not jeton.startswith(":")
            and not any(caractere in jeton for caractere in "*?["))


def _revision_chemin(jeton: str) -> bool:
    """Jeton de la forme ``<révision>:<chemin>``, chemin non vide, qui ne commence pas par ``:``."""
    _, deux_points, partie = jeton.partition(":")
    return bool(deux_points and partie) and not jeton.startswith(":")


def _git_explicite(sous_commande: str, suite: list[tuple[str, bool]]) -> bool:
    """La sous-commande de git (jetons ``suite`` qui la suivent) vise-t-elle un chemin précis (consigne R1) ?"""
    mots = [jeton for jeton, _ in suite]
    if any(jeton.startswith(":") for jeton in mots):
        return False  # chemin « magique » (:/, :(top), :!…) ou :<chemin> de l'index : jamais précis
    if "--full-diff" in mots:
        return False  # consigne R9 : le diff entier des commits retenus est affiché, la borne -- ne limite rien
    if "--" in mots:
        chemins = mots[mots.index("--") + 1:]
        return bool(chemins) and all(_chemin_git_precis(jeton) for jeton in chemins)
    arguments = [jeton for jeton, lie in suite if not lie and not jeton.startswith("-")]
    if sous_commande == "grep":
        arguments = arguments[1:]  # le motif
    return bool(arguments) and all(_revision_chemin(jeton) for jeton in arguments)


def _conseil_full_diff(sous_commande: str, suite: list[tuple[str, bool]]) -> bool:
    """``--full-diff`` suit-il la sous-commande de git (jetons ``suite``), qui serait explicite sans lui (S13) ?"""
    return (any(jeton == "--full-diff" for jeton, _ in suite)
            and _git_explicite(sous_commande, [(jeton, lie) for jeton, lie in suite if jeton != "--full-diff"]))


def _recherche_recursive_du_segment(jetons_lies: list[tuple[str, bool]]) -> tuple[str, bool, bool] | None:
    """``(nom, depuis_racine, full_diff)`` de la recherche récursive implicite d'un segment déjà découpé, sinon
    ``None`` (voir ``_recherche_recursive``)."""
    jetons = [jeton for jeton, _ in jetons_lies]

    def implicite(programme: int) -> bool:
        # Dossier ou fichier explicite (jugé par la règle R1) : un jeton autre que le programme
        # lui-même contient un séparateur. Le chemin du programme (/usr/bin/grep) ne compte pas.
        return not any("/" in jeton or "\\" in jeton for k, jeton in enumerate(jetons) if k != programme)

    noms = [_nom_de_base(jeton) for jeton in jetons]
    for indice, nom in enumerate(noms):
        if nom != "git":
            continue
        position = next((k for k in range(indice + 1, len(jetons)) if jetons[k].lower() in SOUS_COMMANDES_GIT_CONTENU),
                        None)
        if position is None:
            continue
        sous_commande = jetons[position].lower()
        suite = jetons_lies[position + 1:]
        if _git_explicite(sous_commande, suite):
            continue
        if sous_commande == "grep":
            # git grep se limite au dossier courant, sauf chemin « magique » (:/…) qui vise la racine.
            magique = any(jeton.startswith(":") for jeton, _ in suite)
            return "git grep", magique, _conseil_full_diff(sous_commande, suite)
        contenu = any(_option_log_contenu(jeton) for jeton in jetons)
        # A5 (T0.15) : une option « noms seuls » ne protège plus si une option de contenu l'accompagne.
        if any(jeton in OPTIONS_GIT_NOMS_SEULS for jeton in jetons) and not contenu:
            continue
        if sous_commande != "log" or contenu:
            return f"git {sous_commande}", True, _conseil_full_diff(sous_commande, suite)
    for indice, nom in enumerate(noms):
        if nom in PROGRAMMES_RECURSIFS and implicite(indice):
            return nom, False, False
    options_recursives = any(
        jeton in ("--recursive", "--dereference-recursive", "recurse")
        or (jeton.startswith("-") and not jeton.startswith("--") and ("r" in jeton or "R" in jeton))
        for jeton in jetons)
    if options_recursives:
        for indice, nom in enumerate(noms):
            if nom in PROGRAMMES_GREP and implicite(indice):
                return nom, False, False
    return None


def est_nom_court(segment: str) -> bool:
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
    return isinstance(segment, str) and _NOM_COURT.fullmatch(segment) is not None


def abrege(court: str, long: str) -> bool:
    """Indique si ``court`` (nom court) peut abréger le segment ``long``.

    Vrai si ``est_nom_court(court)`` et si ``long``, mis en majuscules et
    privé de ses espaces et de ses points, commence par la partie de
    ``court`` qui précède ``~``, mise en majuscules. Approximation
    volontairement large (elle ne lit pas le disque) : elle peut reconnaître
    une abréviation que Windows n'aurait pas produite, ce qui ne donne que
    des refus en trop. Fonction pure.
    """
    if not est_nom_court(court) or not isinstance(long, str):
        return False
    tete = court.split("~", 1)[0].upper()
    return long.upper().replace(" ", "").replace(".", "").startswith(tete)


#: ``\\?\UNC\`` (ou ``\\.\UNC\``), avec ``\`` ou ``/`` : remplacé par les deux premiers séparateurs (W1).
_PREFIXE_UNC = re.compile(r"([\\/])([\\/])[?.][\\/]UNC[\\/]", re.IGNORECASE)
#: ``\\?\`` ou ``\\.\`` suivi d'une lettre de lecteur : préfixe retiré (W1).
_PREFIXE_LECTEUR = re.compile(r"[\\/]{2}[?.][\\/](?=[A-Za-z]:)")
#: Partage administratif ``\\<hôte>\<lettre>$`` (fin du chemin ou séparateur ensuite), quel que soit l'hôte (W2).
_PARTAGE_ADMINISTRATIF = re.compile(r"[\\/]{2}[^\\/]+[\\/]([A-Za-z])\$(?=[\\/]|$)")


def _segment_sans_fins(segment: str, garder_coupes: bool = False) -> str:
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
    nom, deux_points, reste = segment.partition(":")
    if deux_points and nom and garder_coupes and "$" not in reste:
        return segment
    simple = nom if deux_points and nom else segment
    if simple not in (".", ".."):
        simple = simple.rstrip(" .")
    return simple or segment


def _sans_fins_de_segments(chemin: str, garder_coupes: bool = False) -> str:
    """Retire de chaque segment le suffixe de flux NTFS, puis les points et espaces finaux (consigne R3).

    ``garder_coupes`` : voir ``_segment_sans_fins`` (règle S12 de T0.15).
    """
    tete = chemin[:2] if re.match(r"[A-Za-z]:", chemin) else ""
    morceaux = re.split(r"([\\/])", chemin[len(tete):])
    for indice in range(0, len(morceaux), 2):  # indices pairs : segments ; impairs : séparateurs
        morceaux[indice] = _segment_sans_fins(morceaux[indice], garder_coupes)
    return tete + "".join(morceaux)


def forme_simple_windows(chemin: str) -> str:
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
    return _forme_simple(chemin, fins=True)


def _forme_simple(chemin: str, fins: bool, garder_coupes: bool = False) -> str:
    """``forme_simple_windows`` ; avec ``fins`` faux, sans le retrait des fins de segments ; avec
    ``garder_coupes``, sans ce retrait pour les segments coupés par un ``:`` sans ``$`` (règle S12)."""
    unc = _PREFIXE_UNC.match(chemin)
    if unc:
        chemin = unc.group(1) + unc.group(2) + chemin[unc.end():]
    else:
        lecteur = _PREFIXE_LECTEUR.match(chemin)
        if lecteur:
            chemin = chemin[lecteur.end():]
    if fins:
        chemin = _sans_fins_de_segments(chemin, garder_coupes)
    partage = _PARTAGE_ADMINISTRATIF.match(chemin)
    if partage:
        return partage.group(1) + ":" + chemin[partage.end():]
    return chemin


def decider(role: str, entree: Any, racine: str | Sequence[str]) -> Decision:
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
        return _decider(role, entree, racine)
    except Exception as exc:  # noqa: BLE001 - refus par défaut, decider ne lève jamais
        outil = entree.get("tool_name") if isinstance(entree, dict) else None
        return _refus(role, outil, "-", f"erreur interne du blocage ({type(exc).__name__})")


def main(argv: Sequence[str] | None = None, entree: bytes | None = None) -> int:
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
        return _main(argv, entree)
    except BaseException as exc:  # noqa: BLE001 - refus par défaut : jamais de code 1
        _ecrire_refus(f"BLOQUE [?] ? - : erreur interne du blocage ({type(exc).__name__})")
        return CODE_REFUSE


if __name__ == "__main__":
    # Dernier filet : même ici, aucune sortie avec un code autre que 0 ou 2.
    try:
        _code = main()
    except BaseException:  # noqa: BLE001 - refus par défaut
        _code = CODE_REFUSE
        try:
            sys.stderr.buffer.write("BLOQUE [?] ? - : erreur interne du blocage\n".encode("utf-8"))
            sys.stderr.buffer.flush()
        except BaseException:  # noqa: BLE001
            pass
    sys.exit(_code if _code in (CODE_AUTORISE, CODE_REFUSE) else CODE_REFUSE)
