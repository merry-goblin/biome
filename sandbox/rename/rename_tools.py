#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Renomme les outils du français à l'anglais, d'après la table (tranche T0.19). Mode d'emploi : README.md.

    python sandbox/rename/rename_tools.py check                                 la table est saine, et couvre tout le code
    python sandbox/rename/rename_tools.py names  --step STEP [--only PREFIXE]   renomme ; --dry-run : compte seulement
    python sandbox/rename/rename_tools.py files  [--only PREFIXE]               déplace les fichiers de la table
    python sandbox/rename/rename_tools.py verify --step STEP [--only PREFIXE]   aucun ancien nom, rien d'inconnu
    python sandbox/rename/rename_tools.py report                                homonymes et fusions, à relire

STEP : « internal », les noms que rien ne voit de l'extérieur ; « visible », ceux qui suivent une option, une colonne,
un mot-clé ou un fichier ; « all », les deux.

Trois langages, trois sections de la table : Python (tools/, apps/headless/tests/), C++ (projets d'essai seulement),
CMake. En Python, une chaîne ne change que si elle est dans la section « Chaînes qui portent un nom ». Rien n'est écrit
si la table a un défaut. Codes de sortie : 0 fait ou conforme ; 1 refus ; 2 erreur d'usage. Bibliothèque standard
seulement ; Python 3.12 ou plus, pour lire les noms écrits dans les chaînes « f"…" ».
"""

from __future__ import annotations

import argparse
import ast
import collections
import dataclasses
import functools
import io
import keyword
import re
import sys
import tokenize
from collections.abc import Iterable, Iterator
from dataclasses import dataclass, field
from pathlib import Path

import rename

#: La table, relative à la racine du dépôt.
TABLE = Path("conception/08 Références/Noms français-anglais, outils.md")

#: Ce que le script renomme, par langage.
PYTHON_FILES = ("tools/**/*.py", "apps/headless/tests/*.py")
CPP_FILES = ("tools/tests/proj*/**/*.cpp", "tools/tests/proj*/**/*.hpp")
CMAKE_FILES = ("cmake/*.cmake", "tools/tests/**/CMakeLists.txt", "tools/tests/**/*.cmake", "libs/*/CMakeLists.txt",
               "apps/*/CMakeLists.txt", "libs/core/tests/non_compilation/*.cmake")

#: Noms que Python ou une bibliothèque cherche par leur nom : jamais dans la table.
FOUND_BY_NAME = frozenset(
    """self cls main error write setUp setUpClass setUpModule tearDown tearDownClass tearDownModule maxDiff stdout stderr
    dont_write_bytecode addCleanup""".split())

STEPS = ("internal", "visible", "all")


class TableError(Exception):
    """La table, ou le code devant elle, a un défaut : rien n'est renommé."""


@dataclass(frozen=True)
class Row:
    """Une ligne de la table. ``owner`` : ce qui porte le nom. « mesure. » : après « mesure. », ou dans la classe
    ``mesure`` ; « Mesure( » : argument nommé d'un appel de ``Mesure`` ; « . » : après un point, ou déclaré dans une
    classe, quoi que ce soit ; vide : partout."""

    owner: str
    old: str
    new: str
    scope: str  #: début de chemin, puis « ::Classe.fonction » au besoin, avec les nouveaux noms ; vide : partout
    step: str  #: « internal » ou « visible »
    note: str
    renamed_owner: str = ""  #: ``owner``, une fois le code renommé : l'étape « visible » passe après l'autre


@dataclass(frozen=True)
class Use:
    """Un nom, là où il est écrit. Lignes à partir de 1, colonnes à partir de 0, en caractères."""

    line: int
    start: int
    name: str
    owner: str  #: comme dans ``Row`` ; « x. » ou « F( » ; vide s'il n'y en a pas
    chain: tuple[str, ...]  #: classes et fonctions qui l'entourent, anciens noms


@dataclass
class Names:
    """Les lignes d'un langage."""

    rows: list[Row] = field(default_factory=list)

    @functools.cached_property
    def by_old(self) -> dict[str, list[Row]]:
        rows = collections.defaultdict(list)
        for row in self.rows:
            rows[row.old].append(row)
        for same in rows.values():
            same.sort(key=lambda row: (len(row.owner) > 1, len(row.scope), bool(row.owner)), reverse=True)
        return dict(rows)

    def find(self, name: str, path: str, owner: str = "", chain: tuple[str, ...] = ()) -> Row | None:
        """La ligne la plus précise : ce qui porte le nom d'abord, puis l'endroit. ``path`` et ``chain`` : nouveaux noms."""
        where = f"{path}::{'.'.join(chain)}." if chain else path
        for row in self.by_old.get(name, ()):
            scope = row.scope + "." if "::" in row.scope else row.scope
            if where.startswith(scope) and (row.owner in ("", owner) or (row.owner == "." and owner.endswith("."))
                                            or (owner and row.renamed_owner == owner)):
                return row
        return None


@dataclass(frozen=True)
class Added:
    """Un nom écrit par T0.19 elle-même, sans ancien nom. ``what`` : « définition », au premier niveau d'un module ;
    « nom », à l'intérieur de l'une d'elles ; « fonction changée », ``Classe.fonction`` dont le corps a changé."""

    name: str
    path: str  #: nouveau chemin du fichier
    what: str


@dataclass
class Table:
    python: Names = field(default_factory=Names)
    cpp: Names = field(default_factory=Names)
    cmake: Names = field(default_factory=Names)
    strings: list[Row] = field(default_factory=list)  #: contenus de chaînes Python ; ``scope`` : un fichier
    added: list[Added] = field(default_factory=list)
    files: dict[str, str] = field(default_factory=dict)  #: ancien chemin -> nouveau chemin, fichiers et dossiers
    library: frozenset[str] = frozenset()  #: noms de Python que le projet emploie sans les déclarer

    def is_added(self, name: str, path: str) -> bool:
        """Une définition se cite partout ; un nom, dans son fichier seulement."""
        return any(row.name == name and (row.what == "définition" or (row.what == "nom" and row.path == path))
                   for row in self.added)

    def new_path(self, path: str) -> str:
        """Nouveau chemin d'un fichier, dossiers compris ; le plus précis d'abord."""
        for old in sorted(self.files, key=len, reverse=True):
            if path == old or path.startswith(old + "/"):
                return self.files[old] + path[len(old):]
        return path

    @functools.cached_property
    def includes(self) -> dict[str, str]:
        """Ce qu'écrit un ``#include`` pour chaque en-tête renommé : après ``include/`` ou ``src/``."""
        return {re.split("/(?:include|src)/", old)[-1]: re.split("/(?:include|src)/", new)[-1]
                for old, new in self.files.items() if old.endswith(".hpp")}

    def translate(self, name: str, path: str, owner: str, chain: tuple[str, ...], step: str) -> str:
        """Nom Python après cette étape. ``path`` et ``chain`` : ceux d'avant."""
        row = self.python.find(name, self.new_path(path), owner, self.new_chain(path, chain))
        return row.new if row is not None and wanted(row, step) else name

    def new_chain(self, path: str, chain: tuple[str, ...]) -> tuple[str, ...]:
        result: tuple[str, ...] = ()
        for index, name in enumerate(chain):
            owner = chain[index - 1] + "." if index and chain[index - 1][:1].isupper() else ""
            row = self.python.find(name, self.new_path(path), owner, result)
            result += (row.new if row else name,)
        return result


def wanted(row: Row, step: str) -> bool:
    return step == "all" or row.step == step


# --- Lecture de la table ----------------------------------------------------------------------------------------------


def split_owner(text: str) -> tuple[str, str]:
    """« mesure.date » donne (« mesure. », « date ») ; « Mesure(date » donne (« Mesure( », « date »)."""
    found = re.fullmatch(r"(.*[.(])?(\w+)", text)
    if found is None:
        raise TableError(f"nom illisible : « {text} »")
    return found.group(1) or "", found.group(2)


def read_table(path: Path) -> Table:
    table = Table()
    section = ""
    library: set[str] = set()
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), start=1):
        if line.startswith("## "):
            section = line[3:].strip()
        elif section == "Noms des bibliothèques":
            library.update(re.findall(r"`(\w+)`", line))
        elif line.startswith("| `"):
            cells = [cell.strip() for cell in line.strip("|").split(" | ")]
            texts = [re.sub(r"^`|`$", "", cell) for cell in cells]
            if section == "Fichiers et dossiers":
                table.files[texts[0]] = texts[1]
                continue
            if section == "Noms nouveaux":
                if len(cells) != 4 or texts[2] not in ("définition", "nom", "fonction changée"):
                    raise TableError(f"ligne {number} : nom, fichier, « définition », « nom » ou « fonction changée »")
                table.added.append(Added(*texts[:3]))
                continue
            names = {"Python": table.python.rows, "C++ des projets d'essai": table.cpp.rows, "CMake": table.cmake.rows,
                     "Chaînes qui portent un nom": table.strings}.get(section)
            if names is None:
                continue
            if len(cells) != 5 or texts[3] not in ("interne", "visible"):
                raise TableError(f"ligne {number} : cinq colonnes, et une étape « interne » ou « visible »")
            step = "internal" if texts[3] == "interne" else "visible"
            owner, old = ("", texts[0]) if section == "Chaînes qui portent un nom" else split_owner(texts[0])
            names.append(Row(owner, old, texts[1], texts[2], step, texts[4].strip("|").strip()))
    table.library = frozenset(library)
    owners = {row.old: row.new for row in table.python.rows if not row.owner and not row.scope}
    table.python.rows = [dataclasses.replace(row, renamed_owner=owners.get(row.owner[:-1], row.owner[:-1]) + row.owner[-1:])
                         if row.owner else row for row in table.python.rows]
    if not table.python.rows or not table.files:
        raise TableError(f"table illisible : {path}")
    return table


