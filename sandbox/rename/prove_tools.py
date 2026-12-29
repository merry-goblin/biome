#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Prouve que le renommage des outils n'a changé que des noms (tranche T0.19, C2, C3, C7 et C8). Mode d'emploi : README.md.

    python sandbox/rename/prove_tools.py python    --before X [--after Y] [--step STEP] [--only PREFIXE] [--strings]
    python sandbox/rename/prove_tools.py cpp       --before X [--after Y] [--step STEP]
    python sandbox/rename/prove_tools.py cmake     --before X [--after Y] [--step STEP]
    python sandbox/rename/prove_tools.py build     --before <dossier de construction> --after <dossier de construction>
    python sandbox/rename/prove_tools.py integrity [--branch BRANCHE] [--work DOSSIER]

python : arbres ``ast`` comparés nœud à nœud, noms traduits par la table ; puis portées ``symtable`` : deux anciens noms
d'une même fonction ou classe ne deviennent pas le même ; enfin, noms, attributs et arguments nommés que rien ne déclare.
Ce que T0.19 a écrit, d'après la section « Noms nouveaux » de la table, est affiché et non comparé. ``--strings`` affiche
chaque chaîne changée, à lire.
cpp, cmake : la table est rejouée à l'endroit sur le code d'avant ; il doit être celui d'après, commentaires à part. Les
chaînes changées à la main avec les noms visibles sont comptées, et affichées par ``--strings``.
build : liste JSON de ctest et compile_commands.json, aux nouveaux noms près.
integrity : rejoue ici, sur HEAD, les étapes « run » du job integrite de ci.yml, hors installation. Aucune ne doit être
sautée.

