# SPDX-License-Identifier: MIT
"""Formes de chemin Windows, règles W1 à W3, pour les deux rôles (T0.14, interface E2, critères C6 à C8).

``garde_chemins.py`` appelé dans le processus des tests (``main(argv, raw_input)``).
Racines : RW ``C:\\depot\\biome``, ``C:\\Projets perso\\biome-principal``, sa
forme en noms courts ``C:\\PROJET~1\\BIOME-~1``, et RL ``/depot/biome``.
Traitement textuel : ces chemins n'ont pas besoin d'exister.
"""

from __future__ import annotations

import unittest

import commun

guard = commun.import_tool("garde_chemins")
LINUX_ROOT = commun.FAKE_ROOT
WINDOWS_ROOT = commun.FAKE_WINDOWS_ROOT
SPACED_ROOT = "C:\\Projets perso\\biome-principal"
SHORT_ROOT = "C:\\PROJET~1\\BIOME-~1"

IMPLEMENTER = "implementeur"
TEST_WRITER = "redacteur-tests"

#: Chaque cas : (racine, rôle, outil, valeur du champ examiné, code attendu).
W1 = (
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\?\\C:\\depot\\biome\\cmake\\x.cmake", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\.\\C:\\depot\\biome\\cmake\\x.cmake", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "//?/C:/depot/biome/CMakeLists.txt", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Bash", "type \\\\?\\C:\\depot\\biome\\vcpkg.json", 2),
    (WINDOWS_ROOT, TEST_WRITER, "Read", "\\\\?\\C:\\depot\\biome\\libs\\core\\src\\version.cpp", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\?\\C:\\depot\\biome\\libs\\core\\src\\x.cpp", 0),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\?\\D:\\depot\\biome\\cmake\\x.cmake", 0),
    (WINDOWS_ROOT, TEST_WRITER, "Read", "\\\\?\\C:\\depot\\biome\\libs\\core\\include\\x.hpp", 0),
)

W2 = (
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\localhost\\c$\\depot\\biome\\cmake\\x.cmake", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\127.0.0.1\\C$\\depot\\biome\\CMakeLists.txt", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\MONPC\\c$\\depot\\biome\\.github\\workflows\\ci.yml", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "//localhost/c$/depot/biome/vcpkg.json", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\?\\UNC\\localhost\\c$\\depot\\biome\\cmake\\x.cmake", 2),
    (WINDOWS_ROOT, TEST_WRITER, "Read", "\\\\localhost\\c$\\depot\\biome\\libs\\core\\src\\version.cpp", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\localhost\\d$\\depot\\biome\\cmake\\x.cmake", 0),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\serveur\\partage\\depot\\biome\\cmake\\x.cmake", 0),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "\\\\localhost\\c$\\depot\\biome\\libs\\core\\src\\x.cpp", 0),
)

W3 = (
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "C:\\depot\\BIOME~1\\cmake\\x.cmake", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "C:\\DEPOT~1\\biome\\CMakeLists.txt", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "C:\\depot\\biome\\SCENAR~1\\p0\\x.toml", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "C:\\depot\\biome\\libs\\core\\src\\VERSIO~1.CPP", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Bash", "echo x > C:\\depot\\BIOME~1\\cmake\\x.cmake", 2),
    (WINDOWS_ROOT, TEST_WRITER, "Read", "C:\\depot\\BIOME~1\\libs\\core\\src\\version.cpp", 2),
    (WINDOWS_ROOT, TEST_WRITER, "Read", "C:\\depot\\biome\\libs\\core\\INCLUD~1\\x.hpp", 2),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "C:\\PROGRA~1\\outil\\CMakeLists.txt", 0),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "C:\\depot\\AUTRE~1\\cmake\\x.cmake", 0),
    (WINDOWS_ROOT, TEST_WRITER, "Read", "C:\\depot\\BIOME~1\\libs\\core\\include\\x.hpp", 0),
    (SPACED_ROOT, IMPLEMENTER, "Write", "C:\\PROJET~1\\BIOME-~1\\cmake\\x.cmake", 2),
    (SPACED_ROOT, TEST_WRITER, "Read", "C:\\PROJET~1\\BIOME-~1\\libs\\core\\src\\x.cpp", 2),
    (SPACED_ROOT, IMPLEMENTER, "Write", "C:\\PROJET~1\\BIOME-~1\\libs\\core\\src\\x.cpp", 0),
    (SHORT_ROOT, IMPLEMENTER, "Write", "C:\\Projets perso\\biome-principal\\cmake\\x.cmake", 2),
    (SHORT_ROOT, IMPLEMENTER, "Write", "C:\\Projets perso\\biome-principal\\libs\\core\\src\\x.cpp", 0),
    (LINUX_ROOT, IMPLEMENTER, "Write", "SCENAR~1/p0/x.toml", 2),
    (LINUX_ROOT, TEST_WRITER, "Bash", "git diff HEAD~1 -- libs/core/tests", 0),
)

