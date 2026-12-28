# SPDX-License-Identifier: MIT
"""Blocages lancés comme vrai processus (T0.14, interface E2, critère C10).

Le script ``tools/hooks/garde_chemins.py`` est lancé avec l'interpréteur des
tests, l'entrée JSON sur l'entrée standard, ``--racine`` RL (``/depot/biome``)
ou RW (``C:\\depot\\biome``). La sortie standard doit toujours rester vide.
"""

from __future__ import annotations

import unittest

import commun

SCRIPT = commun.script("hooks/garde_chemins")
LINUX_ROOT = commun.FAKE_ROOT
WINDOWS_ROOT = commun.FAKE_WINDOWS_ROOT

#: (rôle, racine, outil, entrée de l'outil, code attendu).
CASES = (
    ("redacteur-tests", LINUX_ROOT, "Bash", {"command": "grep -rn version libs"}, 2),
    ("redacteur-tests", LINUX_ROOT, "Bash", {"command": "grep -rn version libs/core/include"}, 0),
    ("implementeur", LINUX_ROOT, "Bash", {"command": "python -B tools/verifier_style.py format"}, 0),
    ("implementeur", WINDOWS_ROOT, "Write", {"file_path": "\\\\?\\C:\\depot\\biome\\cmake\\x.cmake", "content": "x"}, 2),
)


class RealProcess(unittest.TestCase):
    """C10 : codes, ligne BLOQUE et sortie standard vide, comme processus."""

    def test_C10_processus_reel(self):
        """C10 : rédacteur grep sur libs → 2 ; sur libs/core/include → 0 ; implémenteur python -B → 0 ; Write \\\\?\\C:\\… → 2."""
        for role, root, tool, tool_input, expected in CASES:
            with self.subTest(role=role, tool=tool, hook_input=tool_input):
                res = commun.run_python(SCRIPT, "--role", role, "--racine", root,
                                        stdin=commun.hook_stdin(tool, tool_input))
                self.assertEqual(res.code, expected, res.summary())
                self.assertEqual(res.output_bytes, b"", "sortie standard non vide\n" + res.summary())
                if expected == 0:
                    self.assertEqual(res.error_bytes, b"", "rien d'écrit\n" + res.summary())
                else:
                    self.assertTrue(res.error_output.startswith(f"BLOQUE [{role}] {tool} "), res.summary())


if __name__ == "__main__":
    unittest.main(verbosity=2)
