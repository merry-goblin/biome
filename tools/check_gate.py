# SPDX-License-Identifier: MIT
"""Contrôle d'intégrité de la porte d'une tranche (tranche T0.3, ADR-0041).

Après le commit de la porte, inscrit dans la fiche de tranche (champ
``porte2_commit``), aucun fichier du périmètre gelé ne doit changer, sauf
exception déclarée dans la fiche telle qu'elle était au commit de la porte
(champ ``porte2_exceptions``), et aucun test découvert par ctest ne doit
disparaître.

Ligne de commande ::

    python tools/check_gate.py files    [--repository DOSSIER] [--note CHEMIN | --branch NOM] [--head REVISION]
    python tools/check_gate.py commit   [--repository DOSSIER] [--note CHEMIN | --branch NOM] [--head REVISION]
    python tools/check_gate.py tests    --gate FICHIER_JSON --head FICHIER_JSON

Codes de sortie : 0 conforme ou sans objet ; 1 manquement ; 2 erreur d'usage
ou d'environnement. Sorties en UTF-8 ; chaque ligne utile commence par un
préfixe ASCII (``OK``, ``SANS OBJET``, ``ECHEC``, ``VIOLATION``, ``DISPARU``,
``NOUVEAU`` sur la sortie standard ; ``ERREUR`` sur la sortie d'erreur).

Contrat complet : ``conception/07 Tranches/T0.3 - Garde-fous.md``, section 1,
interface D. Bibliothèque standard seulement ; Python 3.10 ou plus.
"""

from __future__ import annotations

import argparse
import functools
import json
import re
import subprocess
import sys
from collections.abc import Iterable, Sequence
from dataclasses import dataclass
from pathlib import Path

#: Périmètre gelé après le commit de la porte (ADR-0041). Motifs relatifs à la
#: racine du dépôt, séparateur ``/`` : ``**`` couvre zéro, un ou plusieurs
#: segments entiers ; ``*`` couvre une suite de caractères sans ``/`` ; ``?``
#: couvre un caractère autre que ``/`` ; tout autre caractère est littéral.
#: Cette liste est la seule définition du périmètre : les blocages d'agents
#: (``tools/hooks/guard_paths.py``) l'importent.
FROZEN_PATTERNS: tuple[str, ...] = (
    "libs/*/tests/**",
    "libs/*/bench/**",
    "apps/*/tests/**",
    "scenarios/**",
    "tools/**",
    "cmake/**",
    "**/CMakeLists.txt",
    "**/*.cmake",
    "CMakePresets.json",
    "vcpkg.json",
    "vcpkg-configuration.json",
    ".clang-format",
    ".clang-tidy",
    ".github/**",
    ".claude/**",
)

#: Chemins qui restent libres bien qu'un motif protégé les couvre.
UNFROZEN_PATTERNS: tuple[str, ...] = ("scenarios/rapports/**",)

#: Chemins protégés qu'aucune exception de la fiche ne peut couvrir : les
#: tests (dont les benchmarks) ne sont jamais des exceptions (ADR-0041).
NEVER_EXEMPT_PATTERNS: tuple[str, ...] = (
    "libs/*/tests/**",
    "libs/*/bench/**",
    "apps/*/tests/**",
    "tools/tests/**",
)

#: Dossier des fiches de tranche, relatif à la racine du dépôt.
NOTES_DIRECTORY = "conception/07 Tranches"

#: Champs de l'en-tête (frontmatter) des fiches lus par le contrôle.
COMMIT_FIELD = "porte2_commit"
EXEMPTIONS_FIELD = "porte2_exceptions"

CODE_PASSED = 0
CODE_FAILED = 1
CODE_ERROR = 2


class ConfigurationError(Exception):
    """Erreur d'usage ou d'environnement : le script sort avec le code 2.

    Exemples : arguments invalides, ``git`` introuvable, dossier qui n'est pas
    un dépôt git, révision inconnue, fiche introuvable ou ambiguë, fichier
    JSON illisible.
    """


