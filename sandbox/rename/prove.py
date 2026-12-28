#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Prouve que le renommage n'a changé que des noms (tranche T0.18, critères C2, C3 et C8). Mode d'emploi : README.md.

    python sandbox/rename/prove.py code     --before c7e4ef7 [--after X] [--only /src/] [--formatted] [--ignore-strings]
    python sandbox/rename/prove.py comments --before c7e4ef7 [--after X] [--only /src/] [--translated]
    python sandbox/rename/prove.py machine  --before <dossier de construction> --after <dossier de construction>

code : la table est rejouée, à l'endroit, sur le code d'avant ; on compare jeton par jeton, commentaires à part.
comments : les mots des commentaires, à part leur découpage en lignes.
machine : les objets compilés de src/ (ELF, donc Linux ; Release), octet par octet, symboles traduits par la table.

« --before » et « --after » : une révision git, ou un dossier ; par défaut, « --after » est le dossier de travail.
Codes de sortie : 0 aucun écart ; 1 écart ; 2 erreur d'usage. Bibliothèque standard seulement ; Python 3.10 ou plus.
"""

from __future__ import annotations

import argparse
import difflib
import functools
import io
import itertools
import re
import struct
import subprocess
import sys
import tarfile
from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path

from rename import (FOLDERS, Table, TableError, Token, file_patterns, include_paths, is_assembly, owner_of, read_table,
                    sources, table_defects, tokenize)

#: Écarts affichés par fichier.
SHOWN = 6

_NAME = re.compile(r"[A-Za-z_]\w*", re.ASCII)


def load(root: Path, where: str | None) -> dict[str, str]:
    """Les sources C++ d'un dossier, ou d'une révision git du dépôt : chemin -> texte."""
    folder = root if where is None else Path(where)
    if folder.is_dir():
        return {path: file.read_bytes().decode("utf-8") for path, file in sources(folder)}
    archive = subprocess.run(["git", "-C", str(root), "archive", str(where), *FOLDERS], capture_output=True, check=False)
    if archive.returncode != 0:
        raise TableError(f"ni un dossier, ni une révision de ce dépôt : {where}")
    texts = {}
    with tarfile.open(fileobj=io.BytesIO(archive.stdout)) as content:
        for member in content:
            if member.isfile() and member.name.endswith((".cpp", ".hpp")):
                file = content.extractfile(member)
                assert file is not None
                texts[member.name] = file.read().decode("utf-8")
    return texts


def pairs_of_files(before: dict[str, str], after: dict[str, str], table: Table, only: str) -> tuple[list[tuple[str, str]], int]:
    """Couples (ancien chemin, nouveau chemin), et nombre de fichiers sans vis-à-vis."""
    paths = {table.files.get(old, old): old for old in before if only in old}
    alone = sorted(set(paths) ^ {path for path in after if only in path})
    for path in alone:
        print(f"ECART {path} : présent d'un seul côté")
    return [(old, new) for new, old in sorted(paths.items()) if new in after], len(alone)


# --- Code -------------------------------------------------------------------------------------------------------------


def translated(source: str, path: str, table: Table) -> list[Token]:
    """Les jetons du code d'avant, tels que la table les donne après."""
    tokens = tokenize(source)
    public = include_paths(table)
    module = "/".join(path.split("/")[:2]) + "/"
    private = {old.rsplit("/", 1)[1]: new.rsplit("/", 1)[1] for old, new in table.files.items()
               if old.startswith(module) and "/include/" not in old}
    result = []
    for index, token in enumerate(tokens):
        text = token.text
        if token.kind == "name":
            text = table.translate(text, path, owner_of(tokens, index)) or text
        elif token.kind == "raw" and is_assembly(tokens, index):
            text = _NAME.sub(lambda found: table.translate(found.group(), path) or found.group(), text)
        elif token.kind == "include" and '"' in text:
            name = text.split('"')[1]
            text = text.replace(f'"{name}"', f'"{public.get(name, private.get(name, name))}"')
        result.append(Token(token.kind, text))
    return result


