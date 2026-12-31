# SPDX-License-Identifier: MIT
"""Coût des benchmarks en instructions : ``tools/measure_instructions.py`` et étape de CI (T0.8, interfaces M et G,
critères C18 et C19).

Aucune compilation, aucun appel au vrai Valgrind : un faux Valgrind et un faux
benchmark, écrits en Python, jouent chaque situation d'après le nom du cas. Le
texte des messages n'est pas figé, sauf les préfixes et les lignes écrits dans le
contrat (en-tête du script). La fonction ``cost_defects`` vérifie l'étape de CI ;
elle est appliquée au fichier du dépôt de travail, et contrôlée sur le workflow
conforme de ``outils:ci_conditions`` et sur des variantes fautives.
"""

from __future__ import annotations

import io
import json
import os
import re
import shlex
import sys
import unittest
from pathlib import Path
from unittest import mock

import common
import test_ci
import test_ci_conditions
import test_ci_windows

instructions = common.import_tool("measure_instructions")

#: Interpréteur des faux programmes, sans modules d'installation : démarrage plus rapide.
PYTHON = [sys.executable, "-ISB"]
COUNT = 2_000_000

#: Faux Valgrind : refuse (code 97) toute autre commande que celle du contrat, puis joue le cas nommé.
FAKE_VALGRIND = f"""#!{sys.executable} -ISB
import os, sys, time
arguments = sys.argv[1:]
options = []
while arguments and arguments[0].startswith("--"):
    options.append(arguments.pop(0))
files = [o.split("=", 1)[1] for o in options if o.startswith("--cachegrind-out-file=")]
others = sorted(o for o in options if not o.startswith("--cachegrind-out-file="))
if (len(files) != 1 or others != ["--cache-sim=no", "--instr-at-start=no", "--tool=cachegrind"]
        or len(arguments) < 2 or not os.path.isfile(arguments[-2])):
    sys.exit(97)
name = arguments[-1]
if name == "cas lent":
    time.sleep(3)
if name != "sans fichier":
    count = {instructions.FLOOR} - 1 if name == "zone vide" else {COUNT}
    with open(files[0], "w", encoding="utf-8") as output:
        output.write(f"cmd: ./banc {{name}}\\nevents: Ir\\nfl=x\\nsummary: {{count}}\\n")
sys.exit(3 if name == "plante" else 0)
"""

#: Faux benchmark : refuse (code 96) tout autre appel que la liste des cas ; un premier argument facultatif choisit la
#: situation.
FAKE_BENCHMARK = f"""#!{sys.executable} -ISB
import sys
arguments = sys.argv[1:]
situation = "" if arguments[:1] == ["--list-tests"] else arguments.pop(0)
if arguments != ["--list-tests", "--verbosity", "quiet"]:
    sys.exit(96)
if situation != "vide":
    print("un cas")
    print("plante")
    print("autre-cas_2")
sys.exit(1 if situation == "echec" else 0)
"""

#: Fichier de sortie de Cachegrind, réduit à l'essentiel.
OUTPUT = "cmd: ./banc summary: 5\nevents: Ir\nfl=x\nfn=y\n12 34\nsummary: {}\n"


def run_main(*arguments: str) -> tuple[int, str, str]:
    """Code de sortie, sortie standard et sortie d'erreur de ``main`` (les deux lues en UTF-8)."""
    stream = [io.TextIOWrapper(io.BytesIO(), encoding="utf-8", write_through=True) for _ in range(2)]
    with mock.patch.object(sys, "stdout", stream[0]), mock.patch.object(sys, "stderr", stream[1]):
        try:
            code = instructions.main(list(arguments))
        except SystemExit as exit_request:
            code = exit_request.code
    for f in stream:
        f.flush()
    return code, *(f.buffer.getvalue().decode("utf-8") for f in stream)


def digits(line: str) -> str:
    """Ligne sans séparateur de milliers éventuel."""
    return re.sub(r"(?<=\d)[ _,.'\u00a0\u202f](?=\d{3}(?!\d))", "", line)


