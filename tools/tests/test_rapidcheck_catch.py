# SPDX-License-Identifier: MIT
"""Intégration Catch2 de RapidCheck absente (T0.14, interface A2, critère C12).

Chaque test configure le projet ``projets/rapidcheck_catch``, où RapidCheck est
représenté par des cibles importées vides (``-DESSAI_RAPIDCHECK``) et où l'on
choisit les briques déclarées (``-DESSAI_BRIQUES`` : dossier ``avec_tests``,
brique ``verifiee`` ; dossier ``sans_tests``, brique ``nue``). Comme CMake peut
couper les longues lignes, on cherche le code entre crochets et le nom de la
brique séparément, jamais une phrase.
"""

from __future__ import annotations

import re
import unittest

import commun

CODE = "ALIFE-RAPIDCHECK-CATCH"


def codes_presents(texte: str) -> set[str]:
    return set(re.findall(r"\[(ALIFE-[A-Z-]+)\]", texte))


class IntegrationCatch2DeRapidCheck(unittest.TestCase):
    """C12 : configuration refusée sans rapidcheck_catch pour une brique qui a des tests."""

    def configurer(self, cas: str, cibles: str, briques: str, tests: str = "ON") -> commun.Resultat:
        build = commun.dossier_neuf("rapidcheck_catch", cas)
        projet = commun.ProjetCMake(commun.projet_source("rapidcheck_catch"), build)
        return projet.configurer({"ESSAI_RAPIDCHECK": cibles, "ESSAI_BRIQUES": briques, "BIOME_BUILD_TESTS": tests})

    def verifier_refus(self, res: commun.Resultat) -> None:
        self.assertNotEqual(res.code, 0, "la configuration aurait dû échouer\n" + res.resume())
        self.assertIn(CODE, res.tout, res.resume())
        self.assertEqual(codes_presents(res.tout), {CODE}, res.resume())
        self.assertRegex(res.tout, r"\bverifiee\b", "le nom de la brique manque\n" + res.resume())

    def verifier_accepte(self, res: commun.Resultat) -> None:
        self.assertEqual(res.code, 0, res.resume())
        self.assertNotIn("ALIFE-", res.tout, res.resume())

    def test_C12_cible_rapidcheck_sans_integration(self):
        """C12 : cible importée rapidcheck sans rapidcheck_catch, brique avec tests : échec, ALIFE-RAPIDCHECK-CATCH et le nom."""
        self.verifier_refus(self.configurer("rapidcheck_seul", "rapidcheck", "avec_tests"))

    def test_C12_cible_avec_espace_de_noms_sans_integration(self):
        """C12 : même résultat avec la seule cible rapidcheck::rapidcheck."""
        self.verifier_refus(self.configurer("espace_de_noms_seul", "rapidcheck::rapidcheck", "avec_tests"))

    def test_C12_brique_sans_tests_non_concernee(self):
        """C12 : dans le même projet, une brique sans tests se configure sans message ALIFE-."""
        self.verifier_accepte(self.configurer("sans_tests", "rapidcheck", "sans_tests"))

    def test_A2_tests_desactives_non_concernes(self):
        """Interface A2 : avec BIOME_BUILD_TESTS faux, la brique qui a des tests n'est pas concernée."""
        self.verifier_accepte(self.configurer("tests_desactives", "rapidcheck", "avec_tests", tests="OFF"))

    def test_A2_controle_positif_integration_presente(self):
        """Interface A2 (contrôle positif) : avec rapidcheck_catch (ou rapidcheck::rapidcheck_catch), la configuration réussit."""
        for cas, cibles in (("integration", "rapidcheck;rapidcheck_catch"),
                            ("integration_espace_de_noms", "rapidcheck::rapidcheck;rapidcheck::rapidcheck_catch")):
            with self.subTest(cibles=cibles):
                self.verifier_accepte(self.configurer(cas, cibles, "sans_tests;avec_tests"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
