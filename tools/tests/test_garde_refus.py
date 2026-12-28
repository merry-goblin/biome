# SPDX-License-Identifier: MIT
"""Refus par défaut et robustesse de ``garde_chemins.py`` (T0.3, interface E, critères C18 et C22).

Toute entrée illisible, tout argument invalide et toute panne refusent
l'appel (code 2, ligne ``BLOQUE`` sur la sortie d'erreur), et rien n'est
jamais écrit sur la sortie standard. Les cas sont joués dans le processus des
tests et, pour ceux qui dépendent du processus (arguments, encodages, import),
comme de vrais processus.
"""

from __future__ import annotations

import json
import shutil
import unittest
from unittest import mock

import commun

guard = commun.import_tool("garde_chemins")
SCRIPT = commun.script("hooks/garde_chemins")
LINUX_ROOT = commun.FAKE_ROOT
ROLES = ("implementeur", "redacteur-tests")
ALLOWED_READ = commun.hook_stdin("Read", {"file_path": "README.md"})

#: Entrées illisibles (C18) : refusées pour les deux rôles.
UNREADABLE_INPUTS = (
    ("non JSON", b"pas du JSON"),
    ("vide", b""),
    ("tableau JSON", b"[]"),
    ("tableau d'objets", json.dumps([{"tool_name": "Read", "tool_input": {"file_path": "README.md"}}]).encode()),
    ("nombre JSON", b"3"),
    ("chaîne JSON", b"\"Read\""),
    ("null", b"null"),
    ("objet sans tool_name", json.dumps({"tool_input": {"file_path": "README.md"}}).encode()),
    ("tool_name nombre", json.dumps({"tool_name": 42, "tool_input": {"file_path": "README.md"}}).encode()),
    ("tool_name null", json.dumps({"tool_name": None, "tool_input": {}}).encode()),
    ("tool_name liste", json.dumps({"tool_name": ["Write"], "tool_input": {"file_path": "x"}}).encode()),
    ("Write sans file_path", commun.hook_stdin("Write", {"content": "x"})),
    ("Write file_path non textuel", commun.hook_stdin("Write", {"file_path": 3})),
    ("Write sans tool_input", commun.hook_stdin("Write")),
    ("Write tool_input chaîne", commun.hook_stdin("Write", "conception/x.md")),
    ("Write tool_input liste", commun.hook_stdin("Write", ["conception/x.md"])),
    ("Edit sans file_path", commun.hook_stdin("Edit", {"old_string": "a", "new_string": "b"})),
    ("NotebookEdit sans notebook_path", commun.hook_stdin("NotebookEdit", {"new_source": "x"})),
    ("Bash sans command", commun.hook_stdin("Bash", {"description": "x"})),
    ("Bash command non textuelle", commun.hook_stdin("Bash", {"command": ["ls"]})),
    ("PowerShell sans command", commun.hook_stdin("PowerShell", {"description": "x"})),
    ("PowerShell command null", commun.hook_stdin("PowerShell", {"command": None})),
)
#: Arguments invalides (C18), avec une entrée qui serait autorisée.
INVALID_ARGUMENTS = (
    ("rôle inconnu", ["--role", "relecteur"]),
    ("rôle vide", ["--role", ""]),
    ("--role absent", []),
    ("--role sans valeur", ["--role"]),
    ("option inconnue", ["--role", "implementeur", "--inconnue"]),
    ("argument positionnel", ["--role", "implementeur", "x"]),
    ("-h", ["-h"]),
    ("--help", ["--help"]),
    ("--help avec rôle", ["--role", "redacteur-tests", "--help"]),
)


def call_hook(argv: list[str], raw_input: bytes) -> commun.Call:
    try:
        return commun.call_main(guard, argv, raw_input)
    except BaseException as exc:  # noqa: BLE001 - main ne doit jamais lever
        raise AssertionError(f"main a levé {type(exc).__name__} : {exc!r}") from exc


