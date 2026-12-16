# SPDX-License-Identifier: MIT
"""Graine interne de Catch2 fixée, réglable et affichée (T0.15, interface A3, critères C7 à C9).

Projet ``projets/graine_catch2`` : la brique ``hasard`` a deux cas Catch2,
« tirages premier cas » (lignes ``TIRAGE_A <n>`` et ``RC_PARAMS=[…]``) et
« tirages second cas » (lignes ``TIRAGE_B <n>``), qui écrivent les valeurs d'un
générateur aléatoire de Catch2. Les tests ctest attendus s'appellent
``hasard:tirages premier cas`` et ``hasard:tirages second cas``.

Deux constructions : ``defaut`` (aucune graine donnée à la configuration) et
``reglee`` (reconfigurée avec ``-DBIOME_GRAINE_CATCH2=<graine>`` avant chaque
exécution ; même exécutable). Les valeurs tirées ne sont jamais figées : elles
se comparent entre exécutions (elles diffèrent d'une version de Catch2 à
l'autre, fiche « Catch2, CMake et MSVC - questions de T0.15 », RC1 e). La ligne
``Randomness seeded to:`` n'est visible qu'avec ctest en mode bavard (``-V``).
"""

from __future__ import annotations

import json
import re
import unittest

import commun

GRAINE_PAR_DEFAUT = "20261209"
TEST_A = "hasard:tirages premier cas"
TEST_B = "hasard:tirages second cas"
#: Valeurs refusées à la configuration (C9), et refusées d'après la règle de A3 (vide, zéros de tête au-delà de la borne).
INVALIDES = ("abc", "-1", "1.5", "0x10", "4294967296", "99999999999999999999999")
INVALIDES_REGLE = ("", "004294967296", "12a")
#: Valeurs acceptées : (valeur donnée, graine normalisée attendue dans « Randomness seeded to: »).
ACCEPTEES = (("0", "0"), ("4294967295", "4294967295"), ("0020261209", "20261209"))
ACCEPTEES_REGLE = (("000", "0"), ("00004294967295", "4294967295"), ("012345", "12345"))

_projets: dict[str, commun.ProjetCMake] = {}
_compiles: set[str] = set()
#: Graine donnée à la dernière configuration réussie de la construction ``reglee``.
_graine_reglee: list[str] = []


def regex_exacte(nom: str) -> str:
    return "^" + re.escape(nom) + "$"


def projet_defaut() -> commun.ProjetCMake:
    """Construction sans graine donnée (configurée et compilée une seule fois pour tout le module)."""
    if "defaut" not in _projets:
        p = commun.ProjetCMake(commun.projet_source("graine_catch2"), commun.dossier_neuf("graine_catch2", "defaut"))
        res = p.configurer()
        if res.code != 0:
            raise AssertionError("configuration en échec\n" + res.resume())
        _projets["defaut"] = p
    p = _projets["defaut"]
    if "defaut" not in _compiles:
        res = p.compiler()
        if res.code != 0:
            raise AssertionError("compilation en échec\n" + res.resume())
        _compiles.add("defaut")
    return p


def projet_reglee(graine: str) -> commun.ProjetCMake:
    """Construction ``reglee``, reconfigurée avec ``BIOME_GRAINE_CATCH2=<graine>`` (compilée à la première fois)."""
    if "reglee" not in _projets:
        _projets["reglee"] = commun.ProjetCMake(commun.projet_source("graine_catch2"),
                                                commun.dossier_neuf("graine_catch2", "reglee"))
    p = _projets["reglee"]
    if _graine_reglee == [graine]:
        return p
    _graine_reglee.clear()
    res = p.configurer({"BIOME_GRAINE_CATCH2": graine})
    if res.code != 0:
        raise AssertionError(f"configuration avec BIOME_GRAINE_CATCH2={graine!r} en échec\n" + res.resume())
    res = p.compiler()
    if res.code != 0:
        raise AssertionError("compilation en échec\n" + res.resume())
    _graine_reglee.append(graine)
    return p