# --- Python -----------------------------------------------------------------------------------------------------------


def character_column(lines: list[str], line: int, column: int) -> int:
    """Colonne en caractères, d'après une colonne d'``ast``, qui compte des octets."""
    return len(lines[line - 1].encode("utf-8")[:column].decode("utf-8"))


def callee(node: ast.Call) -> str:
    function = node.func
    return function.attr if isinstance(function, ast.Attribute) else getattr(function, "id", ")")


def owners_and_chains(source: str) -> tuple[dict[tuple[int, int], str], list[tuple[int, int, int, int, str]]]:
    """Ce que les jetons ne disent pas : noms déclarés dans une classe et arguments nommés ; étendue de chaque classe et
    fonction, imbriquées, dans l'ordre."""
    lines = source.splitlines()
    owners: dict[tuple[int, int], str] = {}
    ranges: list[tuple[int, int, int, int, str]] = []
    for node in ast.walk(ast.parse(source)):
        if isinstance(node, ast.Call):
            for argument in node.keywords:
                if argument.arg is not None:
                    owners[argument.lineno, character_column(lines, argument.lineno, argument.col_offset)] = \
                        callee(node) + "("
        elif isinstance(node, (ast.ClassDef, ast.FunctionDef)):
            column = character_column(lines, node.lineno, node.col_offset)
            after_name = column + lines[node.lineno - 1][column:].index(node.name) + len(node.name)
            ranges.append((node.lineno, after_name, node.end_lineno or 0,
                           character_column(lines, node.end_lineno or 1, node.end_col_offset or 0), node.name))
            if isinstance(node, ast.ClassDef):
                for member in node.body:
                    if isinstance(member, ast.FunctionDef):
                        start = character_column(lines, member.lineno, member.col_offset)
                        start += lines[member.lineno - 1][start:].index(member.name)
                        owners[member.lineno, start] = node.name + "."
                    for target in ([member.target] if isinstance(member, ast.AnnAssign)
                                   else member.targets if isinstance(member, ast.Assign) else []):
                        if isinstance(target, ast.Name):
                            owners[target.lineno, character_column(lines, target.lineno, target.col_offset)] = \
                                node.name + "."
    return owners, sorted(ranges)


