# SPDX-License-Identifier: MIT
"""Campagne sur un ordinateur : ``tools/campaign.py`` (T0.13, critères C9 à C12), et reprise d'un historique d'avant
T0.19 (T0.19, critères C13 et C14, règles H1 à H9 : tests ``test_…_T19_…``).

Aucune compilation, aucun vrai ``biome-headless`` : un seul script, ``FAKE``, joue ``cmake`` et le programme. Il lit ce
qu'il doit faire dans ``situation.json``, note chaque appel dans ``calls.jsonl``, et rend le code demandé. Le vrai
programme est lancé par ``headless:campagne``.

La mise en page du rapport est libre : ne sont cherchés que les mots, les codes, les noms et les tables que promet
l'en-tête du script. Aucune durée n'est jugée : quand un temps compte, l'horloge est fausse, et c'est le faux programme
qui l'avance.
"""

from __future__ import annotations

import contextlib
import csv
import dataclasses
import io
import json
import os
import platform
import re
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from collections.abc import Callable, Iterator
from pathlib import Path
from unittest import mock

import common

campaign_tool = common.import_tool("campaign")

#: Interpréteur des faux programmes, sans modules d'installation : démarrage plus rapide.
PYTHON = [sys.executable, "-ISB"]
SYSTEM = platform.system().lower()
OTHER_SYSTEM = "linux" if SYSTEM == "windows" else "windows"
PROCESSOR = platform.processor() or platform.machine()

#: Ce que FAKE écrit pendant une compilation : des octets qui ne sont pas de l'UTF-8, comme un compilateur en français
#: sous Windows, et des fins de ligne de Windows.
NOISE = b"g\xe9n\xe9ration du code\r\nfini \xff\n"

FAKE = r'''
import json, os, re, signal, sys, time
tool, directory, arguments = sys.argv[1], sys.argv[2], sys.argv[3:]
if arguments == ["--version"]:
    print("cmake version 3.31.6")
    sys.exit(0)

def read(name, default=""):
    try:
        with open(os.path.join(directory, name), encoding="utf-8") as file:
            return file.read()
    except FileNotFoundError:
        return default

def write(path, text, mode="w"):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, mode, encoding="utf-8", newline="\n") as file:
        file.write(text)

def options(words):
    return {words[i]: words[i + 1] for i in range(len(words) - 1) if words[i].startswith("-")}

def finish(rule):
    for stream, key in ((sys.stdout, "output"), (sys.stderr, "errors")):
        stream.buffer.write(rule.get(key, "").encode("utf-8"))
        stream.flush()
    if rule.get("hangs"):
        signal.signal(signal.SIGINT, signal.SIG_DFL)
        write(os.path.join(directory, "hanging"), "")
        time.sleep(30)
    sys.exit(rule.get("code", 0))

situation = json.loads(read("situation.json"))
calls = [json.loads(line) for line in read("calls.jsonl").splitlines()]
call = {"tool": tool, "arguments": arguments, "options": options(arguments)}
rule = {}

if tool == "cmake":
    call["name"] = "build" if "--build" in arguments else "configure"
    write(os.path.join(directory, "calls.jsonl"), json.dumps(call) + "\n", "a")
    for one in situation["rules"]:
        if one["name"] == call["name"]:
            rule.update(one)
    sys.stdout.buffer.write(bytes(situation["noise"]))
    sys.stdout.flush()
    if call["name"] == "configure":
        write(os.path.join(call["options"]["-B"], "CMakeFiles", "3.31.6", "CMakeCXXCompiler.cmake"),
              'set(CMAKE_CXX_COMPILER_ID "Faux")\nset(CMAKE_CXX_COMPILER_VERSION "1.2.3")\n')
    elif situation["built_program"]:
        program = os.path.join(call["options"]["--build"], "apps", "headless", "biome-headless")
        write(program, situation["built_program"])
        os.chmod(program, 0o755)
    finish(rule)

scenario = next(word for word in arguments if word.endswith(".toml"))
with open(scenario, encoding="utf-8") as file:
    name = re.search(r'^name = "(\w+)"', file.read(), re.MULTILINE).group(1)
threads = call["options"].get("--threads-per-seed", "")
call.update(name=name, scenario=os.path.abspath(scenario), output=os.path.abspath(call["options"]["--output"]))
launch = 1 + sum((c["name"], c["options"].get("--threads-per-seed", "")) == (name, threads) for c in calls)
write(os.path.join(directory, "calls.jsonl"), json.dumps(call) + "\n", "a")
for one in situation["rules"]:
    if one["name"] == name and one.get("threads", threads) == threads and one.get("launch", launch) == launch:
        rule.update(one)
write(os.path.join(directory, "clock"), str(int(read("clock", "0")) + rule.get("duration", 8)))
result = os.path.join(call["output"], name)
if os.path.exists(result):
    finish({"code": 2, "errors": "biome-headless : ce dossier existe déjà\n"})
if rule.get("code", 0) in (0, 1):
    passed = "true" if rule.get("code", 0) == 0 else "false"
    verdict = f'scenario = "{name}"\npassed = {passed}\nduration_us = 2000000\n\n[[criteria]]\nmetric = "particles"\n'
    verdict += 'condition = "at_least"\nvalue = 1.0\nmin_seed_fraction = 1.0\npassed_seeds = 1\n'
    verdict += f"passed = {passed}\n"
    for seed, state in rule.get("states", situation["states"][name]):
        verdict += f'\n[[seeds]]\nseed = {seed}\nhash = "{state}"\nrejections = 0\npassed = [{passed}]\n'
        verdict += f'values = [{rule.get("value", "3.0")}]\n'
    write(os.path.join(result, "verdict.toml"), verdict)
    rule.setdefault("output", "rempli      particles, à tout instant\nVERDICT reussi\n")
finish(rule)
'''


def states(name: str, *seeds: int) -> dict[int, str]:
    """Des états finaux inventés, tous différents."""
    return {seed: f"0x{(seed * 0x9E3779B97F4A7C15 + sum(name.encode())) % 2**64:016x}" for seed in seeds}


#: États finaux que FAKE rend, scénario par scénario ; les graines de ``p0_bille`` ne sont pas dans l'ordre croissant.
STATES = {
    "p0_bille": states("p0_bille", 7, 9223372036854775807, 2),
    "p0_chute": states("p0_chute", *range(1, 91)),
    "p1_averse": states("p1_averse", 1),
    "speed_crowd": states("speed_crowd", 1),
    "temoin": states("temoin", 1),
}
#: Scénarios de palier du dépôt d'essai, dans l'ordre où ils se lancent.
SCENARIOS = {"scenarios/p0/bille.toml": "p0_bille", "scenarios/p0/chute.toml": "p0_chute",
             "scenarios/p1/averse.toml": "p1_averse"}
CROWD = "scenarios/speed/crowd.toml"


def table_text(name: str, hashes: dict[int, str]) -> str:
    """La table attendue dans un fichier de référence ou dans un rapport, écrite sans l'aide du script."""
    return f"[{name}]\n" + "".join(f'{seed} = "{state}"\n' for seed, state in hashes.items())


def reference_text(tables: dict[str, dict[int, str]]) -> str:
    return "# Un commentaire.\n\n" + "\n".join(table_text(name, hashes) for name, hashes in tables.items())


def scenario_text(name: str) -> str:
    """Assez d'un scénario pour en trouver le nom ; un commentaire en cite un autre."""
    return f'# name = "piege"\n\n[scenario]\nname = "{name}"   # le nom du dossier de résultats\nduration_s = 2\n'


class _Module:
    """Dépôt, faux programme et environnement, communs à tout le module."""

    base: Path
    repository: common.GitRepository
    commit: str
    vcpkg: Path


def setUpModule() -> None:
    common.WORK_DIRECTORY.mkdir(parents=True, exist_ok=True)
    _Module.base = Path(tempfile.mkdtemp(prefix="campagne-", dir=common.WORK_DIRECTORY)).resolve()
    unittest.addModuleCleanup(common.remove, _Module.base)
    _Module.vcpkg = _Module.base / "mon vcpkg"
    common.write_files(_Module.base, {"mon vcpkg/scripts/buildsystems/vcpkg.cmake": "", "fake.py": FAKE})
    environment = mock.patch.dict(os.environ, common.environment({"VCPKG_ROOT": str(_Module.vcpkg)}))
    environment.start()
    unittest.addModuleCleanup(environment.stop)

    directory = _Module.base / "dépôt à essais"
    directory.mkdir()
    _Module.repository = common.GitRepository(directory)
    matching = {name: STATES[name] for name in SCENARIOS.values()}
    wrong = {name: {seed: "0x00000000000000ff" for seed in hashes} for name, hashes in matching.items()}
    _Module.repository.write_files({
        ".gitignore": "/build/\n/runs/\n",
        "conception/07 Tranches/T0.1 - Idée.md": "une idée\n",
        "libs/note.txt": "une note\n",
        "tools/campaign.py": (common.TOOLS_DIRECTORY / "campaign.py").read_bytes(),
        "scenarios/README.md": "mode d'emploi\n",
        "scenarios/p0/notes.md": "pas un scénario\n",
        "scenarios/seeds/jeu.toml": "seeds = [1]\n",
        "scenarios/selfcheck/temoin.toml": scenario_text("temoin"),
        CROWD: scenario_text("speed_crowd"),
        **{path: scenario_text(name) for path, name in reversed(SCENARIOS.items())},
        # Celui de l'autre système est faux : le lire à la place du bon se voit.
        f"scenarios/reference/hashes-{SYSTEM}.toml": reference_text(matching),
        f"scenarios/reference/hashes-{OTHER_SYSTEM}.toml": reference_text(wrong),
    })
    _Module.commit = _Module.repository.commit("dépôt d'essai")