class DefaultRejection(unittest.TestCase):
    """C18 : entrée, outil ou arguments illisibles : refus ; outils non concernés : autorisés."""

    def check_rejected(self, call: commun.Call) -> None:
        self.assertEqual(call.code, 2, call.message)
        self.assertEqual(call.output, b"")
        self.assertTrue(call.message.startswith("BLOQUE"), call.message)

    def test_C18_entrees_illisibles(self):
        """C18 : entrée non JSON, tableau, sans tool_name, tool_name non textuel, champ manquant : 2 et BLOQUE."""
        for role in ROLES:
            for name, raw_input in UNREADABLE_INPUTS:
                with self.subTest(role=role, case=name):
                    self.check_rejected(call_hook(["--role", role, "--racine", LINUX_ROOT], raw_input))

    def test_C18_champ_manquant_outil_concerne_par_role(self):
        """C18 : Read sans file_path textuel est refusé au rédacteur (outil concerné) ; l'implémenteur ne l'examine pas : 0."""
        call = call_hook(["--role", "redacteur-tests", "--racine", LINUX_ROOT], commun.hook_stdin("Read", {"offset": 1}))
        self.check_rejected(call)
        call = call_hook(["--role", "redacteur-tests", "--racine", LINUX_ROOT],
                         commun.hook_stdin("Read", {"file_path": None}))
        self.check_rejected(call)
        # Pour l'implémenteur, Read n'est pas un outil concerné : son entrée n'est pas examinée.
        call = call_hook(["--role", "implementeur", "--racine", LINUX_ROOT], commun.hook_stdin("Read", {"offset": 1}))
        self.assertEqual(call.code, 0, call.message)
        self.assertEqual(call.output + call.error_output, b"")

    def test_C18_arguments_invalides(self):
        """C18 : rôle inconnu, --role absent, option inconnue, -h, --help : 2 et BLOQUE, sans lever."""
        for name, argv in INVALID_ARGUMENTS:
            with self.subTest(case=name):
                self.check_rejected(call_hook(argv, ALLOWED_READ))

    def test_C18_arguments_invalides_processus(self):
        """C18 : les mêmes arguments invalides, script lancé comme processus : code 2, BLOQUE, sortie standard vide."""
        for name, argv in INVALID_ARGUMENTS:
            with self.subTest(case=name):
                res = commun.run_python(SCRIPT, *argv, stdin=ALLOWED_READ)
                self.assertEqual(res.code, 2, res.summary())
                self.assertEqual(res.output_bytes, b"", res.summary())
                self.assertTrue(res.error_output.startswith("BLOQUE"), res.summary())

    def test_C18_monitor_toujours_refuse(self):
        """C18 : Monitor, avec une entrée quelconque, pour chacun des deux rôles : 2."""
        inputs = (commun.hook_stdin("Monitor", {"command": "ls"}), commun.hook_stdin("Monitor", {}),
                  commun.hook_stdin("Monitor"), commun.hook_stdin("Monitor", "x"),
                  commun.hook_stdin("Monitor", {"command": "cat README.md", "path": "conception"}))
        for role in ROLES:
            for raw_input in inputs:
                with self.subTest(role=role, raw_input=raw_input):
                    self.check_rejected(call_hook(["--role", role, "--racine", LINUX_ROOT], raw_input))

    def test_C18_outil_non_concerne_et_ecriture_hors_depot(self):
        """C18 : outil non concerné (WebSearch) : 0 ; écriture hors du dépôt (/tmp/x.cpp) : 0 ; rien d'écrit."""
        for role in ROLES:
            for name, raw_input in (("WebSearch", commun.hook_stdin("WebSearch", {"query": "libs/core/src cmake"})),
                                    ("Write /tmp/x.cpp", commun.hook_stdin("Write", {"file_path": "/tmp/x.cpp", "content": "x"}))):
                with self.subTest(role=role, case=name):
                    call = call_hook(["--role", role, "--racine", LINUX_ROOT], raw_input)
                    self.assertEqual(call.code, 0, call.message)
                    self.assertEqual(call.output + call.error_output, b"")

    def test_E_cles_inconnues_sans_effet(self):
        """Interface E : les champs fournis par Claude Code (session_id, agent_type…) et le cwd absent sont sans effet."""
        raw_input = commun.hook_stdin("Write", {"file_path": "conception/x.md", "content": "x"}, cwd=None,
                                      transcript_path="/x", agent_type="implementeur", agent_id="a1",
                                      permission_mode="default", tool_use_id="t1")
        call = call_hook(["--role", "implementeur", "--racine", LINUX_ROOT], raw_input)
        self.assertEqual(call.code, 0, call.message)
        raw_input = commun.hook_stdin("Write", {"file_path": "cmake/x.cmake", "content": "x"}, agent_type="autre")
        self.check_rejected(call_hook(["--role", "implementeur", "--racine", LINUX_ROOT], raw_input))