@dataclass(frozen=True)
class Violation:
    """Fichier du périmètre gelé changé depuis la porte, sans exception.

    ``status`` : lettre de ``git diff --name-status --no-renames`` (``A``
    ajouté, ``M`` modifié, ``D`` supprimé, ``T`` type changé).
    ``path`` : relatif à la racine du dépôt, séparateur ``/``.
    """

    status: str
    path: str


@dataclass(frozen=True)
class TestComparison:
    """Résultat de la comparaison de deux listes de tests découverts.

    ``missing`` : noms présents à la porte et absents de la liste courante,
    triés. ``added`` : noms absents à la porte et présents dans la liste
    courante, triés. ``gate_count`` et ``head_count`` : nombres de noms
    distincts de chaque liste. La comparaison est conforme si et seulement si
    ``missing`` est vide.
    """

    missing: tuple[str, ...]
    added: tuple[str, ...]
    gate_count: int
    head_count: int


#: Branche de tranche : ``tranche/T<palier>.<n>-<nom>``, éventuellement préfixée de ``refs/heads/``.
_BRANCH_PATTERN = re.compile(r"(?:refs/heads/)?tranche/(T\d+\.\d+)-.+", re.S)


def _split_segments(normalized_path: str) -> tuple[str, ...]:
    return tuple(normalized_path.split("/")) if normalized_path else ()


@functools.lru_cache(maxsize=1024)
def _segment_regex(piece: str) -> re.Pattern[str]:
    """Expression d'un morceau de motif limité à un segment : ``*`` et ``?`` sans ``/``."""
    translation = "".join(
        "[^/]*" if c == "*" else "[^/]" if c == "?" else re.escape(c) for c in piece
    )
    return re.compile(translation, re.S)


@functools.lru_cache(maxsize=4096)
def _segments_match(segments: tuple[str, ...], pieces: tuple[str, ...]) -> bool:
    """Correspondance entière, segment par segment ; ``**`` couvre zéro segment ou plus."""
    if not pieces:
        return not segments
    first, rest = pieces[0], pieces[1:]
    if first == "**":
        return any(_segments_match(segments[i:], rest) for i in range(len(segments) + 1))
    return (
        bool(segments)
        and _segment_regex(first).fullmatch(segments[0]) is not None
        and _segments_match(segments[1:], rest)
    )


def _front_matter(note_text: str) -> list[str] | None:
    """Lignes de l'en-tête (entre la première ligne ``---`` et la suivante), ou ``None``."""
    lines = note_text.lstrip("﻿").splitlines()
    if not lines or lines[0].strip() != "---":
        return None
    for index in range(1, len(lines)):
        if lines[index].strip() == "---":
            return lines[1:index]
    return None


def _yaml_value(raw: str) -> str:
    """Valeur scalaire YAML simple : blancs, commentaire final et guillemets retirés."""
    value = raw.strip()
    if len(value) >= 2 and value[0] == value[-1] and value[0] in "\"'":
        return value[1:-1]
    if value.startswith("#"):
        return ""
    return re.split(r"\s#", value, maxsplit=1)[0].strip()


# ---------------------------------------------------------------------------
# Fonctions pures (aucun accès au disque ni à git)
# ---------------------------------------------------------------------------


def normalize_path(path: str) -> str:
    """Met un chemin relatif sous forme normale, de façon purement textuelle.

    Remplace ``\\`` par ``/``, fusionne les ``/`` successifs, supprime les
    segments ``.``, résout lexicalement les segments ``..`` et retire le ``/``
    final. Un chemin vide, ``.`` ou ``./`` donne ``""`` (la racine). Un ``..``
    qui sort de la racine est conservé en tête (``../x``). Ne lit pas le
    disque. La casse est conservée.

    Exemples : ``"./libs//core/src/../tests/"`` → ``"libs/core/tests"`` ;
    ``"libs\\core\\tests\\t.cpp"`` → ``"libs/core/tests/t.cpp"``.
    """
    segments: list[str] = []
    for segment in path.replace("\\", "/").split("/"):
        if segment in ("", "."):
            continue
        if segment == ".." and segments and segments[-1] != "..":
            segments.pop()
        else:
            segments.append(segment)
    return "/".join(segments)


