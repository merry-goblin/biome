# SPDX-License-Identifier: MIT
"""Graine fixe et affichée de RapidCheck (T0.3, interface A, critères C7 et C8).

Projet ``projects/rapidcheck_seed`` : la brique ``dice`` a deux cas Catch2,
« valeurs generees » (propriété qui écrit chaque valeur tirée, lignes
``VALEUR <n>``) et « propriete en echec ». Les tests ctest attendus s'appellent
``dice:valeurs generees`` et ``dice:propriete en echec``.

Le projet est compilé deux fois : avec la graine par défaut du module, et avec
une autre graine donnée à la configuration. La variable ``RC_PARAMS`` est
retirée de l'environnement des processus lancés.
"""

from __future__ import annotations

import json
import re
import unittest

import common

DEFAULT_SEED = "20261209"
OTHER_SEED = "12345"
VALUES_TEST = "dice:valeurs generees"
FAILING_TEST = "dice:propriete en echec"

_projects: dict[str, common.CMakeProject] = {}
_failures: dict[str, str] = {}


def project(seed: str | None) -> common.CMakeProject:
    """Projet configuré et compilé (une seule fois par graine pour tout le module)."""
    key = seed or "defaut"
    if key in _failures:
        raise AssertionError(_failures[key])
    if key not in _projects:
        build = common.fresh_directory("graine", key)
        p = common.CMakeProject(common.project_source("rapidcheck_seed"), build)
        definitions = {"BIOME_RAPIDCHECK_SEED": seed} if seed else None
        res = p.configure(definitions)
        if res.code == 0:
            build_result = p.compile()
            if build_result.code != 0:
                _failures[key] = "compilation en échec\n" + build_result.summary()
        else:
            _failures[key] = "configuration en échec\n" + res.summary()
        if key in _failures:
            raise AssertionError(_failures[key])
        _projects[key] = p
    return _projects[key]


def exact_regex(name: str) -> str:
    return "^" + re.escape(name) + "$"


def drawn_values(p: common.CMakeProject) -> list[int]:
    res = p.ctest("-V", "-R", exact_regex(VALUES_TEST))
    if res.code != 0:
        raise AssertionError("le test de propriétés qui réussit a échoué\n" + res.summary())
    return [int(v) for v in re.findall(r"VALEUR (-?\d+)", res.output)]


class FixedSeed(unittest.TestCase):
    """Mêmes cas tirés à chaque exécution, graine affichée en cas d'échec."""

    def test_A_graine_par_defaut_en_cache(self):
        """Interface A : BIOME_RAPIDCHECK_SEED est une variable de cache (chaîne) qui vaut 20261209 par défaut."""
        cache = project(None).cache()
        self.assertIn("BIOME_RAPIDCHECK_SEED", cache)
        type_, value = cache["BIOME_RAPIDCHECK_SEED"]
        self.assertEqual(value, DEFAULT_SEED)
        self.assertEqual(type_, "STRING")

    def test_A_un_test_ctest_par_cas_catch2(self):
        """Interface A : chaque cas Catch2 devient un test ctest nommé <brique>:<nom du cas>."""
        res = project(None).ctest("--show-only=json-v1")
        self.assertEqual(res.code, 0, res.summary())
        names = {t["name"] for t in json.loads(res.output)["tests"]}
        self.assertEqual(names, {VALUES_TEST, FAILING_TEST})

    def test_A_variable_RC_PARAMS_des_tests(self):
        """Interface A : les tests de la brique sont exécutés avec RC_PARAMS=seed=<BIOME_RAPIDCHECK_SEED>."""
        for seed in (None, OTHER_SEED):
            with self.subTest(seed=seed):
                res = project(seed).ctest("-V", "-R", exact_regex(VALUES_TEST))
                self.assertEqual(res.code, 0, res.summary())
                match = re.search(r"RC_PARAMS=\[([^\]\r\n]*)\]", res.output)
                self.assertIsNotNone(match, res.summary())
                assert match is not None
                self.assertRegex(match.group(1), rf"(^|\s)seed={seed or DEFAULT_SEED}(\s|$)")

    def test_C7_memes_cas_a_chaque_execution(self):
        """C7 : deux exécutions par ctest produisent la même suite de valeurs, non vide."""
        p = project(None)
        first = drawn_values(p)
        second = drawn_values(p)
        self.assertTrue(first, "aucune valeur écrite par la propriété")
        self.assertEqual(first, second)

    def test_C7_autre_graine_autres_cas(self):
        """C7 : avec une autre BIOME_RAPIDCHECK_SEED à la configuration, la suite diffère."""
        default = drawn_values(project(None))
        other = drawn_values(project(OTHER_SEED))
        self.assertTrue(default)
        self.assertTrue(other)
        self.assertEqual(other, drawn_values(project(OTHER_SEED)),
                         "la suite doit aussi être stable avec l'autre graine")
        self.assertNotEqual(default, other)

    def test_C8_graine_affichee_en_cas_d_echec(self):
        """C8 : un test de propriétés en échec, lancé par ctest, affiche seed=20261209."""
        res = project(None).ctest("--output-on-failure", "-R", exact_regex(FAILING_TEST))
        self.assertNotEqual(res.code, 0, "la propriété en échec aurait dû échouer\n" + res.summary())
        self.assertRegex(res.all_output, r"seed=20261209(?!\d)", res.summary())

    def test_C8_graine_affichee_suit_la_configuration(self):
        """Interface A : avec une autre graine, la sortie de l'échec contient seed=<cette graine>."""
        res = project(OTHER_SEED).ctest("--output-on-failure", "-R", exact_regex(FAILING_TEST))
        self.assertNotEqual(res.code, 0, res.summary())
        self.assertRegex(res.all_output, rf"seed={OTHER_SEED}(?!\d)", res.summary())


if __name__ == "__main__":
    unittest.main(verbosity=2)