def python_uses(source: str) -> list[Use]:
    """Tous les noms d'un source Python, dans l'ordre, y compris dans les chaînes « f"…" » ; ni mots-clés, ni chaînes."""
    owners, ranges = owners_and_chains(source)
    uses: list[Use] = []
    before = ["", ""]  # les deux derniers jetons qui comptent
    for token in tokenize.generate_tokens(io.StringIO(source).readline):
        if token.type in (tokenize.NL, tokenize.COMMENT, tokenize.INDENT, tokenize.DEDENT):
            continue
        soft = token.string in ("match", "case", "type", "_") and token.type == tokenize.NAME
        if token.type == tokenize.NAME and (soft or not keyword.iskeyword(token.string)):
            line, start = token.start
            owner = owners.get((line, start), "")
            if before[1] == ".":
                owner = (before[0] if before[0].isidentifier() else ")") + "."
            chain = tuple(name for first, column, last, end, name in ranges
                          if (first, column) <= (line, start) < (last, end))
            uses.append(Use(line, start, token.string, owner, chain))
        before = [before[1], token.string]
    return uses


def is_test_name(use: Use) -> bool:
    """Méthode ``test_…`` : le nom d'un test est une phrase, il ne change pas."""
    return use.name.startswith("test_") and use.owner.endswith(".")


