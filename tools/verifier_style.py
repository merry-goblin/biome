# SPDX-License-Identifier: MIT
"""Vérifications de style lancées par la CI : formatage, inclusions, analyse statique (T0.3).

Ligne de commande ::

    python tools/verifier_style.py format     [--depot DOSSIER] [--outil EXECUTABLE]
    python tools/verifier_style.py inclusions [--depot DOSSIER]
    python tools/verifier_style.py tidy       --build DOSSIER [--depot DOSSIER] [--base REVISION] [--outil EXECUTABLE]

- ``format`` : vérifie d'abord qu'aucun fichier de réglages de formatage ou
  d'analyse (``.clang-format``, ``_clang-format``, ``.clang-tidy``,
  ``_clang-tidy``, casse ignorée) n'est suivi hors de la racine et de
  ``sandbox/`` (T0.14, interface F2) : sinon une ligne ``REGLAGES <chemin>``
  par fichier, puis ``ECHEC``, code 1, sans lancer l'outil. Passe ensuite
  ``<outil> --dry-run --Werror`` (défaut ``clang-format``) sur tous les
  fichiers C++ suivis par git, hors ``sandbox/`` ; une ligne
  ``FORMAT <chemin>`` par fichier non conforme.
- ``inclusions`` : signale toute directive ``#include`` qui contourne
  l'isolement des briques (chemin relatif avec ``..``, segment ``src``,
  chemin absolu) dans les fichiers C++ suivis sous ``libs/`` et ``apps/`` ;
  une ligne ``INCLUSION <chemin>:<ligne> <fichier inclus>`` par cas.
- ``tidy`` : passe ``<outil> -p <build> --quiet`` (défaut ``clang-tidy``) sur
  les sources de production touchées depuis la base de fusion avec
  ``--base`` (défaut ``origin/main``), arbre de travail compris ; aucune
  source : ``OK``, code 0.

Codes de sortie : 0 conforme ; 1 au moins un fichier non conforme ; 2 erreur
d'usage ou d'environnement (outil introuvable, dossier qui n'est pas un dépôt
git, ``compile_commands.json`` absent du dossier de build, révision inconnue).
Sorties en UTF-8.

Contrat complet : ``conception/07 Tranches/T0.3 - Garde-fous.md``, section 1,
interface F, complété par ``conception/07 Tranches/T0.14 - Ajustements des
agents.md``, interface F2. Bibliothèque standard seulement ; Python 3.10 ou plus.
"""

from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from collections.abc import Iterable, Sequence
from pathlib import Path

# Syntaxe des motifs de chemins : une seule définition, dans tools/check_porte2.py.
sys.dont_write_bytecode = True
_TOOLS_DIRECTORY = Path(__file__).resolve().parent
if str(_TOOLS_DIRECTORY) not in sys.path:
    sys.path.insert(0, str(_TOOLS_DIRECTORY))
import check_porte2  # noqa: E402

#: Extensions des fichiers C++ du projet (comparaison sensible à la casse).
CPP_EXTENSIONS: tuple[str, ...] = (".cpp", ".hpp", ".h", ".ipp")

#: Fichiers exclus de toutes les vérifications de style (voie d'exploration).
UNCHECKED_PATTERNS: tuple[str, ...] = ("sandbox/**",)

#: Dossiers dont les fichiers C++ sont soumis au contrôle des inclusions.
INCLUDE_CHECK_PATTERNS: tuple[str, ...] = ("libs/**", "apps/**")

CODE_PASSED = 0
CODE_FAILED = 1
CODE_ERROR = 2

#: En-têtes C++ (pour la sélection de clang-tidy).
_HEADER_EXTENSIONS: tuple[str, ...] = (".hpp", ".h", ".ipp")

#: Directive d'inclusion : ``#`` et ``include`` éventuellement précédés ou séparés de blancs.
_INCLUDE_DIRECTIVE = re.compile(r'^\s*#\s*include\s*(?:"([^"]*)"|<([^>]*)>)')

#: Nombre de fichiers passés à clang-format en une fois (longueur des lignes de commande sous Windows).
_FORMAT_BATCH = 50


class StyleError(Exception):
    """Erreur d'usage ou d'environnement : le script sort avec le code 2."""


def _matches_any(path: str, patterns: Iterable[str]) -> bool:
    return any(check_porte2.matches(path, pattern) for pattern in patterns)


def select_for_format(tracked: Iterable[str]) -> list[str]:
    """Fichiers à passer à clang-format, triés et sans doublon.

    Parmi les chemins suivis (relatifs à la racine, séparateur ``/``), ceux
    qui ont une extension de ``CPP_EXTENSIONS`` et ne correspondent à aucun
    motif de ``UNCHECKED_PATTERNS``.
    """
    return sorted({
        path for path in tracked
        if path.endswith(CPP_EXTENSIONS) and not _matches_any(path, UNCHECKED_PATTERNS)
    })