class Execution:
    """Exécution d'un cas par ctest en mode bavard : graines affichées et valeurs tirées."""

    def __init__(self, p: commun.ProjetCMake, test: str) -> None:
        self.resultat = p.ctest("-V", "-R", regex_exacte(test))
        sortie = self.resultat.sortie
        self.graines = re.findall(r"Randomness seeded to: (\d+)", sortie)
        self.tirages = [int(v) for v in re.findall(r"TIRAGE_[AB] (-?\d+)", sortie)]
        self.rc_params = re.findall(r"RC_PARAMS=\[([^\]\r\n]*)\]", sortie)


class GraineCatch2(unittest.TestCase):
    """C7 et C8 : graine par défaut, autre graine."""

    def executer(self, p: commun.ProjetCMake, test: str) -> Execution:
        execution = Execution(p, test)
        self.assertEqual(execution.resultat.code, 0, execution.resultat.resume())
        self.assertTrue(execution.tirages, "aucune valeur tirée écrite\n" + execution.resultat.resume())
        return execution

    def test_A3_graine_par_defaut_en_cache(self):
        """Interface A3 : BIOME_GRAINE_CATCH2 est une variable de cache (chaîne) qui vaut 20261209 par défaut."""
        cache = projet_defaut().cache()
        self.assertIn("BIOME_GRAINE_CATCH2", cache)
        self.assertEqual(cache["BIOME_GRAINE_CATCH2"], ("STRING", GRAINE_PAR_DEFAUT))

    def test_C7_noms_des_tests_decouverts(self):
        """C7 : les tests découverts s'appellent <brique>:<cas>, avec la graine par défaut comme avec une autre graine."""
        for nom, p in (("defaut", projet_defaut), ("12345", lambda: projet_reglee("12345"))):
            with self.subTest(graine=nom):
                res = p().ctest("--show-only=json-v1")
                self.assertEqual(res.code, 0, res.resume())
                noms = {t["name"] for t in json.loads(res.sortie)["tests"]}
                self.assertEqual(noms, {TEST_A, TEST_B})

    def test_C7_graine_affichee(self):
        """C7 : la sortie de chaque cas (ctest -V), qui réussit, contient « Randomness seeded to: 20261209 »."""
        for test in (TEST_A, TEST_B):
            with self.subTest(test=test):
                execution = self.executer(projet_defaut(), test)
                self.assertEqual(execution.graines, [GRAINE_PAR_DEFAUT], execution.resultat.resume())

    def test_C7_memes_valeurs_a_chaque_execution(self):
        """C7 : deux exécutions par ctest donnent les mêmes valeurs tirées, pour chaque cas."""
        for test in (TEST_A, TEST_B):
            with self.subTest(test=test):
                premiere = self.executer(projet_defaut(), test).tirages
                seconde = self.executer(projet_defaut(), test).tirages
                self.assertEqual(premiere, seconde)

    def test_A3_graine_de_rapidcheck_inchangee(self):
        """Interface A3 : RC_PARAMS=seed=<BIOME_GRAINE_RAPIDCHECK> ne change pas, quelle que soit la graine de Catch2."""
        for nom, p in (("defaut", projet_defaut), ("12345", lambda: projet_reglee("12345"))):
            with self.subTest(graine=nom):
                execution = self.executer(p(), TEST_A)
                self.assertTrue(execution.rc_params, execution.resultat.resume())
                for valeur in execution.rc_params:
                    self.assertRegex(valeur, rf"(^|\s)seed={GRAINE_PAR_DEFAUT}(\s|$)")

    def test_C8_autre_graine(self):
        """C8 : avec -DBIOME_GRAINE_CATCH2=12345, la sortie contient « Randomness seeded to: 12345 » et les valeurs
        diffèrent de celles de la graine par défaut ; elles sont stables d'une exécution à l'autre."""
        for test in (TEST_A, TEST_B):
            with self.subTest(test=test):
                defaut = self.executer(projet_defaut(), test).tirages
                autre = self.executer(projet_reglee("12345"), test)
                self.assertEqual(autre.graines, ["12345"], autre.resultat.resume())
                self.assertNotEqual(autre.tirages, defaut)
                self.assertEqual(self.executer(projet_reglee("12345"), test).tirages, autre.tirages)


