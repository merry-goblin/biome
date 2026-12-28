# SPDX-License-Identifier: MIT
"""Mots nus de l'implémenteur terminés par une fin de segment Windows (T0.15, règle S10, critères C3 et C4).

``jetons_de_chemin`` (fonction pure) et ``garde_chemins.py --role
implementeur`` appelé dans le processus des tests (``main(argv, entree)``),
avec Bash puis PowerShell, racines RL ``/depot/biome`` et RW
``C:\\depot\\biome``. Les tables viennent de la fiche « T0.15 - Dette des
garde-fous », section 1, interface S10 et « Tables de référence des
blocages ». Les cas de T0.3 (``test_E_jetons_de_chemin``) et de T0.14 (C5)
restent vérifiés par leurs propres modules, inchangés.
"""

from __future__ import annotations

import unittest

import commun

guard = commun.import_tool("garde_chemins")
ROLE = "implementeur"
LINUX_ROOT = commun.FAKE_ROOT
WINDOWS_ROOT = commun.FAKE_WINDOWS_ROOT
TOOLS = ("Bash", "PowerShell")
ROOTS = (LINUX_ROOT, WINDOWS_ROOT)

#: Table S10 de ``jetons_de_chemin`` : commande → jetons examinés.
S10_TABLE = {
    "Set-Content vcpkg.json. x": ["vcpkg.json."],
    "Set-Content vcpkg.json::$DATA x": ["vcpkg.json::$DATA"],
    "notepad CMakeLists.txt:$DATA": ["CMakeLists.txt:$DATA"],
    "type X.CMAKE:zone": ["X.CMAKE:zone"],
    "edit .clang-tidy..": [".clang-tidy.."],
    "python -B -c \"open('vcpkg.json.','w')\"": ["vcpkg.json."],
    "Set-Content notes.txt. x": [],
    "ctest -R \"^core:\"": [],
    "git show HEAD~1": [],
    "echo vcpkg.json.bak": [],
}

#: Cas déduits de la règle S10 (forme sans fins : suffixe retiré à partir du premier « : » si ce qui le précède
#: n'est pas vide, puis points et espaces finaux retirés ; casse ignorée).
S10_RULE = {
    "type VCPKG.JSON.": ["VCPKG.JSON."],
    "type vcpkg.json:": ["vcpkg.json:"],
    "type CMakePresets.json.::$DATA": ["CMakePresets.json.::$DATA"],
    "type .clang-format:zone:$DATA": [".clang-format:zone:$DATA"],
    "type vcpkg-configuration.json...": ["vcpkg-configuration.json..."],
    "Set-Content notes.txt::$DATA x": [],
    "Set-Content notes.txt:zone x": [],
    "echo CMakeLists.txt.old": [],
}

#: Blocage S10 « à refuser » : (commande, jeton cité tel qu'écrit).
S10_REJECTED = (
    ("Set-Content vcpkg.json. x", "vcpkg.json."),
    ("Set-Content vcpkg.json::$DATA x", "vcpkg.json::$DATA"),
    ("Set-Content CMakeLists.txt::$DATA x", "CMakeLists.txt::$DATA"),
    ("cat CMakePresets.json.", "CMakePresets.json."),
    ("python -B -c \"open('vcpkg.json.','w')\"", "vcpkg.json."),
)
#: Blocage S10 « à autoriser ».
S10_ALLOWED = (
    "Set-Content notes.txt. x",
    "ctest --preset debug -R \"^core:\"",
    "git show HEAD~1:libs/core/src/version.cpp",
    "python -B tools/check_porte2.py fichiers",
)

#: NOMS_EXAMINES (T0.3) ; « .cmake » est une fin de nom : un nom de base tiré le précède (voir l'invariant).
EXAMINED_NAMES = ("CMakeLists.txt", "CMakePresets.json", "vcpkg.json", "vcpkg-configuration.json", ".clang-format",
                  ".clang-tidy", ".cmake")
LETTERS = "abcdefghijklmnopqrstuvwxyz"


def call_hook(tool: str, command: str, root: str) -> commun.Call:
    return commun.call_main(guard, ["--role", ROLE, "--racine", root],
                            commun.hook_stdin(tool, {"command": command, "description": "essai"}))