def select_for_includes(tracked: Iterable[str]) -> list[str]:
    """Fichiers dont les inclusions sont contrôlées, triés et sans doublon.

    Ceux de ``select_for_format`` qui correspondent à un motif de
    ``INCLUDE_CHECK_PATTERNS``.
    """
    return [path for path in select_for_format(tracked) if _matches_any(path, INCLUDE_CHECK_PATTERNS)]


def select_for_tidy(modified: Iterable[str], tracked: Iterable[str]) -> list[str]:
    """Unités de compilation à passer à clang-tidy, triées et sans doublon.

    Pour chaque chemin modifié :
    - un ``.cpp`` sous ``libs/<b>/src/`` ou sous ``apps/<a>/`` (hors
      ``apps/<a>/tests/``) est retenu ;
    - un en-tête (``.hpp``, ``.h``, ``.ipp``) sous ``libs/<b>/include/`` ou
      ``libs/<b>/src/`` fait retenir tous les ``.cpp`` suivis sous
      ``libs/<b>/src/`` ; un en-tête sous ``apps/<a>/`` (hors tests) fait
      retenir tous les ``.cpp`` suivis sous ``apps/<a>/`` (hors tests) ;
    - tout autre chemin (tests, benchmarks, ``tools/``, ``sandbox/``,
      fichiers non C++) n'apporte rien.
    Seuls les chemins présents dans ``tracked`` sont renvoyés.
    """
    tracked_cpp = sorted({path for path in tracked if path.endswith(".cpp")})
    selected: set[str] = set()
    for path in modified:
        segments = path.split("/")
        is_header = path.endswith(_HEADER_EXTENSIONS)
        if len(segments) >= 4 and segments[0] == "libs" and segments[2] in ("src", "include"):
            if path.endswith(".cpp") and segments[2] == "src":
                selected.add(path)
            elif is_header:
                prefix = f"libs/{segments[1]}/src/"
                selected.update(c for c in tracked_cpp if c.startswith(prefix))
        elif len(segments) >= 3 and segments[0] == "apps" and segments[2] != "tests":
            if path.endswith(".cpp"):
                selected.add(path)
            elif is_header:
                prefix = f"apps/{segments[1]}/"
                selected.update(c for c in tracked_cpp
                                if c.startswith(prefix) and not c.startswith(prefix + "tests/"))
    return sorted(selected.intersection(tracked_cpp))


def forbidden_includes(text: str) -> list[tuple[int, str]]:
    """Directives ``#include`` interdites d'un fichier C++, en couples ``(ligne, chemin inclus)``.

    Une ligne est une directive si elle commence, après d'éventuels blancs,
    par ``#``, d'éventuels blancs, puis ``include``, suivi de ``"…"`` ou
    ``<…>``. Le chemin inclus est interdit s'il contient un segment ``..``,
    un segment exactement égal à ``src``, ou s'il est absolu (commence par
    ``/``, ``\\`` ou ``X:``). Les lignes sont numérotées à partir de 1, dans
    l'ordre du texte. Les directives placées dans un commentaire de bloc ne
    sont pas reconnues comme telles par cette règle simple.
    """
    forbidden: list[tuple[int, str]] = []
    for number, line in enumerate(text.splitlines(), start=1):
        directive = _INCLUDE_DIRECTIVE.match(line)
        if directive is None:
            continue
        included = directive.group(1) if directive.group(1) is not None else directive.group(2)
        segments = included.replace("\\", "/").split("/")
        absolute = included.startswith(("/", "\\")) or re.match(r"[A-Za-z]:", included) is not None
        if absolute or ".." in segments or "src" in segments:
            forbidden.append((number, included))
    return forbidden


#: Noms des fichiers de réglages de formatage et d'analyse (T0.14). Seuls
#: ``.clang-format`` et ``.clang-tidy`` sont admis, et seulement à la racine.
SETTINGS_NAMES: tuple[str, ...] = (".clang-format", "_clang-format", ".clang-tidy", "_clang-tidy")