def essential(tokens: list[Token], formatted: bool, ignore_strings: bool) -> list[str]:
    """Le code sans blancs ni commentaires. Après clang-format : chaînes voisines réunies, #include et using triés."""
    code = [token for token in tokens if token.kind not in ("blank", "comment")]
    if ignore_strings:
        code = [Token(token.kind, '"…"') if token.kind in ("string", "raw") else token for token in code]
    if formatted:
        joined: list[Token] = []
        for token in code:
            if token.kind == "string" and joined and joined[-1].kind == "string" and token.text.startswith('"'):
                joined[-1] = Token("string", joined[-1].text[:-1] + token.text[1:])
            else:
                joined.append(token)
        code = joined
    elif ignore_strings:
        code = [token for token, previous in zip(code, [None, *code]) if token.kind != "string" or token != previous]
    texts = [re.sub(r"\s+", " ", token.text.strip()) if token.kind == "include" else token.text for token in code]
    return sort_declarations(texts) if formatted else texts


def sort_declarations(texts: list[str]) -> list[str]:
    """Trie chaque suite de #include et chaque suite de « using a::b; », que clang-format range d'après les noms."""
    result: list[str] = []
    index = 0
    while index < len(texts):
        group: list[list[str]] = []
        kind = None
        while index < len(texts):
            if texts[index].startswith("#include"):
                found, length = "include", 1
            elif texts[index] == "using" and texts[index + 1:index + 2] != ["namespace"] and ";" in texts[index:index + 24]:
                length = texts.index(";", index) - index + 1
                found = "other" if "=" in texts[index:index + length] else "using"
            else:
                break
            if found == "other" or kind not in (None, found):
                break
            kind = found
            group.append(texts[index:index + length])
            index += length
        result += itertools.chain.from_iterable(sorted(group))
        if index < len(texts) and not group:
            result.append(texts[index])
            index += 1
    return result


def differences(expected: list[str], actual: list[str]) -> list[str]:
    """Écarts entre deux suites de jetons. Longueurs différentes : la comparaison reprend après chaque écart."""
    if expected == actual:
        return []
    if len(expected) == len(actual):
        return [f"{old[:90]} -> {new[:90]}" for old, new in zip(expected, actual) if old != new]
    matcher = difflib.SequenceMatcher(None, expected, actual, autojunk=False)
    return [f"{' '.join(expected[a:b])[:90] or '(rien)'} -> {' '.join(actual[c:d])[:90] or '(rien)'}"
            for operation, a, b, c, d in matcher.get_opcodes() if operation != "equal"]


def prove_code(before: dict[str, str], after: dict[str, str], table: Table, arguments: argparse.Namespace) -> int:
    pairs, gaps = pairs_of_files(before, after, table, arguments.only)
    compared = changed = 0
    for old, new in pairs:
        raw = tokenize(before[old])
        expected = translated(before[old], new, table)
        changed += sum(a != b for a, b in zip(raw, expected))
        expected_texts = essential(expected, arguments.formatted, arguments.ignore_strings)
        actual_texts = essential(tokenize(after[new]), arguments.formatted, arguments.ignore_strings)
        compared += len(expected_texts)
        found = differences(expected_texts, actual_texts)
        gaps += len(found)
        for text in found[:SHOWN]:
            print(f"ECART {new} : {text}")
    print(f"{'ECHEC' if gaps else 'OK'} : {len(pairs)} fichier(s), {compared} jeton(s) comparés, "
          f"{changed} changé(s) par la table, {gaps} écart(s)")
    return 1 if gaps else 0


# --- Commentaires -----------------------------------------------------------------------------------------------------


def comment_words(source: str) -> list[str]:
    """Mots et ponctuation des commentaires, sans leurs marques ni leur découpage en lignes."""
    words: list[str] = []
    for token in tokenize(source):
        if token.kind == "comment":
            for line in token.text.splitlines():
                words += re.findall(r"\w+|[^\w\s]", re.sub(r"^\s*(?:///?<?|/\*+<?|\*+/|\*(?!\*))|\*+/\s*$", "", line))
    return words


def explained(old: list[str], new: list[str], table: Table, file_words: dict[str, set[str]]) -> bool:
    """Vrai si ces mots ne diffèrent que par des noms de la table ou des noms de fichiers."""
    return len(old) == len(new) and all(a == b or b in table.translations(a) or b in file_words.get(a, ())
                                        for a, b in zip(old, new))