class ReadingAndMeasuring(unittest.TestCase):
    """C18 : lire un compte, trouver les benchmarks, lister et mesurer leurs cas."""

    @classmethod
    def setUpClass(cls):
        cls.directory = common.fresh_directory("mesure_instructions")
        common.write_files(cls.directory, {"valgrind.py": FAKE_VALGRIND, "banc.py": FAKE_BENCHMARK})
        cls.valgrind = [*PYTHON, str(cls.directory / "valgrind.py")]
        cls.bench = [*PYTHON, str(cls.directory / "banc.py")]
        cls.missing_program = str(cls.directory / "programme-absent")

    def test_C18_lire_compte(self):
        """C18 : total de Ir, à n'importe quelle place ; juste au plancher admis, juste en dessous refusé ; lignes
        manquantes, incomplètes ou illisibles refusées."""
        self.assertEqual(instructions.read_count(OUTPUT.format(14067903)), 14067903)
        self.assertEqual(instructions.read_count(OUTPUT.format(instructions.FLOOR)), instructions.FLOOR)
        several = OUTPUT.replace("events: Ir", "events: Dr Ir Dw").format("7 1234567 8")
        self.assertEqual(instructions.read_count(several), 1234567)
        passed = OUTPUT.format(COUNT)
        for name, text in {
            "sous le plancher": OUTPUT.format(instructions.FLOOR - 1),
            "sans events": passed.replace("events: Ir\n", ""),
            "sans summary": passed.replace(f"\nsummary: {COUNT}", ""),
            "summary trop courte": several.replace(" 8\n", "\n"),
            "summary trop longue": OUTPUT.format(f"{COUNT} 5"),
            "sans Ir": passed.replace("events: Ir", "events: Dr"),
            "total illisible": OUTPUT.format("beaucoup"),
            "fichier vide": "",
        }.items():
            with self.subTest(case=name), self.assertRaises(instructions.MeasurementError):
                instructions.read_count(text)

    def test_C18_programmes(self):
        """C18 : benchmarks construits, triés par brique, avec ou sans .exe ; erreur s'il n'y en a aucun."""
        build = self.directory / "build"
        common.write_files(build, {"libs/spatial/alife_spatial_bench": "", "libs/core/alife_core_bench.exe": "",
                                   "libs/core/alife_core_tests": "", "libs/geo/alife_core_bench": "",
                                   "apps/x/alife_x_bench": "", "libs/spatial/alife_spatial_bench.pdb": ""})
        found = instructions.programs(build)
        self.assertEqual([brick for brick, _ in found], ["core", "spatial"])
        self.assertEqual([[Path(word).resolve() for word in command] for _, command in found],
                         [[(build / "libs/core/alife_core_bench.exe").resolve()],
                          [(build / "libs/spatial/alife_spatial_bench").resolve()]])
        for empty in (self.directory / "build" / "apps", self.directory / "build-absent"):
            with self.subTest(directory=empty.name), self.assertRaises(instructions.ConfigurationError):
                instructions.programs(empty)

    def test_C18_noms_des_cas(self):
        """C18 : noms dans l'ordre donné par le programme ; erreur si la liste échoue, est vide ou ne se lance pas."""
        self.assertEqual(instructions.case_names(self.bench), ["un cas", "plante", "autre-cas_2"])
        for program in ([*self.bench, "echec"], [*self.bench, "vide"], [self.missing_program]):
            with self.subTest(program=program[-1]), self.assertRaises(instructions.MeasurementError):
                instructions.case_names(program)

    def test_C18_mesurer_cas(self):
        """C18 : commande du contrat ; refus d'un code non nul malgré un fichier complet, d'un fichier absent, d'une
        zone vide, d'un cas trop long, d'un nom que Catch2 lirait comme un filtre ; Valgrind absent."""
        self.assertEqual(instructions.measure_case(self.valgrind, self.bench, "10 cas_de-test"), COUNT)
        for name in ("plante", "sans fichier", "zone vide", "cas*", "cas [x]", "un, deux", "~cas", "été", "a:b"):
            with self.subTest(name=name), self.assertRaises(instructions.MeasurementError):
                instructions.measure_case(self.valgrind, self.bench, name)
        with mock.patch.object(instructions, "TIMEOUT", 0.1), self.assertRaises(instructions.MeasurementError):
            instructions.measure_case(self.valgrind, self.bench, "cas lent")
        with self.assertRaises(instructions.ConfigurationError):
            instructions.measure_case([self.missing_program], self.bench, "un cas")

    def test_C18_mesurer(self):
        """C18 : un cas en échec est noté avec sa raison sans arrêter les autres ; une liste en échec aussi, sous le
        nom <brique>:*."""
        measurements = instructions.measure(self.valgrind, [("core", self.bench), ("spatial", [*self.bench, "echec"])])
        self.assertEqual(measurements.counts, {"core:un cas": COUNT, "core:autre-cas_2": COUNT})
        self.assertEqual(set(measurements.failures), {"core:plante", "spatial:*"})
        for reason in measurements.failures.values():
            self.assertRegex(reason, r"\A.+\Z")
        with self.assertRaises(instructions.ConfigurationError):
            instructions.measure([self.missing_program], [("core", self.bench)])

    def test_C18_main_mesurer(self):
        """C18 : code 0 et raison notée même si un benchmark ne se lance pas ; code 2 sans aucun benchmark."""
        build, output = self.directory / "build-main", self.directory / "mesures.json"
        common.write_files(build, {"libs/core/alife_core_bench": "pas un programme"})
        code, text, _ = run_main("measure", "--build", str(build), "--output", str(output),
                                 "--valgrind", sys.executable)
        self.assertEqual(code, 0)
        self.assertRegex(text, r"(?m)^NON MESURE core:\* : .+$")
        self.assertEqual(set(json.loads(output.read_text(encoding="utf-8"))["failures"]), {"core:*"})
        code, _, error_output = run_main("measure", "--build", str(self.directory / "build-absent"), "--output",
                                         str(output))
        self.assertEqual(code, 2)
        self.assertRegex(error_output, r"(?m)^ERREUR ")

    @unittest.skipUnless(os.name == "posix", "un script Python ne se lance pas seul sous Windows")
    def test_C18_main_mesurer_complet(self):
        """C18 : la commande entière, avec un benchmark et un Valgrind qui se lancent ; Valgrind introuvable : code 2."""
        build, output = self.directory / "build-complet", self.directory / "complet.json"
        common.write_files(build, {"libs/core/alife_core_bench": FAKE_BENCHMARK, "valgrind": FAKE_VALGRIND})
        for program in (build / "libs/core/alife_core_bench", build / "valgrind"):
            program.chmod(0o755)
        arguments = ("measure", "--build", str(build), "--output", str(output), "--valgrind")
        code, text, _ = run_main(*arguments, str(build / "valgrind"))
        self.assertEqual(code, 0)
        self.assertRegex(text, rf"(?m)^COMPTE core:un cas : {COUNT}$")
        self.assertRegex(text, r"(?m)^NON MESURE core:plante : .+$")
        measurements = instructions.read_measurements(output.read_text(encoding="utf-8"))
        self.assertEqual(measurements.counts, {"core:un cas": COUNT, "core:autre-cas_2": COUNT})
        code, _, error_output = run_main(*arguments, self.missing_program)
        self.assertEqual(code, 2)
        self.assertRegex(error_output, r"(?m)^ERREUR ")


