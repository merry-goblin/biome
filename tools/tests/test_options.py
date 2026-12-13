# SPDX-License-Identifier: MIT
"""Options de compilation sur tout le projet (T0.3, interface B, critère C6).

Projet ``projets/options`` configuré avec une requête de l'API fichier de
CMake (``codemodel-v2``) ; on lit, pour chaque cible, les fragments de ses
commandes de compilation et d'édition de liens. Aucune compilation n'est
nécessaire.
"""

from __future__ import annotations

import json
import unittest
from pathlib import Path

import commun

#: Options obligatoires (interface B), sans -Werror ni /WX.
OBLIGATOIRES_CLANG = (
    "-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wfloat-conversion",
    "-Wdouble-promotion", "-Wshadow", "-ffp-contract=off", "-fno-fast-math",
)
OBLIGATOIRES_MSVC = (
    "/W4", "/permissive-", "/utf-8", "/Zc:__cplusplus", "/fp:precise",
    "/w14242", "/w14254", "/w14826",
)
#: Options interdites, jamais présentes (interface B).
INTERDITES = (
    "-ffast-math", "-Ofast", "-funsafe-math-optimizations", "-ffp-contract=fast",
    "-ffp-contract=on", "/fp:fast", "/fp:contract",
)
#: Cibles qui doivent avoir des commandes de compilation C++.
CIBLES_COMPILEES = ("alife_calcul", "alife_calcul_tests", "consommateur", "autonome")
#: Cibles qui ont une édition de liens (exécutables).
CIBLES_LIEES = ("alife_calcul_tests", "consommateur")


def obligatoires() -> tuple[str, ...]:
    return OBLIGATOIRES_MSVC if commun.est_msvc() else OBLIGATOIRES_CLANG


def option_werror() -> str:
    return "/WX" if commun.est_msvc() else "-Werror"


def jetons(fragments: list[dict]) -> list[str]:
    resultat: list[str] = []
    for fragment in fragments:
        resultat.extend(str(fragment.get("fragment", "")).split())
    return resultat


class ModeleCMake:
    """Lecture de la réponse ``codemodel-v2`` de l'API fichier."""

    def __init__(self, build: Path) -> None:
        reponse = build / ".cmake" / "api" / "v1" / "reply"
        index = sorted(reponse.glob("index-*.json"))
        if not index:
            raise AssertionError(f"aucune réponse de l'API fichier dans {reponse}")
        donnees = json.loads(index[-1].read_text(encoding="utf-8"))
        fichier = next(o["jsonFile"] for o in donnees["objects"] if o["kind"] == "codemodel")
        modele = json.loads((reponse / fichier).read_text(encoding="utf-8"))
        # cibles[(configuration, nom)] = description JSON de la cible
        self.cibles: dict[tuple[str, str], dict] = {}
        for configuration in modele["configurations"]:
            for cible in configuration["targets"]:
                description = json.loads((reponse / cible["jsonFile"]).read_text(encoding="utf-8"))
                self.cibles[(configuration["name"], cible["name"])] = description

    def compilation(self, configuration: str, nom: str) -> list[list[str]]:
        """Jetons de chaque groupe de compilation C++ de la cible."""
        description = self.cibles[(configuration, nom)]
        return [jetons(groupe.get("compileCommandFragments", []))
                for groupe in description.get("compileGroups", []) if groupe.get("language") == "CXX"]

    def edition_de_liens(self, configuration: str, nom: str) -> list[str]:
        description = self.cibles[(configuration, nom)]
        return jetons(description.get("link", {}).get("commandFragments", []))

    def configurations(self) -> set[str]:
        return {configuration for configuration, _ in self.cibles}

    def noms(self) -> set[str]:
        return {nom for _, nom in self.cibles}