@dataclasses.dataclass
class Outcome:
    """Ce que laisse une campagne."""

    code: int
    screen: list[str]  #: lignes de la sortie standard
    directory: Path  #: de la campagne
    report: str
    calls: list[dict]  #: ceux de FAKE, dans l'ordre

    @property
    def first_line(self) -> str:
        return self.report.splitlines()[0].casefold()

    @property
    def preamble(self) -> str:
        """Le rapport avant son premier tableau : la conclusion et ce qui est à regarder."""
        return "\n".join(self.report.splitlines()[:next(
            (index for index, line in enumerate(self.report.splitlines()) if line.startswith("|")), None)])

    @property
    def table_lines(self) -> list[str]:
        return [line for line in self.report.splitlines() if line.startswith("|")]

    def launched(self) -> list[str]:
        """Noms des compilations et des scénarios lancés, dans l'ordre."""
        return [call["name"] for call in self.calls]


def fake_clock(directory: Path) -> Callable[[], float]:
    """Une horloge que seul FAKE avance, par huitièmes de seconde : tous les temps sont exacts en binaire."""
    def read() -> float:
        file = directory / "clock"
        return int(file.read_text(encoding="utf-8")) / 8 if file.exists() else 0.0
    return read


class CampaignTestCase(unittest.TestCase):
    """De quoi mener une campagne, et ce que toute campagne doit laisser."""

    maxDiff = None

    @staticmethod
    def prepare(*rules: dict) -> Path:
        """Un dossier neuf pour FAKE. Une règle vaut pour un ``name``, au besoin pour un nombre de ``threads`` et un
        rang, ``launch``, parmi les lancements de ce nom avec ce nombre ; elle dit ``code``, ``output``, ``errors``,
        ``states``, ``value``, ``duration`` ou ``hangs``."""
        directory = Path(tempfile.mkdtemp(prefix="essai-", dir=_Module.base))
        CampaignTestCase.prepare_in(directory, *rules)
        return directory

    @staticmethod
    def prepare_in(directory: Path, *rules: dict, built_program: str = "") -> None:
        """``built_program`` : contenu du programme que la compilation doit produire ; rien par défaut."""
        situation = {"rules": rules, "noise": list(NOISE), "built_program": built_program,
                     "states": {name: list(hashes.items()) for name, hashes in STATES.items()}}
        common.write_files(directory, {"situation.json": json.dumps(situation)})

    @staticmethod
    def command(tool: str, directory: Path) -> list[str]:
        return [*PYTHON, str(_Module.base / "fake.py"), tool, str(directory)]

    @staticmethod
    def calls(directory: Path) -> list[dict]:
        file = directory / "calls.jsonl"
        return [json.loads(line) for line in file.read_text(encoding="utf-8").splitlines()] \
            if file.exists() else []

    def run_campaign(self, *rules: dict, points: int | None = 0, code: int | None = None, history: bytes | None = None,
                     processor_count: int = 1, rounds: int = 1, use_fake_clock: bool = False, program: bool = True,
                     screen: type[io.TextIOWrapper] = io.TextIOWrapper, previous: bytes | None = None,
                     output: Path | None = None) -> Outcome:
        """Mène une campagne dans le dépôt d'essai et vérifie son issue. ``points`` : nombre annoncé de points à
        regarder, ``None`` si le contrat ne le fixe pas ; ``code`` : par défaut, 0 sans point, 1 sinon ;
        ``program`` : faux pour laisser le script chercher celui de la compilation ; ``history`` et ``previous`` :
        contenus de ``history.csv`` et de ``historique.csv``, déposés avant dans ``output`` ; celui-ci est, par défaut,
        un dossier neuf."""
        directory = self.prepare(*rules)
        output = output or directory / "mes résultats" / "campagnes"
        for name, content in (("history.csv", history), ("historique.csv", previous)):
            if content is not None:
                output.mkdir(parents=True, exist_ok=True)
                (output / name).write_bytes(content)
        stream = screen(io.BytesIO(), encoding="utf-8", write_through=True)
        stream.directory = directory  # type: ignore[attr-defined]
        with contextlib.ExitStack() as stack:
            stack.enter_context(mock.patch.object(sys, "stdout", stream))
            if use_fake_clock:
                stack.enter_context(mock.patch.object(time, "perf_counter", fake_clock(directory)))
                if hasattr(campaign_tool, "perf_counter"):  # « from time import perf_counter »
                    stack.enter_context(mock.patch.object(campaign_tool, "perf_counter", fake_clock(directory)))
            returned = campaign_tool.run_campaign(
                _Module.repository.directory, output, cmake=self.command("cmake", directory),
                program=self.command("program", directory) if program else None,
                processor_count=processor_count, rounds=rounds)
        outcome = self.check(returned, stream.buffer.getvalue().decode("utf-8"), directory, output, points)
        self.assertEqual(returned, code if code is not None else 0 if points == 0 else 1, outcome.report)
        self.assertIn("à regarder" if returned else "conforme", outcome.first_line)
        return outcome

    def check(self, code: int, screen: str, directory: Path, output: Path, points: int | None) -> Outcome:
        """Ce qui est vrai de toute campagne : ses fichiers, son affichage, aucun dossier temporaire oublié."""
        campaigns = [path for path in output.iterdir() if path.is_dir()]
        self.assertEqual(len(campaigns), 1, campaigns)
        campaign = campaigns[0]
        self.assertRegex(campaign.name, r"\A\d{4}-\d\d-\d\d_\d{6}\Z")
        report = (campaign / "report.md").read_bytes()
        self.assertNotIn(b"\r", report)
        outcome = Outcome(code, screen.splitlines(), campaign, report.decode("utf-8"), self.calls(directory))
        *steps, path, conclusion = outcome.screen
        self.assertEqual([line for line in steps if not line.startswith("ETAPE ")], [])
        self.assertTrue(path.startswith("RAPPORT "), path)
        self.assertEqual(Path(path.removeprefix("RAPPORT ")), campaign / "report.md")
        if points is None:
            self.assertRegex(conclusion, r"\AECHEC : [1-9]\d* point\(s\) à regarder\Z")
        elif points:
            self.assertEqual(conclusion, f"ECHEC : {points} point(s) à regarder")
        else:
            self.assertRegex(conclusion, r"\AOK\b")
        for call in outcome.calls:
            if call["name"] == "speed_crowd":
                self.assertFalse(Path(call["output"]).exists(), "les résultats chronométrés ne s'effacent pas")
        return outcome

    @staticmethod
    @contextlib.contextmanager
    def replaced_file(relative_path: str, content: bytes | None) -> Iterator[None]:
        """Remplace un fichier du dépôt d'essai, ou l'enlève, pour un moment."""
        path = _Module.repository.directory / relative_path
        before = path.read_bytes()
        try:
            if content is None:
                path.unlink()
            else:
                path.write_bytes(content)
            yield
        finally:
            path.write_bytes(before)


def measurement(**fields) -> campaign_tool.Measurement:
    """Une mesure de la série que donne ``CampaignTestCase.run_campaign`` avec un seul processeur."""
    return dataclasses.replace(
        campaign_tool.Measurement(date="2025-03-04_050607", commit="0123456789ab", modified=False, processor=PROCESSOR,
                                  processor_count=1, compiler="Faux 1.2.3", scenario="speed_crowd", threads=1,
                                  best_ms=10**9, median_ms=10**9),
        **fields)


def history(*measurements: campaign_tool.Measurement) -> bytes:
    return campaign_tool.history_text(measurements).encode("utf-8")


#: Un historique avant T0.19, puis aujourd'hui (T0.19, H3) : ligne de noms, façon d'écrire « modifié », nom du scénario
#: chronométré. Écrits à la main : rien ici ne vient du script.
BEFORE = ("date,commit,modifie,processeur,processeurs,compilateur,scenario,threads,meilleur_ms,median_ms",
          {True: "oui", False: "non"}, "vitesse_foule")
NOW = ("date,commit,modified,processor,processor_count,compiler,scenario,threads,best_ms,median_ms",
       {True: "yes", False: "no"}, "speed_crowd")


def written_history(era: tuple[str, dict[bool, str], str], *measurements: campaign_tool.Measurement) -> str:
    """Un historique tel que le script de cette époque l'écrit, sans l'aide de celui d'aujourd'hui."""
    names, modified, crowd = era
    text = io.StringIO(newline="")
    writer = csv.writer(text, lineterminator="\n")
    writer.writerow(names.split(","))
    for one in measurements:
        writer.writerow([one.date, one.commit, modified[one.modified], one.processor, one.processor_count, one.compiler,
                         crowd if one.scenario == "speed_crowd" else one.scenario, one.threads, one.best_ms,
                         one.median_ms])
    return text.getvalue()


#: Sur le modèle de l'historique du portable d'Alexandre : trois campagnes, quatre niveaux, un processeur dont le nom
#: contient une virgule. Meilleurs temps des deux premières : ``scenarios/rapports/palier-0.md``, aux arrondis près ; le
#: reste est inventé.
LAPTOP = [measurement(date=date, commit=commit, processor="AMD64 Family 23 Model 96 Stepping 1, AuthenticAMD",
                      processor_count=12, compiler="MSVC 19.44.35230.0", threads=threads, best_ms=best_ms,
                      median_ms=best_ms + 40)
          for date, commit, times in (("2026-12-27_150412", "e7ccb1e00000", (6707, 3290, 1465, 1111)),
                                      ("2026-12-27_151033", "e7ccb1e00000", (6197, 3269, 1470, 1117)),
                                      ("2026-12-28_091502", "c891e7f00000", (6245, 3301, 1482, 1124)))
          for threads, best_ms in zip((1, 2, 6, 12), times)]