class ComparisonTests(unittest.TestCase):
    """C18 : juger la tête par rapport à la base, écrire et relire les mesures."""

    def judge(self, base: dict[str, int], head: dict[str, int], failures: dict[str, str] | None = None, **options):
        return instructions.compare(instructions.Measurements(counts=base),
                                    instructions.Measurements(counts=head, failures=failures or {}), **options)

    def test_C18_comparer_lignes(self):
        """C18 : une ligne par cas, dans l'ordre des noms, avec son préfixe, ses comptes et son écart ; puis ECHEC."""
        base = instructions.Measurements({"a:baisse": 4_000_000, "a:disparu": 5_000_000, "a:hausse": 2_000_000,
                                          "a:rate": 6_000_000},
                                         {"b:nouveau": "squelette"})
        head = instructions.Measurements({"b:nouveau": 1_234_567, "a:hausse": 3_000_000, "a:baisse": 3_000_000},
                                         {"a:rate": "plantage", "b:rate aussi": "plantage"})
        verdict = instructions.compare(base, head)
        self.assertFalse(verdict.passed)
        expected = (("MESURE", "a:baisse", "4000000", "3000000"), ("DISPARU", "a:disparu"),
                    ("HAUSSE", "a:hausse", "2000000", "3000000"), ("NON MESURE", "a:rate"),
                    ("SANS BASE", "b:nouveau", "1234567"), ("NON MESURE", "b:rate aussi"), ("ECHEC",))
        self.assertEqual(len(verdict.lines), len(expected), verdict.lines)
        for line, (prefix, *content) in zip(verdict.lines, expected):
            with self.subTest(expected=prefix, line=line):
                self.assertTrue(line.startswith(prefix + " "))
                for piece in content:
                    self.assertIn(piece, digits(line))
        self.assertRegex(verdict.lines[0], r"25([.,]0+)?\s*%")
        self.assertRegex(verdict.lines[2], r"50([.,]0+)?\s*%")

    def test_C18_comparer_verdicts(self):
        """C18 : hausse de 10 % exactement admise, une instruction de plus refusée, en entiers exacts ; baisse et cas
        nouveau admis ; chaque manquement seul suffit ; rien de comparable est un manquement."""
        one, large = {"a:x": 1_000_000}, 10**17
        new = {"a:x": 1_000_000, "b:y": 5_000_000}
        cases = {
            "égalité": (self.judge(one, one), True),
            "10 % exactement": (self.judge(one, {"a:x": 1_100_000}), True),
            "une instruction de plus": (self.judge(one, {"a:x": 1_100_001}), False),
            "une de plus, grand nombre": (self.judge({"a:x": large}, {"a:x": large // 10 * 11 + 1}), False),
            "baisse de moitié": (self.judge({"a:x": 4_000_000}, {"a:x": 2_000_000}), True),
            "seuil de 20 %": (self.judge(one, {"a:x": 1_150_000}, threshold=20), True),
            "seuil nul": (self.judge(one, {"a:x": 1_000_001}, threshold=0), False),
            "nouveau": (self.judge(one, new), True),
            "disparu": (self.judge(new, one), False),
            "non mesuré": (self.judge(new, one, {"b:y": "plantage"}), False),
            "non mesuré et nouveau": (self.judge(one, one, {"b:y": "plantage"}), False),
            "rien de comparable": (self.judge({}, one), False),
            "aucune mesure": (self.judge({}, {}), False),
        }
        for name, (verdict, passed) in cases.items():
            with self.subTest(case=name, lines=verdict.lines):
                self.assertIs(verdict.passed, passed)
                self.assertTrue(verdict.lines[-1].startswith("OK" if passed else "ECHEC"))

    def test_C18_json(self):
        """C18 : mesures relues à l'identique ; objet à deux clés ; toute autre forme refusée."""
        measurements = instructions.Measurements({"core:un cas": 123456789012},
                                                 {"spatial:*": "code 3 : arrêt « brutal »"})
        text = instructions.measurements_text(measurements)
        self.assertEqual(instructions.read_measurements(text), measurements)
        self.assertEqual(json.loads(text), {"counts": measurements.counts, "failures": measurements.failures})
        for wrong in ("", "pas du JSON", "[]", '{"counts": {}}', '{"failures": {}}', '{"counts": [], "failures": {}}',
                      '{"counts": {"a": "12"}, "failures": {}}', '{"counts": {"a": 1.5}, "failures": {}}',
                      '{"counts": {}, "failures": {"a": 3}}'):
            with self.subTest(text=wrong), self.assertRaises(instructions.ConfigurationError):
                instructions.read_measurements(wrong)

    def test_C18_main_comparer(self):
        """C18 : codes de sortie 0, 1 et 2 ; seuil ; ligne ERREUR pour un fichier absent ou mal formé et pour des
        arguments invalides ; même verdict en lançant le script."""
        directory = common.fresh_directory("mesure_instructions_comparer")
        contents = {"base": {"a:x": 1_000_000}, "bonne": {"a:x": 1_100_000}, "haute": {"a:x": 1_150_000}}
        common.write_files(directory, {
            f"{name}.json": instructions.measurements_text(instructions.Measurements(counts=counts))
            for name, counts in contents.items()})
        common.write_files(directory, {"mauvais.json": "{"})

        def arguments(head: str, *others: str) -> list[str]:
            return ["compare", "--base", str(directory / "base.json"), "--head", str(directory / f"{head}.json"),
                    *others]

        for expected, prefix, call in ((0, "OK", arguments("bonne")), (1, "ECHEC", arguments("haute")),
                                       (0, "OK", arguments("haute", "--threshold", "20"))):
            with self.subTest(code=expected, call=call[4:]):
                code, output, _ = run_main(*call)
                self.assertEqual(code, expected)
                self.assertTrue(output.splitlines()[-1].startswith(prefix), output)
        for call in (arguments("absent"), arguments("mauvais"), arguments("bonne")[:3], ["inconnue"]):
            with self.subTest(error_output=call[-1]):
                code, _, error_output = run_main(*call)
                self.assertEqual(code, 2)
                self.assertRegex(error_output, r"(?m)^ERREUR ")
        res = common.run_python(common.script("measure_instructions"), *arguments("haute"))
        self.assertEqual(res.code, 1, res.summary())
        self.assertTrue(res.output_bytes.decode("utf-8").splitlines()[-1].startswith("ECHEC"), res.summary())


# ---------------------------------------------------------------------------
# C19 : étape de CI
# ---------------------------------------------------------------------------

SCRIPT = "head/tools/measure_instructions.py"
#: Interface G : les trois commandes de l'étape, dans l'ordre.
COMMANDS = [
    ["python", SCRIPT, "measure", "--build", "gate/build/release", "--output", "instructions-gate.json"],
    ["python", SCRIPT, "measure", "--build", "head/build/release", "--output", "instructions-head.json"],
    ["python", SCRIPT, "compare", "--base", "instructions-gate.json", "--head", "instructions-head.json"],
]


def cost_defects(text: str) -> list[str]:
    """Manquements du job integrite à l'interface G ; liste vide si conforme."""
    job = test_ci.jobs(test_ci_windows.without_comments(text)).get("integrite", [])
    steps = test_ci_windows.steps(job)
    commands = [test_ci_conditions.commands(step) for step in steps]

    def indices_of(pattern: str) -> list[int]:
        return [k for k, lines in enumerate(commands) if any(re.search(pattern, line) for line in lines)]

    build_indices = indices_of(r"\bcmake --build --preset release\b")
    measure_indices = indices_of(re.escape("measure_instructions.py"))
    if len(build_indices) != 1 or len(measure_indices) != 1:
        return [f"{len(build_indices)} étape(s) de compilation et {len(measure_indices)} étape(s) de mesure au lieu d'une"]
    build_index, measure_index = build_indices[0], measure_indices[0]
    defects: list[str] = []
    install_indices = indices_of(r"\bapt-get install\b.*\svalgrind(\s|$)")
    if not install_indices or install_indices[0] > build_index:
        defects.append("valgrind n'est pas installé avant la compilation")
    configurations = [shlex.split(line) for lines in commands for line in lines
                      if re.search(r"\bcmake --preset release\b", line)]
    if not configurations or not all("-DBIOME_BUILD_BENCHMARKS=ON" in words for words in configurations):
        defects.append("benchmarks non construits (-DBIOME_BUILD_BENCHMARKS=ON absent)")
    if not re.search(r"\bfor \w+ in (gate head|head gate)\b", "\n".join(commands[build_index])):
        defects.append("les deux arbres, gate et head, ne sont pas construits par la même étape")
    if measure_index <= build_index:
        defects.append("mesure avant la compilation")
    condition = test_ci_conditions.normalize(test_ci_windows.condition(steps[measure_index]))
    if condition != test_ci_conditions.GATE_CONDITION:
        defects.append(f"condition de l'étape de mesure : « {condition} »")
    if [shlex.split(line) for line in commands[measure_index]] != COMMANDS:
        defects.append(f"commandes de mesure : {commands[measure_index]}")
    return defects


class CiStep(unittest.TestCase):
    """C19 : le job integrite mesure la porte, puis la tête, et les compare."""

    def test_C19_workflow_du_depot(self):
        """C19 : valgrind installé, benchmarks construits dans les deux arbres, puis les trois commandes de l'interface
        G, dans cet ordre et avec ces dossiers."""
        defects = cost_defects(test_ci.CI_PATH.read_text(encoding="utf-8"))
        self.assertEqual(defects, [], "\n".join(defects))

    def test_C19_controle_du_controle(self):
        """Contrôle de la vérification : le workflow conforme passe ; chaque variante fautive est détectée."""
        passed = test_ci_conditions.VALID_CI
        self.assertEqual(cost_defects(passed), [])
        beginning, step = passed.rsplit("      - name: Coût", 1)
        step = "      - name: Coût" + step
        build_step = "      - name: Tests découverts"
        compare = f"          {shlex.join(COMMANDS[2])}\n"
        lines = step.splitlines(keepends=True)
        faulty = {
            "étape absente": beginning,
            "comparaison absente": passed.replace(compare, ""),
            "comparaison en commentaire": passed.replace(compare, compare.replace("python", "# python")),
            "base et tête échangées": passed.replace("--base instructions-gate.json --head instructions-head.json",
                                                     "--base instructions-head.json --head instructions-gate.json"),
            "tête mesurée deux fois": passed.replace("--build gate/build", "--build head/build"),
            "comparaison avant la mesure": beginning + "".join(lines[:3] + [lines[5], *lines[3:5]]),
            "seuil relevé": passed.replace(compare, compare.replace("\n", " --threshold 50\n")),
            "étape avant la compilation": beginning.replace(build_step, step + build_step),
            "étape sans condition": beginning + step.replace("        if: steps.gate.outputs.commit != ''\n", ""),
            "valgrind non installé": passed.replace(" valgrind\n", "\n"),
            "benchmarks non construits": passed.replace(" -DBIOME_BUILD_BENCHMARKS=ON", ""),
            "benchmarks désactivés": passed.replace("BENCHMARKS=ON", "BENCHMARKS=OFF"),
            "un seul arbre": passed.replace("in gate head;", "in head;"),
        }
        for name, text in faulty.items():
            with self.subTest(faute=name):
                self.assertNotEqual(text, passed, "variante identique au workflow conforme")
                self.assertNotEqual(cost_defects(text), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