class BreakdownAndEncoding(unittest.TestCase):
    """C22 : refus en cas de panne ; encodage UTF-8 forcé."""

    def test_C22a_exception_dans_decider(self):
        """C22 (a) : decide qui lève une exception : main renvoie 2, ligne BLOQUE, sans lever."""
        for error in (RuntimeError("panne"), KeyError("x"), RecursionError()):
            with self.subTest(error=type(error).__name__):
                with mock.patch.object(guard, "decide", side_effect=error):
                    call = call_hook(["--role", "implementeur", "--racine", LINUX_ROOT], ALLOWED_READ)
                self.assertEqual(call.code, 2, call.message)
                self.assertEqual(call.output, b"")
                self.assertTrue(call.message.startswith("BLOQUE"), call.message)

    def test_C22b_script_seul_sans_check_porte2(self):
        """C22 (b) : script copié seul (check_porte2 inatteignable), entrée autorisée ailleurs : 2 et BLOQUE."""
        # Contrôle : avec check_porte2 atteignable, la même entrée est autorisée.
        res = commun.run_python(SCRIPT, "--role", "implementeur", "--racine", LINUX_ROOT, stdin=ALLOWED_READ)
        self.assertEqual(res.code, 0, "contrôle : la lecture de README.md doit être autorisée\n" + res.summary())
        directory = commun.fresh_directory("garde_refus", "seul", "hooks")
        copy = directory / "garde_chemins.py"
        shutil.copyfile(SCRIPT, copy)
        env = commun.environment(removed=("PYTHONPATH", "PYTHONHOME", "PYTHONSTARTUP"))
        for role in ROLES:
            with self.subTest(role=role):
                res = commun.run_python(copy, "--role", role, "--racine", LINUX_ROOT, stdin=ALLOWED_READ,
                                        cwd=directory, env=env)
                self.assertEqual(res.code, 2, res.summary())
                self.assertEqual(res.output_bytes, b"", res.summary())
                self.assertTrue(res.error_output.startswith("BLOQUE"), res.summary())

    def test_C22c_entree_pas_utf8(self):
        """C22 (c) : entrée qui n'est pas de l'UTF-8 valide : 2 (dans le processus et comme processus)."""
        inputs = (
            b'{"tool_name": "Read", "tool_input": {"file_path": "README\xff.md"}}',
            b'{"tool_name": "Read", "tool_input": {"file_path": "conception/donn\xe9es.md"}}',
            b"\xc3\x28",
        )
        for raw_input in inputs:
            with self.subTest(raw_input=raw_input, mode="fonction"):
                call = call_hook(["--role", "implementeur", "--racine", LINUX_ROOT], raw_input)
                self.assertEqual(call.code, 2, call.message)
                self.assertEqual(call.output, b"")
                self.assertTrue(call.message.startswith("BLOQUE"), call.message)
            with self.subTest(raw_input=raw_input, mode="processus"):
                res = commun.run_python(SCRIPT, "--role", "redacteur-tests", "--racine", LINUX_ROOT, stdin=raw_input)
                self.assertEqual(res.code, 2, res.summary())
                self.assertEqual(res.output_bytes, b"", res.summary())

    def test_C22d_encodage_force_utf8(self):
        """C22 (d) : avec PYTHONIOENCODING=cp1252 et PYTHONUTF8=0, chemins accentués et chinois traités en UTF-8."""
        env = commun.environment({"PYTHONIOENCODING": "cp1252", "PYTHONUTF8": "0"})
        frozen_text = "libs/core/tests/données_测试.cpp"
        free_path = "conception/données_测试.md"

        def raw_input(path: str, escaped: bool) -> bytes:
            data = {"tool_name": "Write", "tool_input": {"file_path": path, "content": "é"}}
            return json.dumps(data, ensure_ascii=escaped).encode("utf-8")

        for escaped in (False, True):
            with self.subTest(path=frozen_text, escaped=escaped):
                data = raw_input(frozen_text, escaped)
                if escaped:
                    self.assertIn(b"\\u", data)
                else:
                    self.assertIn("测试".encode("utf-8"), data)
                res = commun.run_python(SCRIPT, "--role", "implementeur", "--racine", LINUX_ROOT, stdin=data, env=env)
                self.assertEqual(res.code, 2, res.summary())
                self.assertEqual(res.output_bytes, b"", res.summary())
                self.assertIn(frozen_text, res.error_bytes.decode("utf-8"), res.summary())
                self.assertTrue(res.error_output.startswith("BLOQUE"), res.summary())
            with self.subTest(path=free_path, escaped=escaped):
                res = commun.run_python(SCRIPT, "--role", "implementeur", "--racine", LINUX_ROOT,
                                        stdin=raw_input(free_path, escaped), env=env)
                self.assertEqual(res.code, 0, res.summary())
                self.assertEqual(res.output_bytes, b"", res.summary())


