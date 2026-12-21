# SPDX-License-Identifier: MIT
"""Graine de RapidCheck écrite avec des zéros de tête (T0.15, interface A4, critère C17).

Réutilise le projet ``projets/graine`` de T0.3 (inchangé) : la brique ``alea``
a deux cas Catch2, « valeurs generees » (propriété qui réussit et écrit
``RC_PARAMS=[…]``) et « propriete en echec » (propriété qui échoue toujours ;
RapidCheck écrit alors ``Using configuration: seed=<graine>``).

- Valeurs refusées : configuration en échec, sortie avec
  ``ALIFE-GRAINE-INVALIDE`` et ``BIOME_GRAINE_RAPIDCHECK`` (une construction
  neuve par valeur, configuration seulement).
- Valeurs acceptées : une construction ``acceptee``, reconfigurée avec
  ``-DBIOME_GRAINE_RAPIDCHECK=<valeur>`` puis compilée ; les tests reçoivent
  ``RC_PARAMS=seed=<forme normalisée>`` (sans zéros de tête, ``0`` pour une
  valeur faite de zéros), et c'est cette graine que l'échec affiche.

Les comportements sans zéros de tête restent vérifiés par ``test_graine.py``
(T0.3), inchangé. La variable ``RC_PARAMS`` est retirée de l'environnement des
processus lancés (``commun.environnement``).
"""

from __future__ import annotations

import re
import unittest

import commun

TEST_VALEURS = "alea:valeurs generees"
TEST_ECHEC = "alea:propriete en echec"
#: C17 : valeurs refusées (zéros de tête, au-delà de 2^64 - 1).
REFUSEES = ("020000000000000000000", "018446744073709551616", "0000018446744073709551616")
#: C17 : valeurs acceptées → forme normalisée attendue dans RC_PARAMS et dans la sortie de l'échec.
ACCEPTEES = (("0012345", "12345"), ("000", "0"), ("018446744073709551615", "18446744073709551615"))

_projet: list[commun.ProjetCMake] = []
_graine: list[str] = []


def regex_exacte(nom: str) -> str:
    return "^" + re.escape(nom) + "$"


def projet_accepte(valeur: str) -> commun.ProjetCMake:
    """Construction ``acceptee``, reconfigurée avec la valeur donnée (compilée à la première fois)."""
    if not _projet:
        _projet.append(commun.ProjetCMake(commun.projet_source("graine"),
                                          commun.dossier_neuf("graine_rapidcheck", "acceptee")))
    p = _projet[0]
    if _graine == [valeur]:
        return p
    _graine.clear()
    res = p.configurer({"BIOME_GRAINE_RAPIDCHECK": valeur})
    if res.code != 0:
        raise AssertionError(f"configuration avec BIOME_GRAINE_RAPIDCHECK={valeur!r} en échec\n" + res.resume())
    res = p.compiler()
    if res.code != 0:
        raise AssertionError("compilation en échec\n" + res.resume())
    _graine.append(valeur)
    return p


class GraineRapidCheckZerosDeTete(unittest.TestCase):
    """C17 : bornes jugées sur la forme normalisée ; graine transmise et affichée sans zéros de tête."""

    def test_C17_valeurs_refusees(self):
        """C17 : 020000000000000000000, 018446744073709551616 et 0000018446744073709551616 (au-delà de 2^64 - 1, écrits
        avec des zéros de tête) : configuration en échec, sortie avec ALIFE-GRAINE-INVALIDE et BIOME_GRAINE_RAPIDCHECK."""
        for indice, valeur in enumerate(REFUSEES):
            with self.subTest(valeur=valeur):
                p = commun.ProjetCMake(commun.projet_source("graine"),
                                       commun.dossier_neuf("graine_rapidcheck", f"refusee_{indice}"))
                res = p.configurer({"BIOME_GRAINE_RAPIDCHECK": valeur})
                self.assertNotEqual(res.code, 0, "la configuration aurait dû échouer\n" + res.resume())
                self.assertIn("ALIFE-GRAINE-INVALIDE", res.tout, res.resume())
                self.assertIn("BIOME_GRAINE_RAPIDCHECK", res.tout, res.resume())

    def test_C17_valeurs_acceptees_graine_transmise(self):
        """C17 et interface A4 : 0012345, 000 et 018446744073709551615 sont acceptés ; les tests de la brique reçoivent
        RC_PARAMS=seed=12345, seed=0 et seed=18446744073709551615 (forme normalisée), et la propriété qui réussit
        réussit."""
        for valeur, normalisee in ACCEPTEES:
            with self.subTest(valeur=valeur):
                res = projet_accepte(valeur).ctest("-V", "-R", regex_exacte(TEST_VALEURS))
                self.assertEqual(res.code, 0, res.resume())
                trouve = re.search(r"RC_PARAMS=\[([^\]\r\n]*)\]", res.sortie)
                self.assertIsNotNone(trouve, res.resume())
                assert trouve is not None
                self.assertRegex(trouve.group(1), rf"(^|\s)seed={normalisee}(\s|$)", res.resume())

    def test_C17_graine_affichee_sans_zeros_de_tete(self):
        """C17 : avec 0012345, la sortie de la propriété en échec contient seed=12345 ; avec 000, seed=0 (jamais la
        valeur écrite avec ses zéros de tête)."""
        for valeur, normalisee in ACCEPTEES[:2]:
            with self.subTest(valeur=valeur):
                res = projet_accepte(valeur).ctest("--output-on-failure", "-R", regex_exacte(TEST_ECHEC))
                self.assertNotEqual(res.code, 0, "la propriété en échec aurait dû échouer\n" + res.resume())
                self.assertRegex(res.tout, rf"seed={normalisee}(?!\d)", res.resume())
                self.assertNotIn(f"seed={valeur}", res.tout, res.resume())


if __name__ == "__main__":
    unittest.main(verbosity=2)
