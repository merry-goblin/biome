# SPDX-License-Identifier: MIT
"""Acceptation du palier (tranche T0.13, C1 à C4) : le vrai programme, sur ``scenarios/p0/particles.toml``.

Quatre lancements, une fois pour tout le module, avec 1, 2, 8 et 16 threads par graine. Puis, dans cet ordre, pour que
chaque défaut ait son échec à lui :

- C1 : le scénario d'acceptation réussit, avec ses vingt graines ;
- C2 : le nombre de threads ne change pas un octet du verdict ;
- C3 : les états finaux sont ceux qu'on a inscrits pour ce système dans ``scenarios/reference/`` ;
- C4 : ces fichiers sont bien écrits, et parlent des bons scénarios.

ctest le lance sous le nom ``headless:acceptation`` et donne, dans l'environnement : ``BIOME_HEADLESS`` (le programme),
``BIOME_TEST_RACINE`` (les sources) et ``BIOME_TEST_TRAVAIL`` (un dossier où écrire).
"""

from __future__ import annotations

import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

try:
    import tomllib
except ImportError:  # Python 3.10
    tomllib = None  # type: ignore[assignment]

# Un message d'échec peut contenir un accent que la console de Windows ne sait pas écrire.
for _stream in (sys.stdout, sys.stderr):
    _stream.reconfigure(errors="backslashreplace")  # type: ignore[union-attr]

PROGRAM = os.environ["BIOME_HEADLESS"]
SCENARIOS = Path(os.environ["BIOME_TEST_RACINE"]) / "scenarios"
WORK_DIRECTORY = Path(os.environ["BIOME_TEST_TRAVAIL"])

ACCEPTANCE = SCENARIOS / "p0" / "particles.toml"
NAME = "p0_particles"
THREADS = (1, 2, 8, 16)
SYSTEMS = ("linux", "windows")

#: Il arrête un programme bloqué ; il ne mesure pas la vitesse. ctest accorde 120 s aux quatre lancements.
TIMEOUT_S = 100

#: Par nombre de threads : ce que le programme a rendu et affiché, et son ``verdict.toml`` (vide s'il manque).
OUTCOMES: dict[int, subprocess.CompletedProcess[str]] = {}
VERDICTS: dict[int, bytes] = {}


def setUpModule() -> None:
    directory = Path(tempfile.mkdtemp(prefix="acceptation-", dir=WORK_DIRECTORY))
    unittest.addModuleCleanup(shutil.rmtree, directory, ignore_errors=True)
    for threads in THREADS:
        output = directory / f"threads-{threads}"
        OUTCOMES[threads] = subprocess.run(
            [PROGRAM, "run", str(ACCEPTANCE), "--output", str(output), "--threads", "2",
             "--threads-per-seed", str(threads)],
            stdin=subprocess.DEVNULL, capture_output=True, encoding="utf-8", timeout=TIMEOUT_S, check=False)
        verdict = output / NAME / "verdict.toml"
        VERDICTS[threads] = verdict.read_bytes() if verdict.is_file() else b""


# --- Lecture, sans tomllib : Python 3.10 ne l'a pas -------------------------------------------------------------------


def read_verdict(text: str) -> dict:
    """``verdict.toml`` en textes : clés du début, puis listes ``criteria`` et ``seeds`` (format figé, ADR-0051)."""
    verdict: dict = {"criteria": [], "seeds": []}
    block = verdict
    for line in text.splitlines():
        if line in ("[[criteria]]", "[[seeds]]"):
            block = {}
            verdict[line.strip("[]")].append(block)
        elif line:
            key, value = line.split(" = ", 1)
            block[key] = value
    return verdict


def final_states(verdict: bytes) -> dict[int, str]:
    """Le hash de chaque graine, dans l'ordre du verdict."""
    return {int(seed["seed"]): seed["hash"].strip('"')
            for seed in read_verdict(verdict.decode("utf-8"))["seeds"]}


def integers(text: str) -> list[int]:
    """Les entiers de la liste ``seeds = [ … ]`` d'un fichier TOML, commentaires mis à part."""
    without_comments = re.sub(r"#.*", "", text)
    list_match = re.search(r"^seeds\s*=\s*\[([^]]*)]", without_comments, re.MULTILINE)
    if list_match is None:
        raise AssertionError("pas de liste de graines")
    return [int(number_text) for number_text in list_match.group(1).replace(",", " ").split()]