# --- C9 et C10 : fonctions pures --------------------------------------------------------------------------------------


class PureFunctions(unittest.TestCase):
    """C9 : commandes, compilateur, niveaux, états finaux."""

    maxDiff = None

    def test_C9_commandes_de_compilation(self):
        """C9 : les options du contrat, toutes et elles seules, sous Windows et sous Linux ; ordre libre."""
        repository, vcpkg = Path("un dossier").resolve() / "biome", Path("un dossier").resolve() / "vcpkg"
        build = repository / "build" / "campaign"
        for windows, specific in {True: ["-A x64"], False: ["-DCMAKE_BUILD_TYPE=Release"]}.items():
            with self.subTest(windows=windows):
                configure_command, build_command = campaign_tool.build_commands(repository, vcpkg, windows,
                                                                                ["outil", "cmake"])
                self.assertEqual(configure_command[:2], ["outil", "cmake"])
                options, remaining = [], iter(configure_command[2:])
                for word in remaining:
                    options.append(f"{word} {next(remaining)}" if word in ("-S", "-B", "-A") else word)
                self.assertCountEqual(options, [
                    "--fresh", f"-S {repository}", f"-B {build}",
                    f"-DCMAKE_TOOLCHAIN_FILE={vcpkg.as_posix()}/scripts/buildsystems/vcpkg.cmake",
                    "-DBIOME_BUILD_TESTS=OFF", "-DBIOME_WERROR=OFF", *specific])
                self.assertEqual(build_command, ["outil", "cmake", "--build", str(build), "--config", "Release",
                                                 "--parallel"])
        self.assertEqual([command[0] for command in campaign_tool.build_commands(repository, vcpkg, False)],
                         ["cmake", "cmake"])

    def test_C9_compilateur(self):
        """C9 : nom et version, au milieu de lignes qui leur ressemblent ; « inconnu » s'il en manque une."""
        lines = ['set(CMAKE_CXX_COMPILER "/usr/bin/c++")', "set(CMAKE_CXX_COMPILER_ID_RUN 1)",
                 'set(CMAKE_CXX_COMPILER_ID "{}")', 'set(CMAKE_CXX_COMPILER_VERSION "{}")',
                 'set(CMAKE_CXX_COMPILER_VERSION_INTERNAL "")', 'set(CMAKE_CXX_PLATFORM_ID "Linux")',
                 'set(CMAKE_CXX_COMPILER_FRONTEND_VARIANT "GNU")']
        def content(name: str, version: str, without: int | None = None) -> str:
            kept = [line for index, line in enumerate(lines) if index != without]
            return "\n".join(kept).replace('_ID "{}"', f'_ID "{name}"').replace("{}", version) + "\n"
        with tempfile.TemporaryDirectory(dir=_Module.base) as base:
            for index, (text, expected) in enumerate([
                    (content("MSVC", "19.44.35230.0"), "MSVC 19.44.35230.0"),
                    (content("Clang", "18.1.3"), "Clang 18.1.3"),
                    (content("Clang", "18.1.3", without=2), "inconnu"),
                    (content("Clang", "18.1.3", without=3), "inconnu"),
                    (None, "inconnu")]):
                with self.subTest(expected=expected, index=index):
                    build = Path(base) / str(index)
                    if text is not None:
                        common.write_files(build, {"CMakeFiles/4.3.1/CMakeCXXCompiler.cmake": text})
                    self.assertEqual(campaign_tool.compiler_name(build), expected)

    def test_C9_niveaux(self):
        """C9 : 1, 2, la moitié arrondie vers le bas, tous ; sans doublon, et chacun ramené à 256 au plus."""
        for processor_count, expected in {1: [1], 2: [1, 2], 3: [1, 2, 3], 4: [1, 2, 4], 5: [1, 2, 5], 6: [1, 2, 3, 6],
                                          7: [1, 2, 3, 7], 12: [1, 2, 6, 12], 256: [1, 2, 128, 256],
                                          300: [1, 2, 150, 256], 1024: [1, 2, 256]}.items():
            with self.subTest(processor_count=processor_count):
                self.assertEqual(campaign_tool.levels(processor_count), expected)

    def test_C9_lire_hash(self):
        """C9 : table V de T0.12 ; les graines dans l'ordre du fichier, croissant ou non."""
        verdict_start = ('scenario = "exemple"\npassed = false\nduration_us = 2000000\n\n'
                         '[[criteria]]\nmetric = "particles"\n'
                         'condition = "at_most"\nvalue = 1e+23\nmin_seed_fraction = 1.0\npassed_seeds = 2\n'
                         "passed = true\n")
        blocks = {7: ('\n[[seeds]]\nseed = 7\nhash = "0x000000000000002a"\nrejections = 0\npassed = [true]\n'
                      "values = [1e+06]\n"),
                  9223372036854775807: ('\n[[seeds]]\nseed = 9223372036854775807\nhash = "0xfedcba9876543210"\n'
                                        "rejections = 1\npassed = [true]\nvalues = [-0.5]\n")}
        hashes = {7: "0x000000000000002a", 9223372036854775807: "0xfedcba9876543210"}
        for order in ([7, 9223372036854775807], [9223372036854775807, 7]):
            with self.subTest(order=order):
                read_back = campaign_tool.read_hashes(verdict_start + "".join(blocks[seed] for seed in order))
                self.assertEqual(list(read_back.items()), [(seed, hashes[seed]) for seed in order])

    def test_C9_table_et_references(self):
        """C9 : une table s'écrit comme promis ; un fichier de plusieurs se relit à l'identique, ordre compris."""
        self.assertEqual(campaign_tool.reference_table("p0_bille", STATES["p0_bille"]).splitlines(),
                         table_text("p0_bille", STATES["p0_bille"]).splitlines())
        dice = common.random_generator()
        for _ in range(common.CASE_COUNT):
            tables = {}
            for name in dice.sample(["p0_a", "p0_b", "p1_a", "p", "p0_a_2"], dice.randint(1, 5)):
                seeds = {dice.randrange(2 ** dice.choice([3, 32, 63])) for _ in range(dice.randint(1, 20))}
                tables[name] = {seed: f"0x{dice.randrange(2 ** dice.choice([4, 64])):016x}"
                                for seed in dice.sample(sorted(seeds), len(seeds))}
            text = "# des commentaires\n#\n"
            for name, hashes in tables.items():
                text += "\n" * dice.randint(0, 2) + campaign_tool.reference_table(name, hashes).rstrip("\n") + "\n"
            for name, hashes in tables.items():
                self.assertEqual(list((campaign_tool.read_references(text, name) or {}).items()), list(hashes.items()),
                                 text)
            self.assertIsNone(campaign_tool.read_references(text, "p0"))
        self.assertIsNone(campaign_tool.read_references("", "p0_a"))

    def test_C9_lignes_refusees(self):
        """C9 : toute autre ligne est refusée avec son numéro, même dans la table d'un autre scénario."""
        valid_hash = "aaaaaaaaaaaaaaaa"
        # La ligne fautive est la 17e ; le message peut la citer, mais 17 n'y est pas.
        inside_a_table = f'# rien\n[p0_a]\n4 = "0x{valid_hash}"\n' + "#\n" * 13
        before_any_table = "#\n" * 16
        faulty_lines = [(inside_a_table, line) for line in (
            '3 = "0xaaaaaaaaaaaaaaa"', f'3 = "0x{valid_hash}a"', f'3 = "0x{valid_hash.upper()}"',
            f'3 = "{valid_hash}"', f"3 = 0x{valid_hash}",
            f'3 = "0x{valid_hash}"  # un commentaire', f'seed = "0x{valid_hash}"', "[[p0_a]]", "[p0_a", "du texte",
            f'4 = "0x{valid_hash}"', "[p0_a]")]  # les deux dernières : graine répétée, table répétée
        faulty_lines.append((before_any_table, f'4 = "0x{valid_hash}"'))
        for beginning, faulty_line in faulty_lines:
            for requested in ("p0_a", "p0_b", "absent"):
                with self.subTest(line=faulty_line, requested=requested, inside_a_table=beginning is inside_a_table):
                    with self.assertRaises(campaign_tool.CampaignError) as rejection:
                        campaign_tool.read_references(
                            beginning + faulty_line + f'\n[p0_b]\n4 = "0x{valid_hash}"\n', requested)
                    self.assertRegex(str(rejection.exception), r"\b17\b")