class OptionsPartout(unittest.TestCase):
    """Options obligatoires et interdites dans chaque groupe de compilation de chaque cible."""

    def configurer(self, nom: str, definitions: dict[str, str] | None = None) -> ModeleCMake:
        build = commun.dossier_neuf("options", nom)
        requete = build / ".cmake" / "api" / "v1" / "query"
        requete.mkdir(parents=True)
        (requete / "codemodel-v2").write_bytes(b"")
        projet = commun.ProjetCMake(commun.projet_source("options"), build)
        res = projet.configurer(definitions)
        self.assertEqual(res.code, 0, "configuration en échec\n" + res.resume())
        return ModeleCMake(build)

    def verifier_cibles_presentes(self, modele: ModeleCMake) -> None:
        for nom in CIBLES_COMPILEES:
            self.assertIn(nom, modele.noms(), f"cible {nom} absente du modèle")
            for configuration in modele.configurations():
                self.assertTrue(modele.compilation(configuration, nom),
                                f"{nom} ({configuration}) : aucun groupe de compilation C++")

    def groupes(self, modele: ModeleCMake):
        for (configuration, nom) in sorted(modele.cibles):
            for indice, groupe in enumerate(modele.compilation(configuration, nom)):
                yield configuration, nom, indice, groupe

    def test_C6_options_obligatoires_partout(self):
        """C6 : chaque groupe de compilation de chaque cible porte toutes les options obligatoires, -Werror ou /WX compris."""
        modele = self.configurer("defaut")
        self.verifier_cibles_presentes(modele)
        attendues = (*obligatoires(), option_werror())
        for configuration, nom, indice, groupe in self.groupes(modele):
            for option in attendues:
                with self.subTest(cible=nom, configuration=configuration, groupe=indice, option=option):
                    self.assertIn(option, groupe, f"{nom} : {option} manque dans {groupe}")

    def test_C6_aucune_option_interdite(self):
        """C6 : aucune option interdite (fast math, contraction FMA) dans aucun groupe de compilation."""
        modele = self.configurer("interdites")
        self.verifier_cibles_presentes(modele)
        for configuration, nom, indice, groupe in self.groupes(modele):
            for option in INTERDITES:
                with self.subTest(cible=nom, configuration=configuration, groupe=indice, option=option):
                    self.assertNotIn(option, groupe)

    def test_B_werror_desactivable(self):
        """Interface B : avec BIOME_WERROR à OFF, ni -Werror ni /WX ; les autres options restent."""
        modele = self.configurer("sans_werror", {"BIOME_WERROR": "OFF"})
        self.verifier_cibles_presentes(modele)
        for configuration, nom, indice, groupe in self.groupes(modele):
            with self.subTest(cible=nom, configuration=configuration, groupe=indice):
                self.assertNotIn(option_werror(), groupe)
                for option in obligatoires():
                    self.assertIn(option, groupe)

    def test_B_sanitizers_compilation_et_liens(self):
        """Interface B : BIOME_SANITIZE s'applique à la compilation et à l'édition de liens de ces cibles (Clang)."""
        if commun.est_msvc():
            self.skipTest("sanitizers : Clang et GCC seulement (interface B)")
        modele = self.configurer("sanitizers", {"BIOME_SANITIZE": "address,undefined"})
        self.verifier_cibles_presentes(modele)

        def sanitizers(liste: list[str]) -> set[str]:
            valeurs: set[str] = set()
            for jeton in liste:
                if jeton.startswith("-fsanitize="):
                    valeurs.update(jeton.split("=", 1)[1].split(","))
            return valeurs

        for configuration, nom, indice, groupe in self.groupes(modele):
            with self.subTest(cible=nom, configuration=configuration, groupe=indice):
                self.assertLessEqual({"address", "undefined"}, sanitizers(groupe), groupe)
        for configuration in modele.configurations():
            for nom in CIBLES_LIEES:
                with self.subTest(cible=nom, configuration=configuration, etape="liens"):
                    liens = modele.edition_de_liens(configuration, nom)
                    self.assertLessEqual({"address", "undefined"}, sanitizers(liens), liens)


if __name__ == "__main__":
    unittest.main(verbosity=2)