def prove_comments(before: dict[str, str], after: dict[str, str], table: Table, arguments: argparse.Namespace) -> int:
    pairs, gaps = pairs_of_files(before, after, table, arguments.only)
    file_words: dict[str, set[str]] = {}
    for old, new in table.files.items():
        for a, b in zip(re.findall(r"\w+", old), re.findall(r"\w+", new)):
            file_words.setdefault(a, set()).add(b)
    compared = changed = 0
    for old, new in pairs:
        expected, actual = comment_words(before[old]), comment_words(after[new])
        compared += len(expected)
        if expected == actual:
            continue
        for operation, a, b, c, d in difflib.SequenceMatcher(None, expected, actual, autojunk=False).get_opcodes():
            if operation == "equal":
                continue
            if arguments.translated and explained(expected[a:b], actual[c:d], table, file_words):
                changed += b - a
                continue
            gaps += 1
            context = " ".join(expected[max(0, a - 4):a])
            print(f"ECART {new} : … {context} [{' '.join(expected[a:b])[:160]}] -> [{' '.join(actual[c:d])[:160]}]")
    print(f"{'ECHEC' if gaps else 'OK'} : {len(pairs)} fichier(s), {compared} mot(s) de commentaire, "
          f"{changed} nom(s) traduits, {gaps} autre(s) écart(s)" + (" à relire" if gaps else ""))
    return 1 if gaps else 0


# --- Code machine -----------------------------------------------------------------------------------------------------

#: Une position : symbole, et décalage depuis lui.
Place = tuple[str, int]

#: Sections qui ne sont ni du code ni des données : tables de symboles, de noms, de relocalisations (lues à part).
_SKIPPED_TYPES = {0, 2, 3, 4, 9, 0x6FFF4C03}
_SECTION = struct.Struct("<IIQQQQIIQQ")
_SYMBOL = struct.Struct("<IBBHQQ")
_RELOCATION = struct.Struct("<QQq")


@dataclass
class Section:
    name: str
    content: bytes
    symbols: list[tuple[int, int, str]]  #: début, taille et nom de chaque fonction ou donnée
    relocations: list[tuple[Place, int, Place]]  #: où, de quel type, vers quoi

    @functools.cached_property
    def pieces(self) -> list[tuple[int, int, str]]:
        """Les symboles qui la découpent, si l'un d'eux est le nom d'un type ; sinon aucun."""
        return self.symbols if any("_ZTS" in symbol for _, _, symbol in self.symbols) else []

    def locate(self, offset: int) -> Place:
        """Position dans la section, comptée depuis l'objet qui la contient : la longueur d'un nom de type la décale."""
        for start, size, symbol in self.pieces:
            if start <= offset < start + size:
                return symbol, offset - start
        return "", offset

    def parts(self) -> list[tuple[str, bytes]]:
        """Contenu, objet par objet ; entre deux objets, sans les zéros d'alignement."""
        result, last = [], 0
        for start, size, symbol in self.pieces:
            result += [("", self.content[last:start].strip(b"\0")), (symbol, self.content[start:start + size])]
            last = start + size
        return [*result, ("", self.content[last:])]


def read_object(path: Path) -> list[Section]:
    """Sections de code et de données d'un objet ELF 64 bits, avec leurs relocalisations."""
    data = path.read_bytes()
    if data[:6] != b"\x7fELF\x02\x01":
        raise TableError(f"{path} n'est pas un objet ELF 64 bits")
    offset, = struct.unpack_from("<Q", data, 40)
    count, names_index = struct.unpack_from("<HH", data, 60)
    headers = [_SECTION.unpack_from(data, offset + 64 * index) for index in range(count)]

    def content(index: int) -> bytes:
        header = headers[index]
        return b"" if header[1] == 8 else data[header[4]:header[4] + header[5]]

    def text(strings: bytes, start: int) -> str:
        return strings[start:strings.index(b"\0", start)].decode("utf-8")

    section_names = [text(content(names_index), header[0]) for header in headers]
    sections = {index: Section(section_names[index], content(index) or bytes(header[5]), [], [])
                for index, header in enumerate(headers) if header[1] not in _SKIPPED_TYPES and header[1] != 17}
    symbols: list[tuple[str, int]] = []  # nom, et section qu'il désigne à lui seul (0 : aucune)
    for index, header in enumerate(headers):
        if header[1] == 2:
            strings = content(header[6])
            for name, info, _, owner, value, size in _SYMBOL.iter_unpack(content(index)):
                whole = info & 15 == 3
                symbols.append((f"@{section_names[owner]}" if whole else text(strings, name), owner if whole else 0))
                if size and owner in sections:
                    sections[owner].symbols.append((value, size, text(strings, name)))
    for section in sections.values():
        section.symbols.sort(key=lambda symbol: symbol[:2])
    for index, header in enumerate(headers):
        if header[1] == 4 and header[7] in sections:
            section = sections[header[7]]
            for place, info, addend in _RELOCATION.iter_unpack(content(index)):
                kind, (name, target) = info & 0xFFFFFFFF, symbols[info >> 32]
                near = 4 if kind in (2, 4) else 0  # adresses relatives : comptées depuis la fin d'un champ de 4 octets
                inside, shift = sections[target].locate(addend + near) if target in sections else ("", addend + near)
                section.relocations.append((section.locate(place), kind, (inside or name, shift)))
    return list(sections.values())


