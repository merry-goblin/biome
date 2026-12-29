# SPDX-License-Identifier: MIT
"""Nouvelles fonctions de ``guard_paths`` (T0.14, interface E2, « Tables des nouvelles fonctions », critère C9).

``tokens_for_test_writer``, ``implicit_recursive_search``, ``is_short_name``,
``abbreviates`` et ``simple_windows_form`` : fonctions pures, appelées directement.
"""

from __future__ import annotations

import unittest

import common

guard = common.import_tool("guard_paths")


class TestWriterTokens(unittest.TestCase):
    """C9 : ``tokens_for_test_writer``."""

    def test_C9_jetons_du_redacteur(self):
        """C9 : table de l'interface E2 (chaque jeton, y compris celui qui suit un interpréteur ; partie après le premier « : » ; commande vide)."""
        cases = {
            "grep -rn version libs": [("grep", False), ("-rn", False), ("version", False), ("libs", False)],
            "git show HEAD:libs/core/src/x.cpp": [("git", False), ("show", False),
                                                  ("HEAD:libs/core/src/x.cpp", False),
                                                  ("libs/core/src/x.cpp", True)],
            "ctest -R \"^core:\"": [("ctest", False), ("-R", False), ("^core:", False)],
            "a:b:c": [("a:b:c", False), ("b:c", True)],
            "python tools/x.py a": [("python", False), ("tools/x.py", False), ("a", False)],
            "": [],
        }
        for command, expected in cases.items():
            with self.subTest(command=command):
                self.assertEqual(guard.tokens_for_test_writer(command), expected)

    def test_E2_jetons_du_redacteur_decoupage(self):
        """Interface E2 : découpage aux mêmes séparateurs que path_tokens, pas au « \\ »."""
        cases = {
            "cat a\\b;ls|wc": [("cat", False), ("a\\b", False), ("ls", False), ("wc", False)],
            "x=libs (y) `z`": [("x", False), ("libs", False), ("y", False), ("z", False)],
            "  ": [],
            "git show :libs": [("git", False), ("show", False), (":libs", False), ("libs", True)],
        }
        for command, expected in cases.items():
            with self.subTest(command=command):
                self.assertEqual(guard.tokens_for_test_writer(command), expected)


class ImplicitRecursiveSearch(unittest.TestCase):
    """C9 : ``implicit_recursive_search``."""

    def test_C9_recherches_reconnues(self):
        """C9 : git grep, grep -rn, rg, GREP.EXE -r, git log -p, git diff, ls a/b && grep -r x."""
        cases = {
            "git grep version": "git grep",
            "grep -rn x": "grep",
            "rg x": "rg",
            "GREP.EXE -r x": "grep",
            "git log -p": "git log",
            "git diff": "git diff",
            "ls a/b && grep -r x": "grep",
        }
        for command, expected in cases.items():
            with self.subTest(command=command):
                self.assertEqual(guard.implicit_recursive_search(command), expected)

    def test_C9_pas_de_recherche_implicite(self):
        """C9 : grep sans -r, dossier explicite, git log sans -p, options « noms seuls », git status, git grep -- chemin : None."""
        for command in ("grep -n x f.txt", "grep -rn x libs/core/include", "git log --oneline", "git show --stat",
                        "git diff --name-only", "git status", "git grep x -- libs/a"):
            with self.subTest(command=command):
                self.assertIsNone(guard.implicit_recursive_search(command))

    def test_E2_autres_noms_et_options(self):
        """Interface E2 (docstring) : ag, ack, ack-grep, egrep, fgrep, --recursive, -R, show, log --patch, log -u."""
        cases = {
            "ag x": "ag",
            "ack x": "ack",
            "ack-grep x": "ack-grep",
            "egrep -r x": "egrep",
            "fgrep -R x": "fgrep",
            "grep --recursive x": "grep",
            "grep --dereference-recursive x": "grep",
            "git show HEAD": "git show",
            "git log --patch": "git log",
            "git log -u": "git log",
            "rg.exe x": "rg",
            "RG x": "rg",
        }
        for command, expected in cases.items():
            with self.subTest(command=command):
                self.assertEqual(guard.implicit_recursive_search(command), expected)

    def test_E2_premier_segment_et_noms_seuls(self):
        """Interface E2 (docstring) : segments coupés à ; | & ( ) et accent grave ; options « noms seuls » par segment, sauf avec une option de contenu (T0.15, A5)."""
        cases = {
            "git status; git grep x": "git grep",
            "rg x | grep -r y": "rg",
            "(cd a/b) && git diff": "git diff",
            "git diff --stat && git show HEAD": "git show",
            "git diff --numstat": None,
            "git show --name-status HEAD": None,
            "git log -p --shortstat": "git log",
            "echo `git grep x`": "git grep",
            "grep -r x a/b; ls": None,
            "grep --color x": None,
            "git log": None,
            "": None,
        }
        for command, expected in cases.items():
            with self.subTest(command=command):
                self.assertEqual(guard.implicit_recursive_search(command), expected)


