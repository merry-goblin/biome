# SPDX-License-Identifier: MIT
"""Durée des tests : presets, délai de chaque test et CI (T0.17, interfaces P, D et G, critères C1, C2 et C4).

Trois fonctions rendent la liste des manquements d'un texte : ``preset_defects``
(``CMakePresets.json``), ``timeout_defects`` (liste JSON de ctest de la
construction en cours) et ``step_defects`` (``ci.yml``, découpé par les
modules ``test_ci`` et ``test_ci_windows``, inchangés). Chacune est appliquée au
dépôt de travail, et contrôlée sur un texte conforme et quelques variantes
fautives. Ni le nom des étapes ni l'ordre des arguments de ctest ne comptent.
"""

from __future__ import annotations

import json
import os
import re
import shlex
import unittest

import common
import test_ci
import test_ci_windows

# ---------------------------------------------------------------------------
# C1 : presets de test
# ---------------------------------------------------------------------------

PRESETS = ("debug", "release", "asan", "tsan", "win-debug", "win-release")


def preset_defects(text: str) -> list[str]:
    """Manquements de CMakePresets.json à l'interface P ; liste vide si conforme."""
    presets = {p["name"]: p for p in json.loads(text).get("testPresets", [])}
    base = presets.pop("test-base", {})
    defects = [f"preset de test {name} absent" for name in PRESETS if name not in presets]
    execution = base.get("execution", {})
    for key, expected in (("jobs", 4), ("noTestsAction", "error")):
        if execution.get(key) != expected:
            defects.append(f"test-base : execution.{key} vaut {execution.get(key)!r} au lieu de {expected!r}")
    if "filter" in base:
        defects.append("test-base : filter interdit (il cacherait des tests)")
    for name, preset in presets.items():
        if preset.get("inherits") not in ("test-base", ["test-base"]):
            defects.append(f"{name} : n'hérite pas de test-base")
        defects += [f"{name} : {key} interdit" for key in ("execution", "filter") if key in preset]
    return defects


# ---------------------------------------------------------------------------
# C2 : délai de chaque test
# ---------------------------------------------------------------------------

def timeout_defects(text: str) -> list[str]:
    """Tests de la liste ``ctest --show-only=json-v1`` dont le délai manque ou sort des bornes ; vide si conforme."""
    defects: list[str] = []
    core_count = tools_count = 0
    for test in json.loads(text)["tests"]:
        name = test["name"]
        properties = {p["name"]: p["value"] for p in test.get("properties", [])}
        timeout, labels = properties.get("TIMEOUT", 0), properties.get("LABELS", [])
        core_case = name.startswith("core:") and not labels
        core_count += core_case
        tools_count += "tools" in labels
        limit = 1200 if "tools" in labels else 600
        if timeout <= 0:
            defects.append(f"test sans délai : {name}")
        elif core_case and timeout != 60:
            defects.append(f"délai de {timeout} s au lieu de 60 : {name}")
        elif timeout > limit:
            defects.append(f"délai de {timeout} s, plus de {limit} : {name}")
    if not core_count or not tools_count:
        defects.append(f"liste incomplète : {core_count} cas de core, {tools_count} garde-fous")
    return defects


# ---------------------------------------------------------------------------
# C4 : étapes ctest de la CI
# ---------------------------------------------------------------------------

EXCLUSION = "^tools$"
#: Interface G : pour chaque job, les presets testés et si les garde-fous y tournent.
STEPS = {"linux": {"release": True, "asan": False, "tsan": False},
         "windows": {"win-release": False, "win-debug": True}}
MATRIX_CONDITION = re.compile(r"(?:\$\{\{\s*)?matrix\.preset\s*([!=]=)\s*'([\w-]+)'(?:\s*\}\})?")


