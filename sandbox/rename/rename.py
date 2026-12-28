#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Renomme le C++ du français à l'anglais, d'après la table (tranche T0.18). Mode d'emploi : README.md.

    python sandbox/rename/rename.py check     le code d'avant : tout nom est dans la table, la table est saine
    python sandbox/rename/rename.py report    ce qui demande une lecture : fusions dans un même fichier, noms déjà pris
    python sandbox/rename/rename.py files     renomme les fichiers et corrige les #include
    python sandbox/rename/rename.py names     renomme les identifiants
    python sandbox/rename/rename.py comments  de même dans les commentaires, sauf ce qui peut être du français ou un format
    python sandbox/rename/rename.py verify    le code d'après : plus aucun ancien nom, rien d'inconnu

Rien n'est écrit si la table a un défaut. Codes de sortie : 0 fait ou conforme ; 1 refus ; 2 erreur d'usage.
Bibliothèque standard seulement ; Python 3.10 ou plus.
"""

from __future__ import annotations

import argparse
import collections
import functools
import re
import sys
from collections.abc import Iterable, Iterator
from dataclasses import dataclass, field
from pathlib import Path

#: La table, relative à la racine du dépôt.
TABLE = Path("conception/08 Références/Noms français-anglais.md")

#: Dossiers dont le C++ est renommé.
FOLDERS = ("libs", "apps", "sandbox")

#: Mots qu'aucun nom nouveau ne peut prendre : mots-clés de C++ (même contextuels ou abandonnés, comme register) et
#: macros de <windows.h>.
FORBIDDEN = frozenset(
    """alignas alignof and and_eq asm auto bitand bitor bool break case catch char char8_t char16_t char32_t class compl
    concept const consteval constexpr constinit const_cast continue co_await co_return co_yield decltype default delete do
    double dynamic_cast else enum explicit export extern false float for friend goto if inline int long mutable namespace
    new noexcept not not_eq nullptr operator or or_eq private protected public register reinterpret_cast requires return
    short signed sizeof static static_assert static_cast struct switch template this thread_local throw true try typedef
    typeid typename union unsigned using virtual void volatile wchar_t while xor xor_eq
    near far small min max interface IN OUT OPTIONAL ERROR DELETE TRUE FALSE NEAR FAR""".split())

#: Un jeton de C++. Dans l'ordre : les premiers l'emportent. La concaténation des jetons redonne le fichier.
_TOKEN = re.compile(
    r"""(?P<comment>//[^\n]*|/\*.*?\*/)
    |(?P<include>^[ \t]*\#[ \t]*include[ \t]*(?:"[^"\n]*"|<[^>\n]*>))
    |(?P<raw>(?:u8|[uUL])?R"(?P<delimiter>[^()\\\s]{0,16})\(.*?\)(?P=delimiter)")
    |(?P<string>(?:u8|[uUL])?"(?:[^"\\\n]|\\.)*")
    |(?P<number>\.?[0-9](?:'?[0-9a-zA-Z_.]|(?<=[eEpP])[+-])*)
    |(?P<character>(?:u8|[uUL])?'(?:[^'\\\n]|\\.)+')
    |(?P<name>[A-Za-z_][A-Za-z_0-9]*)
    |(?P<blank>\s+)
    |(?P<other>.)""",
    re.X | re.S | re.M)

_IDENTIFIER = re.compile(r"[A-Za-z_][A-Za-z_0-9]*")


class TableError(Exception):
    """La table, ou le code devant elle, a un défaut : rien n'est renommé."""


@dataclass(frozen=True)
class Token:
    kind: str  #: nom du groupe de _TOKEN
    text: str


@dataclass(frozen=True)
class Row:
    """Une ligne de la table des noms. ``owner`` n'est rempli que pour un homonyme : ``resultat.refus`` ne concerne que
    le ``refus`` écrit après ``resultat.``, ``resultat->`` ou ``resultat::`` ; ``].refus``, celui qui suit un crochet."""

    owner: str | None  #: jeton écrit avant le point ; vide : n'importe lequel ; ``None`` : avec ou sans point
    old: str
    new: str
    scope: str  #: début de chemin, avec les nouveaux noms de fichiers ; vide : partout
    kind: str
    note: str


@dataclass
class Table:
    rows: list[Row] = field(default_factory=list)
    files: dict[str, str] = field(default_factory=dict)  #: ancien chemin -> nouveau chemin
    library: frozenset[str] = frozenset()  #: noms que le projet emploie sans les déclarer
    formats: frozenset[str] = frozenset()  #: anciens mots des formats : clés, colonnes, options…

    @functools.cached_property
    def _by_old(self) -> dict[str, list[Row]]:
        rows = collections.defaultdict(list)
        for row in self.rows:
            rows[row.old].append(row)
        for same in rows.values():
            same.sort(key=lambda row: (len(row.scope), row.owner is not None, bool(row.owner)), reverse=True)
        return dict(rows)

    @functools.cached_property
    def old_paths(self) -> dict[str, str]:
        return {new: old for old, new in self.files.items()}

    def translate(self, name: str, path: str, owner: str | None = None) -> str | None:
        """Nouveau nom de ``name`` dans ce fichier (nouveau chemin) ; ``None`` s'il n'est pas dans la table. ``owner`` est
        le jeton écrit avant le point ; ``None`` s'il n'y a pas de point. La ligne la plus précise l'emporte."""
        for row in self._by_old.get(name, ()):
            if path.startswith(row.scope) and (row.owner is None or (owner is not None and row.owner in ("", owner))):
                return row.new
        return None

    def translations(self, name: str) -> set[str]:
        """Toutes les traductions de ce nom, quelle que soit la portée."""
        return {row.new for row in self._by_old.get(name, ())}


def tokenize(source: str) -> list[Token]:
    """Découpe un source C++ en jetons, sans rien perdre."""
    tokens = [Token(found.lastgroup if found.lastgroup != "delimiter" else "raw", found.group())
              for found in _TOKEN.finditer(source)]
    if "".join(token.text for token in tokens) != source:
        raise TableError("un fichier ne se découpe pas en jetons")
    return tokens


def owner_of(tokens: list[Token], index: int) -> str | None:
    """Jeton écrit avant le point, la flèche ou le « :: » qui précède ce nom ; ``None`` s'il n'y en a pas."""
    before = [token.text for token in tokens[max(0, index - 6):index] if token.kind not in ("blank", "comment")]
    if before[-2:] in (["-", ">"], [":", ":"]):
        return before[-3] if len(before) > 2 else ""
    if before[-1:] == ["."]:
        return before[-2] if len(before) > 1 else ""
    return None


def is_assembly(tokens: list[Token], index: int) -> bool:
    """Vrai si cette chaîne est le texte d'un ``asm(…)`` : du code, dont les étiquettes sont des noms C++."""
    before = [token.text for token in tokens[max(0, index - 3):index] if token.kind != "blank"]
    return before[-2:] == ["asm", "("]


# --- Lecture de la table ----------------------------------------------------------------------------------------------


def _cells(line: str) -> list[str]:
    return [cell.strip().strip("`") for cell in line.strip().strip("|").split("|")]


def _tables(text: str, title: str) -> Iterator[list[str]]:
    """Lignes des tableaux de la section « ## <title> », sans en-tête ni séparateur."""
    section = re.search(rf"^## {re.escape(title)}\n(.*?)(?=^## |\Z)", text, re.M | re.S)
    if section is None:
        raise TableError(f"la table n'a pas de section « {title} »")
    header = True
    for line in section.group(1).splitlines():
        if not line.startswith("|"):
            header = True
        elif header or set(line) <= set("|-: "):
            header = False
        else:
            yield _cells(line)


def read_table(root: Path) -> Table:
    text = (root / TABLE).read_text(encoding="utf-8")
    table = Table()
    for cells in _tables(text, "Noms"):
        if len(cells) != 5:
            raise TableError(f"ligne de la table à {len(cells)} colonnes au lieu de 5 : {cells}")
        owner, point, old = cells[0].rpartition(".")
        table.rows.append(Row(owner if point else None, old, *cells[1:]))
    for old, new in _tables(text, "Fichiers"):
        table.files[old] = new
    library = re.search(r"^## Noms des bibliothèques\n.*?^```text\n(.*?)^```", text, re.M | re.S)
    if library is None:
        raise TableError("la table n'a pas de liste « Noms des bibliothèques »")
    table.library = frozenset(library.group(1).split())
    table.formats = frozenset(word for cells in _tables(text, "Formats") for word in _IDENTIFIER.findall(cells[1]))
    return table


# --- Contrôles --------------------------------------------------------------------------------------------------------


def sources(root: Path) -> Iterator[tuple[str, Path]]:
    """Chaque fichier C++ du projet : chemin relatif, avec des « / », et chemin réel."""
    for folder in FOLDERS:
        for path in sorted((root / folder).rglob("*")):
            if path.suffix in (".cpp", ".hpp") and path.is_file():
                yield path.relative_to(root).as_posix(), path


def names_in(source: str) -> set[str]:
    """Identifiants d'un source, étiquettes d'assembleur comprises."""
    tokens = tokenize(source)
    names = {token.text for token in tokens if token.kind == "name"}
    for index, token in enumerate(tokens):
        if token.kind == "raw" and is_assembly(tokens, index):
            names |= {name for name in re.findall(r"^(?:\.weak )?([a-z_]{4,}):?$", token.text, re.M)}
    return names


def table_defects(table: Table) -> list[str]:
    """Ce qui rend la table inapplicable, quel que soit le code."""
    defects = []
    seen = collections.Counter((row.owner, row.old, row.scope) for row in table.rows)
    defects += [f"« {old} » a deux lignes de même portée ({scope or 'partout'})"
                for (_, old, scope), count in seen.items() if count > 1]
    for row in table.rows:
        if not _IDENTIFIER.fullmatch(row.new) or row.new in FORBIDDEN:
            defects.append(f"« {row.old} » -> « {row.new} » : mot interdit")
        if row.new != row.old and row.old in table.library:
            defects.append(f"« {row.old} » est aussi un nom de bibliothèque : il ne peut pas changer")
    by_new = collections.defaultdict(set)
    for row in table.rows:
        by_new[row.new].add(row.old)
    for row in table.rows:
        others = by_new[row.new] - {row.old}
        if others and not row.note.startswith("fusion"):
            defects.append(f"« {row.old} » -> « {row.new} » : fusion non marquée avec {', '.join(sorted(others))}")
    return defects


def check(root: Path, table: Table, renamed_files: bool) -> list[str]:
    """Défauts de la table devant le code d'avant : nom absent, nom nouveau déjà pris par une bibliothèque."""
    defects = table_defects(table)
    known = {row.old for row in table.rows}
    for path, file in sources(root):
        new_path = path if renamed_files else table.files.get(path, path)
        for name in sorted(names_in(file.read_text(encoding="utf-8")) - table.library):
            if name not in known:
                defects.append(f"{path} : « {name} » n'est ni dans la table, ni dans la liste des bibliothèques")
            elif table.translate(name, new_path) is None:
                defects.append(f"{path} : aucune ligne pour « {name} » n'a cette portée")
    return defects


def verify(root: Path, table: Table) -> list[str]:
    """Défauts du code d'après : un nom qui n'est ni un nouveau nom permis à cet endroit, ni une bibliothèque."""
    defects = []
    for path, file in sources(root):
        allowed = {row.new for row in table.rows if path.startswith(row.scope)} | table.library
        for name in sorted(names_in(file.read_text(encoding="utf-8")) - allowed):
            old = table.translate(name, path)
            defects.append(f"{path} : « {name} »" + (f" devrait être « {old} »" if old else " est inconnu"))
    defects += [f"{old} existe encore" for old, new in table.files.items() if old != new and (root / old).exists()]
    return defects


def report(root: Path, table: Table) -> list[str]:
    """Permis, mais à lire, sur le code d'avant : deux anciens noms qui deviennent un seul dans un même fichier, et un
    nouveau nom que le fichier porte déjà, venu d'une bibliothèque."""
    lines = []
    for path, file in sources(root):
        new_path = table.files.get(path, path)
        tokens = tokenize(file.read_text(encoding="utf-8"))
        old_names = collections.defaultdict(set)
        for index, token in enumerate(tokens):
            if token.kind == "name":
                new = table.translate(token.text, new_path, owner_of(tokens, index))
                old_names[new or token.text].add(token.text)
        lines += [f"{new_path} : {', '.join(sorted(old))} -> {new}" for new, old in sorted(old_names.items()) if len(old) > 1]
    return lines


# --- Renommage --------------------------------------------------------------------------------------------------------


def include_paths(table: Table) -> dict[str, str]:
    """Ce qu'on écrit entre guillemets dans un #include : chemin public (« alife/… ») ou nom de fichier voisin."""
    paths: dict[str, str] = {}
    for old, new in table.files.items():
        if "/include/" in old:
            paths[old.split("/include/", 1)[1]] = new.split("/include/", 1)[1]
    return paths


def rename_files(root: Path, table: Table) -> int:
    """Renomme les fichiers, puis corrige les #include. Un nom sans dossier est cherché dans la brique du fichier."""
    public = include_paths(table)
    count = 0
    for old, new in table.files.items():
        (root / old).rename(root / new)
    for path, file in sources(root):
        source = file.read_bytes().decode("utf-8")
        module = "/".join(path.split("/")[:2]) + "/"
        private = {old.rsplit("/", 1)[1]: new.rsplit("/", 1)[1] for old, new in table.files.items()
                   if old.startswith(module) and "/include/" not in old}
        parts = []
        for token in tokenize(source):
            text = token.text
            if token.kind == "include" and '"' in text:
                name = text.split('"')[1]
                text = text.replace(f'"{name}"', f'"{public.get(name, private.get(name, name))}"')
                count += text != token.text
            parts.append(text)
        file.write_bytes("".join(parts).encode("utf-8"))
    return count


def rename_names(root: Path, table: Table) -> int:
    """Remplace les identifiants. Ne touche ni aux chaînes, ni aux commentaires, ni aux nombres, ni aux #include."""
    count = 0
    for path, file in sources(root):
        tokens = tokenize(file.read_bytes().decode("utf-8"))
        parts = []
        for index, token in enumerate(tokens):
            text = token.text
            if token.kind == "name":
                text = table.translate(text, path, owner_of(tokens, index)) or text
            elif token.kind == "raw" and is_assembly(tokens, index):
                text = _IDENTIFIER.sub(lambda found: table.translate(found.group(), path) or found.group(), text)
            count += text != token.text
            parts.append(text)
        file.write_bytes("".join(parts).encode("utf-8"))
    return count


def _surely_a_name(text: str, start: int, end: int) -> bool:
    """Ce mot d'un commentaire ne peut-il être qu'un nom de code ? Un « _ », une majuscule au milieu, « :: », « ( »
    collée, ou des accents graves autour. « lot » ou « Pas » seuls peuvent être du français."""
    word, before, after = text[start:end], text[max(0, start - 2):start], text[end:end + 2]
    if re.search(r"(?<!:):$", before):
        return False  # nom d'un test (« core:non_compilation:… »)
    return ("_" in word or re.search(r"[a-z0-9][A-Z]", word) is not None or before == "::" or after == "::"
            or after[:1] == "(" or (before[-1:] == "`" and after[:1] == "`"))


def _qualified(text: str, start: int, end: int) -> bool:
    """« Monde::nombre » ou « nombre() » : un nom de C++, même si un format emploie le même mot."""
    return text[max(0, start - 2):start] == "::" or text[end:end + 1] == "(" or text[end:end + 2] == "::"


#: Élision devant un nom, et ce qu'elle devient si le nouveau nom commence par une consonne : « l'Etat », « le State ».
_ELISIONS = {"de l'": "du ", "à l'": "au ", "l'": "le ", "L'": "Le ", "d'": "de ", "D'": "De ", "qu'": "que "}
_ELISION = re.compile(r"(?<!\w)(?:" + "|".join(_ELISIONS) + r")$")


def after_elision(before: str, new: str) -> tuple[str, str]:
    """Le texte qui précède un nom, et le nouveau nom, l'élision défaite s'il le faut."""
    elision = _ELISION.search(before)
    if elision is None or new[0].lower() in "aeiouh":
        return before, new
    return before[:elision.start()] + _ELISIONS[elision.group()], new


def translate_comment(text: str, path: str, table: Table, everywhere: Iterable[tuple[re.Pattern[str], str]]) -> str:
    for pattern, new in everywhere:
        found = pattern.search(text)
        while found is not None:
            before = "".join(after_elision(text[:found.start()], new))
            text = before + text[found.end():]
            found = pattern.search(text, len(before))
    parts, last = [], 0
    for found in _IDENTIFIER.finditer(text):
        word = found.group()
        if word in table.library and not table.translations(word):
            continue
        new = table.translate(word, path)
        if new is None or new == word or not _surely_a_name(text, *found.span()):
            continue
        if word in table.formats and not _qualified(text, *found.span()):
            continue  # clé de scénario ou nom de C++ ? Seule une lecture le dit
        parts += after_elision(text[last:found.start()], new)
        last = found.end()
    return "".join([*parts, text[last:]])


def keep_width(old: str, new: str) -> str:
    """Un titre « // --- Nom ------ » garde sa largeur : on ajoute ou on retire des tirets."""
    if re.fullmatch(r"// --- .+ -{3,}", old):
        title = new.rstrip("-")
        return title + "-" * max(3, len(old) - len(title))
    return new


def file_patterns(table: Table) -> list[tuple[re.Pattern[str], str]]:
    """Citations de fichiers dans un commentaire : « alife/… », « libs/… », « src/… », ou le nom seul."""
    pairs = dict(include_paths(table)) | {old: new for old, new in table.files.items()}
    names: dict[str, set[str]] = collections.defaultdict(set)
    for old, new in table.files.items():
        for length in (1, 2):
            names["/".join(old.split("/")[-length:])].add("/".join(new.split("/")[-length:]))
    pairs |= {old: next(iter(new)) for old, new in names.items() if len(new) == 1}
    return [(re.compile(rf"(?<![\w/.]){re.escape(old)}(?!\w)"), new)
            for old, new in sorted(pairs.items(), key=lambda pair: -len(pair[0])) if old != new]


def rename_comments(root: Path, table: Table) -> int:
    count = 0
    patterns = file_patterns(table)
    for path, file in sources(root):
        parts = []
        for token in tokenize(file.read_bytes().decode("utf-8")):
            text = token.text
            if token.kind == "comment":
                text = keep_width(text, translate_comment(text, path, table, patterns))
                count += text != token.text
            parts.append(text)
        file.write_bytes("".join(parts).encode("utf-8"))
    return count


# --- Ligne de commande ------------------------------------------------------------------------------------------------


def main() -> int:
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
    parser = argparse.ArgumentParser(prog="rename.py", description="Renommage du C++ d'après la table (T0.18).")
    parser.add_argument("action", choices=("check", "report", "files", "names", "comments", "verify"))
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2], help="racine du dépôt à traiter")
    arguments = parser.parse_args()
    root = arguments.root
    try:
        table = read_table(root)
        moved = any(old != new and (root / new).exists() for old, new in table.files.items())
        if arguments.action == "verify":
            defects = table_defects(table) + verify(root, table)
        elif arguments.action == "comments":
            defects = table_defects(table)
        else:
            defects = check(root, table, moved)
        if defects:
            for defect in defects:
                print(f"DEFAUT {defect}")
            print(f"ECHEC : {len(defects)} défaut(s)" + ("" if arguments.action == "verify" else " ; rien n'est renommé"))
            return 1
        if arguments.action == "files":
            print(f"OK : {len(table.files)} fichier(s) renommé(s), {rename_files(root, table)} #include corrigé(s)")
        elif arguments.action == "names":
            print(f"OK : {rename_names(root, table)} remplacement(s)")
        elif arguments.action == "comments":
            print(f"OK : {rename_comments(root, table)} commentaire(s) modifié(s)")
        elif arguments.action == "report":
            lines = report(root, table)
            print("\n".join([*lines, f"{len(lines)} rencontre(s) à lire"]))
        else:
            print(f"OK : {len(table.rows)} ligne(s) de table, {sum(1 for _ in sources(root))} fichier(s)")
    except (TableError, OSError, UnicodeDecodeError) as error:
        print(f"ERREUR {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