def matches(path: str, pattern: str, *, ignore_case: bool = False) -> bool:
    """Indique si le chemin, une fois normalisé, correspond entièrement au motif.

    Syntaxe du motif : voir ``FROZEN_PATTERNS``. La correspondance porte sur
    le chemin entier, ancré à la racine (``libs/*/tests/**`` ne correspond pas
    à ``build/debug/libs/core/tests/x``). ``**`` peut ne couvrir aucun segment
    (``scenarios/**`` correspond à ``scenarios``). Avec ``ignore_case``, la
    comparaison ignore la casse.
    """
    segments = _split_segments(normalize_path(path))
    pieces = tuple(m for m in pattern.replace("\\", "/").split("/") if m not in ("", "."))
    if ignore_case:
        segments = tuple(s.lower() for s in segments)
        pieces = tuple(m.lower() for m in pieces)
    return _segments_match(segments, pieces)


def is_frozen(path: str, *, ignore_case: bool = False) -> bool:
    """Indique si un chemin relatif à la racine appartient au périmètre gelé.

    Vrai si le chemin normalisé correspond à au moins un motif de
    ``FROZEN_PATTERNS`` et à aucun motif de ``UNFROZEN_PATTERNS``.
    ``ignore_case`` sert aux blocages d'agents (Windows) ; le contrôle de la
    CI compare des chemins git, sensibles à la casse.
    """
    return any(matches(path, m, ignore_case=ignore_case) for m in FROZEN_PATTERNS) and not any(
        matches(path, m, ignore_case=ignore_case) for m in UNFROZEN_PATTERNS
    )


def slice_id(branch: str) -> str | None:
    """Extrait l'identifiant de tranche d'un nom de branche.

    ``"tranche/T0.3-garde-fous"`` et ``"refs/heads/tranche/T0.3-garde-fous"``
    donnent ``"T0.3"``. Toute autre branche (``main``,
    ``exploration/E1-x``, ``tranche/sans-identifiant``) donne ``None``.
    Forme reconnue : ``tranche/T<entier>.<entier>-<au moins un caractère>``.
    """
    found = _BRANCH_PATTERN.fullmatch(branch)
    return found.group(1) if found else None


def read_field(note_text: str, field: str) -> str | None:
    """Lit un champ simple de l'en-tête (frontmatter) d'une fiche.

    L'en-tête est délimité par une première ligne ``---`` et la ligne ``---``
    suivante. Renvoie la valeur sans espaces ni guillemets autour ; ``""`` si
    le champ est présent mais vide ; ``None`` si le champ ou l'en-tête est
    absent.
    """
    lines = _front_matter(note_text)
    if lines is None:
        return None
    for line in lines:
        found = re.match(rf"^{re.escape(field)}\s*:(.*)$", line)
        if found:
            return _yaml_value(found.group(1))
    return None


def read_list(note_text: str, field: str) -> list[str]:
    """Lit un champ liste de l'en-tête d'une fiche, dans l'ordre.

    Deux écritures YAML sont acceptées : en ligne (``champ: [a, "b"]``) ou en
    bloc (lignes ``  - a`` sous ``champ:``). Les éléments sont débarrassés des
    espaces et des guillemets qui les entourent ; ils ne contiennent pas de
    virgule. Champ absent ou vide : liste vide.
    """
    lines = _front_matter(note_text)
    if lines is None:
        return []
    for index, line in enumerate(lines):
        found = re.match(rf"^{re.escape(field)}\s*:(.*)$", line)
        if not found:
            continue
        rest = found.group(1).strip()
        if rest.startswith("["):
            end = rest.rfind("]")
            content = rest[1:end] if end > 0 else rest[1:]
            inline_items = (_yaml_value(e) for e in content.split(","))
            return [e for e in inline_items if e]
        value = _yaml_value(rest)
        if value:
            # Valeur scalaire : une liste d'un élément.
            return [value]
        items: list[str] = []
        for next_line in lines[index + 1:]:
            if not next_line.strip() or next_line.lstrip().startswith("#"):
                continue
            item = re.match(r"^\s*-(?:\s+(.*))?$", next_line)
            if not item:
                break
            value = _yaml_value(item.group(1) or "")
            if value:
                items.append(value)
        return items
    return []


