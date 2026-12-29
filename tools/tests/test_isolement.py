# SPDX-License-Identifier: MIT
"""Isolement des briques : le ``src/`` d'une brique reste privé (T0.3, interface A, critère C5).

Projet ``projects/isolation`` : ``low`` possède un en-tête privé
``src/low_internal.hpp`` ; ``high`` dépend de ``low`` ; ``top`` dépend de
``high``. Une inclusion de ``low_internal.hpp`` par son nom doit faire échouer
la compilation, que l'inclusion vienne d'une brique dépendante, d'une brique
dépendante par transitivité ou des tests de ``low`` ; le contrôle positif,
où tout inclut l'en-tête public, compile.
"""

from __future__ import annotations

import unittest

import common

PRIVATE_HEADER = "low_internal.hpp"


class PrivateSources(unittest.TestCase):
    """Compilation du projet de test selon ce que chaque source inclut."""

    def prepare(self, case: str) -> common.CMakeProject:
        build = common.fresh_directory("isolement", case)
        project = common.CMakeProject(common.project_source("isolation"), build)
        res = project.configure({"TRIAL_CASE": case})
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
        """C5 : high, qui dépend de low, inclut par son nom l'en-tête du src/ de low : ne compile pas, cite le fichier."""
        self.check_failure("private_direct", "alife_high")

    def test_C5_src_prive_par_transitivite(self):
        """Interface A : top, qui dépend de low par transitivité, ne voit pas non plus son src/."""
        self.check_failure("private_transitive", "alife_top")

    def test_C5_src_prive_pour_les_tests_de_la_brique(self):
        """Interface A : les tests de low voient son include/ et jamais son src/."""
        self.check_failure("private_tests", "alife_low_tests")


if __name__ == "__main__":
    unittest.main(verbosity=2)