def string_edits(source: str, path: str, table: Table, step: str) -> Iterator[tuple[int, int, str, str]]:
    """Chaînes de la table, dans ce fichier : (ligne, colonne, ancien, nouveau). Un contenu peut n'être qu'un morceau
    de la chaîne."""
    rows = [row for row in table.strings if row.scope == table.new_path(path) and wanted(row, step)]
    kinds = {tokenize.STRING, getattr(tokenize, "FSTRING_MIDDLE", -1)}
    for token in tokenize.generate_tokens(io.StringIO(source).readline) if rows else ():
        if token.type in kinds and token.start[0] == token.end[0]:
            for row in rows:
                for found in re.finditer(rf"(?<!\w){re.escape(row.old)}(?!\w)", token.string):
                    yield token.start[0], token.start[1] + found.start(), row.old, row.new


def rename_python(source: str, path: str, table: Table, step: str) -> tuple[str, int]:
    """Le source renommé, et le nombre de remplacements."""
    edits = [(use.line, use.start, use.name, table.translate(use.name, path, use.owner, use.chain, step))
             for use in python_uses(source)
             if not is_test_name(use)]
    edits += string_edits(source, path, table, step)
    edits = [edit for edit in edits if edit[2] != edit[3]]
    lines = source.split("\n")
    for line, start, old, new in sorted(edits, reverse=True):
        text = lines[line - 1]
        if text[start:start + len(old)] != old:
            raise TableError(f"{path}:{line} : « {old} » attendu à la colonne {start}")
        lines[line - 1] = text[:start] + new + text[start + len(old):]
    return realign(source, "\n".join(lines)), len(edits)


def realign(before: str, after: str) -> str:
    """Remet les lignes de suite sous la parenthèse où elles étaient alignées. Ne change que des blancs de début de
    ligne, jamais ceux d'une chaîne."""
    old_tokens = [token for token in tokenize.generate_tokens(io.StringIO(before).readline)]
    new_tokens = [token for token in tokenize.generate_tokens(io.StringIO(after).readline)]
    if [token.type for token in old_tokens] != [token.type for token in new_tokens]:
        raise TableError("le renommage a changé la suite des jetons")
    lines = after.split("\n")
    shift: dict[int, int] = {}  # décalage de chaque ligne
    stack: list[tuple[int, int] | None] = []  # par parenthèse ouverte : colonne d'alignement avant, après
    pending = False
    last_line = 0
    for old, new in zip(old_tokens, new_tokens):
        line = new.start[0]
        if old.type in (tokenize.NEWLINE, tokenize.ENDMARKER, tokenize.DEDENT, tokenize.INDENT):
            continue
        first = line != last_line and old.type != tokenize.NL
        if first and stack and lines[line - 1][:new.start[1]].strip() == "":
            for aligned in reversed(stack):
                if aligned is not None and aligned[0] <= old.start[1] + (old.string in ")]}"):
                    shift[line] = aligned[1] - aligned[0]
                    break
        if pending and old.type not in (tokenize.NL, tokenize.COMMENT):
            stack[-1] = (old.start[1], new.start[1] + shift.get(line, 0)) if not first else None
            pending = False
        elif pending and old.type == tokenize.NL:
            pending = False
        if old.type == tokenize.OP and old.string in "([{":
            stack.append(None)
            pending = True
        elif old.type == tokenize.OP and old.string in ")]}" and stack:
            stack.pop()
            pending = False
        last_line = new.end[0]
    for line, columns in shift.items():
        text = lines[line - 1]
        if columns > 0:
            lines[line - 1] = " " * columns + text
        elif columns < 0:
            lines[line - 1] = text[min(-columns, len(text) - len(text.lstrip())):]
    return "\n".join(lines)