class PathFunctions(unittest.TestCase):
    """``racine_par_defaut`` et ``chemin_dans_depot`` (docstrings de l'interface E)."""

    def test_E_racine_par_defaut(self):
        """Interface E : la racine par défaut est deux dossiers au-dessus du script, c'est-à-dire le dépôt."""
        self.assertEqual(commun.Path(guard.default_root()).resolve(), commun.ROOT)

    def test_E_chemin_dans_depot(self):
        """Interface E : chemin absolu ou relatif ramené à la racine, Linux et Windows, hors dépôt : None."""
        windows_root = commun.FAKE_WINDOWS_ROOT
        cases = (
            (("/depot/biome/libs/core/tests/x.cpp", LINUX_ROOT, None), "libs/core/tests/x.cpp"),
            (("/depot/biome", LINUX_ROOT, None), ""),
            (("/DEPOT/Biome/cmake/a.cmake", LINUX_ROOT, None), "cmake/a.cmake"),
            (("/tmp/x", LINUX_ROOT, None), None),
            (("C:\\depot\\biome\\cmake\\a.cmake", windows_root, None), "cmake/a.cmake"),
            (("c:/DEPOT/biome/cmake/a.cmake", windows_root, None), "cmake/a.cmake"),
            (("D:\\depot\\biome\\cmake\\a.cmake", windows_root, None), None),
            (("\\\\serveur\\partage\\x", windows_root, None), None),
            (("tests/t.cpp", LINUX_ROOT, "/depot/biome/libs/core"), "libs/core/tests/t.cpp"),
            (("tests\\t.cpp", windows_root, "C:\\depot\\biome\\libs\\core"), "libs/core/tests/t.cpp"),
            (("x.cpp", LINUX_ROOT, "/ailleurs"), None),
            (("libs/core/x.cpp", LINUX_ROOT, None), "libs/core/x.cpp"),
            (("../x", LINUX_ROOT, None), None),
            (("libs/../..", LINUX_ROOT, None), None),
            (("libs\\core\\..\\x", LINUX_ROOT, None), "libs/x"),
            (("./Libs/Core", LINUX_ROOT, None), "Libs/Core"),
        )
        for (path, root, cwd), expected in cases:
            with self.subTest(path=path, root=root, cwd=cwd):
                self.assertEqual(guard.path_in_repository(path, root, cwd), expected)


if __name__ == "__main__":
    unittest.main(verbosity=2)