def settings_outside_root(tracked: Iterable[str]) -> list[str]:
    """Fichiers de réglages interdits parmi les chemins suivis, triés et sans doublon (T0.14).

    Un chemin suivi (relatif à la racine, séparateur ``/``) est retenu si son
    dernier segment est l'un des ``SETTINGS_NAMES`` (casse ignorée : Windows
    lirait ``.Clang-Format``) et s'il ne correspond à aucun motif de
    ``UNCHECKED_PATTERNS`` (casse ignorée), sauf ``.clang-format`` et
    ``.clang-tidy`` à la racine (même casse), qui sont admis. Les chemins
    renvoyés sont écrits tels qu'en entrée.
    Contrat : « conception/07 Tranches/T0.14 - Ajustements des agents.md »,
    section 1, interface F2. Fonction pure.
    """
    names = {name.lower() for name in SETTINGS_NAMES}
    selected: set[str] = set()
    for path in tracked:
        if path.split("/")[-1].lower() not in names:
            continue
        if path in (".clang-format", ".clang-tidy"):
            continue
        if any(check_porte2.matches(path, pattern, ignore_case=True) for pattern in UNCHECKED_PATTERNS):
            continue
        selected.add(path)
    return sorted(selected)


def tracked_files(repository: Path) -> list[str]:
    """Fichiers suivis par git dans le dépôt (``git ls-files``), séparateur ``/``."""
    res = _git(repository, "ls-files", "-z")
    if res.returncode != 0:
        raise StyleError(f"fichiers suivis illisibles : {res.stderr.strip()}")
    return [path for path in res.stdout.split("\0") if path]


def modified_files(repository: Path, base: str) -> list[str]:
    """Fichiers ajoutés, modifiés ou renommés depuis la base de fusion avec ``base``.

    Équivaut à ``git diff --name-only --diff-filter=ACMR
    $(git merge-base <base> HEAD)``, arbre de travail compris ; les fichiers
    supprimés sont exclus.
    """
    if not base or base.startswith("-"):
        raise StyleError(f"révision invalide : « {base} »")
    resolved = _git(repository, "rev-parse", "--verify", "--quiet", f"{base}^{{commit}}")
    if resolved.returncode != 0:
        raise StyleError(f"révision inconnue : « {base} »")
    merge_base = _git(repository, "merge-base", base, "HEAD")
    if merge_base.returncode != 0:
        raise StyleError(f"aucune base de fusion entre « {base} » et HEAD : {merge_base.stderr.strip()}")
    res = _git(repository, "diff", "--name-only", "--diff-filter=ACMR", "--no-relative", "--no-ext-diff", "-z",
               merge_base.stdout.strip(), "--")
    if res.returncode != 0:
        raise StyleError(f"git diff a échoué : {res.stderr.strip()}")
    return [path for path in res.stdout.split("\0") if path]


# ---------------------------------------------------------------------------
# Ligne de commande
# ---------------------------------------------------------------------------


def _git(repository: Path, *arguments: str) -> subprocess.CompletedProcess[str]:
    command = ["git", "-c", "core.quotepath=false", "-C", str(repository), *arguments]
    try:
        return subprocess.run(
            command, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            encoding="utf-8", errors="replace", check=False)
    except OSError as exc:
        raise StyleError(f"git introuvable ou impossible à lancer : {exc}") from exc


class _Parser(argparse.ArgumentParser):
    def error(self, message: str):  # type: ignore[override]
        raise StyleError(f"arguments invalides : {message}")


def _parse_arguments(argv: Sequence[str] | None) -> argparse.Namespace:
    parser = _Parser(prog="verifier_style.py", description="Vérifications de style (T0.3).")
    subparsers = parser.add_subparsers(dest="sous_commande", required=True, metavar="{format,inclusions,tidy}")
    for name in ("format", "inclusions", "tidy"):
        subparser = subparsers.add_parser(name)
        subparser.add_argument("--depot", default=".", help="racine du dépôt (défaut : dossier courant)")
        if name == "tidy":
            subparser.add_argument("--build", required=True, help="dossier de build (compile_commands.json)")
            subparser.add_argument("--base", default="origin/main", help="révision de base (défaut : origin/main)")
        if name in ("format", "tidy"):
            subparser.add_argument("--outil", help="exécutable à lancer (nom ou chemin)")
    return parser.parse_args(None if argv is None else list(argv))


def _use_utf8_streams() -> None:
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
        except (AttributeError, ValueError, OSError):
            pass


def _find_tool(name: str) -> str:
    path = shutil.which(name)
    if path is None:
        raise StyleError(f"outil introuvable : {name}")
    return path


def _existing(repository: Path, paths: Iterable[str]) -> list[str]:
    """Chemins suivis encore présents dans l'arbre de travail."""
    return [c for c in paths if (repository / c).is_file()]


def _run(command: Sequence[str], repository: Path, capture: bool) -> subprocess.CompletedProcess[bytes]:
    try:
        return subprocess.run(list(command), cwd=str(repository), stdin=subprocess.DEVNULL,
                              stdout=subprocess.PIPE if capture else None,
                              stderr=subprocess.PIPE if capture else None, check=False)
    except OSError as exc:
        raise StyleError(f"impossible de lancer {command[0]} : {exc}") from exc


