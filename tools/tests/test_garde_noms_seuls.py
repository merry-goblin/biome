# SPDX-License-Identifier: MIT
"""Option « noms seuls » accompagnée d'une option de contenu (T0.15, règle A5, critères C1 et C2).

``implicit_recursive_search`` (fonction pure) et ``guard_paths.py --role
redacteur-tests`` appelé dans le processus des tests (``main(argv, raw_input)``),
avec Bash puis PowerShell. Racine fictive RL ``/depot/biome`` ; les tables
viennent de la fiche « T0.15 - Dette des garde-fous », section 1, interface A5
et « Tables de référence des blocages ».

La correction de l'attente de ``"git log -p --shortstat"`` dans
``test_garde_fonctions.py`` (critère C1) est faite dans ce module-là ; ce
module-ci reprend la table A5 entière.
"""

from __future__ import annotations

import re
import unittest

import common

guard = common.import_tool("guard_paths")
ROLE = "redacteur-tests"
LINUX_ROOT = common.FAKE_ROOT
TOOLS = ("Bash", "PowerShell")
#: Dossiers courants de la ligne A5 de la table de référence : sans cwd, puis RL/libs/core/tests.
CWDS = (None, f"{LINUX_ROOT}/libs/core/tests")

#: Table A5 de ``implicit_recursive_search`` : commande → résultat attendu.
A5_TABLE = {
    "git log -p --stat": "git log",
    "git log -p --shortstat": "git log",
    "git log --stat -p -3 origin/main": "git log",
    "git log --name-only -U3": "git log",
    "git show --stat -p HEAD": "git show",
    "git show --name-only --patch HEAD": "git show",
    "git show --numstat -u": "git show",
    "git diff --stat -p origin/main": "git diff",
    "git diff --numstat -U5": "git diff",
    "git diff --name-status --word-diff": "git diff",
    "git show --stat HEAD": None,
    "git diff --stat": None,
    "git diff --numstat": None,
    "git show --name-status HEAD": None,
    "git log --stat -5": None,
    "git diff --name-only main": None,
    "git log -p --stat -- libs/core/tests/": None,
    "git show --stat -p HEAD -- tools/tests/": None,
    "git diff --stat; echo -p": None,
    "git diff --stat && git log -p": "git log",
}

#: Blocage A5 « à refuser » : (commande, sous-commande citée).
A5_REJECTED = (
    ("git log -p --stat", "git log"),
    ("git log -p --shortstat", "git log"),
    ("git show --stat -p HEAD", "git show"),
    ("git diff --stat -p origin/main", "git diff"),
)
#: Blocage A5 « à autoriser ».
A5_ALLOWED = (
    "git show --stat HEAD",
    "git diff --stat",
    "git log --stat -5",
    "git log -p --stat -- libs/core/tests/",
)

#: Options « noms seuls » (T0.14, GIT_NAME_ONLY_OPTIONS) et options de contenu générées (invariant A5).
NAME_ONLY = ("--stat", "--shortstat", "--numstat", "--name-only", "--name-status")
SUBCOMMANDS = ("show", "diff", "log")


def call_hook(tool: str, command: str, cwd: str | None = None) -> common.Call:
    return common.call_main(guard, ["--role", ROLE, "--root", LINUX_ROOT],
                            common.hook_stdin(tool, {"command": command}, cwd=cwd))


def quoted_token(message: str, tool: str) -> str | None:
    """Texte cité dans la ligne ``BLOQUE [redacteur-tests] <outil> <cité> : <raison>``."""
    first_line = message.splitlines()[0] if message else ""
    found = re.match(rf"^BLOQUE \[{re.escape(ROLE)}\] {re.escape(tool)} (.*?) : ", first_line)
    return found.group(1) if found else None


def content_option(dice) -> str:
    kind = dice.randrange(4)
    if kind == 0:
        return "-p"
    if kind == 1:
        return "--patch"
    if kind == 2:
        return "-u"
    return f"-U{dice.randint(0, 20)}"


def random_revision(dice) -> list[str]:
    kind = dice.randrange(4)
    if kind == 0:
        return []
    if kind == 1:
        return ["HEAD"]
    if kind == 2:
        return [f"HEAD~{dice.randint(1, 30)}"]
    return ["main"]


