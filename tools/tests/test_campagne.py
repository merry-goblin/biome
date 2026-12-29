# SPDX-License-Identifier: MIT
"""Campagne sur un ordinateur : ``tools/campagne.py`` (T0.13, critères C9 à C12).

Aucune compilation, aucun vrai ``biome-headless`` : un seul script, ``FAKE``, joue ``cmake`` et le programme. Il lit ce
qu'il doit faire dans ``situation.json``, note chaque appel dans ``appels.jsonl``, et rend le code demandé. Le vrai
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

import commun

campaign_tool = commun.import_tool("campagne")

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
outil, dossier, suite = sys.argv[1], sys.argv[2], sys.argv[3:]
if suite == ["--version"]:
    print("cmake version 3.31.6")
    sys.exit(0)

def lire(nom, defaut=""):
    try:
        with open(os.path.join(dossier, nom), encoding="utf-8") as fichier:
            return fichier.read()
    except FileNotFoundError:
        return defaut

def ecrire(chemin, texte, mode="w"):
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    with open(chemin, mode, encoding="utf-8", newline="\n") as fichier:
        fichier.write(texte)

def options(mots):
    return {mots[i]: mots[i + 1] for i in range(len(mots) - 1) if mots[i].startswith("-")}

def finir(regle):
    for flux, cle in ((sys.stdout, "sortie"), (sys.stderr, "erreurs")):
        flux.buffer.write(regle.get(cle, "").encode("utf-8"))
        flux.flush()
    if regle.get("bloque"):
        signal.signal(signal.SIGINT, signal.SIG_DFL)
        ecrire(os.path.join(dossier, "bloque"), "")
        time.sleep(30)
    sys.exit(regle.get("code", 0))

situation = json.loads(lire("situation.json"))
appels = [json.loads(ligne) for ligne in lire("appels.jsonl").splitlines()]
appel = {"outil": outil, "arguments": suite, "options": options(suite)}
regle = {}

if outil == "cmake":
    appel["nom"] = "compiler" if "--build" in suite else "configurer"
    ecrire(os.path.join(dossier, "appels.jsonl"), json.dumps(appel) + "\n", "a")
    for une in situation["regles"]:
        if une["nom"] == appel["nom"]:
            regle.update(une)
    sys.stdout.buffer.write(bytes(situation["bruit"]))
    sys.stdout.flush()
    if appel["nom"] == "configurer":
        ecrire(os.path.join(appel["options"]["-B"], "CMakeFiles", "3.31.6", "CMakeCXXCompiler.cmake"),
               'set(CMAKE_CXX_COMPILER_ID "Faux")\nset(CMAKE_CXX_COMPILER_VERSION "1.2.3")\n')
    elif situation["installer"]:
        programme = os.path.join(appel["options"]["--build"], "apps", "headless", "biome-headless")
        ecrire(programme, situation["installer"])
        os.chmod(programme, 0o755)
    finir(regle)

scenario = next(mot for mot in suite if mot.endswith(".toml"))
with open(scenario, encoding="utf-8") as fichier:
    nom = re.search(r'^name = "(\w+)"', fichier.read(), re.MULTILINE).group(1)
threads = appel["options"].get("--threads-per-seed", "")
appel.update(nom=nom, scenario=os.path.abspath(scenario), sortie=os.path.abspath(appel["options"]["--output"]))
rang = 1 + sum((a["nom"], a["options"].get("--threads-per-seed", "")) == (nom, threads) for a in appels)
ecrire(os.path.join(dossier, "appels.jsonl"), json.dumps(appel) + "\n", "a")
for une in situation["regles"]:
    if une["nom"] == nom and une.get("threads", threads) == threads and une.get("rang", rang) == rang:
        regle.update(une)
ecrire(os.path.join(dossier, "horloge"), str(int(lire("horloge", "0")) + regle.get("duree", 8)))
resultat = os.path.join(appel["sortie"], nom)
if os.path.exists(resultat):
    finir({"code": 2, "erreurs": "biome-headless : ce dossier existe déjà\n"})
if regle.get("code", 0) in (0, 1):
    reussi = "true" if regle.get("code", 0) == 0 else "false"
    verdict = f'scenario = "{nom}"\npassed = {reussi}\nduration_us = 2000000\n\n[[criteria]]\nmetric = "particles"\n'
    verdict += 'condition = "at_least"\nvalue = 1.0\nmin_seed_fraction = 1.0\npassed_seeds = 1\n'
    verdict += f"passed = {reussi}\n"
    for graine, etat in regle.get("etats", situation["etats"][nom]):
        verdict += f'\n[[seeds]]\nseed = {graine}\nhash = "{etat}"\nrejections = 0\npassed = [{reussi}]\n'
        verdict += f'values = [{regle.get("valeur", "3.0")}]\n'
    ecrire(os.path.join(resultat, "verdict.toml"), verdict)
    regle.setdefault("sortie", "rempli      particles, à tout instant\nVERDICT reussi\n")
finir(regle)
'''


def states(name: str, *seeds: int) -> dict[int, str]:
    """Des états finaux inventés, tous différents."""
    return {seed: f"0x{(seed * 0x9E3779B97F4A7C15 + sum(name.encode())) % 2**64:016x}" for seed in seeds}


#: États finaux que FAKE rend, scénario par scénario ; les graines de ``p0_bille`` ne sont pas dans l'ordre croissant.
STATES = {
    "p0_bille": states("p0_bille", 7, 9223372036854775807, 2),
    "p0_chute": states("p0_chute", *range(1, 91)),
    "p1_averse": states("p1_averse", 1),
    "vitesse_foule": states("vitesse_foule", 1),
    "temoin": states("temoin", 1),
}
#: Scénarios de palier du dépôt d'essai, dans l'ordre où ils se lancent.
SCENARIOS = {"scenarios/p0/bille.toml": "p0_bille", "scenarios/p0/chute.toml": "p0_chute",
             "scenarios/p1/averse.toml": "p1_averse"}
CROWD = "scenarios/vitesse/foule.toml"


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
    repository: commun.GitRepository
    commit: str
    vcpkg: Path


def setUpModule() -> None:
    commun.WORK_DIRECTORY.mkdir(parents=True, exist_ok=True)
    _Module.base = Path(tempfile.mkdtemp(prefix="campagne-", dir=commun.WORK_DIRECTORY)).resolve()
    unittest.addModuleCleanup(commun.remove, _Module.base)
    _Module.vcpkg = _Module.base / "mon vcpkg"
    commun.write_files(_Module.base, {"mon vcpkg/scripts/buildsystems/vcpkg.cmake": "", "faux.py": FAKE})
    environment = mock.patch.dict(os.environ, commun.environment({"VCPKG_ROOT": str(_Module.vcpkg)}))
    environment.start()
    unittest.addModuleCleanup(environment.stop)

    directory = _Module.base / "dépôt à essais"
    directory.mkdir()
    _Module.repository = commun.GitRepository(directory)
    matching = {name: STATES[name] for name in SCENARIOS.values()}
    wrong = {name: {seed: "0x00000000000000ff" for seed in hashes} for name, hashes in matching.items()}
    _Module.repository.write_files({
        ".gitignore": "/build/\n/runs/\n",
        "conception/07 Tranches/T0.1 - Idée.md": "une idée\n",
        "libs/note.txt": "une note\n",
        "tools/campagne.py": (commun.TOOLS_DIRECTORY / "campagne.py").read_bytes(),
        "scenarios/README.md": "mode d'emploi\n",
        "scenarios/p0/notes.md": "pas un scénario\n",
        "scenarios/seeds/jeu.toml": "seeds = [1]\n",
        "scenarios/selfcheck/temoin.toml": scenario_text("temoin"),
        CROWD: scenario_text("vitesse_foule"),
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
        return [call["nom"] for call in self.calls]


def fake_clock(directory: Path) -> Callable[[], float]:
    """Une horloge que seul FAKE avance, par huitièmes de seconde : tous les temps sont exacts en binaire."""
    def read() -> float:
        file = directory / "horloge"
        return int(file.read_text(encoding="utf-8")) / 8 if file.exists() else 0.0
    return read


class CampaignTestCase(unittest.TestCase):
    """De quoi mener une campagne, et ce que toute campagne doit laisser."""

    maxDiff = None

    @staticmethod
    def prepare(*rules: dict) -> Path:
        """Un dossier neuf pour FAKE. Une règle vaut pour un ``nom``, au besoin pour un nombre de ``threads`` et un
        ``rang`` parmi les lancements de ce nom avec ce nombre ; elle dit ``code``, ``sortie``, ``erreurs``,
        ``etats``, ``valeur``, ``duree`` ou ``bloque``."""
        directory = Path(tempfile.mkdtemp(prefix="essai-", dir=_Module.base))
        CampaignTestCase.prepare_in(directory, *rules)
        return directory

    @staticmethod
    def prepare_in(directory: Path, *rules: dict, built_program: str = "") -> None:
        """``installer`` : contenu du programme que la compilation doit produire ; rien par défaut."""
        situation = {"regles": rules, "bruit": list(NOISE), "installer": built_program,
                     "etats": {name: list(hashes.items()) for name, hashes in STATES.items()}}
        commun.write_files(directory, {"situation.json": json.dumps(situation)})

    @staticmethod
    def command(tool: str, directory: Path) -> list[str]:
        return [*PYTHON, str(_Module.base / "faux.py"), tool, str(directory)]

    @staticmethod
    def calls(directory: Path) -> list[dict]:
        file = directory / "appels.jsonl"
        return [json.loads(line) for line in file.read_text(encoding="utf-8").splitlines()] \
            if file.exists() else []

    def run_campaign(self, *rules: dict, points: int | None = 0, code: int | None = None, history: bytes | None = None,
                     processeurs: int = 1, rounds: int = 1, use_fake_clock: bool = False, program: bool = True,
                     screen: type[io.TextIOWrapper] = io.TextIOWrapper) -> Outcome:
        """Mène une campagne dans le dépôt d'essai et vérifie son issue. ``points`` : nombre annoncé de points à
        regarder, ``None`` si le contrat ne le fixe pas ; ``code`` : par défaut, 0 sans point, 1 sinon ;
        ``program`` : faux pour laisser le script chercher celui de la compilation."""
        directory = self.prepare(*rules)
        output = directory / "mes résultats" / "campagnes"
        if history is not None:
            output.mkdir(parents=True)
            (output / "historique.csv").write_bytes(history)
        stream = screen(io.BytesIO(), encoding="utf-8", write_through=True)
        stream.directory = directory  # type: ignore[attr-defined]
        with contextlib.ExitStack() as stack:
            stack.enter_context(mock.patch.object(sys, "stdout", stream))
            if use_fake_clock:
                stack.enter_context(mock.patch.object(time, "perf_counter", fake_clock(directory)))
                if hasattr(campaign_tool, "perf_counter"):  # « from time import perf_counter »
                    stack.enter_context(mock.patch.object(campaign_tool, "perf_counter", fake_clock(directory)))
            returned = campaign_tool.run_campaign(_Module.repository.directory, output, cmake=self.command("cmake", directory),
                                                  program=self.command("programme", directory) if program else None,
                                                  processeurs=processeurs, rounds=rounds)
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
        report = (campaign / "rapport.md").read_bytes()
        self.assertNotIn(b"\r", report)
        outcome = Outcome(code, screen.splitlines(), campaign, report.decode("utf-8"), self.calls(directory))
        *steps, path, conclusion = outcome.screen
        self.assertEqual([line for line in steps if not line.startswith("ETAPE ")], [])
        self.assertTrue(path.startswith("RAPPORT "), path)
        self.assertEqual(Path(path.removeprefix("RAPPORT ")), campaign / "rapport.md")
        if points is None:
            self.assertRegex(conclusion, r"\AECHEC : [1-9]\d* point\(s\) à regarder\Z")
        elif points:
            self.assertEqual(conclusion, f"ECHEC : {points} point(s) à regarder")
        else:
            self.assertRegex(conclusion, r"\AOK\b")
        for call in outcome.calls:
            if call["nom"] == "vitesse_foule":
                self.assertFalse(Path(call["sortie"]).exists(), "les résultats chronométrés ne s'effacent pas")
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
        campaign_tool.Measurement(date="2025-03-04_050607", commit="0123456789ab", modifie=False, processeur=PROCESSOR, processeurs=1,
                                  compilateur="Faux 1.2.3", scenario="vitesse_foule", threads=1, meilleur_ms=10**9, median_ms=10**9),
        **fields)


def history(*measurements: campaign_tool.Measurement) -> bytes:
    return campaign_tool.history_text(measurements).encode("utf-8")


# --- C9 et C10 : fonctions pures --------------------------------------------------------------------------------------


class PureFunctions(unittest.TestCase):
    """C9 : commandes, compilateur, niveaux, états finaux."""

    maxDiff = None

    def test_C9_commandes_de_compilation(self):
        """C9 : les options du contrat, toutes et elles seules, sous Windows et sous Linux ; ordre libre."""
        repository, vcpkg = Path("un dossier").resolve() / "biome", Path("un dossier").resolve() / "vcpkg"
        build = repository / "build" / "campagne"
        for windows, specific in {True: ["-A x64"], False: ["-DCMAKE_BUILD_TYPE=Release"]}.items():
            with self.subTest(windows=windows):
                configure_command, build_command = campaign_tool.build_commands(repository, vcpkg, windows, ["outil", "cmake"])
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
                    (content("Clang", "18.1.3", without=2), "inconnu"), (content("Clang", "18.1.3", without=3), "inconnu"),
                    (None, "inconnu")]):
                with self.subTest(expected=expected, index=index):
                    build = Path(base) / str(index)
                    if text is not None:
                        commun.write_files(build, {"CMakeFiles/4.3.1/CMakeCXXCompiler.cmake": text})
                    self.assertEqual(campaign_tool.compiler_name(build), expected)

    def test_C9_niveaux(self):
        """C9 : 1, 2, la moitié arrondie vers le bas, tous ; sans doublon, et chacun ramené à 256 au plus."""
        for processeurs, expected in {1: [1], 2: [1, 2], 3: [1, 2, 3], 4: [1, 2, 4], 5: [1, 2, 5], 6: [1, 2, 3, 6],
                                      7: [1, 2, 3, 7], 12: [1, 2, 6, 12], 256: [1, 2, 128, 256],
                                      300: [1, 2, 150, 256], 1024: [1, 2, 256]}.items():
            with self.subTest(processeurs=processeurs):
                self.assertEqual(campaign_tool.levels(processeurs), expected)

    def test_C9_lire_hash(self):
        """C9 : table V de T0.12 ; les graines dans l'ordre du fichier, croissant ou non."""
        verdict_start = ('scenario = "exemple"\npassed = false\nduration_us = 2000000\n\n[[criteria]]\nmetric = "particles"\n'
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
        dice = commun.random_generator()
        for _ in range(commun.CASE_COUNT):
            tables = {}
            for name in dice.sample(["p0_a", "p0_b", "p1_a", "p", "p0_a_2"], dice.randint(1, 5)):
                seeds = {dice.randrange(2 ** dice.choice([3, 32, 63])) for _ in range(dice.randint(1, 20))}
                tables[name] = {seed: f"0x{dice.randrange(2 ** dice.choice([4, 64])):016x}"
                                for seed in dice.sample(sorted(seeds), len(seeds))}
            text = "# des commentaires\n#\n"
            for name, hashes in tables.items():
                text += "\n" * dice.randint(0, 2) + campaign_tool.reference_table(name, hashes).rstrip("\n") + "\n"
            for name, hashes in tables.items():
                self.assertEqual(list((campaign_tool.read_references(text, name) or {}).items()), list(hashes.items()), text)
            self.assertIsNone(campaign_tool.read_references(text, "p0"))
        self.assertIsNone(campaign_tool.read_references("", "p0_a"))

    def test_C9_lignes_refusees(self):
        """C9 : toute autre ligne est refusée avec son numéro, même dans la table d'un autre scénario."""
        valid_hash = "aaaaaaaaaaaaaaaa"
        # La ligne fautive est la 17e ; le message peut la citer, mais 17 n'y est pas.
        inside_a_table = f'# rien\n[p0_a]\n4 = "0x{valid_hash}"\n' + "#\n" * 13
        before_any_table = "#\n" * 16
        faulty_lines = [(inside_a_table, line) for line in (
            '3 = "0xaaaaaaaaaaaaaaa"', f'3 = "0x{valid_hash}a"', f'3 = "0x{valid_hash.upper()}"', f'3 = "{valid_hash}"', f"3 = 0x{valid_hash}",
            f'3 = "0x{valid_hash}"  # un commentaire', f'seed = "0x{valid_hash}"', "[[p0_a]]", "[p0_a", "du texte",
            f'4 = "0x{valid_hash}"', "[p0_a]")]  # les deux dernières : graine répétée, table répétée
        faulty_lines.append((before_any_table, f'4 = "0x{valid_hash}"'))
        for beginning, faulty_line in faulty_lines:
            for requested in ("p0_a", "p0_b", "absent"):
                with self.subTest(line=faulty_line, requested=requested, inside_a_table=beginning is inside_a_table):
                    with self.assertRaises(campaign_tool.CampaignError) as rejection:
                        campaign_tool.read_references(beginning + faulty_line + f'\n[p0_b]\n4 = "0x{valid_hash}"\n', requested)
                    self.assertRegex(str(rejection.exception), r"\b17\b")


class History(unittest.TestCase):
    """C10 : comparer, écrire et relire."""

    maxDiff = None

    def test_C10_table_H(self):
        """C10 : table H. La référence est la meilleure des trois premières campagnes de la série, et ne bouge plus."""
        past = [measurement(meilleur_ms=1000, median_ms=1000, modifie=True),
                *(measurement(meilleur_ms=time_ms, median_ms=median, commit=commit) for time_ms, median, commit in
                  [(1200, 1201, "a" * 12), (1100, 1900, "b" * 12), (1300, 1301, "c" * 12), (900, 901, "d" * 12)])]
        def compare(series: list[campaign_tool.Measurement], time_ms: int, **fields) -> tuple:
            actual = campaign_tool.compare(series, measurement(meilleur_ms=time_ms, median_ms=5000, commit="e" * 12, **fields))
            difference = None if actual.difference is None else round(actual.difference, 6)
            return actual.reference_ms, difference, actual.is_slower
        self.assertEqual(compare(past, 1210), (1100, 10.0, False))
        self.assertEqual(compare(past, 1211), (1100, 10.090909, True))
        self.assertEqual(compare(past, 990), (1100, -10.0, False))
        self.assertEqual(compare([past[1]], 1200), (1200, 0.0, False))
        no_reference = (None, None, False)
        self.assertEqual(compare([], 1200), no_reference)
        self.assertEqual(compare([past[0]], 1200), no_reference)
        for fields in ({"processeur": "un autre"}, {"processeurs": 2}, {"compilateur": "Faux 1.2.4"},
                       {"scenario": "vitesse_autre"}, {"threads": 2}):
            with self.subTest(**fields):
                self.assertEqual(compare(past, 5000, **fields), no_reference)
                # Les campagnes d'une autre série ne comptent pas non plus parmi les trois premières.
                others = [dataclasses.replace(measurement(meilleur_ms=1), **fields)] * 3
                self.assertEqual(compare([*others, *past], 1210), (1100, 10.0, False))
        # Une campagne sur un dépôt modifié se compare comme une autre.
        self.assertEqual(compare(past, 1211, modifie=True), (1100, 10.090909, True))

    def test_C10_historique_relu_a_l_identique(self):
        """C10 : écrire puis lire ne change rien, même avec une virgule ou un guillemet dans un nom de processeur."""
        intel = "Intel64 Family 6, GenuineIntel"
        text = campaign_tool.history_text([measurement(processeur=intel, modifie=True, meilleur_ms=5130)])
        self.assertEqual(list(csv.reader(io.StringIO(text))), [
            ["date", "commit", "modifie", "processeur", "processeurs", "compilateur", "scenario", "threads",
             "meilleur_ms", "median_ms"],
            ["2025-03-04_050607", "0123456789ab", "oui", intel, "1", "Faux 1.2.3",
             "vitesse_foule", "1", "5130", "1000000000"]])
        self.assertNotIn("\r", text)
        self.assertTrue(text.endswith("\n"))
        dice = commun.random_generator()
        for case in range(commun.CASE_COUNT):
            measurements = [measurement(
                date=f"2026-12-{dice.randint(10, 28)}_{dice.randrange(240000):06d}", modifie=dice.random() < 0.5,
                processeur="".join(dice.choices('Aé 6,;"\'()@', k=dice.randint(1, 12))),
                processeurs=dice.randint(1, 256), compilateur=dice.choice(["MSVC 19.44.35230.0", "inconnu"]),
                threads=dice.randint(1, 256), meilleur_ms=dice.randrange(10**7), median_ms=dice.randrange(10**7))
                for _ in range(case % 8)]
            self.assertEqual(campaign_tool.read_history(campaign_tool.history_text(measurements)), measurements)
        self.assertEqual(campaign_tool.read_history(""), [])

    def test_C10_historique_refuse(self):
        """C10 : une autre première ligne, une colonne en moins ou en trop, un texte à la place d'un nombre."""
        names, line, _ = campaign_tool.history_text([measurement(processeur="P")]).split("\n")
        columns = line.split(",")
        def with_options(index: int, value: str) -> str:
            return "\n".join([names, line, ",".join([*columns[:index], value, *columns[index + 1:]]), ""])
        cases = {"sans la ligne de noms": f"{line}\n", "autre nom": f"{names.replace('threads', 'fils')}\n{line}\n",
                 "points-virgules": f"{names}\n{line}\n".replace(",", ";"),
                 "colonne manquante": f"{names}\n{','.join(columns[:-1])}\n", "colonne en trop": f"{names}\n{line},1\n",
                 "ni oui ni non": with_options(2, "peut-être"),
                 **{f"colonne {index} : {value}": with_options(index, value)
                    for index in (4, 7, 8, 9) for value in ("vite", "1.5")}}
        for name, text in cases.items():
            with self.subTest(case=name), self.assertRaises(campaign_tool.CampaignError):
                campaign_tool.read_history(text)


# --- C11 : campagnes conformes ----------------------------------------------------------------------------------------


class PassingCampaign(CampaignTestCase):
    """C11 : une seule campagne, sur quatre processeurs et en trois tours, regardée sous tous ses angles."""

    #: Durée de chaque lancement, en huitièmes de seconde, par nombre de threads puis par tour.
    DURATIONS = {1: (40, 16, 24), 2: (10, 12, 20), 4: (5, 9, 6)}

    outcome: Outcome

    def setUp(self):
        if not hasattr(PassingCampaign, "outcome"):
            PassingCampaign.outcome = self.run_campaign(
                *({"nom": "vitesse_foule", "threads": str(threads), "rang": index, "duree": duration}
                  for threads, durations in self.DURATIONS.items() for index, duration in enumerate(durations, start=1)),
                processeurs=4, rounds=3, use_fake_clock=True)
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
            self.assertEqual(Path(call["sortie"]), self.campaign / "scenarios")
        self.assertEqual({Path(call["scenario"]) for call in speed_calls}, {repository / CROWD})
        self.assertEqual({call["options"]["--threads"] for call in speed_calls}, {"1"})
        levels = [int(call["options"]["--threads-per-seed"]) for call in speed_calls]
        self.assertEqual([sorted(levels[start:start + 3]) for start in range(0, len(levels), 3)], [[1, 2, 4]] * 3)

    def test_C11_fichiers(self):
        """C11 : le dossier de la campagne et les résultats ; le journal, octet pour octet."""
        self.assertEqual({path.name for path in self.campaign.iterdir()},
                         {"journal.txt", "rapport.md", "scenarios"})
        self.assertEqual({path.name for path in (self.campaign / "scenarios").iterdir()}, set(SCENARIOS.values()))
        log = (self.campaign / "journal.txt").read_bytes()
        self.assertEqual(log.count(NOISE), 2)
        self.assertIn("rempli      particles, à tout instant\nVERDICT reussi\n".encode(), log)
        commands = [line for line in log.decode("utf-8", errors="replace").splitlines()
                    if line.startswith("$ ") and "faux.py" in line]
        self.assertEqual(len(commands), len(self.outcome.calls))
        def readable(text: str) -> str:  # la façon d'écrire les « \\ » de Windows est libre
            return re.sub(r"\\+", "/", text)
        for command, call in zip(commands, self.outcome.calls):
            for word in call["arguments"]:
                self.assertIn(readable(word), readable(command))

    def test_C11_historique(self):
        """C11 : une ligne par niveau ; le meilleur temps et le temps médian, en millisecondes."""
        text = (self.campaign.parent / "historique.csv").read_bytes().decode("utf-8")
        shared = measurement(date=self.campaign.name, commit=_Module.commit[:12], processeurs=4)
        self.assertEqual(campaign_tool.read_history(text), [
            dataclasses.replace(shared, threads=1, meilleur_ms=2000, median_ms=3000),
            dataclasses.replace(shared, threads=2, meilleur_ms=1250, median_ms=1500),
            dataclasses.replace(shared, threads=4, meilleur_ms=625, median_ms=750)])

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
                *[measurement(date="2018-01-01_000000", processeur="un autre")] * 3,
                *(measurement(date=f"{2025 if index < 9 else 2019}-01-01_{12 - index:06d}")
                  for index in reversed(range(before))))
            outcome = self.run_campaign(history=past)
            after = (outcome.directory.parent / "historique.csv").read_bytes()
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
        slow, normal = history(measurement(meilleur_ms=1)), history(measurement(meilleur_ms=10**9))
        outcome = self.run_campaign(history=slow)
        self.assertRegex(outcome.first_line, r"\bralenti")
        self.assertEqual(len(campaign_tool.read_history((outcome.directory.parent / "historique.csv").read_text("utf-8"))), 2)
        self.assertNotRegex(self.run_campaign(history=normal).first_line, r"\bralenti")
        outcome = self.run_campaign({"nom": "p0_bille", "code": 77}, points=1, history=slow)
        self.assertRegex(outcome.preamble.casefold(), r"\bralenti")

    def test_C11_depot_modifie(self):
        """C11 : le mot y est dès que quelque chose change hors de ``conception/``, et seulement alors."""
        repository = _Module.repository
        def try_case(case: str, modifie: bool) -> None:
            with self.subTest(case=case):
                outcome = self.run_campaign()
                read_back = campaign_tool.read_history((outcome.directory.parent / "historique.csv").read_text("utf-8"))
                self.assertEqual(([one.modifie for one in read_back], "modifié" in outcome.report), ([modifie], modifie))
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
        after = (outcome.directory.parent / "historique.csv").read_bytes()
        self.assertEqual(after[:len(before)], before)
        self.assertEqual(after[len(before):].count(b"\n"), added_count)

    def test_C12_compilation_impossible(self):
        """C12 : configurer ou compiler échoue : code 2, aucun programme lancé, le code et le journal sont cités."""
        before = history(measurement())
        for name, launched in {"configurer": ["configurer"], "compiler": ["configurer", "compiler"]}.items():
            with self.subTest(stage=name):
                outcome = self.run_campaign({"nom": name, "code": 77}, points=1, code=2, history=before)
                self.assertEqual(outcome.launched(), launched)
                self.assertRegex(outcome.preamble, r"\b77\b")
                self.assertIn("journal.txt", outcome.preamble)
                self.check_history(outcome, before, 0)

    def test_C12_scenarios_en_echec(self):
        """C12 : un scénario en panne, un autre échoué : chacun son point, les suivants et la vitesse ont lieu."""
        before = history(measurement())
        outcome = self.run_campaign({"nom": "p0_bille", "code": 77, "erreurs": "première ligne\npanne à l'écriture\n"},
                                    {"nom": "p0_chute", "code": 1, "sortie": "NON REMPLI  particles\nVERDICT echoue\n"},
                                    points=2, history=before)
        self.assertEqual(outcome.launched()[2:], [*SCENARIOS.values(), "vitesse_foule"])
        self.assertRegex(outcome.preamble, r"\b77\b")
        for piece in ("bille", "panne à l'écriture", "p0_chute/report.md", "VERDICT echoue"):
            self.assertIn(piece, outcome.preamble)
        self.check_history(outcome, before, 1)

    def test_C12_etats_differents(self):
        """C12 : des états changés, une graine en moins, une en trop ; aussi quand le scénario a échoué (code 1)."""
        fall_states = {seed: state if seed > 67 else state[:-1] + ("0" if state[-1] != "0" else "1")
                       for seed, state in STATES["p0_chute"].items()}
        outcome = self.run_campaign({"nom": "p0_chute", "etats": list(fall_states.items())}, points=1)
        self.assertRegex(outcome.preamble, r"\b67\b")
        self.assertIn(table_text("p0_chute", fall_states), outcome.report)
        self.assertNotIn(table_text("p0_bille", STATES["p0_bille"]), outcome.report)
        self.run_campaign({"nom": "p0_chute", "etats": list(fall_states.items()), "code": 1}, points=2)
        self.run_campaign({"nom": "p0_bille", "etats": list(STATES["p0_bille"].items())[:2]},
                          {"nom": "p1_averse", "etats": [*STATES["p1_averse"].items(), (5, "0x0000000000000005")]}, points=2)

    def test_C12_vitesse_qui_change_l_etat(self):
        """C12 : l'état final dépend du nombre de threads, ou change d'un tour à l'autre : rien dans l'historique."""
        before = history(measurement())
        outcome = self.run_campaign({"nom": "vitesse_foule", "threads": "2", "etats": [(1, "0x0000000000000001")]},
                                    points=1, processeurs=2, history=before)
        self.assertIn("thread", outcome.preamble.casefold())
        self.check_history(outcome, before, 0)
        # Un seul chiffre du verdict, qui n'est pas dans le hash.
        outcome = self.run_campaign({"nom": "vitesse_foule", "rang": 2, "valeur": "3.5"}, points=1, rounds=2, history=before)
        self.check_history(outcome, before, 0)

    def test_C12_vitesse_pas_mesuree(self):
        """C12 : un lancement chronométré échoue : l'étape s'arrête, aucune mesure n'est gardée."""
        before = history(measurement())
        outcome = self.run_campaign({"nom": "vitesse_foule", "threads": "2", "code": 1}, points=1, processeurs=2, rounds=2,
                                    history=before)
        speed_calls = [call["options"]["--threads-per-seed"] for call in outcome.calls
                       if call["nom"] == "vitesse_foule"]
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
                launched_names = [call["nom"] for call in CampaignTestCase.calls(self.directory)]
                campaign_tool.TIMEOUT = 1.5 if "compiler" in launched_names and "p0_bille" not in launched_names else 3600
                return super().write(text)

        with mock.patch.object(campaign_tool, "TIMEOUT", campaign_tool.TIMEOUT):
            outcome = self.run_campaign({"nom": "p0_bille", "bloque": True}, points=1, screen=Screen)
        self.assertIn("bille", outcome.preamble)
        self.assertEqual(outcome.launched()[2:], [*SCENARIOS.values(), "vitesse_foule"])

    def test_C12_programme_absent(self):
        """C12 : la compilation dit avoir réussi, mais le programme n'est pas où on l'attend : chaque scénario et la
        vitesse sont à regarder."""
        commun.remove(_Module.repository.directory / "build")
        before = history(measurement())
        outcome = self.run_campaign(points=len(SCENARIOS) + 1, program=False, history=before)
        self.assertEqual(outcome.launched(), ["configurer", "compiler"])
        for piece in ("bille", "chute", "averse", "vitesse"):
            self.assertIn(piece, outcome.preamble.casefold())
        self.check_history(outcome, before, 0)

    def reject(self, expected: str, repository: Path, output: Path, directory: Path, cmake: list[str] | None = None) -> None:
        """La campagne est impossible, le message contient ``expected``, et rien n'a été lancé."""
        with mock.patch.object(sys, "stdout", io.StringIO()), self.assertRaisesRegex(campaign_tool.CampaignError, expected):
            campaign_tool.run_campaign(repository, output, cmake=cmake or self.command("cmake", directory),
                                       program=self.command("programme", directory), processeurs=1, rounds=1)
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
                self.reject(expected, _Module.repository.directory, directory / "mes résultats" / "campagnes", directory, cmake)
                self.assertFalse((directory / "mes résultats").exists())

    def test_C12_dossiers_impossibles(self):
        """C12 : un dépôt que git ne lit pas : rien n'est écrit ; un dossier de campagne déjà pris, ou qui ne peut pas
        être créé."""
        directory = self.prepare()
        commun.write_files(directory, {"pas un dépôt/.git": "gitdir: nulle-part\n", "un fichier": "à garder"})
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
                         "signal.signal(signal.SIGINT, signal.default_int_handler)\n"  # lancé en arrière-plan, il l'ignorerait
                         "tools, repository, output, cmake, program = json.loads(sys.argv[1])\n"
                         "sys.path.insert(0, tools); import campagne\n"
                         "sys.exit(campagne.run_campaign(Path(repository), Path(output), cmake=cmake, program=program, processeurs=1,"
                         " rounds=3))\n")
        before = history(measurement())
        for rule, launch_count in (({"nom": "compiler"}, 0), ({"nom": "vitesse_foule", "rang": 2}, len(SCENARIOS) + 2)):
            with self.subTest(pendant=rule["nom"]):
                directory = self.prepare({**rule, "bloque": True})
                output = directory / "campagnes"
                commun.write_files(output, {"historique.csv": before})
                parameters = json.dumps([str(commun.TOOLS_DIRECTORY), str(_Module.repository.directory), str(output),
                                         self.command("cmake", directory), self.command("programme", directory)])
                with subprocess.Popen([sys.executable, "-B", "-c", child_program, parameters], start_new_session=True,
                                      stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                      stderr=subprocess.PIPE) as process:
                    try:
                        deadline = time.monotonic() + 60
                        while not (directory / "bloque").exists() and process.poll() is None and time.monotonic() < deadline:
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
                    self.assertEqual(any(Path(path).name in line for line in outcome.table_lines), launch_count > 0, path)
                self.check_history(outcome, before, 0)

    def test_C12_arguments(self):
        """C12 : arguments refusés, ou contrôle qui échoue : code 2, un message, rien d'écrit."""
        output = self.prepare() / "campagnes"
        for arguments, rejected_first in ((["--inconnue"], True), (["--sortie"], True), ([str(output)], True),
                                          (["--sortie", str(output)], False)):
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
        """C12 : le script entier, lancé d'ailleurs, avec le programme qu'il vient de compiler ; ``--sortie`` part du
        dossier courant."""
        def launcher(tool: str) -> str:
            command = " ".join(f"'{word}'" for word in self.command(tool, directory))
            return f'#!/bin/sh\nexec {command} "$@"\n'
        repository = _Module.repository.directory
        for written in ("runs", "build"):
            self.addCleanup(commun.remove, repository / written)
        for arguments, rules, output, code in (([], [], None, 0),
                                               (["--sortie", "mes campagnes"], [{"nom": "compiler", "code": 77}],
                                                "mes campagnes", 2)):
            with self.subTest(arguments=arguments):
                commun.remove(repository / "build")
                directory = Path(tempfile.mkdtemp(prefix="essai-", dir=_Module.base))
                self.prepare_in(directory, *rules, built_program=launcher("programme"))
                commun.write_files(directory, {"bin/cmake": launcher("cmake")})
                (directory / "bin" / "cmake").chmod(0o755)
                search_path = os.pathsep.join([str(directory / "bin"), os.environ["PATH"]])
                result = commun.run_python(repository / "tools" / "campagne.py", *arguments, cwd=directory,
                                           env={**os.environ, "PATH": search_path})
                self.assertEqual(result.code, code, result.summary())
                checked = self.check(code, result.output, directory,
                                     directory / output if output else repository / "runs" / "campagnes", 1 if code else 0)
                speed_calls = [name for name in checked.launched() if name == "vitesse_foule"]
                self.assertEqual(len(speed_calls), 0 if code else 5 * len(campaign_tool.levels(os.cpu_count() or 1)))
                self.assertNotIn("modifié", checked.report)


if __name__ == "__main__":
    unittest.main()
