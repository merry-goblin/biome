# SPDX-License-Identifier: MIT
"""Délai des tests d'une brique : ``alife_add_brick(… DELAI_TESTS <secondes>)`` (T0.17, interface D, critère C3).

Les refus sont essayés sans projet (``cmake -P projets/delai/refus.cmake``,
quelques centièmes de seconde par cas). Les délais transmis à Catch2 sont lus
après une seule configuration du projet ``projets/delai``, sans rien compiler.
Comme CMake peut couper les longues lignes, on cherche le code entre crochets
et le nom de la brique séparément, jamais une phrase.
"""

from __future__ import annotations

import re
import unittest

import commun

SCRIPT = commun.project_source("delai") / "refus.cmake"


def codes_found(text: str) -> list[str]:
    return sorted(set(re.findall(r"\[(ALIFE-[A-Z-]+)\]", text)))


class BrickTestTimeout(unittest.TestCase):
    """C3 : 60 secondes par défaut, de 1 à 600 sur demande, refus de toute autre valeur."""

    maxDiff = None

    def check_code(self, arguments: tuple[str, ...], code: str) -> None:
        """alife_add_brick(patiente <arguments>) s'arrête sur ce code, seul, et cite la brique."""
        res = commun.execute([commun.CMAKE, f"-DBIOME_RACINE={commun.ROOT.as_posix()}",
                              "-DESSAI_ARGUMENTS=" + ";".join(arguments), "-P", str(SCRIPT)])
        call = f"alife_add_brick(patiente {' '.join(arguments)})"
        self.assertNotEqual(res.code, 0, f"{call} aurait dû échouer\n" + res.summary())
        self.assertEqual(codes_found(res.all_output), [code], f"{call} : code attendu [{code}], seul\n" + res.summary())
        self.assertRegex(res.all_output, r"\bpatiente\b", f"{call} : le nom de la brique manque\n" + res.summary())

    def test_C3_valeurs_refusees(self):
        """C3 : 0, -5, 1.5, abc, 060, 601, 1000 et le mot-clé sans valeur : ALIFE-DELAI et le nom de la brique, avant
        toute vérification suivante (la brique du script est aussi un doublon)."""
        for value in ("0", "-5", "1.5", "abc", "060", "601", "1000", None):
            with self.subTest(value=value or "(aucune)"):
                self.check_code(("COUCHE", "0", "DELAI_TESTS") + ((value,) if value else ()), "ALIFE-DELAI")

    def test_D_ordre_des_verifications(self):
        """Interface D : les arguments inconnus et la couche sont vérifiés avant le délai, le doublon après."""
        for arguments, code in (
            (("COUCHE", "0"), "ALIFE-DOUBLON"),
            (("COUCHE", "0", "DELAI_TESTS", "60"), "ALIFE-DOUBLON"),
            (("COUCHE", "9", "DELAI_TESTS", "0"), "ALIFE-COUCHE-INVALIDE"),
            (("PRIORITE", "COUCHE", "0", "DELAI_TESTS", "0"), "ALIFE-ARGUMENTS"),
        ):
            with self.subTest(arguments=" ".join(arguments)):
                self.check_code(arguments, code)

    def test_C3_delais_transmis(self):
        """C3 : TIMEOUT 60 sans DELAI_TESTS, 120 avec DELAI_TESTS 120 ; 1 et 600 acceptés ; ENVIRONMENT conservé."""
        build = commun.fresh_directory("delai_brique", "projet")
        res = commun.CMakeProject(commun.project_source("delai"), build).configure()
        self.assertEqual(res.code, 0, "alife_add_brick n'accepte pas DELAI_TESTS 120, 1 ou 600 : "
                         "la configuration a échoué\n" + res.summary())
        properties: dict[str, dict[str, str]] = {}
        for line in (build / "proprietes.txt").read_text(encoding="utf-8").splitlines():
            target, name, value = line.split("|", 2)
            properties.setdefault(target, {})[name] = value
        self.assertEqual({target: values.get("TIMEOUT") for target, values in properties.items()},
                         {"alife_ordinaire_tests": "60", "alife_lente_tests": "120",
                          "alife_minimale_tests": "1", "alife_maximale_tests": "600"},
                         "propriété TIMEOUT transmise à catch_discover_tests pour chaque brique")
        for target, values in properties.items():
            with self.subTest(target=target):
                self.assertRegex(values.get("ENVIRONMENT", "(absente)"), r"^RC_PARAMS=seed=\d+$",
                                 "la graine de RapidCheck n'est plus transmise")


if __name__ == "__main__":
    unittest.main(verbosity=2)