def ctest_calls(stage: str, preset: str) -> list[list[str]]:
    """Arguments de chaque appel à ctest de la clé ``run`` d'une étape, pour une valeur de la matrice."""
    lines = re.sub(r"\$\{\{\s*matrix\.preset\s*\}\}", preset, stage).splitlines()
    for k, line in enumerate(lines):
        key = re.match(r"^(\s*(?:-\s+)?)run\s*:\s*(.*)$", line)
        if key:
            break
    else:
        return []
    following: list[str] = []
    for line in lines[k + 1:]:
        if line.strip() and len(line) - len(line.lstrip()) <= len(key.group(1)):
            break
        following.append(line.strip())
    # « | » garde les fins de ligne ; « > » ou une valeur sur la ligne de la clé les remplace par des espaces.
    block = key.group(2).startswith("|")
    commands = following if block else [" ".join([re.sub(r"^>[+-]?\s*$", "", key.group(2)), *following])]
    found = [re.search(r"(?:^|\s)ctest(\s.*)", command) for command in commands]
    return [shlex.split(t.group(1)) for t in found if t]


def parse_arguments(arguments: list[str]) -> tuple[str, list[str], list[str]]:
    """Preset, motifs de -LE et arguments non prévus par l'interface G (``-j <n>`` est admis, pour le repli Windows)."""
    preset, excluded, others = "", [], []
    following = iter(arguments)
    for argument in following:
        if argument == "--preset":
            preset = next(following, "")
        elif argument == "-LE":
            excluded.append(next(following, ""))
        elif argument == "-j" or re.fullmatch(r"-j\d+", argument):
            count = argument[2:] or next(following, "")
            if not re.fullmatch(r"[1-9]\d*", count):
                others.append(f"-j {count}")
        else:
            others.append(argument)
    return preset, excluded, others


def is_active_step(condition: str, preset: str) -> bool:
    """L'étape tourne-t-elle pour ce preset ? La condition de l'étape Debug est vérifiée par ``outils:ci_windows``."""
    matrix = MATRIX_CONDITION.fullmatch(condition)
    if matrix:
        return (matrix.group(2) == preset) == (matrix.group(1) == "==")
    return not condition or preset == "win-debug"


def step_defects(text: str) -> list[str]:
    """Manquements des étapes ctest du workflow à l'interface G ; liste vide si conforme."""
    defects: list[str] = []
    found = test_ci.jobs(test_ci_windows.without_comments(text))
    for job, expected_presets in STEPS.items():
        lines = found.get(job, [])
        steps = [e for e in test_ci_windows.steps(lines) if ctest_calls(e, "")]
        if len(steps) != 2:
            defects.append(f"job {job} : {len(steps)} étape(s) ctest au lieu de deux")
        if job == "linux":
            matrix = re.search(r"^\s*preset\s*:\s*\[([^\]]*)\]", "\n".join(lines), flags=re.M)
            presets = {p.strip(" '\"") for p in matrix.group(1).split(",")} if matrix else set()
            if presets != set(expected_presets):
                defects.append(f"job linux : presets de la matrice {sorted(presets)} "
                               f"au lieu de {sorted(expected_presets)}")
        for preset, guardrails in expected_presets.items():
            calls = [parse_arguments(a) for e in steps if is_active_step(test_ci_windows.condition(e), preset)
                     for a in ctest_calls(e, preset)]
            calls = [a for a in calls if a[0] == preset]
            if len(calls) != 1:
                defects.append(f"job {job} : ctest --preset {preset} lancé {len(calls)} fois au lieu d'une")
            for _, excluded, others in calls:
                if excluded != ([] if guardrails else [EXCLUSION]):
                    expected = "sans -LE (garde-fous exécutés)" if guardrails else f"un seul -LE '{EXCLUSION}'"
                    defects.append(f"job {job}, ctest --preset {preset} : -LE {excluded}, attendu {expected}")
                if others:
                    defects.append(f"job {job}, ctest --preset {preset} : arguments non prévus {others}")
    # La liste comparée par le job integrite reste complète.
    for stage in test_ci_windows.steps(found.get("integrite", [])):
        for arguments in ctest_calls(stage, ""):
            if {"-L", "-LE", "-R", "-E"} & set(arguments):
                defects.append(f"job integrite : liste de tests filtrée {arguments}")
    return defects