def precise_directory(dice) -> str:
    """Dossier précis écrit avec « / », sans motif ni chemin « magique »."""
    letters = "abcdefghijklmnopqrstuvwxyz"
    name = "".join(dice.choice(letters) for _ in range(dice.randint(1, 8)))
    return dice.choice((f"libs/{name}/tests/", f"libs/{name}/include", f"tools/{name}/", f"conception/{name}",
                        f"scenarios/{name}/x.toml"))


class A5Function(unittest.TestCase):
    """C1 : ``implicit_recursive_search`` donne les résultats de la table A5."""

    def test_C1_table_A5(self):
        """C1 : chaque entrée de la table A5 (option de contenu avec une option « noms seuls », dossier précis, autre segment)."""
        for command, expected in A5_TABLE.items():
            with self.subTest(command=command):
                self.assertEqual(guard.implicit_recursive_search(command), expected)


class A5Guard(unittest.TestCase):
    """C2 : blocage du rédacteur, sans cwd et avec le cwd RL/libs/core/tests, Bash puis PowerShell."""

    def test_C2_a_refuser(self):
        """C2 : chaque commande A5 « à refuser » donne 2 et une seule ligne BLOQUE qui cite git log, git show ou git diff."""
        for tool in TOOLS:
            for cwd in CWDS:
                for command, quoted in A5_REJECTED:
                    with self.subTest(tool=tool, cwd=cwd, command=command):
                        call = call_hook(tool, command, cwd)
                        self.assertEqual(call.code, 2, call.message)
                        self.assertEqual(call.output, b"", "rien sur la sortie standard")
                        self.assertEqual(len(call.message.splitlines()), 1, "une seule ligne BLOQUE\n" + call.message)
                        self.assertRegex(call.message, rf"^BLOQUE \[{ROLE}\] {tool} ", call.message)
                        self.assertEqual(quoted_token(call.message, tool), quoted, call.message)

    def test_C2_a_autoriser(self):
        """C2 : chaque commande A5 « à autoriser » donne 0, rien d'écrit."""
        for tool in TOOLS:
            for cwd in CWDS:
                for command in A5_ALLOWED:
                    with self.subTest(tool=tool, cwd=cwd, command=command):
                        call = call_hook(tool, command, cwd)
                        self.assertEqual(call.code, 0, call.message)
                        self.assertEqual(call.output + call.error_output, b"", "rien d'écrit")


class A5Invariant(unittest.TestCase):
    """Invariant A5, entrées tirées avec la graine du projet (``common.random_generator()``)."""

    def test_P_option_de_contenu_ajoutee(self):
        """git <show|diff|log> <options « noms seuls »> [révision], sans « -- » : ajouter une option de contenu (-p, --patch,
        -u, -U<n>) à une place tirée après la sous-commande rend la recherche non nulle et fait refuser le rédacteur
        depuis la racine ; ajouter ensuite « -- <dossier précis> » la rend nulle."""
        dice = common.random_generator()
        for number in range(common.CASE_COUNT):
            subcommand = dice.choice(SUBCOMMANDS)
            options = [dice.choice(NAME_ONLY) for _ in range(dice.randint(1, 2))]
            if subcommand == "log" and dice.random() < 0.3:
                options.append(f"-{dice.randint(1, 9)}")
            following = options + random_revision(dice)
            dice.shuffle(following)
            base = " ".join(["git", subcommand, *following])
            position = dice.randint(0, len(following))
            with_options = " ".join(["git", subcommand, *following[:position], content_option(dice),
                                     *following[position:]])
            with_directory = with_options + " -- " + precise_directory(dice)
            expected = f"git {subcommand}"
            with self.subTest(case=number, base=base, with_options=with_options, with_directory=with_directory):
                self.assertIsNone(guard.implicit_recursive_search(base), "précondition : « noms seuls » seuls")
                self.assertEqual(guard.implicit_recursive_search(with_options), expected)
                for tool in TOOLS:
                    call = call_hook(tool, with_options)
                    self.assertEqual(call.code, 2, call.message)
                    self.assertEqual(quoted_token(call.message, tool), expected, call.message)
                self.assertIsNone(guard.implicit_recursive_search(with_directory))


if __name__ == "__main__":
    unittest.main(verbosity=2)