def check_files(
    changes: Iterable[tuple[str, str]], exemptions: Iterable[str]
) -> list[Violation]:
    """Retient les changements interdits depuis la porte.

    ``changes`` : couples ``(status, path)`` comme ceux de
    ``changes()``. ``exemptions`` : motifs (même syntaxe que
    ``FROZEN_PATTERNS``) lus dans la fiche au commit de la porte.
    Renvoie, triées par chemin puis par statut, les violations des chemins
    protégés (``is_frozen``, sensible à la casse) qui ne correspondent à
    aucune exception. Une exception est sans effet sur un chemin couvert par
    ``NEVER_EXEMPT_PATTERNS`` : un test modifié reste toujours une violation.
    """
    exemption_patterns = list(exemptions)
    violations = []
    for status, path in changes:
        if not is_frozen(path):
            continue
        never_exempt = any(matches(path, m) for m in NEVER_EXEMPT_PATTERNS)
        if not never_exempt and any(matches(path, m) for m in exemption_patterns):
            continue
        violations.append(Violation(status, path))
    return sorted(set(violations), key=lambda v: (v.path, v.status))


def read_ctest_tests(json_text: str) -> set[str]:
    """Extrait les noms des tests de la sortie de ``ctest --show-only=json-v1``.

    Le texte est un objet JSON dont la clé ``tests`` est une liste d'objets
    portant chacun une clé ``name`` (chaîne). Lève ``ConfigurationError`` si
    le texte n'est pas du JSON, si ``tests`` manque ou n'est pas une liste, ou
    si un élément n'a pas de ``name`` textuel.
    """
    try:
        data = json.loads(json_text)
    except (ValueError, RecursionError) as exc:
        raise ConfigurationError(f"liste de tests illisible (JSON invalide) : {exc}") from exc
    if not isinstance(data, dict) or not isinstance(data.get("tests"), list):
        raise ConfigurationError("liste de tests illisible : clé « tests » absente ou qui n'est pas une liste")
    names = set()
    for test in data["tests"]:
        if not isinstance(test, dict) or not isinstance(test.get("name"), str):
            raise ConfigurationError("liste de tests illisible : un test n'a pas de « name » textuel")
        names.add(test["name"])
    return names


def compare_tests(gate: Iterable[str], head: Iterable[str]) -> TestComparison:
    """Compare les noms de tests découverts au commit de la porte et maintenant.

    L'ordre et les doublons des entrées sont sans effet. Voir
    ``TestComparison``.
    """
    gate_names, head_names = set(gate), set(head)
    return TestComparison(
        missing=tuple(sorted(gate_names - head_names)),
        added=tuple(sorted(head_names - gate_names)),
        gate_count=len(gate_names),
        head_count=len(head_names),
    )


# ---------------------------------------------------------------------------
# Accès à git (lecture seule)
# ---------------------------------------------------------------------------


def full_revision(repository: Path, revision: str) -> str:
    """Résout une révision (hash court ou long, branche, ``HEAD``) en hash complet.

    Lève ``ConfigurationError`` si la révision ne désigne pas un commit.
    """
    if not revision or revision.startswith("-"):
        raise ConfigurationError(f"révision invalide : « {revision} »")
    res = _git(repository, "rev-parse", "--verify", "--quiet", f"{revision}^{{commit}}")
    if res.returncode != 0:
        raise ConfigurationError(f"révision inconnue : « {revision} » (dans {repository})")
    return res.stdout.strip()


def is_ancestor(repository: Path, ancestor: str, descendant: str) -> bool:
    """Indique si ``ancestor`` est un ancêtre de ``descendant`` (ou le même commit)."""
    res = _git(repository, "merge-base", "--is-ancestor", ancestor, descendant)
    if res.returncode in (0, 1):
        return res.returncode == 0
    raise ConfigurationError(f"git merge-base a échoué : {res.stderr.strip()}")


