# SPDX-License-Identifier: MIT
"""Isolement des briques : le ``src/`` d'une brique reste privé (T0.3, interface A, critère C5).

Projet ``projets/isolement`` : ``bas`` possède un en-tête privé
``src/bas_interne.hpp`` ; ``haut`` dépend de ``bas`` ; ``sommet`` dépend de
``haut``. Une inclusion de ``bas_interne.hpp`` par son nom doit faire échouer
la compilation, que l'inclusion vienne d'une brique dépendante, d'une brique
dépendante par transitivité ou des tests de ``bas`` ; le contrôle positif,
où tout inclut l'en-tête public, compile.
"""

from __future__ import annotations

import unittest

import commun

PRIVATE_HEADER = "bas_interne.hpp"


class PrivateSources(unittest.TestCase):
    """Compilation du projet de test selon ce que chaque source inclut."""

    def prepare(self, case: str) -> commun.CMakeProject:
        build = commun.fresh_directory("isolement", case)
        project = commun.CMakeProject(commun.project_source("isolement"), build)
        res = project.configure({"ESSAI_CAS": case})
        self.assertEqual(res.code, 0, "configuration en échec\n" + res.summary())
        return project

    def check_failure(self, case: str, target: str) -> None:
        project = self.prepare(case)
        res = project.compile(target)
        self.assertNotEqual(res.code, 0, f"{target} n'aurait pas dû compiler\n" + res.summary())
        self.assertIn(PRIVATE_HEADER, res.all_output, "la sortie doit citer l'en-tête privé\n" + res.summary())

    def test_C5_controle_positif_en_tete_public(self):
        """C5 : contrôle positif : la même brique qui inclut l'en-tête public compile (tout le projet)."""
        project = self.prepare("public")
        res = project.compile()
        self.assertEqual(res.code, 0, res.summary())

    def test_C5_src_prive_pour_une_brique_dependante(self):
        """C5 : haut, qui dépend de bas, inclut par son nom l'en-tête du src/ de bas : ne compile pas, cite le fichier."""
        self.check_failure("prive_direct", "alife_haut")

    def test_C5_src_prive_par_transitivite(self):
        """Interface A : sommet, qui dépend de bas par transitivité, ne voit pas non plus son src/."""
        self.check_failure("prive_transitif", "alife_sommet")

    def test_C5_src_prive_pour_les_tests_de_la_brique(self):
        """Interface A : les tests de bas voient son include/ et jamais son src/."""
        self.check_failure("prive_tests", "alife_bas_tests")


if __name__ == "__main__":
    unittest.main(verbosity=2)
