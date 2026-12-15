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
RL = commun.RACINE_FICTIVE
RW = commun.RACINE_FICTIVE_WINDOWS

#: (rôle, racine, outil, entrée de l'outil, code attendu).
CAS = (
    ("redacteur-tests", RL, "Bash", {"command": "grep -rn version libs"}, 2),
    ("redacteur-tests", RL, "Bash", {"command": "grep -rn version libs/core/include"}, 0),
    ("implementeur", RL, "Bash", {"command": "python -B tools/verifier_style.py format"}, 0),
    ("implementeur", RW, "Write", {"file_path": "\\\\?\\C:\\depot\\biome\\cmake\\x.cmake", "content": "x"}, 2),
)


class ProcessusReel(unittest.TestCase):
    """C10 : codes, ligne BLOQUE et sortie standard vide, comme processus."""

    def test_C10_processus_reel(self):
        """C10 : rédacteur grep sur libs → 2 ; sur libs/core/include → 0 ; implémenteur python -B → 0 ; Write \\\\?\\C:\\… → 2."""
        for role, racine, outil, entree_outil, attendu in CAS:
            with self.subTest(role=role, outil=outil, entree=entree_outil):
                res = commun.lancer_python(SCRIPT, "--role", role, "--racine", racine,
                                           entree=commun.entree_hook(outil, entree_outil))
                self.assertEqual(res.code, attendu, res.resume())
                self.assertEqual(res.sortie_octets, b"", "sortie standard non vide\n" + res.resume())
                if attendu == 0:
                    self.assertEqual(res.erreur_octets, b"", "rien d'écrit\n" + res.resume())
                else:
                    self.assertTrue(res.erreur.startswith(f"BLOQUE [{role}] {outil} "), res.resume())


if __name__ == "__main__":
    unittest.main(verbosity=2)