« --before » et « --after » : un dossier ou une révision git ; par défaut, « --after » est le dossier de travail.
Codes de sortie : 0 aucun écart ; 1 écart ; 2 erreur d'usage. Bibliothèque standard seulement ; Python 3.12 ou plus.
"""

from __future__ import annotations

import argparse
import ast
import fnmatch
import io
import json
import os
import re
import subprocess
import symtable
import sys
import tarfile
import tempfile
import unittest
from collections import defaultdict
from pathlib import Path

import rename
import rename_tools as tools
from rename_tools import Table

#: Écarts affichés par fichier.
SHOWN = 6


def matching(paths: list[str], patterns: tuple[str, ...], only: str) -> list[str]:
    """Comme ``Path.glob`` : « ** » couvre zéro dossier ou plus."""
    expressions = [re.compile(fnmatch.translate(pattern.replace("**/", "\0")).replace("\0", "(?:.*/)?")
                              .replace("\\\0", "(?:.*/)?")) for pattern in patterns]
    slashes = [pattern.count("/") for pattern in patterns]
    return sorted(path for path in paths if path.startswith(only) and any(
        expression.match(path) and ("**" in pattern or path.count("/") == count)
        for expression, pattern, count in zip(expressions, patterns, slashes)))


def load(root: Path, where: str | None) -> dict[str, str]:
    """Fichiers texte suivis d'un dossier, ou d'une révision du dépôt : chemin -> texte."""
    folder = root if where is None else Path(where)
    names = ["tools", "apps", "libs", "cmake"]
    if folder.is_dir():
        return {path.relative_to(folder).as_posix(): path.read_bytes().decode("utf-8", errors="replace")
                for name in names for path in (folder / name).rglob("*") if path.is_file() and "__pycache__" not in path.parts}
    archive = subprocess.run(["git", "-C", str(root), "archive", str(where), *names], capture_output=True, check=False)
    if archive.returncode:
        raise tools.TableError(f"ni un dossier, ni une révision de ce dépôt : {where}")
    with tarfile.open(fileobj=io.BytesIO(archive.stdout)) as content:
        return {member.name: content.extractfile(member).read().decode("utf-8", errors="replace")  # type: ignore[union-attr]
                for member in content if member.isfile()}


def pairs(before: dict[str, str], after: dict[str, str], table: Table, patterns: tuple[str, ...],
          only: str) -> tuple[list[tuple[str, str]], int]:
    """Couples (chemin d'avant, chemin d'après) : ancien nom, ou nouveau si le fichier est déjà déplacé."""
    found, alone = [], 0
    for old in matching(list(before), patterns, only):
        new = next((path for path in (table.new_path(old), old) if path in after), None)
        if new is None:
            alone += 1
            print(f"ECART {old} : absent après")
        else:
            found.append((old, new))
    extra = set(matching(list(after), patterns, "")) - {new for _, new in found}
    for path in sorted(extra) if not only else ():
        alone += 1
        print(f"ECART {path} : absent avant")
    return found, alone


# --- Python : l'arbre -------------------------------------------------------------------------------------------------


class Trees:
    """Compare deux arbres. Le nom attendu se calcule ici d'après l'arbre, et non d'après les jetons comme le fait
    ``rename_tools.py`` : une faute de l'un se voit par l'autre."""

    def __init__(self, table: Table, path: str, step: str) -> None:
        self.table, self.path, self.step = table, path, step
        self.gaps: list[str] = []
        self.strings: list[tuple[int, str, str]] = []
        self.docstrings = 0
        self.count = 0

    def expect(self, line: int, old: str, new: str, owner: str, chain: tuple[str, ...]) -> None:
        self.count += 1
        expected = old if old.startswith("test_") and owner.endswith(".") else \
            self.table.translate(old, self.path, owner, chain, self.step)
        if expected != new:
            self.gaps.append(f"ligne {line} : {owner}{old} -> {new}, attendu {expected}")

    @staticmethod
    def owner_of(value: ast.AST) -> str:
        """Ce qui précède le point : un nom, ou « ) » pour tout le reste."""
        if isinstance(value, ast.Name):
            return value.id + "."
        return value.attr + "." if isinstance(value, ast.Attribute) else ")."

    def compare(self, a: object, b: object, chain: tuple[str, ...] = (), line: int = 0, owner: str = "") -> None:
        self.count += 1
        if type(a) is not type(b):
            self.gaps.append(f"ligne {line} : {type(a).__name__} -> {type(b).__name__}")
        elif isinstance(a, ast.AST):
            line = getattr(b, "lineno", line)
            self.compare_node(a, b, chain, line, owner)  # type: ignore[arg-type]
        elif isinstance(a, list):
            if len(a) != len(b):  # type: ignore[arg-type]
                self.gaps.append(f"ligne {line} : {len(a)} éléments -> {len(b)}")  # type: ignore[arg-type]
            for x, y in zip(a, b):  # type: ignore[call-overload]
                self.compare(x, y, chain, line, owner)
        elif a != b:
            self.gaps.append(f"ligne {line} : {a!r} -> {b!r}")

    def compare_node(self, a: ast.AST, b: ast.AST, chain: tuple[str, ...], line: int, owner: str) -> None:
        inner, member = chain, ""
        skipped: set[str] = {"kind", "type_comment"}

        def name(field: str, of: str = "") -> None:
            old, new = getattr(a, field), getattr(b, field)
            skipped.add(field)
            if isinstance(old, str) and isinstance(new, str):
                self.expect(line, old, new, of, chain)
            elif old != new:
                self.gaps.append(f"ligne {line} : {old} -> {new}")

        if isinstance(a, ast.Name):
            name("id", owner if isinstance(a.ctx, ast.Store) else "")
        elif isinstance(a, ast.Attribute):
            name("attr", self.owner_of(a.value))
        elif isinstance(a, ast.arg):
            chain = inner
            name("arg")
        elif isinstance(a, ast.Call):
            assert isinstance(b, ast.Call)
            skipped.add("keywords")
            for x, y in zip(a.keywords, b.keywords):
                if x.arg is not None and y.arg is not None:
                    self.expect(y.lineno, x.arg, y.arg, tools.callee(a) + "(", chain)
                elif x.arg != y.arg:
                    self.gaps.append(f"ligne {line} : argument nommé {x.arg} -> {y.arg}")
                self.compare(x.value, y.value, chain, line)
            if len(a.keywords) != len(b.keywords):
                self.gaps.append(f"ligne {line} : arguments nommés")
        elif isinstance(a, (ast.FunctionDef, ast.ClassDef)):
            name("name", owner)
            inner = (*chain, a.name)
            member = a.name + "." if isinstance(a, ast.ClassDef) else ""
        elif isinstance(a, ast.ExceptHandler):
            name("name")
        elif isinstance(a, (ast.Global, ast.Nonlocal)):
            skipped.add("names")
            for old, new in zip(a.names, b.names):  # type: ignore[attr-defined]
                self.expect(line, old, new, "", chain)
        elif isinstance(a, ast.alias):
            for old, new in zip(a.name.split("."), b.name.split(".")):  # type: ignore[attr-defined]
                self.expect(line, old, new, "", chain)
            skipped.add("name")
            name("asname")
        elif isinstance(a, ast.ImportFrom):
            name("module")
        elif isinstance(a, ast.Constant) and isinstance(a.value, str) and isinstance(b.value, str):  # type: ignore[attr-defined]
            skipped.add("value")
            if a.value != b.value:  # type: ignore[attr-defined]
                self.strings.append((line, a.value, b.value))  # type: ignore[attr-defined]
        for field in a._fields:
            if field in skipped:
                continue
            x, y = getattr(a, field, None), getattr(b, field, None)
            if field == "body" and isinstance(a, (ast.Module, ast.ClassDef, ast.FunctionDef)):
                if ast.get_docstring(a, clean=False) is not None and ast.get_docstring(b, clean=False) is not None:  # type: ignore[arg-type]
                    self.docstrings += ast.get_docstring(a, clean=False) != ast.get_docstring(b, clean=False)  # type: ignore[arg-type]
                    x, y = x[1:], y[1:]  # type: ignore[index]
                if len(x) != len(y):  # type: ignore[arg-type]
                    self.gaps.append(f"ligne {line} : {len(x)} instructions -> {len(y)}")  # type: ignore[arg-type]
                for p, q in zip(x, y):  # type: ignore[call-overload]
                    if member and isinstance(p, ast.Assign) and isinstance(q, ast.Assign):
                        self.compare(p.targets, q.targets, inner, line, member)
                        self.compare(p.value, q.value, inner, line)
                    elif member and isinstance(p, ast.AnnAssign) and isinstance(q, ast.AnnAssign):
                        self.compare(p.target, q.target, inner, line, member)
                        self.compare([p.annotation, p.value], [q.annotation, q.value], inner, line)
                    else:
                        self.compare(p, q, inner, line, member if isinstance(p, ast.FunctionDef) else "")
            elif field == "args" and isinstance(a, ast.FunctionDef):
                self.compare(x, y, inner, line)
            else:
                self.compare(x, y, chain, line, owner if field == "elts" else "")


# --- Python : les portées ---------------------------------------------------------------------------------------------

_KINDS = ("is_parameter", "is_global", "is_local", "is_free", "is_assigned", "is_imported", "is_declared_global",
          "is_nonlocal", "is_referenced")


def scope_gaps(before: str, after: str, translations: dict[str, set[str]]) -> tuple[int, list[str]]:
    """Dans chaque portée, autant de noms avant qu'après, et chacun de la même sorte que celui dont il vient."""
    gaps: list[str] = []
    count = 0

    def kinds(symbol: symtable.Symbol) -> tuple[bool, ...]:
        return tuple(getattr(symbol, kind)() for kind in _KINDS)

    def walk(a: symtable.SymbolTable, b: symtable.SymbolTable, where: str) -> None:
        nonlocal count
        count += 1
        old = {symbol.get_name(): kinds(symbol) for symbol in a.get_symbols()}
        new = {symbol.get_name(): kinds(symbol) for symbol in b.get_symbols()}
        taken: dict[str, str] = {}  # nouveau nom -> ancien

        def place(name: str, tried: set[str]) -> bool:
            """Donne à ``name`` un nouveau nom à lui seul, quitte à en déplacer un autre."""
            for candidate in sorted(translations.get(name, {name}) | {name}):
                if candidate not in tried and new.get(candidate) == old[name]:
                    tried.add(candidate)
                    if candidate not in taken or place(taken[candidate], tried):
                        taken[candidate] = name
                        return True
            return False

        for name in sorted(old):
            if not place(name, set()):
                gaps.append(f"{where or 'module'} : « {name} » n'a pas de vis-à-vis à lui : fondu, ou d'une autre sorte")
        for name in sorted(set(new) - set(taken)):
            gaps.append(f"{where or 'module'} : « {name} » vient de nulle part")
        if len(a.get_children()) != len(b.get_children()):
            gaps.append(f"{where} : portées imbriquées")
        for x, y in zip(a.get_children(), b.get_children()):
            walk(x, y, f"{where}.{y.get_name()}".strip("."))

    walk(symtable.symtable(before, "before", "exec"), symtable.symtable(after, "after", "exec"), "")
    return count, gaps


