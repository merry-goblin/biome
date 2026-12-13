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

EN_TETE_PRIVE = "bas_interne.hpp"


class SourcesPrivees(unittest.TestCase):
    """Compilation du projet de test selon ce que chaque source inclut."""

    def preparer(self, cas: str) -> commun.ProjetCMake:
        build = commun.dossier_neuf("isolement", cas)
        projet = commun.ProjetCMake(commun.projet_source("isolement"), build)
        res = projet.configurer({"ESSAI_CAS": cas})
        self.assertEqual(res.code, 0, "configuration en échec\n" + res.resume())
        return projet

    def verifier_echec(self, cas: str, cible: str) -> None:
        projet = self.preparer(cas)
        res = projet.compiler(cible)
        self.assertNotEqual(res.code, 0, f"{cible} n'aurait pas dû compiler\n" + res.resume())
        self.assertIn(EN_TETE_PRIVE, res.tout, "la sortie doit citer l'en-tête privé\n" + res.resume())

    def test_C5_controle_positif_en_tete_public(self):
        """C5 : contrôle positif : la même brique qui inclut l'en-tête public compile (tout le projet)."""
        projet = self.preparer("public")
        res = projet.compiler()
        self.assertEqual(res.code, 0, res.resume())

    def test_C5_src_prive_pour_une_brique_dependante(self):
        """C5 : haut, qui dépend de bas, inclut par son nom l'en-tête du src/ de bas : ne compile pas, cite le fichier."""
        self.verifier_echec("prive_direct", "alife_haut")

    def test_C5_src_prive_par_transitivite(self):
        """Interface A : sommet, qui dépend de bas par transitivité, ne voit pas non plus son src/."""
        self.verifier_echec("prive_transitif", "alife_sommet")

    def test_C5_src_prive_pour_les_tests_de_la_brique(self):
        """Interface A : les tests de bas voient son include/ et jamais son src/."""
        self.verifier_echec("prive_tests", "alife_bas_tests")


if __name__ == "__main__":
    unittest.main(verbosity=2)
