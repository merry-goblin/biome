# SPDX-License-Identifier: MIT
"""Conditions des étapes de la CI : ``.github/workflows/ci.yml`` (T0.8, interface W, critère C20 ; report de T0.17).

Vérifie que les étapes de contrôle tournent bien, et qu'aucun échec n'est
avalé. La fonction ``condition_defects`` procède par liste fermée : toute
condition ``if`` non prévue par l'interface W est un manquement, quelle que soit
sa forme. Vérification textuelle, avec le découpage des modules ``test_ci``,
``test_ci_windows`` et ``test_durees``, inchangés. Elle est appliquée au fichier
du dépôt de travail, et contrôlée sur un workflow synthétique conforme et sur des
variantes fautives.
"""

from __future__ import annotations

import re
import unittest

import test_ci
import test_ci_windows
import test_durees

#: Condition admise pour chaque job ; un job absent de la table n'en a aucune.
JOB_CONDITIONS = {"integrite": ["github.event_name == 'pull_request'"]}
#: Conditions d'étape admises dans tous les jobs (chaîne vide : pas de condition).
COMMON_CONDITIONS = {"", "success() || failure()"}
#: Même chose après un échec, mais seulement si une étape précédente du job a réussi.
AFTER_A_STEP = re.compile(r"\(success\(\) \|\| failure\(\)\) && steps\.([\w-]+)\.outcome == 'success'")
LINUX_CONDITIONS = {"matrix.preset == 'release'", "matrix.preset != 'release'"}
GATE_CONDITION = "steps.gate.outputs.commit != ''"
#: Arguments de ctest dans le job integrite : la liste complète des tests, sans aucun filtre.
FULL_LIST = (["--preset", "release", "--show-only=json-v1"], ["--show-only=json-v1", "--preset", "release"])


def normalize(condition: str) -> str:
    """Condition sans les espaces ni les ``${{ }}`` qui l'entourent."""
    condition = condition.strip()
    wrapped = re.fullmatch(r"\$\{\{(.*)\}\}", condition)
    return wrapped.group(1).strip() if wrapped else condition


def commands(stage: str) -> list[str]:
    """Commandes de la clé ``run`` d'une étape, une par ligne ; une ligne coupée par ``\\`` est recollée."""
    lines = stage.splitlines()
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
        if line.strip():
            following.append(line.strip())
    if key.group(2).startswith("|"):
        return re.sub(r"\\\n", " ", "\n".join(following)).splitlines()
    return [" ".join([re.sub(r"^>[+-]?\s*$", "", key.group(2)), *following]).strip()]


def without_redirection(arguments: list[str]) -> list[str]:
    """Arguments d'une commande, sans ``> fichier``."""
    kept: list[str] = []
    following = iter(arguments)
    for argument in following:
        if argument == ">":
            next(following, "")
        elif not argument.startswith(">"):
            kept.append(argument)
    return kept


def job_conditions(lines: list[str]) -> list[str]:
    """Clés ``if`` au premier niveau d'un job (pas celles des étapes)."""
    useful = [line for line in lines if line.strip()]
    level = min((len(line) - len(line.lstrip()) for line in useful), default=0)
    found = [re.match(r"^(\s*)if\s*:(.*)$", line) for line in useful]
    return [normalize(t.group(2)) for t in found if t and len(t.group(1)) == level]


def is_allowed_condition(condition: str, job: str, previous_ids: set[str]) -> bool:
    """La condition d'une étape est-elle prévue par l'interface W ? ``previous_ids`` : identifiants des étapes déjà
    passées dans ce job."""
    if condition in COMMON_CONDITIONS:
        return True
    after = AFTER_A_STEP.fullmatch(condition)
    if after:
        return after.group(1) in previous_ids
    if job == "linux":
        return condition in LINUX_CONDITIONS
    return job == "integrite" and condition == GATE_CONDITION and "gate" in previous_ids