class Symbols:
    """Correspondance entre symboles d'avant et d'après : chacun n'a qu'un vis-à-vis, que la table explique."""

    _RAW = re.compile(r"L[a-z]n?\d+E|S[0-9A-Z]*_|T[0-9L]*_|A\d+_|\d+|.", re.S)

    def __init__(self, table: Table) -> None:
        self.table = table
        self.known = {row.old for row in table.rows} | {row.new for row in table.rows} | table.library | {"_GLOBAL__N_1"}
        self.new_of: dict[str, str] = {}
        self.old_of: dict[str, str] = {}
        self.files = {old.rsplit("/", 1)[1]: new.rsplit("/", 1)[1] for old, new in table.files.items()}

    @functools.lru_cache(maxsize=None)  # noqa: B019 (un seul objet, qui vit autant que le programme)
    def parts(self, symbol: str) -> tuple[str, tuple[str, ...]]:
        """Un symbole, noms à part : (squelette, noms). Un nom y est précédé de sa longueur : « 5Space »."""
        skeleton, names = [], []
        index = 0
        while index < len(symbol):
            found = self._RAW.match(symbol, index)
            assert found is not None
            text = found.group()
            index = found.end()
            if text.isdigit():
                name = symbol[index:index + int(text)] if len(text) < 4 else ""
                if len(name) == int(text or 0) and name in self.known:
                    skeleton.append("<nom>")
                    names.append(name)
                    index += len(name)
                    continue
            skeleton.append(text)
        return "".join(skeleton), tuple(names)

    def same_name(self, old: str, new: str) -> bool:
        return new in self.table.translations(old) or (old == new and not self.table.translations(old))

    def explained(self, old: str, new: str) -> bool:
        if old == new and "alife" not in old:
            return True
        if "_GLOBAL__sub_I_" in old:
            return new == "_GLOBAL__sub_I_".join(self.files.get(part, part) for part in old.split("_GLOBAL__sub_I_"))
        old_pieces, new_pieces = re.split(r"(\.)", old), re.split(r"(\.)", new)
        if len(old_pieces) != len(new_pieces):
            return False
        for a, b in zip(old_pieces, new_pieces):
            (skeleton_a, names_a), (skeleton_b, names_b) = self.parts(a), self.parts(b)
            if skeleton_a == skeleton_b and len(names_a) == len(names_b) and all(map(self.same_name, names_a, names_b)):
                continue
            if not (_NAME.fullmatch(a) and self.same_name(a, b)):  # variable locale, nommée telle quelle après un point
                return False
        return True

    def same_type_name(self, name_a: str, bytes_a: bytes, name_b: str, bytes_b: bytes) -> bool:
        """Vrai pour le nom d'un type, gardé pour l'exécution (``_ZTS``) : il change avec le type."""
        return "_ZTS" in name_a and "_ZTS" in name_b and self.explained(
            bytes_a.rstrip(b"\0").decode(), bytes_b.rstrip(b"\0").decode())

    def match(self, old: str, new: str) -> bool:
        """Vrai si ces deux symboles se correspondent, ici comme partout ailleurs."""
        if self.new_of.get(old) == new and self.old_of.get(new) == old:
            return True
        if old in self.new_of or new in self.old_of or not self.explained(old, new):
            return False
        self.new_of[old], self.old_of[new] = new, old
        return True


def objects_of(build: Path) -> dict[str, Path]:
    """Objets compilés à partir des src/ et de main.cpp : chemin du source, sans son .cpp -> objet."""
    found = {}
    for path in build.rglob("*.o"):
        source = re.sub(r"CMakeFiles/[^/]+\.dir/", "", path.relative_to(build).as_posix())
        if re.fullmatch(r"(?:libs|apps)/[^/]+/(?:src/.+|main)\.cpp\.o", source):
            found[source[:-2]] = path
    return found