#: Workflow conforme à l'interface G : celui de ``outils:ci_windows``, avec les étapes ctest de T0.17.
VALID_CI = test_ci_windows.VALID_EXAMPLE.replace(
    "    timeout-minutes: 60\n    steps:\n",
    "    timeout-minutes: 60\n    strategy:\n      matrix:\n        preset: [asan, tsan, release]\n    steps:\n"
    "      - name: Avec\n"
    "        if: matrix.preset == 'release'\n"
    "        run: ctest --preset ${{ matrix.preset }}\n"
    "      - name: Sans\n"
    "        if: matrix.preset != 'release'\n"
    "        run: ctest --preset ${{ matrix.preset }} -LE '^tools$'\n", 1).replace(
    "ctest --preset win-release\n", "ctest --preset win-release -LE '^tools$'\n").replace(
    "      - run: |\n", "      - run: |\n          ctest --preset release --show-only=json-v1 > a.json\n")


class TestDuration(unittest.TestCase):
    """C1, C2 et C4 sur le dépôt de travail, et contrôle des trois vérifications."""

    def check_none(self, defects: list[str]) -> None:
        """Échec qui cite les 20 premiers manquements et le nombre des autres."""
        if defects:
            others_text = [f"… et {len(defects) - 20} autres"] if len(defects) > 20 else []
            self.fail("\n".join([f"{len(defects)} manquement(s)", *defects[:20], *others_text]))

    def check_variants(self, function, passed: str, faulty: dict[str, str]) -> None:
        """Le texte conforme passe ; chaque variante fautive en diffère et est détectée."""
        self.assertEqual(function(passed), [])
        for name, text in faulty.items():
            with self.subTest(faute=name):
                self.assertNotEqual(text, passed, "variante identique au texte conforme")
                self.assertNotEqual(function(text), [])

    def test_C1_presets_du_depot(self):
        """C1 : test-base a jobs 4 et noTestsAction error ; les autres presets de test en héritent, sans execution ni
        filter."""
        self.check_none(preset_defects((common.ROOT / "CMakePresets.json").read_text(encoding="utf-8")))

    def test_C1_controle_du_controle(self):
        """Contrôle de C1 : jobs absent ou à 0, noTestsAction absent, filtre, execution propre, héritage perdu."""
        passed = json.dumps({"testPresets": [
            {"name": "test-base", "hidden": True, "execution": {"noTestsAction": "error", "jobs": 4}},
            *({"name": name, "inherits": "test-base", "configurePreset": name} for name in PRESETS)]})
        tsan = '"configurePreset": "tsan"'
        self.check_variants(preset_defects, passed, {
            "jobs absent": passed.replace(', "jobs": 4', ""),
            "jobs à 0": passed.replace('"jobs": 4', '"jobs": 0'),
            "noTestsAction absent": passed.replace('"noTestsAction": "error", ', ""),
            "filtre dans test-base": passed.replace('"hidden": true', '"filter": {}'),
            "filtre dans un preset": passed.replace(tsan, tsan + ', "filter": {"exclude": {"label": "tools"}}'),
            "execution dans un preset": passed.replace(tsan, tsan + ', "execution": {"jobs": 1}'),
            "héritage perdu": passed.replace('"inherits": "test-base", ' + tsan, tsan),
        })

    def test_C2_construction_en_cours(self):
        """C2 : chaque test de la construction en cours a un délai ; 60 s pour un cas de core, au plus 1200 s pour un
        garde-fou et 600 s pour les autres."""
        # Le dossier de travail est <build>/tools/tests/work.
        build = common.WORK_DIRECTORY.parent.parent.parent
        if "BIOME_TEST_WORK_DIR" not in os.environ:
            self.skipTest("lancé hors de ctest : pas de construction en cours")
        res = common.execute([common.CTEST, "--test-dir", str(build), "-C", common.CONFIGURATION,
                              "--show-only=json-v1"])
        self.assertEqual(res.code, 0, res.summary())
        self.check_none(timeout_defects(res.output))

    def test_C2_controle_du_controle(self):
        """Contrôle de C2 : délai absent, nul, trop grand ou différent de 60 ; le test en cause est nommé."""
        def ctest_list(core=60.0, non_compilation=300.0, tools=1200.0) -> str:
            tests = (("core:cas", core, []), ("core:nc", non_compilation, ["non_compilation"]),
                     ("outils:x", tools, ["tools"]))
            return json.dumps({"tests": [{"name": name, "properties": [
                *([{"name": "LABELS", "value": labels}] if labels else []),
                *([{"name": "TIMEOUT", "value": timeout}] if timeout is not None else [])]}
                for name, timeout, labels in tests]})
        self.check_variants(timeout_defects, ctest_list(), {
            "délai nul": ctest_list(tools=0.0), "core différent de 60": ctest_list(core=61.0),
            "plus de 600 sans l'étiquette tools": ctest_list(non_compilation=601.0),
            "plus de 1200": ctest_list(tools=1201.0),
            "liste vide": '{"tests": []}'})
        self.assertRegex(" ".join(timeout_defects(ctest_list(core=None))), "sans délai : core:cas$")

    def test_C4_workflow_du_depot(self):
        """C4 : garde-fous exécutés pour release et win-debug, exclus par -LE '^tools$' pour asan, tsan et
        win-release ; deux étapes ctest par job, aucun autre filtre, -j admis."""
        self.check_none(step_defects(test_ci.CI_PATH.read_text(encoding="utf-8")))

    def test_C4_controle_du_controle(self):
        """Contrôle de C4 : le workflow conforme passe aussi outils:ci et outils:ci_windows ; écritures équivalentes et
        repli -j 1 admis ; exclusion absente, en trop, non ancrée ou doublée, autre filtre, condition fausse détectés."""
        self.assertEqual(test_ci.ci_defects(VALID_CI, test_ci.EXAMPLE_BASELINE), [])
        self.assertEqual(test_ci_windows.windows_defects(VALID_CI), [])
        exclusion = " -LE '^tools$'"
        linux, windows = "}}" + exclusion, "win-release" + exclusion
        for name, text in (
            ("repli Windows", VALID_CI.replace("ctest --preset win-debug", "ctest --preset win-debug -j 1")),
            ("autre ordre", VALID_CI.replace("ctest --preset ${{ matrix.preset }}" + exclusion,
                                             "ctest" + exclusion + " -j2 --preset ${{matrix.preset}}")),
        ):
            with self.subTest(admis=name):
                self.assertNotEqual(text, VALID_CI)
                self.assertEqual(step_defects(text), [])
        self.check_variants(step_defects, VALID_CI, {
            "exclusion absente sous Linux": VALID_CI.replace(linux, "}}"),
            "exclusion absente sous Windows": VALID_CI.replace(windows, "win-release"),
            "exclusion en trop": VALID_CI.replace("ctest --preset win-debug", "ctest --preset win-debug" + exclusion),
            "motif non ancré": VALID_CI.replace(windows, "win-release -LE tools"),
            "deux -LE": VALID_CI.replace(linux, linux + " -LE non_compilation"),
            "autre filtre": VALID_CI.replace(windows, windows + " -R core"),
            "-j 0": VALID_CI.replace(windows, windows + " -j 0"),
            "condition fausse": VALID_CI.replace("preset == 'release'", "preset == 'asan'"),
            "liste du job integrite filtrée": VALID_CI.replace("--show-only", "-LE tools --show-only"),
        })


if __name__ == "__main__":
    unittest.main(verbosity=2)
