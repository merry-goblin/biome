# SPDX-License-Identifier: MIT
"""Blocages de l'implémenteur : ``garde_chemins.py --role implementeur`` (T0.3, interface E,
critères C15 et C16).

Les tables sont appliquées à ``main`` dans le processus des tests (entrée en
octets, sorties capturées), avec la racine fictive ``/depot/biome`` (ou
``C:\\depot\\biome`` pour les écritures Windows) ; quelques cas sont aussi
lancés comme de vrais processus.
"""

from __future__ import annotations

import re
import unittest

import commun

guard = commun.import_tool("garde_chemins")
SCRIPT = commun.script("hooks/garde_chemins")
ROLE = "implementeur"
LINUX_ROOT = commun.FAKE_ROOT
WINDOWS_ROOT = commun.FAKE_WINDOWS_ROOT

#: Chemins gelés (périmètre de l'interface D) que l'implémenteur ne peut pas écrire.
FROZEN = (
    "libs/core/tests/test_version.cpp", "libs/core/bench/b.cpp", "apps/headless/tests/t.cpp",
    "cmake/AlifeBrick.cmake", "CMakeLists.txt", "libs/core/CMakeLists.txt", "libs/x/foo.cmake",
    "CMakePresets.json", "vcpkg.json", "vcpkg-configuration.json", ".clang-format", ".clang-tidy",
    ".github/workflows/ci.yml", ".claude/agents/implementeur.md", "tools/check_porte2.py",
    "tools/tests/test_x.py", "scenarios/p0/particules.toml",
)
#: Chemins libres que l'implémenteur peut écrire.
UNFROZEN = (
    "libs/core/src/version.cpp", "libs/core/src/detail/interne.hpp", "libs/core/include/alife/core/version.hpp",
    "conception/07 Tranches/T0.3 - Garde-fous.md", "conception/x.md", "README.md",
    "scenarios/rapports/p0-2026-12-20.md",
)
WRITE_TOOLS = (("Write", "file_path"), ("Edit", "file_path"), ("NotebookEdit", "notebook_path"))

#: Commandes de référence de l'interface E (racine /depot/biome, sans cwd sauf mention).
REJECTED_COMMANDS = (
    ("sed -i 's/1/2/' libs/core/tests/test_version.cpp", None),
    ("echo x > scenarios/p0/particules.toml", None),
    ("rm -rf libs/core/tests/", None),
    ("git checkout HEAD~1 -- libs/core/tests", None),
    ("cp /tmp/a.cmake cmake/AlifeBrick.cmake", None),
    ("python -c \"open('vcpkg.json','w')\"", None),
    ("notepad CMakePresets.json", None),
    ("type nul > libs\\core\\tests\\t.cpp", None),
    ("git mv .github/workflows/ci.yml ci.old", None),
    ("rm /depot/biome/CMakeLists.txt", None),
    ("echo x > tests/t.cpp", "/depot/biome/libs/core"),
)
ALLOWED_COMMANDS = (
    "cmake --preset debug",
    "cmake --build --preset debug",
    "ctest --preset debug -R \"^core:\"",
    "clang-format -i libs/core/src/version.cpp",
    "git status",
    "git diff --stat",
    "ctest --test-dir build/debug/libs/core",
    "python tools/check_porte2.py fichiers",
    "python tools/verifier_style.py format",
    "cat /tmp/journal.txt",
)


def spellings(relative_path: str) -> list[tuple[str, str, str | None]]:
    """Écritures d'un même chemin du dépôt : (racine, chemin, cwd)."""
    segments = relative_path.split("/")
    backslashed = relative_path.replace("/", "\\")
    variants: list[tuple[str, str, str | None]] = [
        (LINUX_ROOT, relative_path, None),
        (LINUX_ROOT, "./" + relative_path, None),
        (LINUX_ROOT, f"{LINUX_ROOT}/{relative_path}", None),
        (LINUX_ROOT, backslashed, None),
        (LINUX_ROOT, "conception/../" + relative_path, None),
        (LINUX_ROOT, f"{LINUX_ROOT}/libs/../{relative_path}", None),
        (LINUX_ROOT, relative_path.upper(), None),
        (LINUX_ROOT, f"/DEPOT/Biome/{relative_path}", None),
        (WINDOWS_ROOT, f"{WINDOWS_ROOT}\\{backslashed}", None),
        (WINDOWS_ROOT, f"c:/depot/biome/{relative_path}", None),
        (WINDOWS_ROOT, f"C:\\DEPOT\\BIOME\\{backslashed.upper()}", None),
        (WINDOWS_ROOT, f"{WINDOWS_ROOT}\\conception\\..\\{backslashed}", None),
    ]
    if len(segments) > 1:
        rest = "/".join(segments[1:])
        variants += [
            (LINUX_ROOT, rest, f"{LINUX_ROOT}/{segments[0]}"),
            (WINDOWS_ROOT, rest.replace("/", "\\"), f"{WINDOWS_ROOT}\\{segments[0]}"),
            (LINUX_ROOT, "../" + relative_path, f"{LINUX_ROOT}/docs"),
        ]
    else:
        variants.append((LINUX_ROOT, relative_path, LINUX_ROOT))
    return variants