def attribute_gaps(before: str, after: str) -> list[str]:
    """Attributs posés sur ``self`` ou déclarés dans chaque classe : autant avant qu'après. Une fusion en perdrait."""
    def attributes(source: str) -> list[tuple[str, int]]:
        result = []
        for node in ast.walk(ast.parse(source)):
            if isinstance(node, ast.ClassDef):
                names = {child.attr for child in ast.walk(node) if isinstance(child, ast.Attribute)
                         and isinstance(child.value, ast.Name) and child.value.id in ("self", "cls")}
                names |= {member.name for member in node.body if isinstance(member, ast.FunctionDef)}
                names |= {member.target.id for member in node.body
                          if isinstance(member, ast.AnnAssign) and isinstance(member.target, ast.Name)}
                result.append((node.name, len(names)))
        return result
    return [f"classe {new[0]} : {old[1]} attributs et méthodes -> {new[1]}"
            for old, new in zip(attributes(before), attributes(after)) if old[1] != new[1]]


def parameters(sources: list[str]) -> dict[str, list[set[str] | None]]:
    """Paramètres de chaque fonction du projet, et champs de chaque classe, par nom ; ``None`` : accepte tout."""
    found: dict[str, list[set[str] | None]] = defaultdict(list)
    for source in sources:
        for node in ast.walk(ast.parse(source)):
            if isinstance(node, ast.FunctionDef):
                arguments = [*node.args.posonlyargs, *node.args.args, *node.args.kwonlyargs]
                found[node.name].append(None if node.args.kwarg else {argument.arg for argument in arguments})
            elif isinstance(node, ast.ClassDef):
                members = {m.target.id for m in node.body if isinstance(m, ast.AnnAssign) and isinstance(m.target, ast.Name)}
                found[node.name].append(members or None)
    return found


