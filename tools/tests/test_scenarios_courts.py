# SPDX-License-Identifier: MIT
"""Chaque scénario court est lancé par la CI, en Release seulement (T1.3, partie C, critère C8 ; ADR-0058).

Un test réservé à une configuration (``CONFIGURATIONS Release``) est ignoré sans un mot si ctest ne sait pas laquelle
il teste. Deux choses sont donc contrôlées : les presets de test la disent, et la liste de ctest contient exactement un test
par fichier ``scenarios/p<n>/<fichier>.toml``, qui reçoit ce fichier. Deux fonctions rendent la liste des manquements ;
elles sont appliquées au dépôt et à la construction en cours, et contrôlées sur des variantes fautives.

Seuls des noms et des arguments sont lus, rien n'est lancé : sous Visual Studio, les programmes de l'autre configuration
n'existent pas dans le même dossier.
"""

from __future__ import annotations

import copy
import json
import os
import unittest
from pathlib import Path

import common

PREFIX = "headless:scenario_"
#: Lancé dans toutes les configurations : le scénario du palier 0.
EVERYWHERE = "headless:acceptation"
ACCEPTANCE = "p0/particles.toml"
SCRIPT = "short_scenario.py"

RELEASE_PRESETS = {"release", "win-release"}
OTHER_PRESETS = {"debug", "asan", "tsan", "win-debug"}

#: Ce qu'on dit à ctest ; ``None`` : rien.
RELEASE = "Release"
CONFIGURATIONS = (RELEASE, "Debug", "RelWithDebInfo", None)


# --- Presets ----------------------------------------------------------------------------------------------------------


def preset_configurations(presets: dict) -> dict[str, str | None]:
    """Configuration demandée par chaque preset de test visible, héritage compris."""
    by_name = {preset["name"]: preset for preset in presets.get("testPresets", [])}

    def configuration(name: str) -> str | None:
        preset = by_name[name]
        if "configuration" in preset:
            return preset["configuration"]
        parents = preset.get("inherits", [])
        for parent in [parents] if isinstance(parents, str) else parents:
            inherited = configuration(parent)
            if inherited is not None:
                return inherited
        return None

    return {name: configuration(name) for name, preset in by_name.items() if not preset.get("hidden", False)}


def preset_defects(presets: dict) -> list[str]:
    """Manquements des presets de test ; liste vide si conforme."""
    found = preset_configurations(presets)
    defects = [f"preset de test {name} absent" for name in sorted((RELEASE_PRESETS | OTHER_PRESETS) - set(found))]
    for name, configuration in found.items():
        if name in RELEASE_PRESETS and configuration != RELEASE:
            defects.append(f"preset {name} : configuration {configuration}, les scénarios courts seraient ignorés")
        if name not in RELEASE_PRESETS and configuration == RELEASE:
            defects.append(f"preset {name} : demande {RELEASE}")
    return defects


# --- Liste de ctest ---------------------------------------------------------------------------------------------------


def scenario_files(root: Path) -> dict[str, Path]:
    """Nom du test attendu → fichier, pour chaque scénario court sauf celui du palier 0. Ni les longs, ni les autres
    dossiers."""
    scenarios = root / "scenarios"
    files = sorted(file for file in scenarios.glob("p*/*.toml") if file.parent.name[1:].isdigit())
    return {f"{PREFIX}{file.parent.name}_{file.stem}": file for file in files
            if file.relative_to(scenarios).as_posix() != ACCEPTANCE}