def is_quoted(message: str, raw: str, relative_path: str) -> bool:
    """Le message cite-t-il le chemin, tel que donné ou ramené à la racine (casse et séparateurs ignorés) ?"""
    m = message.replace("\\", "/").lower()
    return raw.replace("\\", "/").lower() in m or relative_path.lower() in m


def call_hook(tool: str, tool_input, root: str = LINUX_ROOT, cwd: str | None = None) -> commun.Call:
    return commun.call_main(guard, ["--role", ROLE, "--racine", root],
                            commun.hook_stdin(tool, tool_input, cwd=cwd))


class ImplementerWrites(unittest.TestCase):
    """C15 : Write, Edit et NotebookEdit vers un chemin gelé sont refusés, quelle que soit l'écriture du chemin."""

    def check_rejected(self, call: commun.Call, tool: str, raw: str, relative_path: str) -> None:
        self.assertEqual(call.code, 2, call.message)
        self.assertEqual(call.output, b"")
        lines = [line for line in call.message.splitlines() if line.strip()]
        self.assertEqual(len(lines), 1, call.message)
        self.assertRegex(lines[0], rf"^BLOQUE \[{ROLE}\] {tool} ", call.message)
        self.assertTrue(is_quoted(lines[0], raw, relative_path), f"le chemin {raw} n'est pas cité : {lines[0]}")

    def test_C15_ecriture_d_un_chemin_gele_refusee(self):
        """C15 : chemin gelé, écrit en relatif, absolu Linux ou Windows, avec « \\ », « .. », autre casse, relatif au cwd : 2 et BLOQUE."""
        for relative_path in FROZEN:
            for tool, field in WRITE_TOOLS:
                for root, path, cwd in spellings(relative_path):
                    with self.subTest(tool=tool, path=path, cwd=cwd):
                        call = call_hook(tool, {field: path, "content": "x"}, root, cwd)
                        self.check_rejected(call, tool, path, relative_path)

    def test_C15_ecriture_d_un_chemin_libre_autorisee(self):
        """C15 : vers libs/core/src/, conception/ et les autres chemins libres, toutes écritures : 0, rien d'écrit."""
        for relative_path in UNFROZEN:
            for tool, field in WRITE_TOOLS:
                for root, path, cwd in spellings(relative_path):
                    with self.subTest(tool=tool, path=path, cwd=cwd):
                        call = call_hook(tool, {field: path, "old_string": "a", "new_string": "b"}, root, cwd)
                        self.assertEqual(call.code, 0, call.message)
                        self.assertEqual(call.output, b"")
                        self.assertEqual(call.error_output, b"")

    def test_E_lecture_et_recherche_autorisees(self):
        """Interface E : Read, Grep et Glob ne sont jamais refusés à l'implémenteur, même sur un chemin gelé."""
        for relative_path in FROZEN:
            for tool, tool_input in (("Read", {"file_path": f"{LINUX_ROOT}/{relative_path}"}),
                                     ("Grep", {"pattern": "x", "path": relative_path}),
                                     ("Glob", {"pattern": "**/*", "path": relative_path})):
                with self.subTest(tool=tool, path=relative_path):
                    call = call_hook(tool, tool_input)
                    self.assertEqual(call.code, 0, call.message)
                    self.assertEqual(call.output + call.error_output, b"")

    def test_E_chemin_hors_du_depot_autorise(self):
        """Interface E : une écriture hors du dépôt est autorisée (Linux et Windows)."""
        for root, path in ((LINUX_ROOT, "/tmp/x.cpp"), (WINDOWS_ROOT, "D:\\autre\\CMakeLists.txt"), (LINUX_ROOT, "../ailleurs/CMakeLists.txt")):
            with self.subTest(path=path):
                call = call_hook("Write", {"file_path": path, "content": "x"}, root)
                self.assertEqual(call.code, 0, call.message)
                self.assertEqual(call.output, b"")