class GraineInvalideOuNormalisee(unittest.TestCase):
    """C9 : valeurs refusées à la configuration, valeurs acceptées et graine normalisée."""

    def verifier_refus(self, valeur: str, cas: str) -> None:
        p = commun.ProjetCMake(commun.projet_source("graine_catch2"), commun.dossier_neuf("graine_catch2", cas))
        res = p.configurer({"BIOME_GRAINE_CATCH2": valeur})
        self.assertNotEqual(res.code, 0, "la configuration aurait dû échouer\n" + res.resume())
        self.assertIn("ALIFE-GRAINE-INVALIDE", res.tout, res.resume())
        self.assertIn("BIOME_GRAINE_CATCH2", res.tout, res.resume())

    def verifier_accepte(self, valeur: str, normalisee: str) -> None:
        p = projet_reglee(valeur)
        for test in (TEST_A, TEST_B):
            execution = Execution(p, test)
            self.assertEqual(execution.resultat.code, 0, execution.resultat.resume())
            self.assertEqual(execution.graines, [normalisee], execution.resultat.resume())

    def test_C9_valeurs_invalides(self):
        """C9 : abc, -1, 1.5, 0x10, 4294967296, 99999999999999999999999 : configuration en échec, sortie avec
        ALIFE-GRAINE-INVALIDE et BIOME_GRAINE_CATCH2."""
        for indice, valeur in enumerate(INVALIDES):
            with self.subTest(valeur=valeur):
                self.verifier_refus(valeur, f"invalide_{indice}")

    def test_A3_valeurs_invalides_selon_la_regle(self):
        """Interface A3 : valeur vide, zéros de tête au-delà de la borne (004294967296), chiffres suivis d'une lettre :
        ce ne sont pas des entiers décimaux de 0 à 4294967295, configuration en échec."""
        for indice, valeur in enumerate(INVALIDES_REGLE):
            with self.subTest(valeur=valeur):
                self.verifier_refus(valeur, f"invalide_regle_{indice}")

    def test_C9_valeurs_acceptees(self):
        """C9 : 0, 4294967295 et 0020261209 sont acceptés ; les cas réussissent et affichent la graine normalisée
        (0, 4294967295, 20261209)."""
        for valeur, normalisee in ACCEPTEES:
            with self.subTest(valeur=valeur):
                self.verifier_accepte(valeur, normalisee)

    def test_A3_valeurs_acceptees_selon_la_regle(self):
        """Interface A3 : 000 (forme normalisée 0) et 00004294967295 (borne avec zéros de tête) sont acceptés ;
        avec 012345, la graine affichée est 12345, pas 5349 (lecture octale)."""
        for valeur, normalisee in ACCEPTEES_REGLE:
            with self.subTest(valeur=valeur):
                self.verifier_accepte(valeur, normalisee)

    def test_C9_zeros_de_tete_memes_valeurs(self):
        """C9 : avec 0020261209, les tests réussissent, la sortie contient « Randomness seeded to: 20261209 » et les
        valeurs tirées sont celles de la graine par défaut ; avec 012345, « Randomness seeded to: 12345 »."""
        for test in (TEST_A, TEST_B):
            with self.subTest(test=test, graine="0020261209"):
                defaut = Execution(projet_defaut(), test)
                zeros = Execution(projet_reglee("0020261209"), test)
                self.assertEqual(zeros.resultat.code, 0, zeros.resultat.resume())
                self.assertEqual(zeros.graines, [GRAINE_PAR_DEFAUT], zeros.resultat.resume())
                self.assertTrue(zeros.tirages, zeros.resultat.resume())
                self.assertEqual(zeros.tirages, defaut.tirages)
            with self.subTest(test=test, graine="012345"):
                octal = Execution(projet_reglee("012345"), test)
                self.assertEqual(octal.resultat.code, 0, octal.resultat.resume())
                self.assertEqual(octal.graines, ["12345"], octal.resultat.resume())
                self.assertNotIn("Randomness seeded to: 5349", octal.resultat.sortie)


if __name__ == "__main__":
    unittest.main(verbosity=2)