def random_name(dice) -> str:
    return "".join(dice.choice(LETTERS) for _ in range(dice.randint(1, 8)))


def random_case(dice, text: str) -> str:
    return "".join(c.upper() if dice.random() < 0.5 else c.lower() for c in text)


def random_ending(dice) -> str:
    """Fin de segment Windows tirée parmi celles de l'invariant S10."""
    kind = dice.randrange(7)
    if kind == 0:
        return "."
    if kind == 1:
        return ".."
    if kind == 2:
        return "::$DATA"
    if kind == 3:
        return ":$DATA"
    if kind == 4:
        return ":" + random_name(dice)
    if kind == 5:
        return f":{random_name(dice)}:$DATA"
    return ".::$DATA"


class S10Function(unittest.TestCase):
    """C3 : ``jetons_de_chemin``."""

    def test_C3_table_S10(self):
        """C3 : chaque entrée de la table S10 (point final, flux NTFS, suffixe nommé, casse, mot ordinaire, HEAD~1)."""
        for command, expected in S10_TABLE.items():
            with self.subTest(command=command):
                self.assertEqual(guard.path_tokens(command), expected)

    def test_S10_regle_forme_sans_fins(self):
        """Interface S10 : autres fins (« : » final, « .::$DATA », « :<nom>:$DATA », points multiples, casse) ; un nom
        ordinaire avec une fin, ou un nom protégé suivi d'une extension, n'est pas examiné."""
        for command, expected in S10_RULE.items():
            with self.subTest(command=command):
                self.assertEqual(guard.path_tokens(command), expected)


class S10Guard(unittest.TestCase):
    """C4 : blocage de l'implémenteur, racines RL et RW, Bash puis PowerShell."""

    def test_C4_a_refuser(self):
        """C4 : chaque commande S10 « à refuser » donne 2 et une seule ligne BLOQUE qui cite le jeton tel qu'écrit."""
        for root in ROOTS:
            for tool in TOOLS:
                for command, token in S10_REJECTED:
                    with self.subTest(root=root, tool=tool, command=command):
                        call = call_hook(tool, command, root)
                        self.assertEqual(call.code, 2, call.message)
                        self.assertEqual(call.output, b"", "rien sur la sortie standard")
                        self.assertEqual(len(call.message.splitlines()), 1, call.message)
                        self.assertTrue(call.message.startswith(f"BLOQUE [{ROLE}] {tool} {token} : "),
                                        call.message)

    def test_C4_a_autoriser(self):
        """C4 : chaque commande S10 « à autoriser » donne 0, rien d'écrit."""
        for root in ROOTS:
            for tool in TOOLS:
                for command in S10_ALLOWED:
                    with self.subTest(root=root, tool=tool, command=command):
                        call = call_hook(tool, command, root)
                        self.assertEqual(call.code, 0, call.message)
                        self.assertEqual(call.output + call.error_output, b"", "rien d'écrit")


class S10Invariant(unittest.TestCase):
    """Invariant S10, entrées tirées avec la graine du projet (``commun.generateur()``)."""

    def test_P_fins_d_un_mot_nu(self):
        """Pour chaque nom de NOMS_EXAMINES (casse tirée) et une fin tirée (., .., ::$DATA, :$DATA, :<nom>,
        :<nom>:$DATA, .::$DATA), le mot nu est examiné et « Set-Content <mot> x » est refusé à l'implémenteur
        (RL et RW, Bash et PowerShell). « .cmake » étant une fin de nom, il est précédé d'un nom de base tiré."""
        dice = commun.random_generator()
        for number in range(commun.CASE_COUNT):
            frozen_name = EXAMINED_NAMES[number % len(EXAMINED_NAMES)]
            if frozen_name == ".cmake":
                frozen_name = random_name(dice) + frozen_name
            word = random_case(dice, frozen_name) + random_ending(dice)
            command = f"Set-Content {word} x"
            with self.subTest(case=number, command=command):
                self.assertEqual(guard.path_tokens(command), [word])
                for root in ROOTS:
                    for tool in TOOLS:
                        call = call_hook(tool, command, root)
                        self.assertEqual(call.code, 2, f"{root} {tool} : {call.message}")


if __name__ == "__main__":
    unittest.main(verbosity=2)
