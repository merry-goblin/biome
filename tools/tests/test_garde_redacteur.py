# SPDX-License-Identifier: MIT
"""Blocages du rédacteur de tests : ``garde_chemins.py --role redacteur-tests`` (T0.3, interface E,
critère C17).

Le rédacteur ne doit pas lire les sources privées (``libs/*/src/``,
``apps/*/src/``). Racine fictive ``/depot/biome`` (``C:\\depot\\biome`` pour
les écritures Windows).
"""

from __future__ import annotations

import unittest

import commun

guard = commun.import_tool("garde_chemins")
SCRIPT = commun.script("hooks/garde_chemins")
ROLE = "redacteur-tests"
LINUX_ROOT = commun.FAKE_ROOT
WINDOWS_ROOT = commun.FAKE_WINDOWS_ROOT

#: Commandes de référence de l'interface E (racine /depot/biome, sans cwd sauf mention).
REJECTED_COMMANDS = (
    ("cat libs/core/src/version.cpp", None),
    ("grep -rn version libs/core/src", None),
    ("grep -rn version libs/", None),
    ("find libs/core -name \"*.cpp\"", None),
    ("type libs\\core\\src\\version.cpp", None),
    ("grep -r version ./", None),
    ("cat src/version.cpp", "/depot/biome/libs/core"),
)
ALLOWED_COMMANDS = (
    "cmake --build --preset debug",
    "ctest --preset debug -R \"^core:\"",
    "cat libs/core/include/alife/core/version.hpp",
    "grep -rn version libs/core/include",
    "git status",
    "ls build/debug",
)

SOURCE = "libs/core/src/version.cpp"


def source_spellings() -> list[tuple[str, str, str | None]]:
    """Écritures de libs/core/src/version.cpp : (racine, chemin, cwd)."""
    return [
        (LINUX_ROOT, SOURCE, None),
        (LINUX_ROOT, "./" + SOURCE, None),
        (LINUX_ROOT, f"{LINUX_ROOT}/{SOURCE}", None),
        (LINUX_ROOT, SOURCE.replace("/", "\\"), None),
        (LINUX_ROOT, "libs/core/tests/../src/version.cpp", None),
        (LINUX_ROOT, SOURCE.upper(), None),
        (LINUX_ROOT, "Libs/Core/Src/version.cpp", None),
        (LINUX_ROOT, "src/version.cpp", f"{LINUX_ROOT}/libs/core"),
        (LINUX_ROOT, "../src/version.cpp", f"{LINUX_ROOT}/libs/core/tests"),
        (WINDOWS_ROOT, f"{WINDOWS_ROOT}\\libs\\core\\src\\version.cpp", None),
        (WINDOWS_ROOT, "c:/depot/biome/libs/core/src/version.cpp", None),
        (WINDOWS_ROOT, "src\\version.cpp", f"{WINDOWS_ROOT}\\libs\\core"),
        (LINUX_ROOT, "libs/core/src", None),
        (LINUX_ROOT, "apps/headless/src/main.cpp", None),
        (LINUX_ROOT, "libs/spatial/src/detail/grille.hpp", None),
    ]


def call_hook(tool: str, tool_input, root: str = LINUX_ROOT, cwd: str | None = None) -> commun.Call:
    return commun.call_main(guard, ["--role", ROLE, "--racine", root],
                            commun.hook_stdin(tool, tool_input, cwd=cwd))