def condition_defects(text: str) -> list[str]:
    """Manquements du workflow à l'interface W ; liste vide si conforme."""
    clean = test_ci_windows.without_comments(text)
    defects = [f"continue-on-error interdit : {line.strip()}" for line in clean.splitlines()
               if "continue-on-error" in line]
    full_list_count = 0
    found = test_ci.jobs(clean)
    for job, lines in found.items():
        expected = JOB_CONDITIONS.get(job, [])
        if job_conditions(lines) != expected:
            defects.append(f"job {job} : conditions {job_conditions(lines)} au lieu de {expected}")
        previous_ids: set[str] = set()
        for stage in test_ci_windows.steps(lines):
            condition = normalize(test_ci_windows.condition(stage))
            if not is_allowed_condition(condition, job, previous_ids):
                defects.append(f"job {job} : condition d'étape non prévue « {condition} »")
            previous_ids |= set(re.findall(r"^\s*(?:-\s+)?id\s*:\s*([\w-]+)\s*$", stage, flags=re.M))
            for command in commands(stage):
                if "||" in command or re.search(r"\bset\s+\+(\w*e|o\s+errexit)", command):
                    defects.append(f"job {job} : échec avalé par « {command} »")
            if job == "integrite":
                for arguments in map(without_redirection, test_durees.ctest_calls(stage, "")):
                    full_list_count += arguments in FULL_LIST
                    if arguments not in FULL_LIST:
                        defects.append(f"job integrite : ctest {arguments} au lieu de {FULL_LIST[0]}")
    if not full_list_count:
        defects.append("job integrite : aucune liste complète des tests")
    return defects


#: Étapes du job integrite, avec la mesure du coût des benchmarks (interface G de T0.8).
INTEGRITY_STEPS = """\
      - uses: actions/checkout@{hash} # v4.2.2
      - name: Commit de la porte
        id: gate
        run: |
          gate="$(python head/tools/check_gate.py commit --repository head)"
          echo "commit=$gate" >> "$GITHUB_OUTPUT"
      - name: Fichiers gelés depuis la porte
        if: steps.gate.outputs.commit != ''
        run: python head/tools/check_gate.py files --repository head
      - name: Outils de compilation
        if: steps.gate.outputs.commit != ''
        run: |
          sudo apt-get update -q
          sudo apt-get install -y -q ninja-build clang-18 clang-format-18 valgrind
      - name: Tests découverts au commit de la porte et à la tête
        if: steps.gate.outputs.commit != ''
        run: |
          for tree in gate head; do
            (
              cd "$tree"
              cmake --preset release -DCMAKE_CXX_COMPILER=clang++-18 -DBIOME_BUILD_BENCHMARKS=ON
              cmake --build --preset release
              ctest --preset release --show-only=json-v1 > "$GITHUB_WORKSPACE/tests-$tree.json"
            )
          done
      - name: Aucun test disparu depuis la porte
        if: steps.gate.outputs.commit != ''
        run: python head/tools/check_gate.py tests --gate tests-gate.json --head tests-head.json
      - name: Coût des benchmarks depuis la porte
        if: steps.gate.outputs.commit != ''
        run: |
          python head/tools/measure_instructions.py measure --build gate/build/release --output instructions-gate.json
          python head/tools/measure_instructions.py measure --build head/build/release --output instructions-head.json
          python head/tools/measure_instructions.py compare --base instructions-gate.json --head instructions-head.json
""".replace("{hash}", test_ci.HASH)

#: Workflow conforme aux interfaces W et G : celui de ``outils:durees``, avec les conditions Debug du dépôt et les
#: étapes ci-dessus. Employé aussi par ``outils:mesure_instructions`` (C19).
VALID_CI = re.sub(
    r"(  integrite:\n.*?    steps:\n).*", lambda start: start.group(1) + INTEGRITY_STEPS,
    test_durees.VALID_CI.replace(
        "      - name: Configuration (Debug)\n", "      - name: Configuration (Debug)\n        id: cfg\n").replace(
        "if: ${{ !cancelled() && steps.cfg.outcome == 'success' }}",
        "if: ${{ (success() || failure()) && steps.cfg.outcome == 'success' }}").replace(
        "if: always()", "if: success() || failure()"),
    flags=re.S)


