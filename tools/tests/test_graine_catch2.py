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

DEFAULT_SEED = "20261209"
TEST_A = "hasard:tirages premier cas"
TEST_B = "hasard:tirages second cas"
#: Valeurs refusées à la configuration (C9), et refusées d'après la règle de A3 (vide, zéros de tête au-delà de la borne).
INVALID = ("abc", "-1", "1.5", "0x10", "4294967296", "99999999999999999999999")
INVALID_BY_RULE = ("", "004294967296", "12a")
#: Valeurs acceptées : (valeur donnée, graine normalisée attendue dans « Randomness seeded to: »).
ACCEPTED = (("0", "0"), ("4294967295", "4294967295"), ("0020261209", "20261209"))
ACCEPTED_BY_RULE = (("000", "0"), ("00004294967295", "4294967295"), ("012345", "12345"))

_projects: dict[str, commun.CMakeProject] = {}
_compiled: set[str] = set()
#: Graine donnée à la dernière configuration réussie de la construction ``reglee``.
_set_seed: list[str] = []


def exact_regex(name: str) -> str:
    return "^" + re.escape(name) + "$"


def default_project() -> commun.CMakeProject:
    """Construction sans graine donnée (configurée et compilée une seule fois pour tout le module)."""
    if "defaut" not in _projects:
        p = commun.CMakeProject(commun.project_source("graine_catch2"), commun.fresh_directory("graine_catch2", "defaut"))
        res = p.configure()
        if res.code != 0:
            raise AssertionError("configuration en échec\n" + res.summary())
        _projects["defaut"] = p
    p = _projects["defaut"]
    if "defaut" not in _compiled:
        res = p.compile()
        if res.code != 0:
            raise AssertionError("compilation en échec\n" + res.summary())
        _compiled.add("defaut")
    return p


def project_with_seed(seed: str) -> commun.CMakeProject:
    """Construction ``reglee``, reconfigurée avec ``BIOME_GRAINE_CATCH2=<graine>`` (compilée à la première fois)."""
    if "reglee" not in _projects:
        _projects["reglee"] = commun.CMakeProject(commun.project_source("graine_catch2"),
                                                  commun.fresh_directory("graine_catch2", "reglee"))
    p = _projects["reglee"]
    if _set_seed == [seed]:
        return p
    _set_seed.clear()
    res = p.configure({"BIOME_GRAINE_CATCH2": seed})
    if res.code != 0:
        raise AssertionError(f"configuration avec BIOME_GRAINE_CATCH2={seed!r} en échec\n" + res.summary())
    res = p.compile()
    if res.code != 0:
        raise AssertionError("compilation en échec\n" + res.summary())
    _set_seed.append(seed)
    return p


class Execution:
    """Exécution d'un cas par ctest en mode bavard : graines affichées et valeurs tirées."""

    def __init__(self, p: commun.CMakeProject, test: str) -> None:
        self.result = p.ctest("-V", "-R", exact_regex(test))
        output = self.result.output
        self.seeds = re.findall(r"Randomness seeded to: (\d+)", output)
        self.draws = [int(v) for v in re.findall(r"TIRAGE_[AB] (-?\d+)", output)]
        self.rc_params = re.findall(r"RC_PARAMS=\[([^\]\r\n]*)\]", output)


class Catch2Seed(unittest.TestCase):
    """C7 et C8 : graine par défaut, autre graine."""

    def execute(self, p: commun.CMakeProject, test: str) -> Execution:
        execution = Execution(p, test)
        self.assertEqual(execution.result.code, 0, execution.result.summary())
        self.assertTrue(execution.draws, "aucune valeur tirée écrite\n" + execution.result.summary())
        return execution

    def test_A3_graine_par_defaut_en_cache(self):
        """Interface A3 : BIOME_GRAINE_CATCH2 est une variable de cache (chaîne) qui vaut 20261209 par défaut."""
        cache = default_project().cache()
        self.assertIn("BIOME_GRAINE_CATCH2", cache)
        self.assertEqual(cache["BIOME_GRAINE_CATCH2"], ("STRING", DEFAULT_SEED))

    def test_C7_noms_des_tests_decouverts(self):
        """C7 : les tests découverts s'appellent <brique>:<cas>, avec la graine par défaut comme avec une autre graine."""
        for name, p in (("defaut", default_project), ("12345", lambda: project_with_seed("12345"))):
            with self.subTest(seed=name):
                res = p().ctest("--show-only=json-v1")
                self.assertEqual(res.code, 0, res.summary())
                names = {t["name"] for t in json.loads(res.output)["tests"]}
                self.assertEqual(names, {TEST_A, TEST_B})

    def test_C7_graine_affichee(self):
        """C7 : la sortie de chaque cas (ctest -V), qui réussit, contient « Randomness seeded to: 20261209 »."""
        for test in (TEST_A, TEST_B):
            with self.subTest(test=test):
                execution = self.execute(default_project(), test)
                self.assertEqual(execution.seeds, [DEFAULT_SEED], execution.result.summary())

    def test_C7_memes_valeurs_a_chaque_execution(self):
        """C7 : deux exécutions par ctest donnent les mêmes valeurs tirées, pour chaque cas."""
        for test in (TEST_A, TEST_B):
            with self.subTest(test=test):
                first = self.execute(default_project(), test).draws
                second = self.execute(default_project(), test).draws
                self.assertEqual(first, second)

    def test_A3_graine_de_rapidcheck_inchangee(self):
        """Interface A3 : RC_PARAMS=seed=<BIOME_GRAINE_RAPIDCHECK> ne change pas, quelle que soit la graine de Catch2."""
        for name, p in (("defaut", default_project), ("12345", lambda: project_with_seed("12345"))):
            with self.subTest(seed=name):
                execution = self.execute(p(), TEST_A)
                self.assertTrue(execution.rc_params, execution.result.summary())
                for value in execution.rc_params:
                    self.assertRegex(value, rf"(^|\s)seed={DEFAULT_SEED}(\s|$)")

    def test_C8_autre_graine(self):
        """C8 : avec -DBIOME_GRAINE_CATCH2=12345, la sortie contient « Randomness seeded to: 12345 » et les valeurs
        diffèrent de celles de la graine par défaut ; elles sont stables d'une exécution à l'autre."""
        for test in (TEST_A, TEST_B):
            with self.subTest(test=test):
                default = self.execute(default_project(), test).draws
                other = self.execute(project_with_seed("12345"), test)
                self.assertEqual(other.seeds, ["12345"], other.result.summary())
                self.assertNotEqual(other.draws, default)
                self.assertEqual(self.execute(project_with_seed("12345"), test).draws, other.draws)