def keyword_gaps(before: str, after: str, known: dict[str, list[set[str] | None]]) -> list[str]:
    """Argument nommé changé, qu'aucune fonction de ce nom n'accepte : la déclaration a reçu un autre nom."""
    calls = [[node for node in ast.walk(ast.parse(source)) if isinstance(node, ast.Call)] for source in (before, after)]
    return [f"ligne {new.lineno} : {tools.callee(new)}({y.arg}=…) : pas de paramètre de ce nom"
            for old, new in zip(*calls) for x, y in zip(old.keywords, new.keywords)
            if y.arg is not None and x.arg != y.arg and tools.callee(new) in known
            and all(names is not None and y.arg not in names for names in known[tools.callee(new)])]


def members(sources: list[str]) -> set[str]:
    """Tout ce qu'un point peut atteindre dans le projet : attributs posés, méthodes, champs, noms de module, options
    d'``argparse``."""
    names: set[str] = set()
    for source in sources:
        tree = ast.parse(source)
        for node in ast.walk(tree):
            if isinstance(node, ast.Call) and tools.callee(node) in ("add_argument", "add_subparsers"):
                names |= {value.value.lstrip("-").replace("-", "_")
                          for value in [*node.args, *(k.value for k in node.keywords if k.arg == "dest")]
                          if isinstance(value, ast.Constant) and isinstance(value.value, str)}
        names |= {node.attr for node in ast.walk(tree) if isinstance(node, ast.Attribute) and isinstance(node.ctx, ast.Store)}
        for body in [tree.body, *(node.body for node in ast.walk(tree) if isinstance(node, ast.ClassDef))]:
            for node in body:
                if isinstance(node, (ast.FunctionDef, ast.ClassDef)):
                    names.add(node.name)
                else:
                    inner = {id(name) for child in ast.walk(node) if isinstance(child, ast.comprehension)
                             for name in ast.walk(child.target)}  # variables de compréhension : à elle seule
                    names |= {child.id for child in ast.walk(node) if isinstance(child, ast.Name)
                              and isinstance(child.ctx, ast.Store) and id(child) not in inner}
    return names


