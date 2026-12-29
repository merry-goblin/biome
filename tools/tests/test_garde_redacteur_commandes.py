# SPDX-License-Identifier: MIT
"""Commandes du rédacteur de tests : règles R1 à R3 (T0.14, interface E2, critères C1 à C4).

``garde_chemins.py --role redacteur-tests``, appelé dans le processus des tests
(``main(argv, raw_input)``), avec Bash puis PowerShell. Racine fictive
``/depot/biome`` (RL), sans ``cwd`` sauf mention ; les tables viennent de la
fiche « T0.14 - Ajustements des agents », section 1, « Tables de référence ».

Quand plusieurs règles refusent la même commande (par exemple
``grep -rn version libs`` : R1 pour ``libs``, R3 pour ``grep``), la
spécification ne dit pas laquelle est citée : chaque cas donne donc
l'ensemble des citations admises, toutes « en cause » selon la spécification.
"""

from __future__ import annotations

import re
import unittest

import commun

guard = commun.import_tool("garde_chemins")
ROLE = "redacteur-tests"
LINUX_ROOT = commun.FAKE_ROOT
TOOLS = ("Bash", "PowerShell")

#: R1 « à refuser » : (commande, cwd, citations admises).
R1_REJECTED = (
    ("grep -rn version libs", None, {"libs", "grep"}),
    ("grep -rn version apps", None, {"apps", "grep"}),
    ("grep -rn version .", None, {".", "grep"}),
    ("ls libs", None, {"libs"}),
    ("find . -name \"*.hpp\"", None, {"."}),
    ("python libs/core/src/outil.py", None, {"libs/core/src/outil.py"}),
    ("grep -rn version ..", f"{LINUX_ROOT}/libs/core/tests", {".."}),
    # Depuis libs, chaque jeton nu désigne libs/<x>, un ancêtre de sources : tous sont en cause.
    ("grep -rn version core", f"{LINUX_ROOT}/libs", {"grep", "-rn", "version", "core"}),
)

#: R2 « à refuser » : (commande, cwd).
R2_REJECTED = (
    ("git show HEAD:libs/core/src/version.cpp", None),
    ("git show HEAD~1:apps/headless/src/main.cpp", None),
    ("git cat-file -p main:libs/core/src/version.cpp", None),
    ("git show HEAD:libs", None),
    ("git show HEAD:./src/version.cpp", f"{LINUX_ROOT}/libs/core"),
)

#: R2 « à refuser » où seule R2 refuse : le jeton entier est cité (interface E2, « Citation »).
R2_QUOTED = (
    ("git show HEAD:libs/core/src/version.cpp", None, "HEAD:libs/core/src/version.cpp"),
    ("git show HEAD~1:apps/headless/src/main.cpp", None, "HEAD~1:apps/headless/src/main.cpp"),
    ("git cat-file -p main:libs/core/src/version.cpp", None, "main:libs/core/src/version.cpp"),
    ("git show HEAD:./src/version.cpp", f"{LINUX_ROOT}/libs/core", "HEAD:./src/version.cpp"),
)

#: R3 « à refuser » : (commande, cwd, citations admises). Le nom de la recherche est cité ;
#: depuis libs, R1 refuse aussi chaque jeton nu (voir l'en-tête du module).
R3_REJECTED = (
    ("git grep version", None, {"git grep"}),
    ("git grep -n version", f"{LINUX_ROOT}/libs", {"git grep", "git", "grep", "-n", "version"}),
    ("grep -r version", None, {"grep"}),
    ("grep -Rn version", None, {"grep"}),
    ("grep --recursive version", None, {"grep"}),
    ("rg version", None, {"rg"}),
    ("git show HEAD", None, {"git show"}),
    ("git diff main", None, {"git diff"}),
    ("git log -p", None, {"git log"}),
    ("ls build/debug && grep -rn version", None, {"grep"}),
    ("grep -rn version", f"{LINUX_ROOT}/libs/core", {"grep"}),
)

#: C4 « à autoriser » : (commande, cwd).
C4_ALLOWED = (
    ("grep -rn version libs/core/include", None),
    ("grep -rn version libs/core/tests", None),
    ("grep -rn version ./include", f"{LINUX_ROOT}/libs/core"),
    ("grep -rn version", f"{LINUX_ROOT}/libs/core/tests"),
    ("rg version libs/core/tests", None),
    ("git grep version -- libs/core/include", None),
    ("git show HEAD:libs/core/include/alife/core/version.hpp", None),
    ("git diff --stat", None),
    ("git diff -- libs/core/tests", None),
    ("git diff HEAD~1 -- libs/core/tests", None),
    ("git show --stat HEAD", None),
    ("git log --oneline -5", None),
    ("git status", None),
    ("grep -rn src libs/core/include", None),
    ("grep -c version libs/core/include/alife/core/version.hpp", None),
    ("ctest --preset debug -R \"^core:\"", None),
    ("cmake --build --preset debug", None),
    ("python -B tools/tests/test_garde_redacteur.py", None),
)


def call_hook(tool: str, command: str, cwd: str | None = None) -> commun.Call:
    return commun.call_main(guard, ["--role", ROLE, "--racine", LINUX_ROOT],
                            commun.hook_stdin(tool, {"command": command}, cwd=cwd))


def quoted_token(message: str, tool: str) -> str | None:
    """Texte cité dans la ligne ``BLOQUE [redacteur-tests] <outil> <cité> : <raison>``."""
    first_line = message.splitlines()[0] if message else ""
    found = re.match(rf"^BLOQUE \[{re.escape(ROLE)}\] {re.escape(tool)} (.*?) : ", first_line)
    return found.group(1) if found else None