def current_branch(repository: Path) -> str:
    """Nom de la branche extraite dans le dépôt (``""`` si HEAD est détachée)."""
    res = _git(repository, "symbolic-ref", "--quiet", "--short", "HEAD")
    if res.returncode == 0:
        return res.stdout.strip()
    if res.returncode == 1:
        return ""
    raise ConfigurationError(f"branche courante illisible : {res.stderr.strip()}")


def find_note(repository: Path, revision: str, identifier: str) -> str:
    """Chemin, à la révision donnée, de la fiche de la tranche ``identifier``.

    Cherche dans ``NOTES_DIRECTORY`` le fichier dont le nom commence par
    ``f"{identifier} - "`` et finit par ``.md``. Lève
    ``ConfigurationError`` s'il n'y en a aucun ou plusieurs.
    """
    res = _git(repository, "ls-tree", "-z", "--name-only", revision, "--", NOTES_DIRECTORY + "/")
    if res.returncode != 0:
        raise ConfigurationError(f"liste des fiches illisible à la révision {revision} : {res.stderr.strip()}")
    found = sorted(
        path
        for path in res.stdout.split("\0")
        if path
        and path.rsplit("/", 1)[-1].startswith(f"{identifier} - ")
        and path.endswith(".md")
    )
    if not found:
        raise ConfigurationError(f"fiche de la tranche {identifier} introuvable dans « {NOTES_DIRECTORY} »")
    if len(found) > 1:
        raise ConfigurationError(f"fiche de la tranche {identifier} ambiguë : {', '.join(found)}")
    return found[0]


def read_file(repository: Path, revision: str, path: str) -> str | None:
    """Contenu (UTF-8) d'un fichier à une révision, ou ``None`` s'il n'y existe pas."""
    res = _git(repository, "cat-file", "blob", f"{revision}:{path}")
    if res.returncode == 0:
        return res.stdout
    full_revision(repository, revision)  # révision inconnue : ConfigurationError
    return None


def changes(repository: Path, since: str, until: str) -> list[tuple[str, str]]:
    """Fichiers qui diffèrent entre deux révisions, en couples ``(status, path)``.

    Équivaut à ``git diff --name-status --no-renames <since> <until>`` :
    un renommage compte comme une suppression et un ajout. Compare des états,
    pas un historique : un fichier modifié puis restauré à l'identique
    n'apparaît pas. Les chemins accentués ou avec espaces sont rendus tels
    quels (pas de guillemets ni d'échappement octal).
    """
    res = _git(repository, "diff", "--name-status", "--no-renames", "--no-relative", "--no-ext-diff", "-z",
               since, until, "--")
    if res.returncode != 0:
        raise ConfigurationError(f"git diff a échoué : {res.stderr.strip()}")
    fields = res.stdout.split("\0")
    if fields and fields[-1] == "":
        fields.pop()
    if len(fields) % 2:
        raise ConfigurationError("sortie de git diff inattendue")
    return [(fields[i], fields[i + 1]) for i in range(0, len(fields), 2)]


def _git(repository: Path, *arguments: str) -> subprocess.CompletedProcess[str]:
    """Lance git dans le dépôt (lecture seule) ; sorties décodées en UTF-8."""
    command = ["git", "-c", "core.quotepath=false", "-C", str(repository), *arguments]
    try:
        return subprocess.run(
            command, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            encoding="utf-8", errors="replace", check=False)
    except FileNotFoundError as exc:
        raise ConfigurationError("git introuvable (absent du PATH)") from exc
    except OSError as exc:
        raise ConfigurationError(f"git ne peut pas être lancé : {exc}") from exc


def _check_repository(repository: Path) -> None:
    if not repository.is_dir():
        raise ConfigurationError(f"dossier introuvable : {repository}")
    if _git(repository, "rev-parse", "--git-dir").returncode != 0:
        raise ConfigurationError(f"{repository} n'est pas un dépôt git")


# ---------------------------------------------------------------------------
# Ligne de commande
# ---------------------------------------------------------------------------