def member_gaps(before: str, after: str, known: set[str]) -> list[str]:
    """Nom changé après un point, que rien ne déclare ; méthode qui en cache une de ``unittest``."""
    found = [[node for node in ast.walk(ast.parse(source)) if isinstance(node, ast.Attribute)] for source in (before, after)]
    gaps = [f"ligne {new.lineno} : « .{new.attr} » n'est déclaré nulle part"
            for old, new in zip(*found) if old.attr != new.attr and new.attr not in known]
    hidden = set(dir(unittest.TestCase)) - {"setUp", "setUpClass", "tearDown", "tearDownClass", "maxDiff"}
    for node in ast.walk(ast.parse(after)):
        if isinstance(node, ast.ClassDef) and any("TestCase" in ast.unparse(base) for base in node.bases):
            gaps += [f"ligne {child.lineno} : « {node.name}.{child.name} » cache une méthode de unittest"
                     for child in node.body if isinstance(child, ast.FunctionDef) and child.name in hidden]
    return gaps


def undefined(source: str) -> list[str]:
    """Noms globaux lus et jamais définis : ce qu'un compilateur dirait d'un nom oublié."""
    top = symtable.symtable(source, "source", "exec")
    known = {s.get_name() for s in top.get_symbols() if s.is_assigned() or s.is_imported() or s.is_namespace()}
    known |= set(dir(__import__("builtins"))) | {"__file__", "__name__", "__doc__"}
    missing: set[str] = set()

    def walk(table: symtable.SymbolTable) -> None:
        missing.update(s.get_name() for s in table.get_symbols()
                       if s.is_referenced() and (s.is_global() or table is top) and s.get_name() not in known)
        for child in table.get_children():
            walk(child)

    walk(top)
    return [f"« {name} » est lu, jamais défini" for name in sorted(missing) if not name.startswith("__")]


def without_added(source: str, path: str, table: Table, is_before: bool) -> tuple[str, list[str]]:
    """Le source sans ce que T0.19 y a écrit, d'après « Noms nouveaux » : définitions nouvelles, et fonctions dont le
    corps a changé, ôtées des deux côtés. Leurs lignes deviennent vides : les numéros des autres ne bougent pas."""
    new_path = table.new_path(path) if is_before else path
    rows = [row for row in table.added if row.path == new_path]
    added = {row.name for row in rows if row.what == "définition"}
    changed = {row.name for row in rows if row.what == "fonction changée"}
    lines = source.split("\n")
    removed: list[str] = []

    def visit(body: list[ast.stmt], chain: tuple[str, ...]) -> None:
        for node in body:
            names = [node.name] if isinstance(node, (ast.FunctionDef, ast.ClassDef)) else \
                [target.id for target in node.targets if isinstance(target, ast.Name)] if isinstance(node, ast.Assign) else []
            inner = (*chain, *names[:1])
            where = ".".join(table.new_chain(path, inner) if is_before else inner)
            if (not is_before and not chain and added & set(names)) or where in changed:
                first = min([node.lineno, *(item.lineno for item in getattr(node, "decorator_list", []))])
                lines[first - 1:node.end_lineno] = [""] * ((node.end_lineno or first) - first + 1)
                removed.append(where)
            elif isinstance(node, ast.ClassDef):
                visit(node.body, inner)

    if rows:
        visit(ast.parse(source).body, ())
    return "\n".join(lines), removed