class History(unittest.TestCase):
    """C10 : comparer, écrire et relire."""

    maxDiff = None

    def test_C10_table_H(self):
        """C10 : table H. La référence est la meilleure des trois premières campagnes de la série, et ne bouge plus."""
        past = [measurement(best_ms=1000, median_ms=1000, modified=True),
                *(measurement(best_ms=time_ms, median_ms=median, commit=commit) for time_ms, median, commit in
                  [(1200, 1201, "a" * 12), (1100, 1900, "b" * 12), (1300, 1301, "c" * 12), (900, 901, "d" * 12)])]
        def compare(series: list[campaign_tool.Measurement], time_ms: int, **fields) -> tuple:
            actual = campaign_tool.compare(
                series, measurement(best_ms=time_ms, median_ms=5000, commit="e" * 12, **fields))
            difference = None if actual.difference is None else round(actual.difference, 6)
            return actual.reference_ms, difference, actual.is_slower
        self.assertEqual(compare(past, 1210), (1100, 10.0, False))
        self.assertEqual(compare(past, 1211), (1100, 10.090909, True))
        self.assertEqual(compare(past, 990), (1100, -10.0, False))
        self.assertEqual(compare([past[1]], 1200), (1200, 0.0, False))
        no_reference = (None, None, False)
        self.assertEqual(compare([], 1200), no_reference)
        self.assertEqual(compare([past[0]], 1200), no_reference)
        for fields in ({"processor": "un autre"}, {"processor_count": 2}, {"compiler": "Faux 1.2.4"},
                       {"scenario": "vitesse_autre"}, {"threads": 2}):
            with self.subTest(**fields):
                self.assertEqual(compare(past, 5000, **fields), no_reference)
                # Les campagnes d'une autre série ne comptent pas non plus parmi les trois premières.
                others = [dataclasses.replace(measurement(best_ms=1), **fields)] * 3
                self.assertEqual(compare([*others, *past], 1210), (1100, 10.0, False))
        # Une campagne sur un dépôt modifié se compare comme une autre.
        self.assertEqual(compare(past, 1211, modified=True), (1100, 10.090909, True))

    def test_C10_historique_relu_a_l_identique(self):
        """C10 : écrire puis lire ne change rien, même avec une virgule ou un guillemet dans un nom de processeur."""
        intel = "Intel64 Family 6, GenuineIntel"
        text = campaign_tool.history_text([measurement(processor=intel, modified=True, best_ms=5130)])
        self.assertEqual(list(csv.reader(io.StringIO(text))), [
            ["date", "commit", "modified", "processor", "processor_count", "compiler", "scenario", "threads",
             "best_ms", "median_ms"],
            ["2025-03-04_050607", "0123456789ab", "yes", intel, "1", "Faux 1.2.3",
             "speed_crowd", "1", "5130", "1000000000"]])
        self.assertNotIn("\r", text)
        self.assertTrue(text.endswith("\n"))
        dice = common.random_generator()
        for case in range(common.CASE_COUNT):
            measurements = [measurement(
                date=f"2026-12-{dice.randint(10, 28)}_{dice.randrange(240000):06d}", modified=dice.random() < 0.5,
                processor="".join(dice.choices('Aé 6,;"\'()@', k=dice.randint(1, 12))),
                processor_count=dice.randint(1, 256), compiler=dice.choice(["MSVC 19.44.35230.0", "inconnu"]),
                threads=dice.randint(1, 256), best_ms=dice.randrange(10**7), median_ms=dice.randrange(10**7))
                for _ in range(case % 8)]
            self.assertEqual(campaign_tool.read_history(campaign_tool.history_text(measurements)), measurements)
        self.assertEqual(campaign_tool.read_history(""), [])

    def test_C10_historique_refuse(self):
        """C10 : une autre première ligne, une colonne en moins ou en trop, un texte à la place d'un nombre."""
        names, line, _ = campaign_tool.history_text([measurement(processor="P")]).split("\n")
        columns = line.split(",")
        def with_value(index: int, value: str) -> str:
            return "\n".join([names, line, ",".join([*columns[:index], value, *columns[index + 1:]]), ""])
        cases = {"sans la ligne de noms": f"{line}\n", "autre nom": f"{names.replace('threads', 'fils')}\n{line}\n",
                 "points-virgules": f"{names}\n{line}\n".replace(",", ";"),
                 "colonne manquante": f"{names}\n{','.join(columns[:-1])}\n", "colonne en trop": f"{names}\n{line},1\n",
                 "ni oui ni non": with_value(2, "peut-être"),
                 **{f"colonne {index} : {value}": with_value(index, value)
                    for index in (4, 7, 8, 9) for value in ("vite", "1.5")}}
        for name, text in cases.items():
            with self.subTest(case=name), self.assertRaises(campaign_tool.CampaignError):
                campaign_tool.read_history(text)


class PreviousHistory(unittest.TestCase):
    """T0.19, C13 et C14 : trouver un historique d'avant T0.19 et le convertir, sans lancer de campagne."""

    maxDiff = None

    def test_C13_T19_conversion(self):
        """C13 (H3, H4) : l'exemple de la fiche, mot pour mot ; puis l'historique du portable, douze lignes dans leur
        ordre, dont les références sont les meilleurs temps des trois campagnes (H7)."""
        self.assertEqual(
            campaign_tool.convert_history(
                "date,commit,modifie,processeur,processeurs,compilateur,scenario,threads,meilleur_ms,median_ms\n"
                "2026-12-28_225157,15f202b91108,non,x86_64,2,Clang 18.1.3,vitesse_foule,1,5234,5437\n"),
            "date,commit,modified,processor,processor_count,compiler,scenario,threads,best_ms,median_ms\n"
            "2026-12-28_225157,15f202b91108,no,x86_64,2,Clang 18.1.3,speed_crowd,1,5234,5437\n")
        text = campaign_tool.convert_history(written_history(BEFORE, *LAPTOP))
        self.assertEqual(text, written_history(NOW, *LAPTOP))
        past = campaign_tool.read_history(text)
        self.assertEqual([campaign_tool.compare(past, one).reference_ms for one in LAPTOP[:4]],
                         [6197, 3269, 1465, 1111])

    def test_C13_T19_conversion_garde_les_valeurs(self):
        """Invariant : autant de lignes, dans le même ordre, et toutes les autres valeurs, même une virgule, un
        guillemet, ou un mot à traduire dans une colonne où il ne se traduit pas."""
        dice = common.random_generator()
        for case in range(common.CASE_COUNT):
            measurements = [measurement(
                date=f"2026-12-{dice.randint(10, 28)}_{dice.randrange(240000):06d}", modified=dice.random() < 0.5,
                processor=dice.choice(["".join(dice.choices('Aé 6,;"\'()@', k=dice.randint(1, 12))),
                                       "oui", "non", "vitesse_foule", "processeur"]),
                processor_count=dice.randint(1, 256),
                compiler=dice.choice(["MSVC 19.44.35230.0", "inconnu", "oui", "non, ou oui"]),
                scenario=dice.choice(["speed_crowd", "speed_crowd", "vitesse_foule_2", "ma_vitesse_foule", "non"]),
                threads=dice.randint(1, 256), best_ms=dice.randrange(10**7), median_ms=dice.randrange(10**7))
                for _ in range(case % 8)]
            text = campaign_tool.convert_history(written_history(BEFORE, *measurements))
            self.assertEqual(text, written_history(NOW, *measurements))
            self.assertEqual(campaign_tool.read_history(text), measurements)

    def test_C13_T19_ancien_fichier_cherche(self):
        """C13 (H1, H2) : ``historique.csv`` à côté, puis, pour la sortie par défaut seulement, dans
        ``runs/campagnes/`` ; rien si ``history.csv`` est là, même vide. Seule compte l'existence : aucun de ces
        fichiers ne se lit."""
        default, beside, former = "runs/campaigns", "runs/campaigns/historique.csv", "runs/campagnes/historique.csv"
        for case, output, files, expected in (
                ("aucun dossier", default, [], None),
                ("à côté", default, [beside], beside),
                ("à l'ancien endroit", default, [former], former),
                ("aux deux endroits", default, [former, beside], beside),
                ("history.csv est là", default, ["runs/campaigns/history.csv", beside, former], None),
                ("une autre sortie, à côté", "ailleurs", ["ailleurs/historique.csv", former],
                 "ailleurs/historique.csv"),
                ("une autre sortie, rien à côté", "ailleurs", [former, beside], None),
                ("un dossier de même nom, hors de runs", "ailleurs/campaigns",
                 [former, "ailleurs/campagnes/historique.csv"], None)):
            for content in (b"", b"\xff illisible"):
                with self.subTest(case=case, content=content), tempfile.TemporaryDirectory(dir=_Module.base) as base:
                    repository = Path(base) / "dépôt"
                    repository.mkdir()
                    common.write_files(repository, dict.fromkeys(files, content))
                    self.assertEqual(campaign_tool.find_previous_history(repository / output, repository),
                                     None if expected is None else repository / expected)
                    self.assertEqual({path.relative_to(repository).as_posix(): path.read_bytes()
                                      for path in repository.rglob("*") if path.is_file()},
                                     dict.fromkeys(files, content))

    def test_C14_T19_conversion_refusee(self):
        """C14 (H6) : un texte vide, une autre première ligne, une ligne qui ne se lit pas ; avec son numéro."""
        with self.assertRaises(campaign_tool.CampaignError):
            campaign_tool.convert_history("")
        # Aucune valeur ne contient 17, le numéro de la ligne fautive, ni 1 tout seul, celui de la première ligne.
        valid = measurement(date="2025-03-04_050600", processor="P", processor_count=2, compiler="C", threads=2,
                            best_ms=300, median_ms=300)
        text = written_history(BEFORE, *[valid] * 15)
        names, line = text.split("\n")[:2]
        for case, first_line in {"sans la ligne de noms": line, "celle d'aujourd'hui": NOW[0], "vide": "",
                                 "autre nom": names.replace("threads", "fils"), "autre casse": names.upper(),
                                 "autre ordre": names.replace("date,commit", "commit,date"),
                                 "colonne en moins": names.removesuffix(",median_ms"),
                                 "colonne en trop": f"{names},note",
                                 "points-virgules": names.replace(",", ";")}.items():
            with self.subTest(first_line=case):
                with self.assertRaises(campaign_tool.CampaignError) as rejection:
                    campaign_tool.convert_history(text.replace(names, first_line, 1))
                self.assertRegex(str(rejection.exception), r"\b1\b")
        columns = line.split(",")
        def with_value(index: int, value: str) -> str:
            return ",".join([*columns[:index], value, *columns[index + 1:]])
        for case, faulty_line in {
                "colonne manquante": ",".join(columns[:-1]), "colonne en trop": f"{line},4",
                "ni oui ni non": with_value(2, "peut-être"), "déjà traduit": with_value(2, "no"),
                "guillemets mal placés": with_value(3, '"P"x'),
                **{f"colonne {index} : {value}": with_value(index, value)
                   for index in (4, 7, 8, 9) for value in ("vite", "2.5")}}.items():
            with self.subTest(line=case):
                with self.assertRaises(campaign_tool.CampaignError) as rejection:
                    campaign_tool.convert_history(f"{text}{faulty_line}\n{line}\n")
                self.assertRegex(str(rejection.exception), r"\b17\b")