def compare_objects(old: Path, new: Path, symbols: Symbols) -> list[str]:
    before, after = read_object(old), read_object(new)
    if len(before) != len(after):
        return [f"{len(before)} sections -> {len(after)}"]
    gaps = []
    for a, b in zip(before, after):
        if not symbols.explained(a.name, b.name):
            gaps.append(f"section {a.name} -> {b.name}")
        gaps += [f"section {b.name}, {name_b or 'octets'} : contenus différents"
                 for (name_a, bytes_a), (name_b, bytes_b) in itertools.zip_longest(a.parts(), b.parts(), fillvalue=("", b""))
                 if not (bytes_a == bytes_b or symbols.same_type_name(name_a, bytes_a, name_b, bytes_b))]
        gaps += [f"section {b.name} : {old_symbol} -> {new_symbol}"
                 for (_, _, old_symbol), (_, _, new_symbol) in
                 itertools.zip_longest(a.symbols, b.symbols, fillvalue=(0, 0, "(rien)"))
                 if not symbols.match(old_symbol, new_symbol)]
        if len(a.relocations) != len(b.relocations):
            gaps.append(f"section {b.name} : {len(a.relocations)} références -> {len(b.relocations)}")
        for (place_a, kind_a, target_a), (place_b, kind_b, target_b) in zip(a.relocations, b.relocations):
            if (kind_a, place_a[1], target_a[1]) != (kind_b, place_b[1], target_b[1]) or not (
                    symbols.match(place_a[0], place_b[0]) and symbols.match(target_a[0], target_b[0])):
                gaps.append(f"section {b.name} : {target_a[0]}+{target_a[1]} -> {target_b[0]}+{target_b[1]}")
    return gaps


def prove_machine(before: Path, after: Path, table: Table) -> int:
    old_objects, new_objects = objects_of(before), objects_of(after)
    symbols = Symbols(table)
    identical = 0
    paths = {table.files.get(old, old): old for old in old_objects}
    for new, old in sorted(paths.items()):
        gaps = compare_objects(old_objects[old], new_objects[new], symbols) if new in new_objects else ["objet absent"]
        identical += not gaps
        for gap in gaps[:SHOWN]:
            print(f"ECART {new} : {gap}")
    extra = sorted(set(new_objects) - set(paths))
    for path in extra:
        print(f"ECART {path} : objet en trop")
    good = identical == len(paths) and not extra and bool(paths)
    print(f"{'OK' if good else 'ECHEC'} : {identical} objet(s) identique(s) sur {len(paths)}, "
          f"{len(symbols.new_of)} symbole(s) appariés")
    return 0 if good else 1


# --- Ligne de commande ------------------------------------------------------------------------------------------------


def main() -> int:
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
    parser = argparse.ArgumentParser(prog="prove.py", description="Preuves du renommage (T0.18).")
    parser.add_argument("action", choices=("code", "comments", "machine"))
    parser.add_argument("--before", required=True, help="révision git, dossier, ou dossier de construction")
    parser.add_argument("--after", help="de même ; par défaut, le dossier de travail")
    parser.add_argument("--only", default="", help="seulement les fichiers dont le chemin contient ce texte, comme /src/")
    parser.add_argument("--formatted", action="store_true", help="code : après clang-format")
    parser.add_argument("--ignore-strings", action="store_true", help="code : les chaînes peuvent changer")
    parser.add_argument("--translated", action="store_true", help="comments : les noms y sont traduits")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2], help="dépôt qui porte la table")
    arguments = parser.parse_args()
    try:
        table = read_table(arguments.root)
        for defect in table_defects(table):
            raise TableError(f"la table a un défaut : {defect}")
        if arguments.action == "machine":
            if arguments.after is None:
                raise TableError("machine : --after est obligatoire")
            return prove_machine(Path(arguments.before), Path(arguments.after), table)
        before, after = load(arguments.root, arguments.before), load(arguments.root, arguments.after)
        return (prove_code if arguments.action == "code" else prove_comments)(before, after, table, arguments)
    except (TableError, OSError, UnicodeDecodeError) as error:
        print(f"ERREUR {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