# --- C++ et CMake -----------------------------------------------------------------------------------------------------


def rename_cpp(source: str, path: str, table: Table, step: str) -> tuple[str, int]:
    """Identifiants, et en-têtes renommés à l'étape « visible » ; mêmes jetons que ``rename.py``."""
    tokens = rename.tokenize(source)
    count = 0
    texts = []
    for token in tokens:
        row = table.cpp.find(token.text, table.new_path(path)) if token.kind == "name" else None
        text = row.new if row is not None and wanted(row, step) else token.text
        if token.kind == "include" and step != "internal":
            text = re.sub(r'(?<=")[^"]+(?=")', lambda found: table.includes.get(found.group(), found.group()), text)
        count += text != token.text
        texts.append(text)
    return "".join(texts), count


#: Un morceau de CMake : commentaire, chaîne, reste.
_CMAKE = re.compile(r"(?P<comment>#[^\n]*)|(?P<string>\"(?:[^\"\\]|\\.)*\")|(?P<code>[^\"#]+)", re.S)
_WORD = re.compile(r"[A-Za-z_]\w*")


def rename_cmake(source: str, path: str, table: Table, step: str) -> tuple[str, int]:
    """Mots du code, et noms entre « ${ } » dans une chaîne. Le reste d'une chaîne est un texte : il ne change pas."""
    count = 0

    def word(found: re.Match[str]) -> str:
        nonlocal count
        row = table.cmake.find(found.group(), table.new_path(path))
        new = row.new if row is not None and wanted(row, step) else found.group()
        count += new != found.group()
        return new

    parts = []
    for part in _CMAKE.finditer(source):
        text = part.group()
        if part.lastgroup == "code":
            text = _WORD.sub(word, text)
        elif part.lastgroup == "string":
            text = re.sub(r"(?<=\$\{)\w+(?=\})", word, text)
        parts.append(text)
    if "".join(part.group() for part in _CMAKE.finditer(source)) != source:
        raise TableError(f"{path} : ne se découpe pas")
    return "".join(parts), count


# --- Fichiers ---------------------------------------------------------------------------------------------------------


def sources(root: Path, patterns: Iterable[str], only: str = "") -> list[str]:
    return sorted({path.relative_to(root).as_posix() for pattern in patterns for path in root.glob(pattern)
                   if path.is_file() and path.relative_to(root).as_posix().startswith(only)})


def renamers(root: Path, only: str = "") -> Iterator[tuple[str, object]]:
    for patterns, function in ((PYTHON_FILES, rename_python), (CPP_FILES, rename_cpp), (CMAKE_FILES, rename_cmake)):
        for path in sources(root, patterns, only):
            yield path, function


def declared(source: str) -> set[str]:
    """Noms que ce source déclare : fonctions, classes, paramètres, variables, attributs."""
    names: set[str] = set()
    for node in ast.walk(ast.parse(source)):
        if isinstance(node, (ast.FunctionDef, ast.ClassDef)):
            names.add(node.name)
        elif isinstance(node, ast.arg):
            names.add(node.arg)
        elif isinstance(node, ast.Name) and isinstance(node.ctx, ast.Store):
            names.add(node.id)
        elif isinstance(node, ast.Attribute) and isinstance(node.ctx, ast.Store):
            names.add(node.attr)
        elif isinstance(node, ast.ExceptHandler) and node.name:
            names.add(node.name)
        elif isinstance(node, ast.alias) and node.asname:
            names.add(node.asname)
    return {name for name in names if not name.startswith("test_") and not re.fullmatch(r"__\w+__|_+", name)}


# --- Commandes --------------------------------------------------------------------------------------------------------