class _Parser(argparse.ArgumentParser):
    """Analyseur dont les erreurs donnent ``ERREUR …`` et le code 2, comme les autres erreurs d'usage."""

    def error(self, message: str):  # type: ignore[override]
        raise ConfigurationError(f"arguments invalides : {message}")


def _parse_arguments(argv: Sequence[str] | None) -> argparse.Namespace:
    parser = _Parser(prog="check_gate.py", description="Contrôle d'intégrité de la porte (T0.3).")
    subparsers = parser.add_subparsers(dest="subcommand", required=True, metavar="{files,commit,tests}")
    for name, help_text in (("files", "fichiers gelés changés depuis la porte"),
                            ("commit", "hash complet du commit de la porte")):
        subparser = subparsers.add_parser(name, help=help_text)
        subparser.add_argument("--repository", default=".", help="racine du dépôt (défaut : dossier courant)")
        choice = subparser.add_mutually_exclusive_group()
        choice.add_argument("--note", help="chemin de la fiche, relatif au dépôt")
        choice.add_argument("--branch", help="branche dont on déduit la tranche")
        subparser.add_argument("--head", default="HEAD", help="révision contrôlée (défaut : HEAD)")
    tests_parser = subparsers.add_parser("tests", help="tests découverts à la porte absents de la liste courante")
    tests_parser.add_argument("--gate", required=True,
                              help="sortie de ctest --show-only=json-v1 au commit de la porte")
    tests_parser.add_argument("--head", required=True, help="sortie de ctest --show-only=json-v1 de la tête")
    return parser.parse_args(None if argv is None else list(argv))


def _use_utf8_streams() -> None:
    """Sorties en UTF-8 quelle que soit la page de code de la console (Windows)."""
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
        except (AttributeError, ValueError, OSError):
            pass


def _write_line(line: str) -> None:
    print(line, flush=True)


def _write_error(message: str) -> None:
    print(f"ERREUR {message}", file=sys.stderr, flush=True)


def _gate_command(arguments: argparse.Namespace) -> int:
    """Sous-commandes ``files`` et ``commit``."""
    repository = Path(arguments.repository)
    _check_repository(repository)
    print_commit = arguments.subcommand == "commit"

    identifier: str | None = None
    if arguments.note is not None:
        note = normalize_path(arguments.note)
    else:
        branch = arguments.branch
        if branch is None:
            branch = current_branch(repository)
            if not branch:
                raise ConfigurationError("HEAD détachée : préciser la branche (--branch) ou la fiche (--note)")
        elif not branch.strip():
            # Un nom vide passerait pour « hors tranche » : `integrite` sauterait ses contrôles et finirait vert.
            raise ConfigurationError("arguments invalides : --branch vide ou fait de blancs")
        identifier = slice_id(branch)
        if identifier is None:
            if not print_commit:
                _write_line(f"SANS OBJET : « {branch} » n'est pas une branche de tranche (tranche/T<p>.<n>-<nom>)")
            return CODE_PASSED
        note = ""

    head = full_revision(repository, arguments.head)
    if identifier is not None:
        note = find_note(repository, head, identifier)
    text = read_file(repository, head, note)
    if text is None:
        raise ConfigurationError(f"fiche introuvable à la révision {head[:12]} : {note}")

    value = read_field(text, COMMIT_FIELD)
    if not value:
        _write_line(f"ECHEC : champ {COMMIT_FIELD} vide ou absent dans « {note} » (porte non inscrite)")
        return CODE_FAILED
    if not re.fullmatch(r"[0-9a-fA-F]{4,64}", value):
        _write_line(f"ECHEC : {COMMIT_FIELD} (« {value} ») n'est pas un hash de commit")
        return CODE_FAILED
    gate = full_revision(repository, value)
    if not is_ancestor(repository, gate, head):
        _write_line(f"ECHEC : le commit de la porte {gate} n'est pas un ancêtre de la cible {head}")
        return CODE_FAILED
    if print_commit:
        _write_line(gate)
        return CODE_PASSED

    gate_text = read_file(repository, gate, note)
    exemptions = read_list(gate_text, EXEMPTIONS_FIELD) if gate_text is not None else []
    violations = check_files(changes(repository, gate, head), exemptions)
    for violation in violations:
        _write_line(f"VIOLATION {violation.status} {violation.path}")
    if violations:
        _write_line(f"ECHEC : {len(violations)} fichier(s) gelé(s) changé(s) depuis la porte {gate[:12]} "
                    f"sans exception valable (fiche « {note} »)")
        return CODE_FAILED
    _write_line(f"OK : aucun fichier gelé changé depuis la porte {gate[:12]} (cible {head[:12]} ; "
                f"{len(exemptions)} exception(s) déclarée(s) à la porte)")
    return CODE_PASSED