def prove_python(before: dict[str, str], after: dict[str, str], table: Table, arguments: argparse.Namespace) -> int:
    files, gaps = pairs(before, after, table, tools.PYTHON_FILES, arguments.only)
    nodes = scopes = strings = docstrings = aside = 0
    translations: dict[str, set[str]] = defaultdict(set)
    for row in table.python.rows:
        translations[row.old].add(row.new if tools.wanted(row, arguments.step) else row.old)
    sources = [after[path] for path in matching(list(after), tools.PYTHON_FILES, "")]
    known, reachable = parameters(sources), members(sources)
    for old, new in files:
        trees = Trees(table, old, arguments.step)
        one, changed = without_added(before[old], old, table, is_before=True)
        other, removed = without_added(after[new], new, table, is_before=False)
        if removed:
            aside += len(removed)
            print(f"NOUVEAU {new} : {', '.join(removed)}"
                  + (f" ; corps changé : {', '.join(changed)}" if changed else "") + " : non comparé")
        trees.compare(ast.parse(one), ast.parse(other))
        count, found = scope_gaps(one, other, translations)
        found = trees.gaps + found + attribute_gaps(one, other) + undefined(after[new])
        found += keyword_gaps(one, other, known) + member_gaps(one, other, reachable)
        for text in found[:SHOWN]:
            print(f"ECART {new} : {text}")
        if arguments.strings:
            for line, a, b in trees.strings:
                print(f"CHAINE {new}:{line} : {a[:150]!r} -> {b[:150]!r}")
        gaps += len(found)
        nodes, scopes = nodes + trees.count, scopes + count
        strings, docstrings = strings + len(trees.strings), docstrings + trees.docstrings
    print(f"{'ECHEC' if gaps else 'OK'} : {len(files)} fichier(s) ; {nodes} éléments d'arbre et noms, {scopes} portées ; "
          f"{gaps} écart(s) ; {strings} chaîne(s) et {docstrings} docstring(s) changée(s)"
          + (f" ; {aside} définition(s) de T0.19, dans la table, non comparée(s)" if aside else ""))
    return 1 if gaps else 0


# --- C++ et CMake -----------------------------------------------------------------------------------------------------


def essential_cpp(source: str) -> list[str]:
    return [token.text for token in rename.tokenize(source) if token.kind not in ("blank", "comment")]


def essential_cmake(source: str) -> list[str]:
    """Mots et chaînes, sans commentaires ni blancs."""
    texts: list[str] = []
    for part in tools._CMAKE.finditer(source):
        texts += part.group().split() if part.lastgroup == "code" else [part.group()] if part.lastgroup == "string" else []
    return texts


def prove_replay(before: dict[str, str], after: dict[str, str], table: Table, arguments: argparse.Namespace,
                 cpp: bool) -> int:
    patterns = tools.CPP_FILES if cpp else tools.CMAKE_FILES
    function, essential = (tools.rename_cpp, essential_cpp) if cpp else (tools.rename_cmake, essential_cmake)
    files, gaps = pairs(before, after, table, patterns, arguments.only)
    compared = changed = strings = 0
    for old, new in files:
        renamed, count = function(before[old], old, table, arguments.step)
        expected, actual = essential(renamed), essential(after[new])
        compared, changed = compared + len(expected), changed + count
        differences = [(x, y) for x, y in zip(expected, actual) if x != y]
        texts = [pair for pair in differences if arguments.step != "internal" and all(t.startswith('"') for t in pair)]
        found = [f"{x[:80]} -> {y[:80]}" for x, y in differences if (x, y) not in texts]
        strings += len(texts)
        for x, y in texts if arguments.strings else ():
            print(f"CHAINE {new} : {x[:150]} -> {y[:150]}")
        if len(expected) != len(actual):
            found.append(f"{len(expected)} mots -> {len(actual)}")
        gaps += len(found)
        for text in found[:SHOWN]:
            print(f"ECART {new} : {text}")
    print(f"{'ECHEC' if gaps else 'OK'} : {len(files)} fichier(s), {compared} mot(s) comparés, {changed} changé(s) par la "
          f"table, {gaps} écart(s), {strings} chaîne(s) changée(s) à la main")
    return 1 if gaps else 0


# --- Construction -----------------------------------------------------------------------------------------------------