def read_scenario(file: Path) -> tuple[str, list[int]]:
    """Nom et graines d'un scénario du dépôt ; ses graines sont une liste, ou un jeu de ``scenarios/seeds/``."""
    text = file.read_text(encoding="utf-8")
    name = re.search(r'^name\s*=\s*"(\w+)"', text, re.MULTILINE)
    if name is None:
        raise AssertionError(f"{file.name} : pas de nom")
    seed_set = re.search(r'^seeds\s*=\s*"(\w+)"', text, re.MULTILINE)
    if seed_set is not None:
        text = (SCENARIOS / "seeds" / f"{seed_set.group(1)}.toml").read_text(encoding="utf-8")
    return name.group(1), integers(text)


def reference_file(system: str) -> Path:
    return SCENARIOS / "reference" / f"hashes-{system}.toml"


def read_reference(file: Path) -> dict[str, dict[int, str]]:
    """Toutes les tables d'un fichier de référence, ligne à ligne. Refuse ce que ``scenarios/README.md`` ne permet pas.
    """
    tables: dict[str, dict[int, str]] = {}
    table: dict[int, str] | None = None
    for number, line in enumerate(file.read_text(encoding="utf-8").splitlines(), start=1):
        where = f"{file.name}, ligne {number}"
        if not line or line.startswith("#"):
            continue
        if title := re.fullmatch(r"\[([a-z][a-z0-9_]*)]", line):
            if title.group(1) in tables:
                raise AssertionError(f"{where} : table répétée")
            table = tables[title.group(1)] = {}
        elif state := re.fullmatch(r'(0|[1-9][0-9]*) = "(0x[0-9a-f]{16})"', line):
            if table is None or int(state.group(1)) in table:
                raise AssertionError(f"{where} : graine répétée, ou hors d'une table")
            table[int(state.group(1))] = state.group(2)
        else:
            raise AssertionError(f"{where} : ni vide, ni commentaire, ni table, ni état : {line}")
    return tables


# --- Comparaison ------------------------------------------------------------------------------------------------------


def difference_text(name: str, file: str, expected: dict[int, str], actual: dict[int, str]) -> str:
    """Vide si les états finaux sont les mêmes ; sinon, de quoi comprendre et corriger."""
    seeds = [*expected, *(seed for seed in actual if seed not in expected)]
    different = [seed for seed in seeds if expected.get(seed) != actual.get(seed)]
    if not different:
        return ""
    first = different[0]
    table = "\n".join([f"[{name}]", *(f'{seed} = "{state}"' for seed, state in actual.items())])
    return (
        f"\n{len(different)} graine(s) sur {len(seeds)} n'ont pas l'état final inscrit dans {file}.\n"
        f"La première, {first} : attendu {expected.get(first, 'aucun')}, "
        f"obtenu {actual.get(first, 'aucun')}.\n"
        "La simulation n'est donc plus la même, au dernier chiffre près. Si la tranche ne l'avait pas annoncé à sa "
        "porte,\nc'est une régression : chercher la cause, sans toucher à la référence. Sinon, recopier cette table "
        "(mode d'emploi :\nscenarios/README.md, « États de référence ») :\n\n" + table + "\n")


# --- Tests ------------------------------------------------------------------------------------------------------------