def table_defects(table: Table) -> list[str]:
    """Ce que la table a de faux à elle seule."""
    defects = []
    for label, names in (("Python", table.python), ("C++", table.cpp), ("CMake", table.cmake)):
        seen: set[tuple[str, str, str]] = set()
        news = collections.defaultdict(set)
        for row in names.rows:
            if (row.owner, row.old, row.scope) in seen:
                defects.append(f"{label} : « {row.owner}{row.old} » a deux lignes pour « {row.scope or 'partout'} »")
            seen.add((row.owner, row.old, row.scope))
            news[row.new].add(row.old)
            if label == "Python" and (keyword.iskeyword(row.new) or not row.new.isidentifier()):
                defects.append(f"{label} : « {row.new} » ne peut pas être un nom")
            if label == "Python" and row.old in FOUND_BY_NAME and row.new != row.old:
                defects.append(f"{label} : « {row.old} » est cherché par son nom, il ne se renomme pas")
            if label == "Python" and row.old in table.library and row.owner in ("", ".") and not row.scope:
                defects.append(f"{label} : « {row.old} » est aussi dans la liste des bibliothèques")
            if not re.fullmatch(r"[A-Za-z0-9_]+", row.new):
                defects.append(f"{label} : « {row.new} » : lettres sans accent, chiffres et « _ » seulement")
        for new, olds in news.items():
            if len(olds) > 1:
                defects += [f"{label} : « {row.old} » -> « {new} » : fusion non marquée avec {', '.join(olds - {row.old})}"
                            for row in names.rows if row.new == new and "fusion" not in row.note]
    changed = {row.old for row in table.python.rows if row.new != row.old} - {row.new for row in table.python.rows}
    defects += [f"« {row.name} » est donné comme nouveau, mais c'est un ancien nom" for row in table.added
                if row.name in changed]
    return defects


def check(root: Path, table: Table) -> list[str]:
    """Défauts de la table devant le code d'avant : nom déclaré absent, nom employé inconnu, ligne sans emploi."""
    defects = table_defects(table)
    used: set[Row] = set()
    for path in sources(root, PYTHON_FILES):
        source = (root / path).read_text(encoding="utf-8")
        for use in python_uses(source):
            if is_test_name(use):
                continue
            row = table.python.find(use.name, table.new_path(path), use.owner, table.new_chain(path, use.chain))
            if row is not None:
                used.add(row)
            elif use.name not in table.library and use.name not in FOUND_BY_NAME \
                    and not re.fullmatch(r"__\w+__|_+", use.name):
                defects.append(f"{path}:{use.line} : « {use.name} » n'est ni dans la table, ni dans les bibliothèques")
        for name in sorted(declared(source) & table.library):
            if name not in table.python.by_old:  # sinon, ce qui le porte les distingue : « self.format », « "…".format »
                defects.append(f"{path} : « {name} » est déclaré ici, mais rangé dans les bibliothèques")
        strings = {(old, new) for _, _, old, new in string_edits(source, path, table, "all")}
        used.update(row for row in table.strings if row.scope == table.new_path(path) and (row.old, row.new) in strings)
    for row in [*table.python.rows, *table.strings]:
        if row not in used:
            defects.append(f"ligne sans emploi : « {row.owner}{row.old} » dans « {row.scope or 'partout'} »")
    defects += [f"fichier absent : {old}" for old in table.files if not (root / old).exists()]
    return defects


def verify(root: Path, table: Table, step: str, only: str) -> list[str]:
    """Anciens noms qui restent, et noms inconnus, dans le code d'après."""
    defects = []
    new_names = {row.new for row in table.python.rows}
    waiting = {row.old for row in table.python.rows if not wanted(row, step)}
    seen: set[tuple[str, str]] = set()
    for path in sources(root, PYTHON_FILES, only):
        for use in python_uses((root / path).read_text(encoding="utf-8")):
            seen.add((path, use.name))
            known = (use.name in new_names or use.name in waiting or use.name in table.library or is_test_name(use)
                     or use.name in FOUND_BY_NAME or re.fullmatch(r"__\w+__|_+", use.name)
                     or table.is_added(use.name, path))
            if not known:
                defects.append(f"{path}:{use.line} : « {use.name} »")
    if step == "all" and not only:
        defects += [f"nom nouveau sans emploi : « {row.name} » dans {row.path}" for row in table.added
                    if (row.path, row.name.split(".")[-1]) not in seen]
    for path, function in renamers(root, only):
        if function is not rename_python:
            _, count = function((root / path).read_text(encoding="utf-8"), path, table, step)  # type: ignore[operator]
            if count:
                defects.append(f"{path} : {count} ancien(s) nom(s)")
    return defects