def prove_build(before: Path, after: Path, table: Table) -> int:
    """Même liste de tests, mêmes propriétés, mêmes commandes de compilation, aux noms de la table près."""
    words: dict[str, set[str]] = defaultdict(set)
    for old, new in table.files.items():
        for a, b in zip(old.split("/"), new.split("/")):
            words[a].add(b)
    for row in table.cmake.rows:
        words[row.old].add(row.new)
    for a, b in (("outils", "tools"), ("fumee", "smoke"), ("travail", "work"), ("BIOME_TEST_RACINE", "BIOME_TEST_ROOT"),
                 ("BIOME_TEST_TRAVAIL", "BIOME_TEST_WORK_DIR"), ("BIOME_TEST_GRAINE", "BIOME_TEST_SEED"),
                 ("BIOME_TEST_GENERATEUR", "BIOME_TEST_GENERATOR"), ("BIOME_TEST_PLATEFORME", "BIOME_TEST_PLATFORM"),
                 ("BIOME_TEST_VCPKG_INSTALLE", "BIOME_TEST_VCPKG_INSTALLED")):
        words[a].add(b)

    def listing(build: Path) -> dict[str, dict]:
        run = subprocess.run(["ctest", "--test-dir", str(build), "--show-only=json-v1"], capture_output=True, check=True)
        root = str(build.resolve().parents[1])
        tests = json.loads(run.stdout.decode("utf-8").replace(root, "<racine>"))["tests"]
        return {test["name"]: {"command": test.get("command"), **{p["name"]: p["value"] for p in test.get("properties", [])}}
                for test in tests}

    def commands(build: Path) -> list[dict]:
        text = (build / "compile_commands.json").read_text(encoding="utf-8")
        return json.loads(text.replace(str(build.resolve().parents[1]), "<racine>"))

    old, new = listing(before), listing(after)
    gaps = [f"test d'un seul côté : {name}" for name in sorted(old.keys() ^ new.keys())]
    explained: dict[str, int] = defaultdict(int)
    for name in old.keys() & new.keys():
        for key in old[name].keys() | new[name].keys():
            a, b = json.dumps(old[name].get(key), ensure_ascii=False), json.dumps(new[name].get(key), ensure_ascii=False)
            if a == b:
                continue
            split = r"([\w.-]+)"
            left, right = re.split(split, a), re.split(split, b)
            changes = [(x, y) for x, y in zip(left, right) if x != y]
            if len(left) == len(right) and all(y in words.get(x, ()) for x, y in changes):
                for x, y in changes:
                    explained[f"{key} : {x} -> {y}"] += 1
            else:
                gaps.append(f"{name}, {key} : {a[:120]} -> {b[:120]}")
    a, b = commands(before), commands(after)
    if a != b:
        gaps.insert(0, "compile_commands.json diffère")
    for text in gaps[:20]:
        print(f"ECART {text}")
    for text, count in sorted(explained.items()):
        print(f"EXPLIQUE {text} ({count} fois)")
    print(f"{'ECHEC' if gaps else 'OK'} : {len(old)} tests avant, {len(new)} après, {len(a)} commandes de compilation, "
          f"{len(gaps)} écart(s)")
    return 1 if gaps else 0


# --- Le job integrite -------------------------------------------------------------------------------------------------


#: Étapes qui installent des outils : ni rejouées, ni comptées comme sautées.
INSTALLING = ("apt-get", "microsoft/vcpkg", "vcpkg.json")


def job_steps(text: str, job: str) -> tuple[dict[str, str], list[dict]]:
    """Variables et étapes d'un job. Lit la seule forme de YAML qu'emploie ci.yml : retraits de deux espaces, textes
    longs après « | » ou « >- ». Autre chose est une erreur, jamais une étape oubliée."""
    lines = text.split("\n")
    start = lines.index(f"  {job}:") + 1
    end = next((i for i in range(start, len(lines)) if re.match(r"  \S", lines[i])), len(lines))
    environment: dict[str, str] = {}
    steps: list[dict] = []
    current: dict = {}
    section, group, index = "", "", start
    while index < end:
        line = lines[index]
        index += 1
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        indent = len(line) - len(line.lstrip())
        found = re.fullmatch(r"(?:- )?([\w-]+): ?(.*)", line.strip())
        if found is None:
            raise tools.TableError(f"ci.yml, ligne {index} : forme imprévue")
        key, value = found.groups()
        if value in ("|", ">-"):
            depth = len(lines[index]) - len(lines[index].lstrip())
            block = []
            while index < end and (not lines[index].strip() or lines[index].startswith(" " * depth)):
                block.append(lines[index][depth:])
                index += 1
            value = ("\n" if value == "|" else " ").join(block).strip()
        if indent == 4:
            section = key
        elif section == "env":
            environment[key] = value
        elif section == "steps" and line.startswith("      - "):
            current = {key: value, "env": {}, "with": {}}
            steps.append(current)
        elif section == "steps" and indent == 8:
            current[key] = value or {}
            group = key
        elif section == "steps":
            current[group][key] = value
    return environment, steps