def list_defects(lists: dict[str | None, dict], expected: dict[str, Path], multi_config: bool) -> list[str]:
    """Manquements des listes de ctest, une par configuration ; liste vide si conforme.

    ``multi_config`` : un même dossier sert à plusieurs configurations (Visual Studio). ctest ne sait alors lancer aucun
    test sans ``-C``, et sa liste JSON les omet tous, ``headless:acceptation`` compris : il n'y est pas exigé.
    """
    defects = []
    for configuration, listing in lists.items():
        tests = listing["tests"]
        names = [test["name"] for test in tests]
        if names.count(EVERYWHERE) != 1 and not (configuration is None and multi_config):
            defects.append(f"{configuration} : {EVERYWHERE} présent {names.count(EVERYWHERE)} fois")
        found = sorted(name for name in names if name.startswith(PREFIX))
        wanted = sorted(expected) if configuration == RELEASE else []
        if found != wanted:
            defects.append(f"{configuration} : {found} au lieu de {wanted}")
        for test in tests:
            if test["name"] not in expected:
                continue
            command = [Path(word) for word in test.get("command", [])]
            file = expected[test["name"]]
            if not command or command[-1].resolve() != file.resolve():
                defects.append(f"{test['name']} ne reçoit pas {file} : {test.get('command')}")
            if SCRIPT not in [word.name for word in command]:
                defects.append(f"{test['name']} ne lance pas {SCRIPT} : {test.get('command')}")
    return defects


# --- Exemples conformes -----------------------------------------------------------------------------------------------

VALID_PRESETS = {"testPresets": [
    {"name": "test-base", "hidden": True},
    {"name": "debug", "inherits": "test-base"},
    {"name": "release", "inherits": "test-base", "configuration": "Release"},
    {"name": "asan", "inherits": "test-base"},
    {"name": "tsan", "inherits": ["test-base"]},
    {"name": "win-debug", "inherits": "test-base", "configuration": "Debug"},
    {"name": "win-release", "inherits": "test-base", "configuration": "Release"},
]}

VALID_FILES = {f"{PREFIX}p1_a": Path("/biome/scenarios/p1/a.toml"), f"{PREFIX}p2_b": Path("/biome/scenarios/p2/b.toml")}


def example_lists() -> dict[str | None, dict]:
    def listing(configuration: str | None) -> dict:
        tests = [{"name": EVERYWHERE, "command": ["python", "test_acceptation.py"]}, {"name": "core:a"}]
        if configuration == RELEASE:
            tests += [{"name": name, "command": ["python", "-B", f"/biome/{SCRIPT}", str(file)]}
                      for name, file in VALID_FILES.items()]
        return {"tests": tests}

    return {configuration: listing(configuration) for configuration in CONFIGURATIONS}


