# SPDX-License-Identifier: MIT
"""Implémenteur : options de l'interpréteur Python, règle I1 (T0.14, interface E2, critère C5).

``garde_chemins.py --role implementeur`` dans le processus des tests, racine
fictive ``/depot/biome``, avec Bash puis PowerShell ; ``jetons_de_chemin``
appelée directement.
"""

from __future__ import annotations

import unittest

import commun

garde = commun.importer("garde_chemins")
ROLE = "implementeur"
RL = commun.RACINE_FICTIVE
OUTILS = ("Bash", "PowerShell")

#: Table I1, colonne « à refuser ».
I1_REFUSEES = (
    "python -B -c \"open('vcpkg.json','w')\"",
    "python -Bc \"open('vcpkg.json','w')\"",
    "python -B tools/x.py cmake/AlifeBrick.cmake",
    "python -m json.tool CMakePresets.json",
)

#: Table I1, colonne « à autoriser ».
I1_AUTORISEES = (
    "python -B tools/verifier_style.py format",
    "python -B -u tools/check_porte2.py fichiers",
    "python -I tools/check_porte2.py fichiers",
    "python -X utf8 tools/check_porte2.py fichiers",
    "python3 -OO tools/check_porte2.py fichiers",
    "py -3 tools/verifier_style.py inclusions",
)


def appeler(outil: str, commande: str) -> commun.Appel:
    return commun.appeler_main(garde, ["--role", ROLE, "--racine", RL],
                               commun.entree_hook(outil, {"command": commande}))


class OptionsDeLInterpreteur(unittest.TestCase):
    """C5 : options de l'interpréteur sautées, script ignoré, jetons suivants examinés."""

    def test_C5_commandes_a_refuser(self):
        """C5 : chaque commande I1 « à refuser » donne 2 et une ligne BLOQUE, avec Bash puis PowerShell."""
        for outil in OUTILS:
            for commande in I1_REFUSEES:
                with self.subTest(outil=outil, commande=commande):
                    appel = appeler(outil, commande)
                    self.assertEqual(appel.code, 2, appel.message)
                    self.assertEqual(appel.sortie, b"")
                    self.assertRegex(appel.message, rf"^BLOQUE \[{ROLE}\] {outil} ", appel.message)

    def test_C5_commandes_a_autoriser(self):
        """C5 : chaque commande I1 « à autoriser » donne 0, rien d'écrit, avec Bash puis PowerShell."""
        for outil in OUTILS:
            for commande in I1_AUTORISEES:
                with self.subTest(outil=outil, commande=commande):
                    appel = appeler(outil, commande)
                    self.assertEqual(appel.code, 0, appel.message)
                    self.assertEqual(appel.sortie + appel.erreur, b"")

    def test_C5_jetons_de_chemin_exemples_du_critere(self):
        """C5 : jetons_de_chemin("python -B tools/verifier_style.py format") vaut [] ; avec -B -u … a/b : ["a/b"]."""
        self.assertEqual(garde.jetons_de_chemin("python -B tools/verifier_style.py format"), [])
        self.assertEqual(garde.jetons_de_chemin("python -B -u tools/x.py a/b"), ["a/b"])

    def test_E2_jetons_de_chemin_options_sautees(self):
        """Interface E2 (I1) : options simples, version de py, -W et -X avec leur argument sautés ; script ignoré."""
        cas = {
            "python -OO tools/x.py": [],
            "python -Bu tools/x.py a/b": ["a/b"],
            "python3 -I -E -s tools/x.py a/b": ["a/b"],
            "python -b -d -i -P -q -R -S -v tools/x.py a/b": ["a/b"],
            "py -3.12 tools/x.py a/b": ["a/b"],
            "py -3.12-64 tools/x.py a/b": ["a/b"],
            "python -W ignore tools/x.py a/b": ["a/b"],
            "python -W ignore::DeprecationWarning tools/x.py a/b": ["a/b"],
            "python -X utf8 -B tools/x.py a/b": ["a/b"],
            "python -B -X dev -W error -u tools/x.py a/b c\\d": ["a/b", "c\\d"],
            "PYTHON.EXE -B tools/x.py": [],
        }
        for commande, attendu in cas.items():
            with self.subTest(commande=commande):
                self.assertEqual(garde.jetons_de_chemin(commande), attendu)

    def test_E2_jetons_de_chemin_autre_option_ignoree_seule(self):
        """Interface E2 (I1) : -c, -m, -Bc… sont eux-mêmes le jeton ignoré ; les jetons suivants sont examinés."""
        cas = {
            "python -c \"open('vcpkg.json','w')\"": ["vcpkg.json"],
            "python -Bc \"open('cmake/x','w')\"": ["cmake/x"],
            "python -B -c x a/b": ["a/b"],
            "python -m json.tool CMakePresets.json": ["CMakePresets.json"],
            "python -B -m outil tools/x.py": ["tools/x.py"],
        }
        for commande, attendu in cas.items():
            with self.subTest(commande=commande):
                self.assertEqual(garde.jetons_de_chemin(commande), attendu)


if __name__ == "__main__":
    unittest.main(verbosity=2)