def prove_integrity(root: Path, branch: str, work: Path) -> int:
    """Une étape sautée est un échec : une faute de frappe dans un nom de ci.yml rend le job vert, tout étant sauté."""
    environment, steps = job_steps((root / ".github/workflows/ci.yml").read_text(encoding="utf-8"), "integrite")
    head = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"], capture_output=True, check=True, text=True).stdout
    outputs: dict[str, str] = {}

    def value(text: str) -> str:
        text = re.sub(r"\$\{\{\s*github\.head_ref\s*\}\}", lambda _: branch, text)
        text = re.sub(r"\$\{\{\s*github\.event\.pull_request\.head\.sha\s*\}\}", lambda _: head.strip(), text)
        return re.sub(r"\$\{\{\s*steps\.(\w+)\.outputs\.(\w+)\s*\}\}",
                      lambda m: outputs.get(f"{m.group(1)}.{m.group(2)}", ""), text)

    work.mkdir(parents=True)
    subprocess.run(["git", "clone", "-q", str(root), str(work / steps[0]["with"]["path"])], check=True)
    base = {**os.environ, "GITHUB_WORKSPACE": str(work), **{k: value(v) for k, v in environment.items()}}
    output = work / "github-output.txt"
    played = skipped = 0
    for step in steps:
        if "run" not in step or any(word in step["run"] for word in INSTALLING):
            continue
        condition = re.fullmatch(r"steps\.(\w+)\.outputs\.(\w+) != ''", step.get("if", ""))
        if "if" in step and condition is None:
            raise tools.TableError(f"condition imprévue : {step['if']}")
        if condition is not None and not outputs.get(".".join(condition.groups())):
            skipped += 1
            print(f"SAUTEE {step['name']}")
            continue
        output.write_text("", encoding="utf-8")
        run = subprocess.run(["bash", "-e", "-o", "pipefail", "-c", value(step["run"])], cwd=work, check=False, text=True,
                             env={**base, "GITHUB_OUTPUT": str(output), **{k: value(v) for k, v in step["env"].items()}},
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        for line in output.read_text(encoding="utf-8").splitlines():
            key, _, text = line.partition("=")
            outputs[f"{step.get('id', '')}.{key}"] = text
        played += 1
        print(f"code {run.returncode} : {step['name']} : " + " / ".join(run.stdout.strip().splitlines()[-2:])[-240:])
        if run.returncode:
            print("ECHEC : le job s'arrête ici")
            return 1
    print(f"{'ECHEC' if skipped or not played else 'OK'} : {played} étape(s) jouée(s), {skipped} sautée(s)")
    return 1 if skipped or not played else 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Preuves du renommage des outils (T0.19).")
    parser.add_argument("command", choices=("python", "cpp", "cmake", "build", "integrity"))
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--before", help="dossier ou révision git ; build : dossier de construction")
    parser.add_argument("--after", help="de même ; par défaut, le dossier de travail")
    parser.add_argument("--step", choices=tools.STEPS, default="all")
    parser.add_argument("--only", default="", help="début de chemin, ancien nom")
    parser.add_argument("--strings", action="store_true", help="affiche les chaînes changées")
    parser.add_argument("--branch", default="tranche/T0.19-noms-en-anglais-outils", help="integrity : branche de la PR")
    parser.add_argument("--work", type=Path, help="integrity : dossier de travail, à créer")
    arguments = parser.parse_args()
    if arguments.command != "integrity" and arguments.before is None:
        parser.error("--before est requis")
    if arguments.command == "build" and arguments.after is None:
        parser.error("--after est requis")
    root = arguments.root.resolve()
    try:
        if arguments.command == "integrity":
            return prove_integrity(root, arguments.branch, arguments.work or Path(tempfile.mkdtemp()) / "integrity")
        table = tools.read_table(root / tools.TABLE)
        if arguments.command == "build":
            return prove_build(Path(arguments.before), Path(arguments.after), table)
        before, after = load(root, arguments.before), load(root, arguments.after)
        if arguments.command == "python":
            return prove_python(before, after, table, arguments)
        return prove_replay(before, after, table, arguments, cpp=arguments.command == "cpp")
    except (tools.TableError, rename.TableError, OSError, SyntaxError, subprocess.CalledProcessError) as exc:
        print(f"ERREUR {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