class TestWriterCommands(unittest.TestCase):
    """C1 à C4 : commandes Bash et PowerShell du rédacteur de tests."""

    def check_rejected(self, call: commun.Call, tool: str) -> str | None:
        self.assertEqual(call.code, 2, call.message)
        self.assertEqual(call.output, b"", "rien sur la sortie standard")
        self.assertRegex(call.message, rf"^BLOQUE \[{ROLE}\] {tool} ", call.message)
        self.assertEqual(len(call.message.splitlines()), 1, "une seule ligne BLOQUE\n" + call.message)
        return quoted_token(call.message, tool)

    def check_allowed(self, call: commun.Call) -> None:
        self.assertEqual(call.code, 0, call.message)
        self.assertEqual(call.output + call.error_output, b"", "rien d'écrit")

    def test_C1_jetons_nus_refuses(self):
        """C1 (R1) : chaque commande « à refuser » donne 2 et une ligne BLOQUE qui cite le jeton en cause."""
        for tool in TOOLS:
            for command, cwd, allowed_quotes in R1_REJECTED:
                with self.subTest(tool=tool, command=command, cwd=cwd):
                    quoted = self.check_rejected(call_hook(tool, command, cwd), tool)
                    self.assertIn(quoted, allowed_quotes, f"citation inattendue : {quoted!r}")

    def test_C2_revision_chemin_refuses(self):
        """C2 (R2) : chaque commande <révision>:<chemin> « à refuser » donne 2."""
        for tool in TOOLS:
            for command, cwd in R2_REJECTED:
                with self.subTest(tool=tool, command=command, cwd=cwd):
                    self.check_rejected(call_hook(tool, command, cwd), tool)

    def test_C2_revision_chemin_public_autorise(self):
        """C2 (R2) : git show HEAD:libs/core/include/alife/core/version.hpp donne 0, rien d'écrit."""
        for tool in TOOLS:
            with self.subTest(tool=tool):
                self.check_allowed(call_hook(tool, "git show HEAD:libs/core/include/alife/core/version.hpp"))

    def test_E2_revision_chemin_jeton_entier_cite(self):
        """Interface E2 (citation) : pour R2, la ligne BLOQUE cite le jeton entier, tel qu'écrit."""
        for tool in TOOLS:
            for command, cwd, token in R2_QUOTED:
                with self.subTest(tool=tool, command=command, cwd=cwd):
                    self.assertEqual(self.check_rejected(call_hook(tool, command, cwd), tool), token)

    def test_E2_revision_chemin_partie_vide_ignoree(self):
        """Interface E2 (R2) : une partie vide après « : » est ignorée (^core:, HEAD: suivi d'un chemin public)."""
        for tool in TOOLS:
            for command in ("ctest --preset debug -R \"^core:\"", "ctest -R ^core: --preset debug"):
                with self.subTest(tool=tool, command=command):
                    self.check_allowed(call_hook(tool, command))

    def test_E2_revision_chemin_depuis_la_racine_et_le_cwd(self):
        """Interface E2 (R2) : la partie après « : » est ramenée depuis la racine ET depuis le cwd."""
        for tool in TOOLS:
            # Depuis la racine : libs/core/src/x.cpp ; depuis le cwd (libs/core/include) : chemin public.
            with self.subTest(tool=tool, meaning="racine"):
                self.check_rejected(call_hook(tool, "git show HEAD:libs/core/src/x.cpp -- ./alife",
                                              f"{LINUX_ROOT}/libs/core/include"), tool)
            # Depuis le cwd seulement : ./src/x.cpp sous libs/core.
            with self.subTest(tool=tool, meaning="cwd"):
                self.check_rejected(call_hook(tool, "git show HEAD:./src/x.cpp", f"{LINUX_ROOT}/libs/core"), tool)
            # Ni l'un ni l'autre : chemin public depuis les deux.
            with self.subTest(tool=tool, meaning="aucun"):
                self.check_allowed(call_hook(tool, "git show HEAD:./alife/core/version.hpp",
                                             f"{LINUX_ROOT}/libs/core/include"))

    def test_C3_recherche_recursive_implicite_refusee(self):
        """C3 (R3) : chaque commande « à refuser » donne 2, et la ligne BLOQUE cite le nom de la recherche."""
        for tool in TOOLS:
            for command, cwd, allowed_quotes in R3_REJECTED:
                with self.subTest(tool=tool, command=command, cwd=cwd):
                    quoted = self.check_rejected(call_hook(tool, command, cwd), tool)
                    self.assertIn(quoted, allowed_quotes, f"citation inattendue : {quoted!r}")

    def test_C4_travail_normal_autorise(self):
        """C4 : chaque commande de la ligne C4 donne 0, rien d'écrit, avec Bash puis PowerShell."""
        for tool in TOOLS:
            for command, cwd in C4_ALLOWED:
                with self.subTest(tool=tool, command=command, cwd=cwd):
                    self.check_allowed(call_hook(tool, command, cwd))

    def test_E2_jeton_apres_interpreteur_examine(self):
        """Interface E2 (R1) : le jeton qui suit un interpréteur est examiné pour le rédacteur (pas pour l'implémenteur)."""
        for tool in TOOLS:
            for command in ("python3 apps/headless/src/main.py", "py -3 libs/core/src/x.py", "python libs"):
                with self.subTest(tool=tool, command=command):
                    self.check_rejected(call_hook(tool, command), tool)


if __name__ == "__main__":
    unittest.main(verbosity=2)