class TestWriter(unittest.TestCase):
    """C17 : sources privées illisibles pour le rédacteur de tests."""

    def check_rejected(self, call: commun.Call, tool: str) -> None:
        self.assertEqual(call.code, 2, call.message)
        self.assertEqual(call.output, b"")
        self.assertRegex(call.message, rf"^BLOQUE \[{ROLE}\] {tool} ", call.message)

    def check_allowed(self, call: commun.Call) -> None:
        self.assertEqual(call.code, 0, call.message)
        self.assertEqual(call.output + call.error_output, b"")

    def test_C17_commandes_de_reference_refusees(self):
        """C17 : chaque commande « à refuser » de l'interface E donne 2, avec Bash puis PowerShell."""
        for tool in ("Bash", "PowerShell"):
            for command, cwd in REJECTED_COMMANDS:
                with self.subTest(tool=tool, command=command, cwd=cwd):
                    self.check_rejected(call_hook(tool, {"command": command}, LINUX_ROOT, cwd), tool)

    def test_C17_commandes_de_reference_autorisees(self):
        """C17 : chaque commande « à autoriser » de l'interface E donne 0, avec Bash puis PowerShell."""
        for tool in ("Bash", "PowerShell"):
            for command in ALLOWED_COMMANDS:
                with self.subTest(tool=tool, command=command):
                    self.check_allowed(call_hook(tool, {"command": command}))

    def test_C17_lecture_ecriture_sous_src_refusees(self):
        """C17 : Read, Write, Edit (et NotebookEdit) sous libs/core/src/, toutes écritures du chemin : 2."""
        for tool, field in (("Read", "file_path"), ("Write", "file_path"), ("Edit", "file_path"),
                            ("NotebookEdit", "notebook_path")):
            for root, path, cwd in source_spellings():
                with self.subTest(tool=tool, path=path, cwd=cwd):
                    self.check_rejected(call_hook(tool, {field: path}, root, cwd), tool)

    def test_C17_grep_sur_src_ou_un_ancetre_refuse(self):
        """C17 : Grep sur libs/core/src, libs, libs/core, ou sans chemin : 2 (aussi la racine et apps/<x>)."""
        cases = (
            ({"pattern": "x", "path": "libs/core/src"}, None),
            ({"pattern": "x", "path": f"{LINUX_ROOT}/libs/core/src/version.cpp"}, None),
            ({"pattern": "x", "path": "libs"}, None),
            ({"pattern": "x", "path": "libs/core"}, None),
            ({"pattern": "x", "path": "LIBS\\Core"}, None),
            ({"pattern": "x", "path": "apps/headless"}, None),
            ({"pattern": "x", "path": "apps"}, None),
            ({"pattern": "x", "path": "."}, None),
            ({"pattern": "x", "path": LINUX_ROOT}, None),
            ({"pattern": "x"}, None),
            ({"pattern": "x"}, LINUX_ROOT),
            ({"pattern": "x"}, f"{LINUX_ROOT}/libs"),
            ({"pattern": "x"}, f"{LINUX_ROOT}/libs/core/src"),
        )
        for tool_input, cwd in cases:
            with self.subTest(tool_input=tool_input, cwd=cwd):
                self.check_rejected(call_hook("Grep", tool_input, LINUX_ROOT, cwd), "Grep")

    def test_C17_lecture_et_grep_hors_src_autorises(self):
        """C17 : Read ou Grep sur libs/core/include, libs/core/tests, conception : 0 ; Read de libs/srcutil/include/x.hpp : 0."""
        for path in ("libs/core/include", "libs/core/tests", "conception"):
            with self.subTest(tool="Grep", path=path):
                self.check_allowed(call_hook("Grep", {"pattern": "x", "path": path}))
        for path in ("libs/core/include/alife/core/version.hpp", "libs/core/tests/test_version.cpp",
                     "conception/07 Tranches/T0.3 - Garde-fous.md", "libs/srcutil/include/x.hpp",
                     f"{LINUX_ROOT}/libs/core/tests/test_version.cpp", "libs/core/CMakeLists.txt",
                     "libs/core/src_ancien/x.cpp", "/tmp/x.cpp"):
            with self.subTest(tool="Read", path=path):
                self.check_allowed(call_hook("Read", {"file_path": path}))
        with self.subTest(tool="Grep", cwd="libs/core/include"):
            self.check_allowed(call_hook("Grep", {"pattern": "x"}, LINUX_ROOT, f"{LINUX_ROOT}/libs/core/include"))

    def test_E_glob_toujours_autorise(self):
        """Interface E : Glob reste autorisé au rédacteur, même sur un dossier src (il ne livre que des noms)."""
        for tool_input in ({"pattern": "**/*.cpp", "path": "libs/core/src"}, {"pattern": "libs/**/*.cpp"}):
            with self.subTest(tool_input=tool_input):
                self.check_allowed(call_hook("Glob", tool_input))

    def test_C17_processus_reel(self):
        """C17 : le script lancé comme processus refuse la lecture de src et autorise celle de include."""
        for path, expected in ((SOURCE, 2), ("libs/core/include/alife/core/version.hpp", 0)):
            with self.subTest(path=path):
                res = commun.run_python(SCRIPT, "--role", ROLE, "--racine", LINUX_ROOT,
                                        stdin=commun.hook_stdin("Read", {"file_path": f"{LINUX_ROOT}/{path}"}))
                self.assertEqual(res.code, expected, res.summary())
                self.assertEqual(res.output_bytes, b"", res.summary())


class SourceFunctions(unittest.TestCase):
    """``est_source`` et ``est_ancetre_de_sources`` (docstrings de l'interface E)."""

    def test_E_est_source(self):
        """Interface E : vrai sous libs/<x>/src/ et apps/<x>/src/, dossier src compris, casse ignorée."""
        for path in ("libs/core/src", "libs/core/src/version.cpp", "apps/headless/src/a/b.cpp", "LIBS/Core/SRC/x"):
            with self.subTest(path=path):
                self.assertTrue(guard.is_source(path))
        for path in ("libs/core", "libs/srcutil/include/x.hpp", "libs/core/include/src/x.hpp", "src/x.cpp",
                     "libs/core/tests/src/x.cpp", "sandbox/src/x.cpp", ""):
            with self.subTest(path=path):
                self.assertFalse(guard.is_source(path))

    def test_E_est_ancetre_de_sources(self):
        """Interface E : vrai pour la racine, libs, apps, libs/<x>, apps/<x> ; faux sinon."""
        for path in ("", "libs", "apps", "libs/core", "apps/headless", "Libs/Core"):
            with self.subTest(path=path):
                self.assertTrue(guard.is_source_ancestor(path))
        for path in ("conception", "libs/core/include", "libs/core/tests", "libs/core/src", "tools", "build"):
            with self.subTest(path=path):
                self.assertFalse(guard.is_source_ancestor(path))


if __name__ == "__main__":
    unittest.main(verbosity=2)