class ImplementerCommands(unittest.TestCase):
    """C16 : commandes shell de l'implémenteur, avec Bash puis PowerShell."""

    def test_C16_commandes_a_refuser(self):
        """C16 : chaque commande « à refuser » de l'interface E donne 2 et une ligne BLOQUE, avec Bash et PowerShell."""
        for tool in ("Bash", "PowerShell"):
            for command, cwd in REJECTED_COMMANDS:
                with self.subTest(tool=tool, command=command, cwd=cwd):
                    call = call_hook(tool, {"command": command, "description": "essai"}, LINUX_ROOT, cwd)
                    self.assertEqual(call.code, 2, call.message)
                    self.assertEqual(call.output, b"")
                    self.assertRegex(call.message, rf"^BLOQUE \[{ROLE}\] {tool} ", call.message)

    def test_C16_commandes_a_autoriser(self):
        """C16 : chaque commande « à autoriser » de l'interface E donne 0, rien d'écrit, avec Bash et PowerShell."""
        for tool in ("Bash", "PowerShell"):
            for command in ALLOWED_COMMANDS:
                with self.subTest(tool=tool, command=command):
                    call = call_hook(tool, {"command": command, "timeout": 120000})
                    self.assertEqual(call.code, 0, call.message)
                    self.assertEqual(call.output + call.error_output, b"")

    def test_C16_processus_reel(self):
        """C16 : le script lancé comme processus donne les mêmes codes (une commande refusée, une autorisée)."""
        for tool in ("Bash", "PowerShell"):
            for command, expected in (("rm -rf libs/core/tests/", 2), ("cmake --build --preset debug", 0)):
                with self.subTest(tool=tool, command=command):
                    res = commun.run_python(SCRIPT, "--role", ROLE, "--racine", LINUX_ROOT,
                                            stdin=commun.hook_stdin(tool, {"command": command}))
                    self.assertEqual(res.code, expected, res.summary())
                    self.assertEqual(res.output_bytes, b"", res.summary())
                    if expected == 2:
                        self.assertTrue(res.error_output.startswith("BLOQUE"), res.summary())
                    else:
                        self.assertEqual(res.error_bytes, b"", res.summary())


class PathTokens(unittest.TestCase):
    """Découpage des commandes en jetons de chemin (interface E, docstring de ``jetons_de_chemin``)."""

    def test_E_jetons_de_chemin(self):
        """Interface E : séparateurs, jeton qui suit l'interpréteur ignoré, jetons examinés (« / », « \\ », noms protégés)."""
        cases = {
            "cat a/b.txt": ["a/b.txt"],
            "echo x>libs/core/tests/t.cpp;ls": ["libs/core/tests/t.cpp"],
            "type nul > libs\\core\\tests\\t.cpp": ["libs\\core\\tests\\t.cpp"],
            "a=b/c": ["b/c"],
            "(cd x/y && ls)|grep z": ["x/y"],
            "echo `cat d/e`": ["d/e"],
            "notepad CMakePresets.json": ["CMakePresets.json"],
            "edit cmakelists.txt X.CMAKE .clang-format .clang-tidy vcpkg.json vcpkg-configuration.json":
                ["cmakelists.txt", "X.CMAKE", ".clang-format", ".clang-tidy", "vcpkg.json", "vcpkg-configuration.json"],
            "python tools/check_porte2.py fichiers": [],
            "python3 tools/x.py a/b": ["a/b"],
            "py tools/x.py": [],
            "PYTHON.EXE tools/x.py": [],
            "git status": [],
            "python -c \"open('vcpkg.json','w')\"": ["vcpkg.json"],
        }
        for command, expected in cases.items():
            with self.subTest(command=command):
                self.assertEqual(guard.path_tokens(command), expected)


if __name__ == "__main__":
    unittest.main(verbosity=2)