class ShortScenarios(unittest.TestCase):
    """C8 : aucun scénario court n'est oublié en silence."""

    def check_none(self, defects: list[str]) -> None:
        self.assertEqual(defects, [], "\n".join(defects))

    def test_C8_presets(self):
        """C8 (a) : les presets de test release et win-release demandent Release, les quatre autres non."""
        self.check_none(preset_defects(json.loads((common.ROOT / "CMakePresets.json").read_text(encoding="utf-8"))))

    def test_C8_liste_de_ctest(self):
        """C8 (b) : avec -C Release, un test par scénario court, qui reçoit son fichier ; aucun avec Debug,
        RelWithDebInfo ou rien ; headless:acceptation partout (sous Visual Studio, sauf sans -C : ctest n'y liste rien).
        Le script que ctest lancerait existe."""
        # Le dossier de travail est <build>/tools/tests/work.
        build = common.WORK_DIRECTORY.parent.parent.parent
        if "BIOME_TEST_WORK_DIR" not in os.environ:
            self.skipTest("lancé hors de ctest : pas de construction en cours")
        lists = {}
        for configuration in CONFIGURATIONS:
            option = ["-C", configuration] if configuration else []
            res = common.execute([common.CTEST, "--test-dir", str(build), *option, "--show-only=json-v1"])
            self.assertEqual(res.code, 0, res.summary())
            lists[configuration] = json.loads(res.output)
        expected = scenario_files(common.ROOT)
        self.assertIn(f"{PREFIX}p1_calendar", expected)
        self.check_none(list_defects(lists, expected, common.is_multi_config_generator()))
        self.assertTrue((common.ROOT / "apps" / "headless" / "tests" / SCRIPT).is_file())

    def test_C8_fichiers(self):
        """C8 : les fichiers cherchés sont ceux de p<n>/, sans le scénario du palier 0, ni les longs, ni les autres
        dossiers."""
        root = common.fresh_directory("scenarios_courts")
        common.write_files(root, {f"scenarios/{file}": "" for file in (
            "p0/particles.toml", "p0/autre.toml", "p1/particles.toml", "p1/long/an.toml", "p12/b.toml", "p12/b.md",
            "selfcheck/pass.toml", "speed/crowd.toml", "seeds/p.toml")})
        scenarios = root / "scenarios"
        self.assertEqual(scenario_files(root), {
            f"{PREFIX}p0_autre": scenarios / "p0" / "autre.toml",
            f"{PREFIX}p1_particles": scenarios / "p1" / "particles.toml",
            f"{PREFIX}p12_b": scenarios / "p12" / "b.toml"})

    def test_C8_controle_du_controle_presets(self):
        """C8 (c) : les presets conformes passent, chaque manquement est détecté."""
        self.assertEqual(preset_defects(VALID_PRESETS), [])
        faulty = {name: copy.deepcopy(VALID_PRESETS) for name in
                  ("release muet", "win-release muet", "release en Debug", "asan en Release", "tous en Release",
                   "tsan absent", "release caché")}
        # Rang de chaque preset dans la liste : debug 1, release 2, asan 3, tsan 4, win-debug 5, win-release 6.
        del faulty["release muet"]["testPresets"][2]["configuration"]
        del faulty["win-release muet"]["testPresets"][6]["configuration"]
        faulty["release en Debug"]["testPresets"][2]["configuration"] = "Debug"
        faulty["asan en Release"]["testPresets"][3]["configuration"] = "Release"
        faulty["tous en Release"]["testPresets"][0]["configuration"] = "Release"
        del faulty["tsan absent"]["testPresets"][4]
        faulty["release caché"]["testPresets"][2]["hidden"] = True
        for name, presets in faulty.items():
            with self.subTest(faute=name):
                self.assertNotEqual(preset_defects(presets), [])

    def test_C8_controle_du_controle_liste(self):
        """C8 (c) : les listes conformes passent, chaque manquement est détecté."""
        for multi_config in (False, True):
            self.assertEqual(list_defects(example_lists(), VALID_FILES, multi_config), [])
        # Sous Visual Studio, la liste sans -C est vide ; avec un seul type de construction, ce serait un défaut.
        empty = {**example_lists(), None: {"tests": []}}
        self.assertEqual(list_defects(empty, VALID_FILES, True), [])
        self.assertNotEqual(list_defects(empty, VALID_FILES, False), [])
        faulty = {name: example_lists() for name in
                  ("scénario oublié", "scénario en double", "test sans fichier", "deux fichiers échangés",
                   "sans argument", "autre script", "en Debug aussi", "sans configuration aussi",
                   "acceptation oubliée", "acceptation en Release seulement")}
        tests = {name: lists[RELEASE]["tests"] for name, lists in faulty.items()}
        tests["scénario oublié"].pop()
        tests["scénario en double"].append(tests["scénario en double"][-1])
        tests["test sans fichier"].append({"name": f"{PREFIX}p3_c", "command": ["python"]})
        swapped = tests["deux fichiers échangés"]
        swapped[-1]["command"], swapped[-2]["command"] = swapped[-2]["command"], swapped[-1]["command"]
        tests["sans argument"][-1]["command"].pop()
        tests["autre script"][-1]["command"][2] = "/biome/autre.py"
        faulty["en Debug aussi"]["Debug"]["tests"].append(tests["en Debug aussi"][-1])
        faulty["sans configuration aussi"][None]["tests"].append(tests["sans configuration aussi"][-1])
        del tests["acceptation oubliée"][0]
        del faulty["acceptation en Release seulement"][None]["tests"][0]
        for name, lists in faulty.items():
            with self.subTest(faute=name):
                self.assertNotEqual(list_defects(lists, VALID_FILES, False), [])
                if name != "acceptation en Release seulement":  # le seul dont le défaut est dans la liste sans -C
                    self.assertNotEqual(list_defects(lists, VALID_FILES, True), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