# --- C11 : campagnes conformes ----------------------------------------------------------------------------------------


class PassingCampaign(CampaignTestCase):
    """C11 : une seule campagne, sur quatre processeurs et en trois tours, regardée sous tous ses angles."""

    #: Durée de chaque lancement, en huitièmes de seconde, par nombre de threads puis par tour.
    DURATIONS = {1: (40, 16, 24), 2: (10, 12, 20), 4: (5, 9, 6)}

    outcome: Outcome

    def setUp(self):
        if not hasattr(PassingCampaign, "outcome"):
            PassingCampaign.outcome = self.run_campaign(
                *({"name": "speed_crowd", "threads": str(threads), "launch": index, "duration": duration}
                  for threads, durations in self.DURATIONS.items()
                  for index, duration in enumerate(durations, start=1)),
                processor_count=4, rounds=3, use_fake_clock=True)
        self.campaign = PassingCampaign.outcome.directory

    def test_C11_commandes(self):
        """C11 : compiler, puis chaque scénario de palier par ordre de chemin, puis la vitesse en tours alternés."""
        calls = self.outcome.calls
        repository = _Module.repository.directory
        expected = campaign_tool.build_commands(repository, _Module.vcpkg, os.name == "nt", ["cmake"])
        self.assertEqual([call["arguments"] for call in calls[:2]], [command[1:] for command in expected])
        scenarios, speed_calls = calls[2:2 + len(SCENARIOS)], calls[2 + len(SCENARIOS):]
        self.assertEqual([Path(call["scenario"]) for call in scenarios], [repository / path for path in SCENARIOS])
        for call in scenarios:
            self.assertEqual(call["arguments"][0], "run")
            self.assertEqual((len(call["arguments"]), list(call["options"])), (4, ["--output"]))
            self.assertEqual(Path(call["output"]), self.campaign / "scenarios")
        self.assertEqual({Path(call["scenario"]) for call in speed_calls}, {repository / CROWD})
        self.assertEqual({call["options"]["--threads"] for call in speed_calls}, {"1"})
        levels = [int(call["options"]["--threads-per-seed"]) for call in speed_calls]
        self.assertEqual([sorted(levels[start:start + 3]) for start in range(0, len(levels), 3)], [[1, 2, 4]] * 3)

    def test_C11_fichiers(self):
        """C11 : le dossier de la campagne et les résultats ; le journal, octet pour octet."""
        self.assertEqual({path.name for path in self.campaign.iterdir()},
                         {"log.txt", "report.md", "scenarios"})
        self.assertEqual({path.name for path in (self.campaign / "scenarios").iterdir()}, set(SCENARIOS.values()))
        log = (self.campaign / "log.txt").read_bytes()
        self.assertEqual(log.count(NOISE), 2)
        self.assertIn("rempli      particles, à tout instant\nVERDICT reussi\n".encode(), log)
        commands = [line for line in log.decode("utf-8", errors="replace").splitlines()
                    if line.startswith("$ ") and "fake.py" in line]
        self.assertEqual(len(commands), len(self.outcome.calls))
        def readable(text: str) -> str:  # la façon d'écrire les « \\ » de Windows est libre
            return re.sub(r"\\+", "/", text)
        for command, call in zip(commands, self.outcome.calls):
            for word in call["arguments"]:
                self.assertIn(readable(word), readable(command))

    def test_C11_historique(self):
        """C11 : une ligne par niveau ; le meilleur temps et le temps médian, en millisecondes."""
        text = (self.campaign.parent / "history.csv").read_bytes().decode("utf-8")
        shared = measurement(date=self.campaign.name, commit=_Module.commit[:12], processor_count=4)
        self.assertEqual(campaign_tool.read_history(text), [
            dataclasses.replace(shared, threads=1, best_ms=2000, median_ms=3000),
            dataclasses.replace(shared, threads=2, best_ms=1250, median_ms=1500),
            dataclasses.replace(shared, threads=4, best_ms=625, median_ms=750)])

    def test_C11_rapport_et_ecran(self):
        """C11 : le rapport dit d'où viennent les mesures, une ligne par scénario, le gain ; l'écran, chaque étape."""
        report = self.outcome.report
        for piece in (_Module.commit[:7], platform.system(), PROCESSOR, "Faux 1.2.3"):
            self.assertIn(piece, report)
        self.assertNotIn("modifié", report)
        self.assertNotIn("sans référence", report)
        for path in SCENARIOS:
            self.assertEqual(sum(Path(path).name in line for line in self.outcome.table_lines), 1, path)
        # Temps avec un thread, divisé par le temps avec n : 2 / 1,25 et 2 / 0,625.
        for gain in (r"\b1[,.]60?\b", r"\b3[,.]20?\b"):
            self.assertTrue(any(re.search(gain, line) for line in self.outcome.table_lines), gain)
        steps = [line for line in self.outcome.screen if line.startswith("ETAPE ")]
        self.assertGreaterEqual(len(steps), 1 + len(SCENARIOS) + 3)  # compilation, scénarios, tours


class PassingCampaigns(CampaignTestCase):
    """C11 : ce qui ne change pas le code de sortie."""

    def test_C11_historique_prolonge(self):
        """C11 : la campagne s'ajoute à la suite ; le rapport montre les dix dernières de la série, et elles seules."""
        lines = {}
        for before in (8, 9, 12):
            past = history(
                *[measurement(date="2018-01-01_000000", processor="un autre")] * 3,
                *(measurement(date=f"{2025 if index < 9 else 2019}-01-01_{12 - index:06d}")
                  for index in reversed(range(before))))
            outcome = self.run_campaign(history=past)
            after = (outcome.directory.parent / "history.csv").read_bytes()
            self.assertTrue(after.startswith(past))
            self.assertEqual([one.date for one in campaign_tool.read_history(after.decode("utf-8"))[before + 3:]],
                             [outcome.directory.name])
            for year in ("2018", "2019"):  # une autre série, puis des campagnes trop anciennes
                self.assertNotRegex(outcome.report, rf"(?<!\d){year}(?!\d)")
            lines[before] = len(outcome.table_lines)
        self.assertLess(lines[8], lines[9])
        self.assertEqual(lines[9], lines[12])

    def test_C11_ralentissement(self):
        """C11 : un ralentissement se dit dès la première ligne, sans rien changer au code, au nombre de points, ni à
        l'historique ; s'il y a un point à regarder, il se dit encore avant le premier tableau."""
        slow, normal = history(measurement(best_ms=1)), history(measurement(best_ms=10**9))
        outcome = self.run_campaign(history=slow)
        self.assertRegex(outcome.first_line, r"\bralenti")
        self.assertEqual(
            len(campaign_tool.read_history((outcome.directory.parent / "history.csv").read_text("utf-8"))), 2)
        self.assertNotRegex(self.run_campaign(history=normal).first_line, r"\bralenti")
        outcome = self.run_campaign({"name": "p0_bille", "code": 77}, points=1, history=slow)
        self.assertRegex(outcome.preamble.casefold(), r"\bralenti")

    def test_C11_depot_modifie(self):
        """C11 : le mot y est dès que quelque chose change hors de ``conception/``, et seulement alors."""
        repository = _Module.repository
        def try_case(case: str, modified: bool) -> None:
            with self.subTest(case=case):
                outcome = self.run_campaign()
                read_back = campaign_tool.read_history((outcome.directory.parent / "history.csv").read_text("utf-8"))
                self.assertEqual(([one.modified for one in read_back], "modifié" in outcome.report),
                                 ([modified], modified))
        note_path = "conception/07 Tranches/T0.1 - Idée.md"
        with self.replaced_file(note_path, "une autre idée\n".encode()):
            new_note_path = "conception/08 Références/É.md"
            repository.write_files({new_note_path: "nouvelle"})
            try_case("conception seule", False)
            repository.remove_file(new_note_path)
        with self.replaced_file("libs/note.txt", b"une autre note\n"):
            try_case("un fichier suivi", True)
        repository.write_files({"conception.md": "un voisin, pas le dossier"})
        try_case("un fichier nouveau", True)
        repository.remove_file("conception.md")
        try:
            repository.git("mv", note_path, "libs/idee.md")
            try_case("une note sortie de conception", True)
        finally:
            repository.git("reset", "-q", "--hard")

    def test_C11_sans_reference(self):
        """C11 : un scénario sans table, puis un système sans fichier : « sans référence », et la table obtenue."""
        replaced_file = f"scenarios/reference/hashes-{SYSTEM}.toml"
        without_marble = {name: STATES[name] for name in ("p0_chute", "p1_averse")}
        for case, content, unreferenced in (("scénario", reference_text(without_marble).encode(), ["p0_bille"]),
                                            ("système", None, list(SCENARIOS.values()))):
            with self.subTest(case=case), self.replaced_file(replaced_file, content):
                outcome = self.run_campaign()
                for path, name in SCENARIOS.items():
                    line = next(one for one in outcome.table_lines if Path(path).name in one)
                    self.assertEqual("sans référence" in line, name in unreferenced, line)
                    self.assertEqual(table_text(name, STATES[name]) in outcome.report, name in unreferenced, name)


