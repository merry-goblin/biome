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

VALUE = "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
TARGETS = ("essai_executable", "essai_statique")


def values_in(text: str) -> dict[str, str]:
    """Valeurs écrites par le projet : nom (variable ou cible) → valeur entre crochets."""
    return dict(re.findall(r"ESSAI_BIBLIOTHEQUE_C ([\w]+)=\[([^\]\r\n]*)\]", text))


class CRuntimeLibrary(unittest.TestCase):
    """C10 : propriété MSVC_RUNTIME_LIBRARY des cibles créées après include(AlifeOptions)."""

    def configure(self, case: str, definitions: dict[str, str] | None = None) -> dict[str, str]:
        project = commun.CMakeProject(commun.project_source("bibliotheque_c"), commun.fresh_directory("bibliotheque_c", case))
        res = project.configure(definitions)
        self.assertEqual(res.code, 0, "configuration en échec\n" + res.summary())
        found = values_in(res.output)
        for name in ("variable", *TARGETS):
            self.assertIn(name, found, f"ligne ESSAI_BIBLIOTHEQUE_C {name} absente\n" + res.summary())
        return found

    def test_C10_cibles_creees_ensuite(self):
        """C10 : un exécutable et une bibliothèque statique créés après include(AlifeOptions) ont la propriété
        MSVC_RUNTIME_LIBRARY égale à MultiThreaded$<$<CONFIG:Debug>:Debug>DLL."""
        found = self.configure("defaut")
        for target in TARGETS:
            with self.subTest(target=target):
                self.assertEqual(found[target], VALUE)

    def test_C10_valeur_donnee_a_la_configuration_ignoree(self):
        """C10 : même résultat quand la configuration reçoit -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded."""
        found = self.configure("multithreaded", {"CMAKE_MSVC_RUNTIME_LIBRARY": "MultiThreaded"})
        for target in TARGETS:
            with self.subTest(target=target):
                self.assertEqual(found[target], VALUE)

    def test_B2_variable_apres_inclusion(self):
        """Interface B2 : après include(AlifeOptions), la variable CMAKE_MSVC_RUNTIME_LIBRARY vaut
        MultiThreaded$<$<CONFIG:Debug>:Debug>DLL, avec ou sans valeur donnée à la configuration."""
        for case, definitions in (("variable_defaut", None),
                                  ("variable_multithreaded", {"CMAKE_MSVC_RUNTIME_LIBRARY": "MultiThreaded"})):
            with self.subTest(case=case):
                self.assertEqual(self.configure(case, definitions)["variable"], VALUE)


if __name__ == "__main__":
    unittest.main(verbosity=2)
