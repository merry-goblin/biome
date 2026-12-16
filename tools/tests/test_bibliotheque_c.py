# SPDX-License-Identifier: MIT
"""Bibliothèque C de Windows fixée explicitement (T0.15, interface B2, critère C10 ; ADR-0043).

Projet ``projets/bibliotheque_c`` : après ``include(AlifeOptions)``, un
exécutable et une bibliothèque statique ; le projet écrit, à la configuration,
la variable ``CMAKE_MSVC_RUNTIME_LIBRARY`` et la propriété
``MSVC_RUNTIME_LIBRARY`` de chaque cible (lignes ``ESSAI_BIBLIOTHEQUE_C
<nom>=[<valeur>]``). Seule la configuration est lancée ; sur toutes les
plateformes (la propriété est posée quel que soit le compilateur, fiche
« Catch2, CMake et MSVC - questions de T0.15 », RC4).
"""

from __future__ import annotations

import re
import unittest

import commun

VALEUR = "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
CIBLES = ("essai_executable", "essai_statique")


def valeurs(texte: str) -> dict[str, str]:
    """Valeurs écrites par le projet : nom (variable ou cible) → valeur entre crochets."""
    return dict(re.findall(r"ESSAI_BIBLIOTHEQUE_C ([\w]+)=\[([^\]\r\n]*)\]", texte))


class BibliothequeC(unittest.TestCase):
    """C10 : propriété MSVC_RUNTIME_LIBRARY des cibles créées après include(AlifeOptions)."""

    def configurer(self, cas: str, definitions: dict[str, str] | None = None) -> dict[str, str]:
        projet = commun.ProjetCMake(commun.projet_source("bibliotheque_c"), commun.dossier_neuf("bibliotheque_c", cas))
        res = projet.configurer(definitions)
        self.assertEqual(res.code, 0, "configuration en échec\n" + res.resume())
        trouvees = valeurs(res.sortie)
        for nom in ("variable", *CIBLES):
            self.assertIn(nom, trouvees, f"ligne ESSAI_BIBLIOTHEQUE_C {nom} absente\n" + res.resume())
        return trouvees

    def test_C10_cibles_creees_ensuite(self):
        """C10 : un exécutable et une bibliothèque statique créés après include(AlifeOptions) ont la propriété
        MSVC_RUNTIME_LIBRARY égale à MultiThreaded$<$<CONFIG:Debug>:Debug>DLL."""
        trouvees = self.configurer("defaut")
        for cible in CIBLES:
            with self.subTest(cible=cible):
                self.assertEqual(trouvees[cible], VALEUR)

    def test_C10_valeur_donnee_a_la_configuration_ignoree(self):
        """C10 : même résultat quand la configuration reçoit -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded."""
        trouvees = self.configurer("multithreaded", {"CMAKE_MSVC_RUNTIME_LIBRARY": "MultiThreaded"})
        for cible in CIBLES:
            with self.subTest(cible=cible):
                self.assertEqual(trouvees[cible], VALEUR)

    def test_B2_variable_apres_inclusion(self):
        """Interface B2 : après include(AlifeOptions), la variable CMAKE_MSVC_RUNTIME_LIBRARY vaut
        MultiThreaded$<$<CONFIG:Debug>:Debug>DLL, avec ou sans valeur donnée à la configuration."""
        for cas, definitions in (("variable_defaut", None),
                                 ("variable_multithreaded", {"CMAKE_MSVC_RUNTIME_LIBRARY": "MultiThreaded"})):
            with self.subTest(cas=cas):
                self.assertEqual(self.configurer(cas, definitions)["variable"], VALEUR)


if __name__ == "__main__":
    unittest.main(verbosity=2)
