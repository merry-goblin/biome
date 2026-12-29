# SPDX-License-Identifier: MIT
"""Intégration Catch2 de RapidCheck absente (T0.14, interface A2, critère C12).

Chaque test configure le projet ``projects/rapidcheck_catch``, où RapidCheck est
représenté par des cibles importées vides (``-DTRIAL_RAPIDCHECK``) et où l'on
choisit les briques déclarées (``-DTRIAL_BRICKS`` : dossier ``with_tests``,
brique ``checked`` ; dossier ``without_tests``, brique ``bare``). Comme CMake peut
couper les longues lignes, on cherche le code entre crochets et le nom de la
brique séparément, jamais une phrase.
"""

from __future__ import annotations

import re
import unittest

import common

CODE = "ALIFE-RAPIDCHECK-CATCH"


def codes_found(text: str) -> set[str]:
    return set(re.findall(r"\[(ALIFE-[A-Z-]+)\]", text))


class RapidCheckCatch2Integration(unittest.TestCase):
    """C12 : configuration refusée sans rapidcheck_catch pour une brique qui a des tests."""

    def configure(self, case: str, targets: str, bricks: str, tests: str = "ON") -> common.Result:
        build = common.fresh_directory("rapidcheck_catch", case)
        project = common.CMakeProject(common.project_source("rapidcheck_catch"), build)
        return project.configure({"TRIAL_RAPIDCHECK": targets, "TRIAL_BRICKS": bricks, "BIOME_BUILD_TESTS": tests})

    def check_rejected(self, res: common.Result) -> None:
        self.assertNotEqual(res.code, 0, "la configuration aurait dû échouer\n" + res.summary())
        self.assertIn(CODE, res.all_output, res.summary())
        self.assertEqual(codes_found(res.all_output), {CODE}, res.summary())
        self.assertRegex(res.all_output, r"\bchecked\b", "le nom de la brique manque\n" + res.summary())

    def check_accepted(self, res: common.Result) -> None:
        self.assertEqual(res.code, 0, res.summary())
        self.assertNotIn("ALIFE-", res.all_output, res.summary())

    def test_C12_cible_rapidcheck_sans_integration(self):
        """C12 : cible importée rapidcheck sans rapidcheck_catch, brique avec tests : échec, ALIFE-RAPIDCHECK-CATCH et le nom."""
        self.check_rejected(self.configure("rapidcheck_seul", "rapidcheck", "with_tests"))

    def test_C12_cible_avec_espace_de_noms_sans_integration(self):
        """C12 : même résultat avec la seule cible rapidcheck::rapidcheck."""
        self.check_rejected(self.configure("espace_de_noms_seul", "rapidcheck::rapidcheck", "with_tests"))

    def test_C12_brique_sans_tests_non_concernee(self):
        """C12 : dans le même projet, une brique sans tests se configure sans message ALIFE-."""
        self.check_accepted(self.configure("without_tests", "rapidcheck", "without_tests"))

    def test_A2_tests_desactives_non_concernes(self):
        """Interface A2 : avec BIOME_BUILD_TESTS faux, la brique qui a des tests n'est pas concernée."""
        self.check_accepted(self.configure("tests_desactives", "rapidcheck", "with_tests", tests="OFF"))

    def test_A2_controle_positif_integration_presente(self):
        """Interface A2 (contrôle positif) : avec rapidcheck_catch (ou rapidcheck::rapidcheck_catch), la configuration réussit."""
        for case, targets in (("integration", "rapidcheck;rapidcheck_catch"),
                              ("integration_espace_de_noms", "rapidcheck::rapidcheck;rapidcheck::rapidcheck_catch")):
            with self.subTest(targets=targets):
                self.check_accepted(self.configure(case, targets, "without_tests;with_tests"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