class InvalidOrNormalizedSeed(unittest.TestCase):
    """C9 : valeurs refusées à la configuration, valeurs acceptées et graine normalisée."""

    def check_rejected(self, value: str, case: str) -> None:
        p = commun.CMakeProject(commun.project_source("graine_catch2"), commun.fresh_directory("graine_catch2", case))
        res = p.configure({"BIOME_GRAINE_CATCH2": value})
        self.assertNotEqual(res.code, 0, "la configuration aurait dû échouer\n" + res.summary())
        self.assertIn("ALIFE-GRAINE-INVALIDE", res.all_output, res.summary())
        self.assertIn("BIOME_GRAINE_CATCH2", res.all_output, res.summary())

    def check_accepted(self, value: str, normalized: str) -> None:
        p = project_with_seed(value)
        for test in (TEST_A, TEST_B):
            execution = Execution(p, test)
            self.assertEqual(execution.result.code, 0, execution.result.summary())
            self.assertEqual(execution.seeds, [normalized], execution.result.summary())

    def test_C9_valeurs_invalides(self):
        """C9 : abc, -1, 1.5, 0x10, 4294967296, 99999999999999999999999 : configuration en échec, sortie avec
        ALIFE-GRAINE-INVALIDE et BIOME_GRAINE_CATCH2."""
        for index, value in enumerate(INVALID):
            with self.subTest(value=value):
                self.check_rejected(value, f"invalide_{index}")

    def test_A3_valeurs_invalides_selon_la_regle(self):
        """Interface A3 : valeur vide, zéros de tête au-delà de la borne (004294967296), chiffres suivis d'une lettre :
        ce ne sont pas des entiers décimaux de 0 à 4294967295, configuration en échec."""
        for index, value in enumerate(INVALID_BY_RULE):
            with self.subTest(value=value):
                self.check_rejected(value, f"invalide_regle_{index}")

    def test_C9_valeurs_acceptees(self):
        """C9 : 0, 4294967295 et 0020261209 sont acceptés ; les cas réussissent et affichent la graine normalisée
        (0, 4294967295, 20261209)."""
        for value, normalized in ACCEPTED:
            with self.subTest(value=value):
                self.check_accepted(value, normalized)

    def test_A3_valeurs_acceptees_selon_la_regle(self):
        """Interface A3 : 000 (forme normalisée 0) et 00004294967295 (borne avec zéros de tête) sont acceptés ;
        avec 012345, la graine affichée est 12345, pas 5349 (lecture octale)."""
        for value, normalized in ACCEPTED_BY_RULE:
            with self.subTest(value=value):
                self.check_accepted(value, normalized)

    def test_C9_zeros_de_tete_memes_valeurs(self):
        """C9 : avec 0020261209, les tests réussissent, la sortie contient « Randomness seeded to: 20261209 » et les
        valeurs tirées sont celles de la graine par défaut ; avec 012345, « Randomness seeded to: 12345 »."""
        for test in (TEST_A, TEST_B):
            with self.subTest(test=test, seed="0020261209"):
                default = Execution(default_project(), test)
                zeros = Execution(project_with_seed("0020261209"), test)
                self.assertEqual(zeros.result.code, 0, zeros.result.summary())
                self.assertEqual(zeros.seeds, [DEFAULT_SEED], zeros.result.summary())
                self.assertTrue(zeros.draws, zeros.result.summary())
                self.assertEqual(zeros.draws, default.draws)
            with self.subTest(test=test, seed="012345"):
                octal = Execution(project_with_seed("012345"), test)
                self.assertEqual(octal.result.code, 0, octal.result.summary())
                self.assertEqual(octal.seeds, ["12345"], octal.result.summary())
                self.assertNotIn("Randomness seeded to: 5349", octal.result.output)


if __name__ == "__main__":
    unittest.main(verbosity=2)
