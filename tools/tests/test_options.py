# SPDX-License-Identifier: MIT
"""Options de compilation sur tout le projet (T0.3, interface B, critère C6).

Projet ``projects/options`` configuré avec une requête de l'API fichier de
CMake (``codemodel-v2``) ; on lit, pour chaque cible, les fragments de ses
commandes de compilation et d'édition de liens. Aucune compilation n'est
nécessaire.
"""

from __future__ import annotations

import json
import unittest
from pathlib import Path

import common

#: Options obligatoires (interface B), sans -Werror ni /WX.
CLANG_REQUIRED = (
    "-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wfloat-conversion",
    "-Wdouble-promotion", "-Wshadow", "-ffp-contract=off", "-fno-fast-math",
)
MSVC_REQUIRED = (
    "/W4", "/permissive-", "/utf-8", "/Zc:__cplusplus", "/fp:precise",
    "/w14242", "/w14254", "/w14826",
)
#: Options interdites, jamais présentes (interface B).
FORBIDDEN = (
    "-ffast-math", "-Ofast", "-funsafe-math-optimizations", "-ffp-contract=fast",
    "-ffp-contract=on", "/fp:fast", "/fp:contract",
)
#: Cibles qui doivent avoir des commandes de compilation C++.
COMPILED_TARGETS = ("alife_arithmetic", "alife_arithmetic_tests", "consumer", "standalone")
#: Cibles qui ont une édition de liens (exécutables).
LINKED_TARGETS = ("alife_arithmetic_tests", "consumer")


def required() -> tuple[str, ...]:
    return MSVC_REQUIRED if common.is_msvc() else CLANG_REQUIRED


def werror_option() -> str:
    return "/WX" if common.is_msvc() else "-Werror"


def tokens(fragments: list[dict]) -> list[str]:
    result: list[str] = []
    for fragment in fragments:
        result.extend(str(fragment.get("fragment", "")).split())
    return result


class CMakeModel:
    """Lecture de la réponse ``codemodel-v2`` de l'API fichier."""

    def __init__(self, build: Path) -> None:
        response = build / ".cmake" / "api" / "v1" / "reply"
        index_files = sorted(response.glob("index-*.json"))
        if not index_files:
            raise AssertionError(f"aucune réponse de l'API fichier dans {response}")
        data = json.loads(index_files[-1].read_text(encoding="utf-8"))
        file = next(o["jsonFile"] for o in data["objects"] if o["kind"] == "codemodel")
        model = json.loads((response / file).read_text(encoding="utf-8"))
        # cibles[(configuration, nom)] = description JSON de la cible
        self.targets: dict[tuple[str, str], dict] = {}
        for configuration in model["configurations"]:
            for target in configuration["targets"]:
                description = json.loads((response / target["jsonFile"]).read_text(encoding="utf-8"))
                self.targets[(configuration["name"], target["name"])] = description

    def compile_tokens(self, configuration: str, name: str) -> list[list[str]]:
        """Jetons de chaque groupe de compilation C++ de la cible."""
        description = self.targets[(configuration, name)]
        return [tokens(group.get("compileCommandFragments", []))
                for group in description.get("compileGroups", []) if group.get("language") == "CXX"]

    def link_flags(self, configuration: str, name: str) -> list[str]:
        description = self.targets[(configuration, name)]
        return tokens(description.get("link", {}).get("commandFragments", []))

    def configurations(self) -> set[str]:
        return {configuration for configuration, _ in self.targets}

    def names(self) -> set[str]:
        return {name for _, name in self.targets}


class OptionsEverywhere(unittest.TestCase):
    """Options obligatoires et interdites dans chaque groupe de compilation de chaque cible."""

    def configure(self, name: str, definitions: dict[str, str] | None = None) -> CMakeModel:
        build = common.fresh_directory("options", name)
        query = build / ".cmake" / "api" / "v1" / "query"
        query.mkdir(parents=True)
        (query / "codemodel-v2").write_bytes(b"")
        project = common.CMakeProject(common.project_source("options"), build)
        res = project.configure(definitions)
        self.assertEqual(res.code, 0, "configuration en échec\n" + res.summary())
        return CMakeModel(build)

    def check_targets_present(self, model: CMakeModel) -> None:
        for name in COMPILED_TARGETS:
            self.assertIn(name, model.names(), f"cible {name} absente du modèle")
            for configuration in model.configurations():
                self.assertTrue(model.compile_tokens(configuration, name),
                                f"{name} ({configuration}) : aucun groupe de compilation C++")

    def groups(self, model: CMakeModel):
        for (configuration, name) in sorted(model.targets):
            for index, group in enumerate(model.compile_tokens(configuration, name)):
                yield configuration, name, index, group

    def test_C6_options_obligatoires_partout(self):
        """C6 : chaque groupe de compilation de chaque cible porte toutes les options obligatoires, -Werror ou /WX compris."""
        model = self.configure("defaut")
        self.check_targets_present(model)
        expected = (*required(), werror_option())
        for configuration, name, index, group in self.groups(model):
            for option in expected:
                with self.subTest(target=name, configuration=configuration, group=index, option=option):
                    self.assertIn(option, group, f"{name} : {option} manque dans {group}")

    def test_C6_aucune_option_interdite(self):
        """C6 : aucune option interdite (fast math, contraction FMA) dans aucun groupe de compilation."""
        model = self.configure("interdites")
        self.check_targets_present(model)
        for configuration, name, index, group in self.groups(model):
            for option in FORBIDDEN:
                with self.subTest(target=name, configuration=configuration, group=index, option=option):
                    self.assertNotIn(option, group)

    def test_B_werror_desactivable(self):
        """Interface B : avec BIOME_WERROR à OFF, ni -Werror ni /WX ; les autres options restent."""
        model = self.configure("sans_werror", {"BIOME_WERROR": "OFF"})
        self.check_targets_present(model)
        for configuration, name, index, group in self.groups(model):
            with self.subTest(target=name, configuration=configuration, group=index):
                self.assertNotIn(werror_option(), group)
                for option in required():
                    self.assertIn(option, group)

    def test_B_sanitizers_compilation_et_liens(self):
        """Interface B : BIOME_SANITIZE s'applique à la compilation et à l'édition de liens de ces cibles (Clang)."""
        if common.is_msvc():
            self.skipTest("sanitizers : Clang et GCC seulement (interface B)")
        model = self.configure("sanitizers", {"BIOME_SANITIZE": "address,undefined"})
        self.check_targets_present(model)

        def sanitizers(tokens: list[str]) -> set[str]:
            values: set[str] = set()
            for token in tokens:
                if token.startswith("-fsanitize="):
                    values.update(token.split("=", 1)[1].split(","))
            return values

        for configuration, name, index, group in self.groups(model):
            with self.subTest(target=name, configuration=configuration, group=index):
                self.assertLessEqual({"address", "undefined"}, sanitizers(group), group)
        for configuration in model.configurations():
            for name in LINKED_TARGETS:
                with self.subTest(target=name, configuration=configuration, link_step="liens"):
                    links = model.link_flags(configuration, name)
                    self.assertLessEqual({"address", "undefined"}, sanitizers(links), links)


if __name__ == "__main__":
    unittest.main(verbosity=2)