# --- C12 : campagnes à regarder ou impossibles ------------------------------------------------------------------------


class CampaignsToReview(CampaignTestCase):
    """C12 : un cas à la fois ; le rapport est écrit chaque fois, et dit ce qui s'est passé."""

    def check_history(self, outcome: Outcome, before: bytes, added_count: int) -> None:
        """Rien n'a changé dans ce qu'il y avait avant ; ``added_count`` : lignes de cette campagne."""
        after = (outcome.directory.parent / "history.csv").read_bytes()
        self.assertEqual(after[:len(before)], before)
        self.assertEqual(after[len(before):].count(b"\n"), added_count)

    def test_C12_compilation_impossible(self):
        """C12 : configurer ou compiler échoue : code 2, aucun programme lancé, le code et le journal sont cités."""
        before = history(measurement())
        for name, launched in {"configure": ["configure"], "build": ["configure", "build"]}.items():
            with self.subTest(stage=name):
                outcome = self.run_campaign({"name": name, "code": 77}, points=1, code=2, history=before)
                self.assertEqual(outcome.launched(), launched)
                self.assertRegex(outcome.preamble, r"\b77\b")
                self.assertIn("log.txt", outcome.preamble)
                self.check_history(outcome, before, 0)

    def test_C12_scenarios_en_echec(self):
        """C12 : un scénario en panne, un autre échoué : chacun son point, les suivants et la vitesse ont lieu."""
        before = history(measurement())
        outcome = self.run_campaign({"name": "p0_bille", "code": 77, "errors": "première ligne\npanne à l'écriture\n"},
                                    {"name": "p0_chute", "code": 1,
                                     "output": "NON REMPLI  particles\nVERDICT echoue\n"},
                                    points=2, history=before)
        self.assertEqual(outcome.launched()[2:], [*SCENARIOS.values(), "speed_crowd"])
        self.assertRegex(outcome.preamble, r"\b77\b")
        for piece in ("bille", "panne à l'écriture", "p0_chute/report.md", "VERDICT echoue"):
            self.assertIn(piece, outcome.preamble)
        self.check_history(outcome, before, 1)

    def test_C12_etats_differents(self):
        """C12 : des états changés, une graine en moins, une en trop ; aussi quand le scénario a échoué (code 1)."""
        fall_states = {seed: state if seed > 67 else state[:-1] + ("0" if state[-1] != "0" else "1")
                       for seed, state in STATES["p0_chute"].items()}
        outcome = self.run_campaign({"name": "p0_chute", "states": list(fall_states.items())}, points=1)
        self.assertRegex(outcome.preamble, r"\b67\b")
        self.assertIn(table_text("p0_chute", fall_states), outcome.report)
        self.assertNotIn(table_text("p0_bille", STATES["p0_bille"]), outcome.report)
        self.run_campaign({"name": "p0_chute", "states": list(fall_states.items()), "code": 1}, points=2)
        self.run_campaign({"name": "p0_bille", "states": list(STATES["p0_bille"].items())[:2]},
                          {"name": "p1_averse", "states": [*STATES["p1_averse"].items(), (5, "0x0000000000000005")]},
                          points=2)

    def test_C12_vitesse_qui_change_l_etat(self):
        """C12 : l'état final dépend du nombre de threads, ou change d'un tour à l'autre : rien dans l'historique."""
        before = history(measurement())
        outcome = self.run_campaign({"name": "speed_crowd", "threads": "2", "states": [(1, "0x0000000000000001")]},
                                    points=1, processor_count=2, history=before)
        self.assertIn("thread", outcome.preamble.casefold())
        self.check_history(outcome, before, 0)
        # Un seul chiffre du verdict, qui n'est pas dans le hash.
        outcome = self.run_campaign({"name": "speed_crowd", "launch": 2, "value": "3.5"}, points=1, rounds=2,
                                    history=before)
        self.check_history(outcome, before, 0)

    def test_C12_vitesse_pas_mesuree(self):
        """C12 : un lancement chronométré échoue : l'étape s'arrête, aucune mesure n'est gardée."""
        before = history(measurement())
        outcome = self.run_campaign({"name": "speed_crowd", "threads": "2", "code": 1}, points=1, processor_count=2,
                                    rounds=2, history=before)
        speed_calls = [call["options"]["--threads-per-seed"] for call in outcome.calls
                       if call["name"] == "speed_crowd"]
        self.assertIn(speed_calls, (["2"], ["1", "2"]))
        self.assertIn("vitesse", outcome.preamble.casefold())
        self.check_history(outcome, before, 0)

    def test_C12_fichiers_illisibles(self):
        """C12 : un historique ou un fichier de référence mal écrit, ou pas en UTF-8, comme après un tableur."""
        valid_history = history(measurement())
        for before in (b"date;commit\n1;2\n", valid_history.decode("utf-8").encode("utf-16")):
            with self.subTest(history=before[:12]):
                outcome = self.run_campaign(points=1, history=before)
                self.assertIn("historique", outcome.preamble.casefold())
                self.check_history(outcome, before, 0)
        replaced_file = f"scenarios/reference/hashes-{SYSTEM}.toml"
        for content in (b'[p0_bille]\n7 = "0x12"\n', "# états finaux\n".encode("cp1252")):
            with self.subTest(reference_text=content), self.replaced_file(replaced_file, content):
                outcome = self.run_campaign(points=None, history=valid_history)
                self.assertIn(f"hashes-{SYSTEM}", outcome.preamble)
                self.check_history(outcome, valid_history, 1)

    def test_C12_programme_bloque(self):
        """C12 : un scénario qui ne finit jamais est arrêté au bout de ``TIMEOUT``, et la campagne continue."""
        class Screen(io.TextIOWrapper):
            """Le délai ne devient court que pour le programme bloqué : il est changé quand le script annonce une étape,
            une fois la compilation finie et tant que ce programme n'est pas parti."""

            directory: Path

            def write(self, text: str) -> int:
                launched_names = [call["name"] for call in CampaignTestCase.calls(self.directory)]
                campaign_tool.TIMEOUT = 1.5 if "build" in launched_names and "p0_bille" not in launched_names else 3600
                return super().write(text)

        with mock.patch.object(campaign_tool, "TIMEOUT", campaign_tool.TIMEOUT):
            outcome = self.run_campaign({"name": "p0_bille", "hangs": True}, points=1, screen=Screen)
        self.assertIn("bille", outcome.preamble)
        self.assertEqual(outcome.launched()[2:], [*SCENARIOS.values(), "speed_crowd"])

    def test_C12_programme_absent(self):
        """C12 : la compilation dit avoir réussi, mais le programme n'est pas où on l'attend : chaque scénario et la
        vitesse sont à regarder."""
        common.remove(_Module.repository.directory / "build")
        before = history(measurement())
        outcome = self.run_campaign(points=len(SCENARIOS) + 1, program=False, history=before)
        self.assertEqual(outcome.launched(), ["configure", "build"])
        for piece in ("bille", "chute", "averse", "vitesse"):
            self.assertIn(piece, outcome.preamble.casefold())
        self.check_history(outcome, before, 0)

    def reject(self, expected: str, repository: Path, output: Path, directory: Path,
               cmake: list[str] | None = None) -> None:
        """La campagne est impossible, le message contient ``expected``, et rien n'a été lancé."""
        with mock.patch.object(sys, "stdout", io.StringIO()), \
                self.assertRaisesRegex(campaign_tool.CampaignError, expected):
            campaign_tool.run_campaign(repository, output, cmake=cmake or self.command("cmake", directory),
                                       program=self.command("program", directory), processor_count=1, rounds=1)
        self.assertEqual(self.calls(directory), [])

    def test_C12_controles(self):
        """C12 : il manque ``VCPKG_ROOT``, ``cmake`` ou ``git`` : le message le nomme, rien n'est écrit."""
        directory = self.prepare()
        empty = directory / "vide"
        empty.mkdir()
        for case, variables, cmake, expected in (
                ("VCPKG_ROOT absente", {"VCPKG_ROOT": None}, None, "VCPKG_ROOT"),
                ("VCPKG_ROOT vide", {"VCPKG_ROOT": ""}, None, "VCPKG_ROOT"),
                ("un dossier sans vcpkg", {"VCPKG_ROOT": str(empty)}, None, "VCPKG_ROOT"),
                ("cmake absent", {}, [str(empty / "cmake")], "cmake"),
                ("git absent", {"PATH": str(empty)}, None, "git")):
            with self.subTest(case=case), mock.patch.dict(os.environ):
                for name, value in variables.items():
                    os.environ.pop(name, None)
                    if value is not None:
                        os.environ[name] = value
                self.reject(expected, _Module.repository.directory, directory / "mes résultats" / "campagnes",
                            directory, cmake)
                self.assertFalse((directory / "mes résultats").exists())

    def test_C12_dossiers_impossibles(self):
        """C12 : un dépôt que git ne lit pas : rien n'est écrit ; un dossier de campagne déjà pris, ou qui ne peut pas
        être créé."""
        directory = self.prepare()
        common.write_files(directory, {"pas un dépôt/.git": "gitdir: nulle-part\n", "un fichier": "à garder"})
        self.reject("", directory / "pas un dépôt", directory / "ailleurs", directory)
        self.assertFalse((directory / "ailleurs").exists())
        self.reject("", _Module.repository.directory, directory / "un fichier" / "campagnes", directory)
        # Le nom est l'heure qu'il est : toutes les secondes des deux prochaines minutes sont prises.
        output, now = directory / "campagnes", time.time()
        taken = {time.strftime("%Y-%m-%d_%H%M%S", time.localtime(now + second)) for second in range(-1, 120)}
        for name in taken:
            (output / name).mkdir(parents=True)
        self.reject("", _Module.repository.directory, output, directory)
        self.assertEqual({path.relative_to(output).as_posix() for path in output.rglob("*")}, taken)

    @unittest.skipUnless(os.name == "posix", "un Ctrl-C ne s'envoie pas proprement à un programme sous Windows")
    def test_C12_interruption(self):
        """C12 : Ctrl-C pendant la compilation, puis pendant la vitesse : code 1, et ce qui est fait est dit."""
        child_program = ("import json, signal, sys; from pathlib import Path\n"
                         # Lancé en arrière-plan, il l'ignorerait.
                         "signal.signal(signal.SIGINT, signal.default_int_handler)\n"
                         "tools, repository, output, cmake, program = json.loads(sys.argv[1])\n"
                         "sys.path.insert(0, tools); import campaign\n"
                         "sys.exit(campaign.run_campaign(Path(repository), Path(output), cmake=cmake, program=program,"
                         " processor_count=1, rounds=3))\n")
        before = history(measurement())
        for rule, launch_count in (({"name": "build"}, 0), ({"name": "speed_crowd", "launch": 2}, len(SCENARIOS) + 2)):
            with self.subTest(pendant=rule["name"]):
                directory = self.prepare({**rule, "hangs": True})
                output = directory / "campagnes"
                common.write_files(output, {"history.csv": before})
                parameters = json.dumps([str(common.TOOLS_DIRECTORY), str(_Module.repository.directory), str(output),
                                         self.command("cmake", directory), self.command("program", directory)])
                with subprocess.Popen([sys.executable, "-B", "-c", child_program, parameters], start_new_session=True,
                                      stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                      stderr=subprocess.PIPE) as process:
                    try:
                        deadline = time.monotonic() + 60
                        while not (directory / "hanging").exists() and process.poll() is None \
                                and time.monotonic() < deadline:
                            time.sleep(0.01)
                        if process.poll() is None:  # comme un terminal : au script et à ce qu'il a lancé
                            os.killpg(process.pid, signal.SIGINT)
                        displayed, errors = process.communicate(timeout=60)
                    finally:
                        process.kill()
                self.assertEqual(process.returncode, 1, errors.decode("utf-8", errors="replace"))
                outcome = self.check(1, displayed.decode("utf-8"), directory, output, 1)
                self.assertRegex(outcome.preamble.casefold(), r"interr(omp|upt)")
                self.assertEqual(len(outcome.launched()[2:]), launch_count)
                for path in SCENARIOS:
                    self.assertEqual(any(Path(path).name in line for line in outcome.table_lines), launch_count > 0,
                                     path)
                self.check_history(outcome, before, 0)

    def test_C12_arguments(self):
        """C12 : arguments refusés, ou contrôle qui échoue : code 2, un message, rien d'écrit."""
        output = self.prepare() / "campagnes"
        for arguments, rejected_first in ((["--inconnue"], True), (["--output"], True), ([str(output)], True),
                                          (["--output", str(output)], False)):
            with self.subTest(arguments=arguments), mock.patch.dict(os.environ):
                del os.environ["VCPKG_ROOT"]  # arrête une campagne qui partirait quand même, sur le vrai dépôt
                errors = io.TextIOWrapper(io.BytesIO(), encoding="utf-8", write_through=True)
                with mock.patch.object(sys, "stdout", io.TextIOWrapper(io.BytesIO(), encoding="utf-8")), \
                        mock.patch.object(sys, "stderr", errors):
                    try:
                        code = campaign_tool.main(arguments)
                    except SystemExit as exit_request:
                        code = exit_request.code
                text = errors.buffer.getvalue().decode("utf-8")
                self.assertEqual(code, 2)
                self.assertNotEqual(text, "")
                self.assertEqual("VCPKG_ROOT" in text, not rejected_first, text)
                if not rejected_first:
                    self.assertRegex(text, r"(?m)^ERREUR ")
                self.assertFalse(output.exists())

    @unittest.skipUnless(os.name == "posix", "un faux cmake ne se lance pas seul sous Windows")
    def test_C12_ligne_de_commande(self):
        """C12 : le script entier, lancé d'ailleurs, avec le programme qu'il vient de compiler ; ``--output`` part du
        dossier courant."""
        def launcher(tool: str) -> str:
            command = " ".join(f"'{word}'" for word in self.command(tool, directory))
            return f'#!/bin/sh\nexec {command} "$@"\n'
        repository = _Module.repository.directory
        for written in ("runs", "build"):
            self.addCleanup(common.remove, repository / written)
        for arguments, rules, output, code in (([], [], None, 0),
                                               (["--output", "mes campagnes"], [{"name": "build", "code": 77}],
                                                "mes campagnes", 2)):
            with self.subTest(arguments=arguments):
                common.remove(repository / "build")
                directory = Path(tempfile.mkdtemp(prefix="essai-", dir=_Module.base))
                self.prepare_in(directory, *rules, built_program=launcher("program"))
                common.write_files(directory, {"bin/cmake": launcher("cmake")})
                (directory / "bin" / "cmake").chmod(0o755)
                search_path = os.pathsep.join([str(directory / "bin"), os.environ["PATH"]])
                result = common.run_python(repository / "tools" / "campaign.py", *arguments, cwd=directory,
                                           env={**os.environ, "PATH": search_path})
                self.assertEqual(result.code, code, result.summary())
                checked = self.check(code, result.output, directory,
                                     directory / output if output else repository / "runs" / "campaigns",
                                     1 if code else 0)
                speed_calls = [name for name in checked.launched() if name == "speed_crowd"]
                self.assertEqual(len(speed_calls), 0 if code else 5 * len(campaign_tool.levels(os.cpu_count() or 1)))
                self.assertNotIn("modifié", checked.report)