#: Cas W3 refusés pour la seule raison « nom court dans le dépôt » (règle W3 b) : (racine, rôle, outil, valeur).
W3_SHORT_NAME_ONLY = (
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "C:\\depot\\biome\\SCENAR~1\\p0\\x.toml"),
    (WINDOWS_ROOT, IMPLEMENTER, "Write", "C:\\depot\\biome\\libs\\core\\src\\VERSIO~1.CPP"),
    (WINDOWS_ROOT, TEST_WRITER, "Read", "C:\\depot\\biome\\libs\\core\\INCLUD~1\\x.hpp"),
    (LINUX_ROOT, IMPLEMENTER, "Write", "SCENAR~1/p0/x.toml"),
)


def tool_input_for(tool: str, value: str) -> dict:
    if tool in ("Bash", "PowerShell"):
        return {"command": value}
    if tool == "Write":
        return {"file_path": value, "content": "x"}
    return {"file_path": value}


def call_hook(root: str, role: str, tool: str, value: str) -> commun.Call:
    return commun.call_main(guard, ["--role", role, "--racine", root],
                            commun.hook_stdin(tool, tool_input_for(tool, value)))


def quoted_token(tool: str, value: str) -> str:
    """Chemin cité attendu : le champ tel qu'écrit, ou, pour une commande, son dernier jeton (le chemin)."""
    return value.split(" ")[-1] if tool in ("Bash", "PowerShell") else value