class ShortNames(unittest.TestCase):
    """C9 : ``is_short_name`` et ``abbreviates``."""

    def test_C9_est_nom_court_vrai(self):
        """C9 : BIOME~1, PROGRA~1, VERSIO~1.CPP, GITHUB~12, a~1, biome-~1."""
        for segment in ("BIOME~1", "PROGRA~1", "VERSIO~1.CPP", "GITHUB~12", "a~1", "biome-~1"):
            with self.subTest(segment=segment):
                self.assertTrue(guard.is_short_name(segment))

    def test_C9_est_nom_court_faux(self):
        """C9 : biome, ~1, ABCDEFG~1, x~, x~a, x~1.long, HEAD~1:libs (un jeton n'est pas un segment)."""
        for segment in ("biome", "~1", "ABCDEFG~1", "x~", "x~a", "x~1.long", "HEAD~1:libs"):
            with self.subTest(segment=segment):
                self.assertFalse(guard.is_short_name(segment))

    def test_E2_est_nom_court_bornes(self):
        """Interface E2 (docstring) : 1 à 6 caractères avant ~, chiffres, extension de 0 à 3 caractères ; ni ~, ni . avant."""
        for segment in ("ABCDEF~1", "A~123", "X~1.", "X~1.A", "X~1.ABC"):
            with self.subTest(segment=segment, expected=True):
                self.assertTrue(guard.is_short_name(segment))
        for segment in ("A.B~1", "A~B~1", "X~1.ABCD", "X~1.A.B", "", "x/y~1", "x\\y~1"):
            with self.subTest(segment=segment, expected=False):
                self.assertFalse(guard.is_short_name(segment))

    def test_C9_abrege_vrai(self):
        """C9 : (BIOME~1, biome-principal), (PROGRA~1, Program Files), (GITHUB~1, .github), (biome-~1, BIOME-PRINCIPAL)."""
        for short, long in (("BIOME~1", "biome-principal"), ("PROGRA~1", "Program Files"), ("GITHUB~1", ".github"),
                            ("biome-~1", "BIOME-PRINCIPAL")):
            with self.subTest(short=short, long=long):
                self.assertTrue(guard.abbreviates(short, long))

    def test_C9_abrege_faux(self):
        """C9 : (BIOME~1, autre), (biome, biome), (BIOMEX~1, biome)."""
        for short, long in (("BIOME~1", "autre"), ("biome", "biome"), ("BIOMEX~1", "biome")):
            with self.subTest(short=short, long=long):
                self.assertFalse(guard.abbreviates(short, long))


class SimpleWindowsForm(unittest.TestCase):
    """C9 : ``simple_windows_form``."""

    def test_C9_formes_simplifiees(self):
        """C9 : préfixes \\\\?\\, //?/, \\\\.\\, \\\\?\\UNC\\ et partages administratifs."""
        cases = {
            "\\\\?\\C:\\x\\y": "C:\\x\\y",
            "//?/C:/x": "C:/x",
            "\\\\.\\C:\\x": "C:\\x",
            "\\\\?\\UNC\\srv\\part\\x": "\\\\srv\\part\\x",
            "\\\\localhost\\c$\\x\\y": "c:\\x\\y",
            "\\\\?\\UNC\\localhost\\D$\\x": "D:\\x",
            "//h/e$/x": "e:/x",
        }
        for path, expected in cases.items():
            with self.subTest(path=path):
                self.assertEqual(guard.simple_windows_form(path), expected)

    def test_C9_formes_inchangees(self):
        """C9 : partage ordinaire, chemin Windows simple, chemin Linux, chemin relatif : inchangés."""
        for path in ("\\\\srv\\partage\\x", "C:\\x", "/depot/x", "x/y"):
            with self.subTest(path=path):
                self.assertEqual(guard.simple_windows_form(path), path)


if __name__ == "__main__":
    unittest.main(verbosity=2)