def _format_command(repository: Path, tool_name: str) -> int:
    tracked = tracked_files(repository)
    # T0.14, interface F2 : réglages de formatage ou d'analyse hors de la racine, contrôlés en premier,
    # avant de chercher l'outil. Lignes REGLAGES puis ECHEC sur la sortie standard, comme FORMAT.
    settings = settings_outside_root(tracked)
    if settings:
        for path in settings:
            print(f"REGLAGES {path}", flush=True)
        print(f"ECHEC : {len(settings)} fichier(s) de réglages de formatage ou d'analyse hors de la racine ; "
              "seuls .clang-format et .clang-tidy à la racine sont admis (hors sandbox/)", flush=True)
        return CODE_FAILED
    tool = _find_tool(tool_name)
    files = _existing(repository, select_for_format(tracked))
    misformatted: list[str] = []
    for start in range(0, len(files), _FORMAT_BATCH):
        batch = files[start:start + _FORMAT_BATCH]
        if _run([tool, "--dry-run", "--Werror", *batch], repository, capture=True).returncode == 0:
            continue
        # Au moins un fichier non conforme dans le paquet : on les reprend un par un.
        for file in batch:
            res = _run([tool, "--dry-run", "--Werror", file], repository, capture=True)
            if res.returncode != 0:
                misformatted.append(file)
                sys.stderr.write(res.stderr.decode("utf-8", errors="replace"))
    for file in misformatted:
        print(f"FORMAT {file}", flush=True)
    if misformatted:
        print(f"ECHEC : {len(misformatted)} fichier(s) C++ mal formaté(s) sur {len(files)} ; "
              f"corriger avec « {tool_name} -i <fichiers> »", flush=True)
        return CODE_FAILED
    print(f"OK : {len(files)} fichier(s) C++ bien formaté(s)", flush=True)
    return CODE_PASSED


def _includes_command(repository: Path) -> int:
    files = _existing(repository, select_for_includes(tracked_files(repository)))
    count = 0
    for file in files:
        text = (repository / file).read_bytes().decode("utf-8", errors="replace")
        for line, included in forbidden_includes(text):
            print(f"INCLUSION {file}:{line} {included}", flush=True)
            count += 1
    if count:
        print(f"ECHEC : {count} inclusion(s) interdite(s) (chemin avec « .. », segment « src » ou chemin "
              "absolu) ; inclure les en-têtes publics « alife/<brique>/… »", flush=True)
        return CODE_FAILED
    print(f"OK : inclusions conformes dans {len(files)} fichier(s)", flush=True)
    return CODE_PASSED


def _tidy_command(repository: Path, build: Path, base: str, tool_name: str) -> int:
    if not (build / "compile_commands.json").is_file():
        raise StyleError(f"compile_commands.json absent de {build}")
    tool = _find_tool(tool_name)
    units = _existing(repository, select_for_tidy(modified_files(repository, base), tracked_files(repository)))
    if not units:
        print(f"OK : aucune unité de compilation de production modifiée depuis la base de fusion avec {base}",
              flush=True)
        return CODE_PASSED
    print(f"Analyse de {len(units)} unité(s) : {', '.join(units)}", flush=True)
    res = _run([tool, "-p", str(build), "--quiet", *(str((repository / u).resolve()) for u in units)],
               repository, capture=False)
    if res.returncode != 0:
        print(f"ECHEC : l'analyse statique signale des défauts (code {res.returncode})", flush=True)
        return CODE_FAILED
    print(f"OK : {len(units)} unité(s) sans défaut", flush=True)
    return CODE_PASSED


def main(argv: Sequence[str] | None = None) -> int:
    """Point d'entrée ; renvoie le code de sortie (0, 1 ou 2)."""
    _use_utf8_streams()
    try:
        arguments = _parse_arguments(argv)
        repository = Path(arguments.depot)
        if not repository.is_dir() or _git(repository, "rev-parse", "--git-dir").returncode != 0:
            raise StyleError(f"{repository} n'est pas un dépôt git")
        if arguments.sous_commande == "format":
            return _format_command(repository, arguments.outil or "clang-format")
        if arguments.sous_commande == "inclusions":
            return _includes_command(repository)
        return _tidy_command(repository, Path(arguments.build), arguments.base, arguments.outil or "clang-tidy")
    except StyleError as exc:
        print(f"ERREUR {exc}", file=sys.stderr, flush=True)
        return CODE_ERROR
    except OSError as exc:
        print(f"ERREUR accès impossible : {exc}", file=sys.stderr, flush=True)
        return CODE_ERROR


if __name__ == "__main__":
    sys.exit(main())