class WindowsForms(unittest.TestCase):
    """C6 à C8 : préfixes, partages administratifs, noms courts."""

    def check(self, cases, must_quote: bool) -> None:
        for root, role, tool, value, expected in cases:
            with self.subTest(root=root, role=role, tool=tool, value=value):
                call = call_hook(root, role, tool, value)
                self.assertEqual(call.code, expected, call.message)
                self.assertEqual(call.output, b"", "rien sur la sortie standard")
                if expected == 0:
                    self.assertEqual(call.error_output, b"", "rien d'écrit")
                    continue
                self.assertRegex(call.message, rf"^BLOQUE \[{role}\] {tool} ", call.message)
                if must_quote:
                    self.assertTrue(call.message.startswith(
                        f"BLOQUE [{role}] {tool} {quoted_token(tool, value)} : "), call.message)

    def test_C6_prefixes(self):
        """C6 (W1) : préfixes \\\\?\\ et \\\\.\\ (aussi avec /) retirés ; la ligne BLOQUE cite le chemin tel qu'écrit."""
        self.check(W1, must_quote=True)

    def test_C7_partages_administratifs(self):
        """C7 (W2) : \\\\<hôte>\\<lettre>$\\… lu comme le lecteur local, quel que soit l'hôte ; autre partage hors du dépôt."""
        self.check(W2, must_quote=False)

    def test_C8_noms_courts(self):
        """C8 (W3) : noms courts reconnus contre la racine (dans les deux sens) ; nom court dans le dépôt refusé."""
        self.check(W3, must_quote=False)

    def test_C8_raison_nom_court(self):
        """C8 (W3 b) : un refus pour nom court dans le dépôt a une raison qui contient « nom court »."""
        for root, role, tool, value in W3_SHORT_NAME_ONLY:
            with self.subTest(root=root, role=role, tool=tool, value=value):
                call = call_hook(root, role, tool, value)
                self.assertEqual(call.code, 2, call.message)
                reason = call.message.split(" : ", 1)[1] if " : " in call.message else ""
                self.assertIn("nom court", reason, call.message)

    def test_E2_nom_court_jeton_nu_admis(self):
        """Interface E2 (W3 b) : un jeton nu de commande (HEAD~1) n'est pas un nom court dans le dépôt, pour les deux rôles."""
        commands = {IMPLEMENTER: ("git diff HEAD~1 -- libs/core/src", "git log --oneline HEAD~12"),
                    TEST_WRITER: ("git diff HEAD~1 -- libs/core/tests", "git log --oneline HEAD~12")}
        for role in (IMPLEMENTER, TEST_WRITER):
            for tool in ("Bash", "PowerShell"):
                for command in commands[role]:
                    with self.subTest(role=role, tool=tool, command=command):
                        call = call_hook(LINUX_ROOT, role, tool, command)
                        self.assertEqual(call.code, 0, call.message)
                        self.assertEqual(call.output + call.error_output, b"")

    def test_E2_nom_court_champs_examines(self):
        """Interface E2 (W3 b) : Edit et NotebookEdit (deux rôles), Grep path (rédacteur), jeton de commande avec « / »."""
        cases = (
            (IMPLEMENTER, "Edit", {"file_path": "C:\\depot\\biome\\conception\\NOTES~1.MD"}),
            (IMPLEMENTER, "NotebookEdit", {"notebook_path": "C:\\depot\\biome\\sandbox\\CARNET~1.IPY"}),
            (TEST_WRITER, "Edit", {"file_path": "C:\\depot\\biome\\libs\\core\\tests\\TEST_V~1.CPP"}),
            (TEST_WRITER, "Grep", {"pattern": "x", "path": "C:\\depot\\biome\\libs\\core\\INCLUD~1"}),
            (IMPLEMENTER, "Bash", {"command": "cat C:\\depot\\biome\\conception\\NOTES~1.MD"}),
            (TEST_WRITER, "PowerShell", {"command": "Get-Content C:/depot/biome/libs/core/TESTS~1/t.cpp"}),
        )
        for role, tool, tool_input in cases:
            with self.subTest(role=role, tool=tool, tool_input=tool_input):
                call = commun.call_main(guard, ["--role", role, "--racine", WINDOWS_ROOT],
                                        commun.hook_stdin(tool, tool_input))
                self.assertEqual(call.code, 2, call.message)
                self.assertIn("nom court", call.message)

    def test_E2_hors_du_depot_avec_nom_court_autorise(self):
        """Interface E2 (W3) : un nom court hors du dépôt ne fait rien refuser (C:\\PROGRA~1, D:\\…, autre dossier)."""
        for role, tool, value in ((IMPLEMENTER, "Write", "C:\\PROGRA~1\\outil\\x.cmake"),
                                  (TEST_WRITER, "Read", "C:\\PROGRA~1\\libs\\core\\src\\x.cpp"),
                                  (IMPLEMENTER, "Write", "D:\\depot\\BIOME~1\\cmake\\x.cmake")):
            with self.subTest(role=role, tool=tool, value=value):
                call = call_hook(WINDOWS_ROOT, role, tool, value)
                self.assertEqual(call.code, 0, call.message)
                self.assertEqual(call.output + call.error_output, b"")


if __name__ == "__main__":
    unittest.main(verbosity=2)