# --- T0.19, C13 et C14 : reprise d'un historique d'avant T0.19 --------------------------------------------------------


class TakenOverHistory(CampaignTestCase):
    """T0.19, C13 et C14 : ce que fait une campagne d'un ``historique.csv`` (partie E de la fiche, H1 à H9)."""

    #: Celui du portable d'Alexandre, avant et après la reprise.
    BEFORE_BYTES = written_history(BEFORE, *LAPTOP).encode("utf-8")
    NOW_BYTES = written_history(NOW, *LAPTOP).encode("utf-8")

    @staticmethod
    @contextlib.contextmanager
    def default_output(previous: bytes) -> Iterator[Path]:
        """La sortie par défaut du dépôt d'essai, et l'ancienne à côté, avec son historique et une campagne ; les deux
        effacées à la fin."""
        runs = _Module.repository.directory / "runs"
        common.write_files(runs, {"campagnes/historique.csv": previous,
                                  "campagnes/2026-12-28_091502/rapport.md": "# Une ancienne campagne\n"})
        try:
            yield runs / "campaigns"
        finally:
            common.remove(runs)

    def check_files(self, output: Path, *names: str) -> None:
        """Ce qui est à côté du dossier de la campagne : rien d'oublié, rien de provisoire."""
        self.assertEqual(sorted(path.name for path in output.iterdir() if path.is_file()), sorted(names))

    @staticmethod
    def cited(outcome: Outcome) -> list[str]:
        """Les anciens fichiers dont le rapport donne le chemin avant son premier tableau. Dans le dépôt, « … » tient la
        place des dossiers de l'ordinateur."""
        text = outcome.preamble.replace("\\", "/")
        return [path for path in ("/mes résultats/campagnes/historique.csv", "…/runs/campaigns/historique.csv",
                                  "…/runs/campagnes/historique.csv") if path in text]

    def check_taken_over(self, outcome: Outcome, before: bytes, added_count: int = 1) -> None:
        """``history.csv`` : ces octets, puis les lignes de cette campagne, et elles seules."""
        after = (outcome.directory.parent / "history.csv").read_bytes()
        self.assertEqual(after[:len(before)].decode("utf-8"), before.decode("utf-8"))
        added = campaign_tool.read_history(after.decode("utf-8"))[-added_count:]
        self.assertEqual([one.date for one in added], [outcome.directory.name] * added_count)
        self.assertEqual(after[len(before):].count(b"\n"), added_count)

    def test_C13_T19_reprise_aux_deux_endroits(self):
        """C13 (H2 à H5) : l'historique du portable, repris à côté, puis à l'ancien endroit de la sortie par défaut ; à
        côté d'abord. Les anciens fichiers gardent leurs octets."""
        with self.subTest(place="à côté"):
            outcome = self.run_campaign(previous=self.BEFORE_BYTES, processor_count=2)
            self.assertEqual((outcome.directory.parent / "historique.csv").read_bytes(), self.BEFORE_BYTES)
            self.check_files(outcome.directory.parent, "historique.csv", "history.csv")
            self.check_taken_over(outcome, self.NOW_BYTES, added_count=2)
        other = [measurement(date="2024-01-01_000000", processor="à côté")]
        for place, beside, expected in (
                ("à l'ancien endroit", None, self.NOW_BYTES),
                ("aux deux", written_history(BEFORE, *other).encode(), written_history(NOW, *other).encode())):
            with self.subTest(place=place), self.default_output(self.BEFORE_BYTES) as output:
                former = output.parent / "campagnes"
                outcome = self.run_campaign(previous=beside, output=output)
                self.assertEqual({path.relative_to(former).as_posix(): path.read_bytes()
                                  for path in former.rglob("*") if path.is_file()},
                                 {"historique.csv": self.BEFORE_BYTES,
                                  "2026-12-28_091502/rapport.md": "# Une ancienne campagne\n".encode()})
                self.check_files(output, "history.csv", *([] if beside is None else ["historique.csv"]))
                if beside is not None:
                    self.assertEqual((output / "historique.csv").read_bytes(), beside)
                self.check_taken_over(outcome, expected)

    def test_C13_T19_pas_de_reprise(self):
        """C13 (H1, H2) : la campagne qui suit une reprise ne reprend pas une seconde fois, même si l'ancien fichier est
        devenu illisible ; une autre sortie que celle par défaut ne regarde pas dans ``runs/campagnes/``."""
        with self.subTest(case="après une reprise"):
            first = self.run_campaign(previous=self.BEFORE_BYTES)
            self.check_taken_over(first, self.NOW_BYTES)
            history_bytes = (first.directory.parent / "history.csv").read_bytes()
            for previous in (self.BEFORE_BYTES, b"", b"\xff illisible"):
                outcome = self.run_campaign(history=history_bytes, previous=previous)
                self.check_taken_over(outcome, history_bytes)
                self.assertEqual((outcome.directory.parent / "historique.csv").read_bytes(), previous)
        with self.subTest(case="une autre sortie"), self.default_output(self.BEFORE_BYTES) as output:
            outcome = self.run_campaign()
            self.check_taken_over(outcome, f"{NOW[0]}\n".encode())
            self.assertFalse(output.exists())

    def test_C13_T19_vitesse_pas_mesuree(self):
        """C13 (H9) : une première campagne dont la vitesse échoue ne reprend rien et ne crée pas ``history.csv`` ;
        l'ancien fichier garde ses octets. La suivante, mesurée, le reprend."""
        def check(output: Path | None, previous: bytes | None, former: Path | None, *names: str) -> None:
            outcome = self.run_campaign({"name": "speed_crowd", "code": 1}, points=1, previous=previous, output=output)
            output = outcome.directory.parent
            former = former or output / "historique.csv"
            self.check_files(output, *names)
            self.assertEqual(former.read_bytes(), self.BEFORE_BYTES)
            common.remove(outcome.directory)  # la suivante peut porter le même nom, dans la même seconde
            self.check_taken_over(self.run_campaign(output=output), self.NOW_BYTES)
            self.check_files(output, "history.csv", *names)
            self.assertEqual(former.read_bytes(), self.BEFORE_BYTES)
        with self.subTest(place="à côté"):
            check(None, self.BEFORE_BYTES, None, "historique.csv")
        with self.subTest(place="à l'ancien endroit"), self.default_output(self.BEFORE_BYTES) as output:
            check(output, None, output.parent / "campagnes" / "historique.csv")

    def test_C13_T19_lignes_reprises_comptent(self):
        """C13 (H7) : la référence est la meilleure des trois premières campagnes reprises, dépôt modifié mis à part ;
        le rapport montre autant de campagnes qu'avec un ``history.csv`` des mêmes mesures."""
        past = [measurement(date=f"2019-01-0{day}_000000", best_ms=best_ms, modified=modified)
                for day, (best_ms, modified) in enumerate(
                    [(500, True), (1200, False), (1100, False), (1300, False), (900, False)], start=1)]
        previous = written_history(BEFORE, *past).encode()
        # En millisecondes : 1 250 dépasse 1 100 de plus de 10 %, 1 125 non, mais dépasserait 500 et 900.
        for eighths, is_slower in ((10, True), (9, False)):
            with self.subTest(eighths=eighths):
                outcome = self.run_campaign({"name": "speed_crowd", "duration": eighths}, previous=previous,
                                            use_fake_clock=True)
                self.check_taken_over(outcome, written_history(NOW, *past).encode())
                self.assertEqual(re.search(r"\bralenti", outcome.first_line) is not None, is_slower, outcome.first_line)
        past = [measurement(date=f"{2019 if index < 3 else 2025}-01-01_{index:06d}") for index in range(12)]
        outcome = self.run_campaign(previous=written_history(BEFORE, *past).encode())
        same = self.run_campaign(history=written_history(NOW, *past).encode())
        self.assertEqual(len(outcome.table_lines), len(same.table_lines))
        self.assertGreater(len(outcome.table_lines), len(self.run_campaign().table_lines))
        self.assertNotRegex(outcome.report, r"(?<!\d)2019(?!\d)")  # trop anciennes : dix campagnes, celle-ci comprise

    def test_C14_T19_ancien_historique_refuse(self):
        """C14 (H6) : un ancien fichier vide ou illisible est un point à regarder, qui donne son chemin : code 1. Il
        garde ses octets, et ``history.csv`` n'est pas créé."""
        text = written_history(BEFORE, measurement(processor="P"))
        cases = {"vide": b"", "celui d'aujourd'hui": written_history(NOW, measurement()).encode(),
                 "points-virgules": text.replace(",", ";").encode(),
                 "un temps illisible": text.replace(",1000000000,", ",vite,").encode(),
                 "ligne coupée": text[:-20].encode(), "UTF-16": text.encode("utf-16"),
                 "marque d'ordre des octets": text.encode("utf-8-sig")}
        for case, previous in cases.items():
            with self.subTest(place="à côté", case=case):
                outcome = self.run_campaign(previous=previous, points=1)
                self.assertIn("/mes résultats/campagnes/historique.csv", self.cited(outcome), outcome.preamble)
                self.assertEqual((outcome.directory.parent / "historique.csv").read_bytes(), previous)
                self.check_files(outcome.directory.parent, "historique.csv")
        # Le premier trouvé est vide : l'autre, qui se lit, ne le remplace pas.
        for place, beside, former, expected in (
                ("à l'ancien endroit", None, b"", "…/runs/campagnes/historique.csv"),
                ("aux deux", b"", self.BEFORE_BYTES, "…/runs/campaigns/historique.csv")):
            with self.subTest(place=place), self.default_output(former) as output:
                outcome = self.run_campaign(previous=beside, output=output, points=1)
                self.assertIn(expected, self.cited(outcome), outcome.preamble)
                self.assertEqual((output.parent / "campagnes" / "historique.csv").read_bytes(), former)
                self.check_files(output, *([] if beside is None else ["historique.csv"]))

    def test_C14_T19_repartir_de_zero(self):
        """C14 (H8) : ``history.csv`` vide ou illisible : s'il reste un ou deux anciens fichiers, lisibles ou non, le
        point à regarder donne le chemin de chacun et dit de les renommer aussi ; sinon, il dit ce qu'il disait. Aucun
        fichier ne change."""
        def check(outcome: Outcome, content: bytes, *expected: str) -> None:
            self.assertEqual((outcome.directory.parent / "history.csv").read_bytes(), content)
            self.assertIn("history.csv", outcome.preamble)
            self.assertEqual(self.cited(outcome), list(expected), outcome.preamble)
            if expected:
                self.assertRegex(outcome.preamble, r"(?i)\brenomm")
                self.assertRegex(outcome.preamble, r"(?i)\b(aussi|deux)\b")
            else:
                self.assertNotIn("historique.csv", outcome.preamble)
                self.assertIn("la prochaine campagne en commencera un autre", outcome.preamble)
        first, second = "…/runs/campaigns/historique.csv", "…/runs/campagnes/historique.csv"
        for content in (b"", b"date;commit\n1;2\n"):
            with self.subTest(content=content, place="à côté"):
                outcome = self.run_campaign(history=content, previous=self.BEFORE_BYTES, points=1)
                check(outcome, content, "/mes résultats/campagnes/historique.csv")
                self.assertEqual((outcome.directory.parent / "historique.csv").read_bytes(), self.BEFORE_BYTES)
            with self.subTest(content=content, place="aucun"):
                check(self.run_campaign(history=content, points=1), content)
            with self.subTest(content=content, place="à l'ancien endroit, mais une autre sortie"), \
                    self.default_output(self.BEFORE_BYTES):
                check(self.run_campaign(history=content, points=1), content)
            for place, beside, former, expected in (
                    ("à l'ancien endroit", None, self.BEFORE_BYTES, [second]),
                    ("à l'ancien endroit, illisible", None, b"\xff illisible", [second]),
                    ("aux deux", self.BEFORE_BYTES, self.BEFORE_BYTES, [first, second]),
                    ("aux deux, illisibles", b"", b"\xff illisible", [first, second])):
                with self.subTest(content=content, place=place), self.default_output(former) as output:
                    outcome = self.run_campaign(history=content, previous=beside, output=output, points=1)
                    check(outcome, content, *expected)
                    self.assertEqual((output.parent / "campagnes" / "historique.csv").read_bytes(), former)
                    if beside is not None:
                        self.assertEqual((output / "historique.csv").read_bytes(), beside)


if __name__ == "__main__":
    unittest.main()