def _read_tests_file(path: str) -> set[str]:
    try:
        data = Path(path).read_bytes()
    except OSError as exc:
        raise ConfigurationError(f"fichier illisible : {path} ({exc.strerror or exc})") from exc
    try:
        text = data.decode("utf-8-sig")
    except UnicodeDecodeError as exc:
        raise ConfigurationError(f"fichier qui n'est pas en UTF-8 : {path}") from exc
    try:
        return read_ctest_tests(text)
    except ConfigurationError as exc:
        raise ConfigurationError(f"{path} : {exc}") from exc


def _tests_command(arguments: argparse.Namespace) -> int:
    """Sous-commande ``tests``. Avant-dernière ligne : ``NOMBRES porte=<n> courant=<m>``."""
    comparison = compare_tests(_read_tests_file(arguments.gate), _read_tests_file(arguments.head))
    for name in comparison.missing:
        _write_line(f"DISPARU {name}")
    for name in comparison.added:
        _write_line(f"NOUVEAU {name}")
    _write_line(f"NOMBRES porte={comparison.gate_count} courant={comparison.head_count}")
    if comparison.missing:
        _write_line(f"ECHEC : {len(comparison.missing)} test(s) découvert(s) à la porte absent(s) de la liste courante")
        return CODE_FAILED
    _write_line(f"OK : aucun test disparu ({len(comparison.added)} nouveau(x))")
    return CODE_PASSED


def main(argv: Sequence[str] | None = None) -> int:
    """Point d'entrée ; renvoie le code de sortie (0, 1 ou 2).

    Sous-commande ``files`` :
      1. fiche : ``--note`` (chemin relatif au dépôt), sinon déduite de
         ``--branch``, sinon de la branche courante ; une branche qui n'est
         pas de tranche donne ``SANS OBJET`` et le code 0 ; un ``--branch``
         vide, ou fait de blancs, est une erreur d'usage (``ERREUR``, code 2) ;
      2. lit ``porte2_commit`` dans la fiche à la révision ``--head``
         (défaut ``HEAD``) ; vide ou absent : ``ECHEC``, code 1 ;
      3. révision inconnue : code 2 ; commit de la porte qui n'est pas un
         ancêtre de la cible : ``ECHEC``, code 1 ;
      4. lit ``porte2_exceptions`` dans la fiche **au commit de la porte**
         (fiche absente à ce commit : aucune exception) ;
      5. une ligne ``VIOLATION <statut> <chemin>`` par violation et code 1,
         sinon une ligne ``OK`` et code 0.

    Sous-commande ``commit`` : étapes 1 à 3, puis écrit le hash complet du
    commit de la porte seul sur la sortie standard (code 0) ; branche hors
    tranche : n'écrit rien, code 0.

    Sous-commande ``tests`` : lit les deux fichiers JSON, une ligne
    ``DISPARU <nom>`` par test disparu, une ligne ``NOUVEAU <nom>`` par test
    nouveau (information), une ligne donnant les deux nombres ; code 1 si un
    test a disparu, 0 sinon, 2 si un fichier est illisible.
    """
    _use_utf8_streams()
    try:
        arguments = _parse_arguments(argv)
        if arguments.subcommand == "tests":
            return _tests_command(arguments)
        return _gate_command(arguments)
    except ConfigurationError as exc:
        _write_error(str(exc))
        return CODE_ERROR
    except OSError as exc:
        _write_error(f"accès impossible : {exc}")
        return CODE_ERROR


if __name__ == "__main__":
    sys.exit(main())
