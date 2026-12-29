# SPDX-License-Identifier: MIT
"""Délai des tests d'une brique : ``alife_add_brick(… TEST_TIMEOUT <secondes>)`` (T0.17, interface D, critère C3).

Les refus sont essayés sans projet (``cmake -P projects/test_timeout/rejection.cmake``,
quelques centièmes de seconde par cas). Les délais transmis à Catch2 sont lus
après une seule configuration du projet ``projects/test_timeout``, sans rien compiler.
Comme CMake peut couper les longues lignes, on cherche le code entre crochets
et le nom de la brique séparément, jamais une phrase.
"""

from __future__ import annotations

import re
import unittest

import common

SCRIPT = common.project_source("test_timeout") / "rejection.cmake"


def codes_found(text: str) -> list[str]:
    return sorted(set(re.findall(r"\[(ALIFE-[A-Z-]+)\]", text)))


class BrickTestTimeout(unittest.TestCase):
    """C3 : 60 secondes par défaut, de 1 à 600 sur demande, refus de toute autre valeur."""

    maxDiff = None

    def check_code(self, arguments: tuple[str, ...], code: str) -> None:
        """alife_add_brick(patient <arguments>) s'arrête sur ce code, seul, et cite la brique."""
        res = common.execute([common.CMAKE, f"-DBIOME_ROOT={common.ROOT.as_posix()}",
                              "-DTRIAL_ARGUMENTS=" + ";".join(arguments), "-P", str(SCRIPT)])
        call = f"alife_add_brick(patient {' '.join(arguments)})"
        self.assertNotEqual(res.code, 0, f"{call} aurait dû échouer\n" + res.summary())
        self.assertEqual(codes_found(res.all_output), [code], f"{call} : code attendu [{code}], seul\n" + res.summary())
        self.assertRegex(res.all_output, r"\bpatient\b", f"{call} : le nom de la brique manque\n" + res.summary())

    def test_C3_valeurs_refusees(self):
        """C3 : 0, -5, 1.5, abc, 060, 601, 1000 et le mot-clé sans valeur : ALIFE-TEST-TIMEOUT et le nom de la brique,
        avant toute vérification suivante (la brique du script est aussi un doublon)."""
        for value in ("0", "-5", "1.5", "abc", "060", "601", "1000", None):
            with self.subTest(value=value or "(aucune)"):
                self.check_code(("LAYER", "0", "TEST_TIMEOUT") + ((value,) if value else ()), "ALIFE-TEST-TIMEOUT")

    def test_D_ordre_des_verifications(self):
        """Interface D : les arguments inconnus et la couche sont vérifiés avant le délai, le doublon après."""
        for arguments, code in (
            (("LAYER", "0"), "ALIFE-DUPLICATE"),
            (("LAYER", "0", "TEST_TIMEOUT", "60"), "ALIFE-DUPLICATE"),
            (("LAYER", "9", "TEST_TIMEOUT", "0"), "ALIFE-INVALID-LAYER"),
            (("PRIORITY", "LAYER", "0", "TEST_TIMEOUT", "0"), "ALIFE-ARGUMENTS"),
        ):
            with self.subTest(arguments=" ".join(arguments)):
                self.check_code(arguments, code)

    def test_C3_delais_transmis(self):
        """C3 : TIMEOUT 60 sans TEST_TIMEOUT, 120 avec TEST_TIMEOUT 120 ; 1 et 600 acceptés ; ENVIRONMENT conservé."""
        build = common.fresh_directory("delai_brique", "projet")
        res = common.CMakeProject(common.project_source("test_timeout"), build).configure()
        self.assertEqual(res.code, 0, "alife_add_brick n'accepte pas TEST_TIMEOUT 120, 1 ou 600 : "
                         "la configuration a échoué\n" + res.summary())
        properties: dict[str, dict[str, str]] = {}
        for line in (build / "properties.txt").read_text(encoding="utf-8").splitlines():
            target, name, value = line.split("|", 2)
            properties.setdefault(target, {})[name] = value
        self.assertEqual({target: values.get("TIMEOUT") for target, values in properties.items()},
                         {"alife_ordinary_tests": "60", "alife_slow_tests": "120",
                          "alife_minimal_tests": "1", "alife_maximal_tests": "600"},
                         "propriété TIMEOUT transmise à catch_discover_tests pour chaque brique")
        for target, values in properties.items():
            with self.subTest(target=target):
                self.assertRegex(values.get("ENVIRONMENT", "(absente)"), r"^RC_PARAMS=seed=\d+$",
                                 "la graine de RapidCheck n'est plus transmise")


if __name__ == "__main__":
    unittest.main(verbosity=2)