def report(root: Path, table: Table) -> None:
    """Ce qui demande une lecture : noms à plusieurs sens, et noms fondus."""
    for old, rows in sorted(table.python.by_old.items()):
        if len({row.new for row in rows}) > 1:
            print(f"HOMONYME {old} : " + " ; ".join(f"{row.owner}{old} -> {row.new} ({row.scope or 'partout'})"
                                                   for row in rows))
    news = collections.defaultdict(set)
    for row in table.python.rows:
        news[row.new].add(row.old)
    for new, olds in sorted(news.items()):
        if len(olds) > 1:
            print(f"FUSION {new} : {', '.join(sorted(olds))}")


def rename_names(root: Path, table: Table, arguments: argparse.Namespace) -> int:
    total = files = 0
    long_lines: list[str] = []
    for path, function in renamers(root, arguments.only):
        source = (root / path).read_bytes().decode("utf-8")
        renamed, count = function(source, path, table, arguments.step)  # type: ignore[operator]
        if not count:
            continue
        total, files = total + count, files + 1
        if path.endswith(".py"):
            old_lines = source.split("\n")
            long_lines += [f"{path}:{number}" for number, (old, new) in
                           enumerate(zip(old_lines, renamed.split("\n")), start=1) if len(new) > 120 >= len(old)]
        if not arguments.dry_run:
            (root / path).write_bytes(renamed.encode("utf-8"))
    for line in long_lines:
        print(f"PLUS DE 120 COLONNES {line}")
    print(f"OK : {total} remplacement(s) dans {files} fichier(s)")
    return 0


def move_files(root: Path, table: Table, only: str) -> int:
    count = 0
    for old in sorted(table.files, key=len, reverse=True):  # le contenu d'un dossier avant le dossier
        parent = old
        new = table.files[old]
        # Un fichier d'un dossier lui aussi renommé : d'abord son nom, à sa place ; le dossier suivra.
        folder = next((f for f in sorted(table.files, key=len, reverse=True) if old.startswith(f + "/")), None)
        target = new if folder is None else folder + new[len(table.new_path(folder)):]
        if not old.startswith(only) or not (root / parent).exists() or target == old:
            continue
        (root / target).parent.mkdir(parents=True, exist_ok=True)
        (root / old).rename(root / target)
        count += 1
    print(f"OK : {count} fichier(s) ou dossier(s) déplacé(s)")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Renommage des outils (T0.19).")
    parser.add_argument("command", choices=("check", "names", "files", "verify", "report"))
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--step", choices=STEPS, default="all")
    parser.add_argument("--only", default="", help="début de chemin")
    parser.add_argument("--dry-run", action="store_true")
    arguments = parser.parse_args()
    root = arguments.root.resolve()
    try:
        table = read_table(root / TABLE)
        if arguments.command == "report":
            report(root, table)
            return 0
        if arguments.command == "files":
            return move_files(root, table, arguments.only)
        if arguments.command == "names":
            defects = table_defects(table)
            if not defects:
                return rename_names(root, table, arguments)
        else:
            defects = (check(root, table) if arguments.command == "check"
                       else verify(root, table, arguments.step, arguments.only))
    except (TableError, rename.TableError, OSError, SyntaxError) as exc:
        print(f"ERREUR {exc}", file=sys.stderr)
        return 2
    for defect in defects:
        print(f"DEFAUT {defect}")
    if defects:
        print(f"ECHEC : {len(defects)} défaut(s)")
        return 1
    print(f"OK : {len(table.python.rows)} ligne(s) de Python, {len(table.cpp.rows)} de C++, "
          f"{len(table.cmake.rows)} de CMake, {len(table.strings)} chaîne(s), {len(table.files)} fichier(s) et dossier(s), "
          f"{len(table.added)} nom(s) nouveau(x)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