class Acceptance(unittest.TestCase):
    """Critères du palier, sur les quatre lancements. unittest suit l'ordre alphabétique : C1, C2, C3, C4."""

    maxDiff = None

    def test_C1_scenario_d_acceptation(self) -> None:
        """C1 : code 0, vingt graines, aucun refus, les deux critères remplis par toutes."""
        outcome = OUTCOMES[1]
        self.assertEqual((outcome.returncode, outcome.stderr), (0, ""))
        self.assertEqual(outcome.stdout.splitlines()[-1], "VERDICT reussi")
        verdict = read_verdict(VERDICTS[1].decode("utf-8"))
        self.assertEqual((verdict["scenario"], verdict["passed"], verdict["duration_us"]),
                         (f'"{NAME}"', "true", "2000000"))
        met = {"condition": '"equal_to"', "min_seed_fraction": "1.0", "passed_seeds": "20",
               "passed": "true"}
        self.assertEqual(verdict["criteria"], [
            {"metric": '"total_energy"', "value": "2000.0", "relative_tolerance": "1e-12", **met},
            {"metric": '"particles_outside_world"', "value": "0.0", "relative_tolerance": "0.0", **met},
        ])
        seeds = verdict["seeds"]
        self.assertEqual([int(seed["seed"]) for seed in seeds], read_scenario(ACCEPTANCE)[1])
        self.assertEqual(len(seeds), 20)
        self.assertEqual({(seed["rejections"], seed["passed"]) for seed in seeds}, {("0", "[true, true]")})
        # Jugé une seconde fois, sans le programme, sur la valeur la plus défavorable de chaque graine.
        for seed in seeds:
            energy, outside = (float(value) for value in seed["values"].strip("[]").split(", "))
            self.assertLessEqual(abs(energy - 2000), 2000 * 1e-12, seed["seed"])
            self.assertEqual(outside, 0, seed["seed"])
        # Deux graines confondues, dont une réduite à 32 bits, donneraient le même monde.
        self.assertEqual(len({seed["hash"] for seed in seeds}), 20)

    def test_C2_nombre_de_threads(self) -> None:
        """C2 : avec 1, 2, 8 et 16 threads par graine, le même verdict, octet pour octet."""
        self.assertNotEqual(VERDICTS[1], b"")
        for threads in THREADS[1:]:
            with self.subTest(threads_par_graine=threads):
                self.assertEqual((OUTCOMES[threads].returncode, OUTCOMES[threads].stderr), (0, ""))
                if VERDICTS[threads] != VERDICTS[1]:
                    one, several = final_states(VERDICTS[1]), final_states(VERDICTS[threads])
                    different = [seed for seed in one if one[seed] != several.get(seed)]
                    self.fail(f"le résultat dépend du nombre de threads : avec {threads} au lieu de 1, "
                              f"{len(different)} état(s) final(s) sur {len(one)} diffèrent {different}")

    def test_C3_etats_de_reference(self) -> None:
        """C3 : les vingt états finaux sont ceux inscrits pour ce système."""
        file = reference_file(platform.system().lower())
        if not file.is_file():
            self.skipTest(f"pas d'état de référence pour ce système : {file.name} n'existe pas")
        expected = read_reference(file).get(NAME, {})
        message = difference_text(NAME, f"scenarios/reference/{file.name}", expected, final_states(VERDICTS[1]))
        if message:
            self.fail(message)  # tel quel : la table se recopie depuis le journal de la CI

    def test_C3_contre_epreuve(self) -> None:
        """C3 : un chiffre changé, une graine en moins ou en trop se voient, et le message dit tout ce qu'il faut."""
        expected = {7: "0x00000000000000a7", 5: "0x00000000000000a5", 9223372036854775807: "0x00000000000000af"}
        self.assertEqual(difference_text("p", "f.toml", expected, dict(expected)), "")
        missing = {seed: state for seed, state in expected.items() if seed != 5}
        cases = {
            "un chiffre": ({**expected, 5: "0x00000000000000b5"}, ["1 graine(s) sur 3", "5 : attendu "
                           "0x00000000000000a5, obtenu 0x00000000000000b5"]),
            "deux chiffres": ({**expected, 7: "0x10000000000000a7", 5: "0x00000000000000b5"},
                              ["2 graine(s) sur 3", "7 : attendu 0x00000000000000a7, obtenu 0x10000000000000a7"]),
            "une en moins": (missing, ["1 graine(s) sur 3", "5 : attendu 0x00000000000000a5, obtenu aucun"]),
            "une en trop": ({**expected, 6: "0x00000000000000a6"},
                            ["1 graine(s) sur 4", "6 : attendu aucun, obtenu 0x00000000000000a6"]),
            "aucune": ({}, ["3 graine(s) sur 3"]),
        }
        for name, (actual, pieces) in cases.items():
            with self.subTest(cases=name):
                message = difference_text("p", "f.toml", expected, actual)
                table = "\n[p]\n" + "".join(f'{seed} = "{state}"\n' for seed, state in actual.items())
                for piece in [*pieces, "f.toml", "régression", table]:
                    self.assertIn(piece, message)

    def test_C4_fichiers_de_reference(self) -> None:
        """C4 : les deux fichiers se lisent, et ont une table par scénario de palier, avec ses graines dans l'ordre."""
        scenarios = dict(read_scenario(file) for file in sorted(SCENARIOS.glob("p*/*.toml")))
        self.assertIn(NAME, scenarios)
        for system in SYSTEMS:
            with self.subTest(system=system):
                tables = read_reference(reference_file(system))
                self.assertEqual({name: list(table) for name, table in tables.items()}, scenarios)
                if tomllib is not None:
                    parsed = tomllib.loads(reference_file(system).read_text(encoding="utf-8"))
                    self.assertEqual({name: {str(seed): state for seed, state in table.items()}
                                      for name, table in tables.items()}, parsed)


if __name__ == "__main__":
    unittest.main()
