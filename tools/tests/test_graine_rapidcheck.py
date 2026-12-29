# SPDX-License-Identifier: MIT
"""Graine de RapidCheck écrite avec des zéros de tête (T0.15, interface A4, critère C17).

Réutilise le projet ``projects/rapidcheck_seed`` de T0.3 (inchangé) : la brique ``dice``
a deux cas Catch2, « valeurs generees » (propriété qui réussit et écrit
``RC_PARAMS=[…]``) et « propriete en echec » (propriété qui échoue toujours ;
RapidCheck écrit alors ``Using configuration: seed=<graine>``).

- Valeurs refusées : configuration en échec, sortie avec
  ``ALIFE-INVALID-SEED`` et ``BIOME_RAPIDCHECK_SEED`` (une construction
  neuve par valeur, configuration seulement).
- Valeurs acceptées : une construction ``acceptee``, reconfigurée avec
  ``-DBIOME_RAPIDCHECK_SEED=<valeur>`` puis compilée ; les tests reçoivent
  ``RC_PARAMS=seed=<forme normalisée>`` (sans zéros de tête, ``0`` pour une
  valeur faite de zéros), et c'est cette graine que l'échec affiche.

Les comportements sans zéros de tête restent vérifiés par ``test_graine.py``
(T0.3), inchangé. La variable ``RC_PARAMS`` est retirée de l'environnement des
processus lancés (``common.environment``).
"""

from __future__ import annotations

import re
import unittest

import common

VALUES_TEST = "dice:valeurs generees"
FAILING_TEST = "dice:propriete en echec"
#: C17 : valeurs refusées (zéros de tête, au-delà de 2^64 - 1).
REJECTED = ("020000000000000000000", "018446744073709551616", "0000018446744073709551616")
#: C17 : valeurs acceptées → forme normalisée attendue dans RC_PARAMS et dans la sortie de l'échec.
ACCEPTED = (("0012345", "12345"), ("000", "0"), ("018446744073709551615", "18446744073709551615"))

_project: list[common.CMakeProject] = []
_seed: list[str] = []


def exact_regex(name: str) -> str:
    return "^" + re.escape(name) + "$"


def accepted_project(value: str) -> common.CMakeProject:
    """Construction ``acceptee``, reconfigurée avec la valeur donnée (compilée à la première fois)."""
    if not _project:
        _project.append(common.CMakeProject(common.project_source("rapidcheck_seed"),
                                            common.fresh_directory("graine_rapidcheck", "acceptee")))
    p = _project[0]
    if _seed == [value]:
        return p
    _seed.clear()
    res = p.configure({"BIOME_RAPIDCHECK_SEED": value})
    if res.code != 0:
        raise AssertionError(f"configuration avec BIOME_RAPIDCHECK_SEED={value!r} en échec\n" + res.summary())
    res = p.compile()
    if res.code != 0:
        raise AssertionError("compilation en échec\n" + res.summary())
    _seed.append(value)
    return p


class RapidCheckSeedLeadingZeros(unittest.TestCase):
    """C17 : bornes jugées sur la forme normalisée ; graine transmise et affichée sans zéros de tête."""

    def test_C17_valeurs_refusees(self):
        """C17 : 020000000000000000000, 018446744073709551616 et 0000018446744073709551616 (au-delà de 2^64 - 1, écrits
        avec des zéros de tête) : configuration en échec, sortie avec ALIFE-INVALID-SEED et BIOME_RAPIDCHECK_SEED."""
        for index, value in enumerate(REJECTED):
            with self.subTest(value=value):
                p = common.CMakeProject(common.project_source("rapidcheck_seed"),
                                        common.fresh_directory("graine_rapidcheck", f"refusee_{index}"))
                res = p.configure({"BIOME_RAPIDCHECK_SEED": value})
                self.assertNotEqual(res.code, 0, "la configuration aurait dû échouer\n" + res.summary())
                self.assertIn("ALIFE-INVALID-SEED", res.all_output, res.summary())
                self.assertIn("BIOME_RAPIDCHECK_SEED", res.all_output, res.summary())

    def test_C17_valeurs_acceptees_graine_transmise(self):
        """C17 et interface A4 : 0012345, 000 et 018446744073709551615 sont acceptés ; les tests de la brique reçoivent
        RC_PARAMS=seed=12345, seed=0 et seed=18446744073709551615 (forme normalisée), et la propriété qui réussit
        réussit."""
        for value, normalized in ACCEPTED:
            with self.subTest(value=value):
                res = accepted_project(value).ctest("-V", "-R", exact_regex(VALUES_TEST))
                self.assertEqual(res.code, 0, res.summary())
                found = re.search(r"RC_PARAMS=\[([^\]\r\n]*)\]", res.output)
                self.assertIsNotNone(found, res.summary())
                assert found is not None
                self.assertRegex(found.group(1), rf"(^|\s)seed={normalized}(\s|$)", res.summary())

    def test_C17_graine_affichee_sans_zeros_de_tete(self):
        """C17 : avec 0012345, la sortie de la propriété en échec contient seed=12345 ; avec 000, seed=0 (jamais la
        valeur écrite avec ses zéros de tête)."""
        for value, normalized in ACCEPTED[:2]:
            with self.subTest(value=value):
                res = accepted_project(value).ctest("--output-on-failure", "-R", exact_regex(FAILING_TEST))
                self.assertNotEqual(res.code, 0, "la propriété en échec aurait dû échouer\n" + res.summary())
                self.assertRegex(res.all_output, rf"seed={normalized}(?!\d)", res.summary())
                self.assertNotIn(f"seed={value}", res.all_output, res.summary())


if __name__ == "__main__":
    unittest.main(verbosity=2)