class CiConditions(unittest.TestCase):
    """C20 : les étapes de contrôle de la CI tournent, et un échec y reste un échec."""

    def test_C20_workflow_du_depot(self):
        """C20 : conditions du workflow du dépôt toutes prévues par l'interface W, aucun continue-on-error, aucun
        échec avalé, liste complète des tests dans le job integrite."""
        defects = condition_defects(test_ci.CI_PATH.read_text(encoding="utf-8"))
        self.assertEqual(defects, [], "\n".join(defects))

    def test_C20_controle_du_controle(self):
        """Contrôle de la vérification : le workflow conforme passe (et passe aussi outils:ci, outils:ci_windows et
        outils:durees), de même que deux écritures équivalentes ; chaque variante fautive est détectée."""
        self.assertEqual(condition_defects(VALID_CI), [])
        for function, arguments in ((test_ci.ci_defects, (test_ci.EXAMPLE_BASELINE,)), (test_ci.job_defects, ()),
                                    (test_ci_windows.windows_defects, ()), (test_durees.step_defects, ())):
            self.assertEqual(function(VALID_CI, *arguments), [], function.__name__)

        def replace_once(old: str, new: str) -> str:
            self.assertIn(old, VALID_CI)
            return VALID_CI.replace(old, new, 1)

        for name, text in (
            ("accolades", replace_once("if: matrix.preset == 'release'", "if: ${{matrix.preset == 'release'}}")),
            ("autre ordre", replace_once("ctest --preset release --show-only=json-v1 > ",
                                         "ctest --show-only=json-v1 --preset release >")),
        ):
            with self.subTest(admis=name):
                self.assertEqual(condition_defects(text), [])

        debug = "if: success() || failure()"
        after = "steps.cfg.outcome == 'success' }}"
        list_command = "ctest --preset release --show-only=json-v1"
        gate = "if: " + GATE_CONDITION
        windows_step = "      - name: Tests (Release)\n"
        linux_step = "      - name: Avec\n"
        faulty = {
            "Debug en failure()": replace_once(debug, "if: failure()"),
            "Debug en always()": replace_once(debug, "if: always()"),
            "&& false": replace_once(debug, debug + " && false"),
            "outcome == 'failure'": replace_once(after, after.replace("success", "failure")),
            "identifiant inconnu": replace_once(after, after.replace("cfg", "configuration")),
            "identifiant d'une étape suivante": replace_once("        id: cfg\n", "").replace(
                "      - name: Tests (Debug)\n", "      - name: Tests (Debug)\n        id: cfg\n"),
            "condition sur plusieurs lignes": replace_once(debug, "if: >-\n          failure()"),
            "condition ajoutée": replace_once(windows_step, windows_step + "        if: false\n"),
            "condition de matrice hors de linux": replace_once(
                windows_step, windows_step + "        if: matrix.preset == 'release'\n"),
            "autre preset": replace_once("if: matrix.preset == 'release'", "if: matrix.preset == 'debug'"),
            "continue-on-error sous Windows": replace_once(windows_step, windows_step + "        continue-on-error: true\n"),
            "continue-on-error sous Linux": replace_once(linux_step, linux_step + "        continue-on-error: true\n"),
            "continue-on-error au niveau du job": replace_once(
                "    runs-on: windows-2022\n", "    runs-on: windows-2022\n    continue-on-error: true\n"),
            "job windows sauté": replace_once("    runs-on: windows-2022\n",
                                              "    runs-on: windows-2022\n    if: false\n"),
            "job integrite toujours lancé": replace_once("    if: github.event_name == 'pull_request'\n", ""),
            "job integrite sauté": replace_once("== 'pull_request'", "== 'pull_request' && false"),
            "étape gate absente": replace_once("        id: gate\n", ""),
            "condition de la porte inversée": replace_once(gate, gate.replace("!=", "==")),
            "--label-exclude avec une espace": replace_once(list_command, list_command + " --label-exclude tools"),
            "--label-exclude avec =": replace_once(list_command, list_command + " --label-exclude=tools"),
            "-LE": replace_once(list_command, list_command + " -LE tools"),
            "liste des tests absente": replace_once(list_command, "echo"),
            "|| true": replace_once("run: ctest --preset win-release -LE '^tools$'",
                                    "run: ctest --preset win-release -LE '^tools$' || true"),
            "set +e": replace_once("          for tree in", "          set +e\n          for tree in"),
        }
        for name, text in faulty.items():
            with self.subTest(faute=name):
                self.assertNotEqual(text, VALID_CI, "variante identique au workflow conforme")
                self.assertNotEqual(condition_defects(text), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
