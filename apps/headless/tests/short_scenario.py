# SPDX-License-Identifier: MIT
"""Un scénario court d'un palier (tranche T1.3, C7 ; ADR-0058) : le vrai programme, avec 1 et 16 threads par graine.

    python short_scenario.py <scénario.toml>

ctest le lance une fois par fichier ``scenarios/p<n>/<fichier>.toml``, sous le nom ``headless:scenario_p<n>_<fichier>``,
en Release seulement, et donne dans l'environnement : ``BIOME_HEADLESS`` (le programme), ``BIOME_TEST_ROOT`` (les
sources) et ``BIOME_TEST_WORK_DIR`` (un dossier où écrire). Le scénario du palier 0 a son propre module,
``test_acceptation``, dont la lecture des verdicts et des états de référence sert ici aussi.

Exigé : un scénario réussi, un verdict qui ne dépend pas du nombre de threads, et les états finaux inscrits pour ce
système dans ``scenarios/reference/``. Ce module porte ses contre-épreuves : chaque défaut, fabriqué, est vu.
"""

from __future__ import annotations

import platform
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import test_acceptation as acceptance

THREADS = (1, 16)

#: Il arrête un programme bloqué ; il ne mesure pas la vitesse. ctest accorde 120 s aux deux lancements.
TIMEOUT_S = 55

#: Le scénario, donné sur la ligne de commande.
SCENARIO = Path()

#: Par nombre de threads : ce que le programme a rendu et affiché, et son ``verdict.toml`` (vide s'il manque).
OUTCOMES: dict[int, subprocess.CompletedProcess[str]] = {}
VERDICTS: dict[int, bytes] = {}


def setUpModule() -> None:
    directory = Path(tempfile.mkdtemp(prefix="scenario-", dir=acceptance.WORK_DIRECTORY))
    unittest.addModuleCleanup(shutil.rmtree, directory, ignore_errors=True)
    name = acceptance.read_scenario(SCENARIO)[0]
    for threads in THREADS:
        output = directory / f"threads-{threads}"
        OUTCOMES[threads] = subprocess.run(
            [acceptance.PROGRAM, "run", str(SCENARIO), "--output", str(output), "--threads", "2",
             "--threads-per-seed", str(threads)],
            stdin=subprocess.DEVNULL, capture_output=True, encoding="utf-8", timeout=TIMEOUT_S, check=False)
        verdict = output / name / "verdict.toml"
        VERDICTS[threads] = verdict.read_bytes() if verdict.is_file() else b""


# --- Contrôles : vides si tout va bien --------------------------------------------------------------------------------


def outcome_defect(outcome: subprocess.CompletedProcess[str]) -> str:
    """Le programme a-t-il réussi, sans rien écrire sur la sortie d'erreur ?"""
    last_line = (outcome.stdout.splitlines() or [""])[-1]
    if (outcome.returncode, outcome.stderr, last_line) == (0, "", "VERDICT reussi"):
        return ""
    return f"scénario non réussi, code {outcome.returncode}\n{outcome.stdout}\n{outcome.stderr}"


def threads_defect(verdicts: dict[int, bytes]) -> str:
    """Les verdicts sont-ils présents, et les mêmes octet pour octet ?"""
    missing = [threads for threads, verdict in verdicts.items() if not verdict]
    if missing:
        return f"pas de verdict.toml avec {missing} thread(s) par graine"
    first, *others = verdicts
    different = [threads for threads in others if verdicts[threads] != verdicts[first]]
    if not different:
        return ""
    return f"le verdict dépend du nombre de threads : avec {different}, il n'est pas celui de {first}"


def states_defect(name: str, file: str, tables: dict[str, dict[int, str]], actual: dict[int, str]) -> str:
    """Les états finaux sont-ils ceux de la table de ce scénario ? Sinon, le texte finit par la table obtenue."""
    absent = "" if name in tables else f"\nAucune table [{name}] dans {file}."
    difference = acceptance.difference_text(name, file, tables.get(name, {}), actual)
    return absent + difference


# --- Tests ------------------------------------------------------------------------------------------------------------


class ShortScenario(unittest.TestCase):
    """unittest suit l'ordre alphabétique : chaque défaut a son échec à lui."""

    maxDiff = None

    def check_none(self, defect: str) -> None:
        if defect:
            self.fail(defect)  # tel quel : la table se recopie depuis le journal de la CI

    def test_C7_1_reussi(self) -> None:
        """C7 : code 0, rien sur la sortie d'erreur, verdict « reussi », avec les deux nombres de threads."""
        for threads in THREADS:
            with self.subTest(threads_par_graine=threads):
                self.check_none(outcome_defect(OUTCOMES[threads]))

    def test_C7_2_nombre_de_threads(self) -> None:
        """C7 : le même verdict, octet pour octet, avec 1 et 16 threads par graine."""
        self.check_none(threads_defect(VERDICTS))

    def test_C7_3_etats_de_reference(self) -> None:
        """C7 : les états finaux sont ceux inscrits pour ce système."""
        file = acceptance.reference_file(platform.system().lower())
        if not file.is_file():
            self.skipTest(f"pas d'état de référence pour ce système : {file.name} n'existe pas")
        name = acceptance.read_scenario(SCENARIO)[0]
        self.check_none(states_defect(name, f"scenarios/reference/{file.name}", acceptance.read_reference(file),
                                      acceptance.final_states(VERDICTS[THREADS[0]])))

    def test_C7_4_une_table_par_systeme(self) -> None:
        """C7 : les deux fichiers de référence ont la table de ce scénario, avec ses graines, dans leur ordre."""
        name, seeds = acceptance.read_scenario(SCENARIO)
        for system in acceptance.SYSTEMS:
            with self.subTest(system=system):
                tables = acceptance.read_reference(acceptance.reference_file(system))
                self.assertEqual(list(tables.get(name, {})), seeds)

    def test_C7_5_contre_epreuve_des_etats(self) -> None:
        """C7 : un état changé et une table absente sont vus ; le message donne la table obtenue, prête à recopier."""
        name = acceptance.read_scenario(SCENARIO)[0]
        for system in acceptance.SYSTEMS:
            tables = acceptance.read_reference(acceptance.reference_file(system))
            actual = tables[name]
            ready = f"\n[{name}]\n" + "".join(f'{seed} = "{state}"\n' for seed, state in actual.items())
            self.assertEqual(states_defect(name, "f.toml", tables, actual), "")
            first = next(iter(actual))
            digit = "1" if actual[first][-1] == "0" else "0"
            changed = {**tables, name: {**actual, first: actual[first][:-1] + digit}}
            without = {other: table for other, table in tables.items() if other != name}
            for defect, faulty in (("un chiffre changé", changed), ("table absente", without),
                                   ("table vide", {**tables, name: {}})):
                with self.subTest(system=system, defect=defect):
                    message = states_defect(name, "f.toml", faulty, actual)
                    self.assertIn(ready, message)
                    self.assertIn("f.toml", message)
            self.assertIn(f"Aucune table [{name}]", states_defect(name, "f.toml", without, actual))

    def test_C7_6_contre_epreuve_des_threads(self) -> None:
        """C7 : un verdict qui dépend des threads, ou qui manque, est vu."""
        self.assertEqual(threads_defect({1: b"a = 1\n", 16: b"a = 1\n"}), "")
        for defect, verdicts in {
            "un octet": {1: b"a = 1\n", 16: b"a = 2\n"},
            "une fin de ligne": {1: b"a = 1\n", 16: b"a = 1\r\n"},
            "absent avec 16": {1: b"a = 1\n", 16: b""},
            "absents": {1: b"", 16: b""},
        }.items():
            with self.subTest(defect=defect):
                self.assertNotEqual(threads_defect(verdicts), "")

    def test_C7_7_contre_epreuve_du_resultat(self) -> None:
        """C7 : un autre code, un avertissement ou un verdict « echoue » sont vus."""
        def outcome(code: int, output: str, error: str) -> subprocess.CompletedProcess[str]:
            return subprocess.CompletedProcess([], code, output, error)

        self.assertEqual(outcome_defect(outcome(0, "graine 1\nVERDICT reussi\n", "")), "")
        for faulty in (outcome(1, "VERDICT reussi\n", ""), outcome(0, "VERDICT reussi\n", "avertissement\n"),
                       outcome(0, "VERDICT echoue\n", ""), outcome(0, "", "")):
            with self.subTest(outcome=faulty):
                self.assertNotEqual(outcome_defect(faulty), "")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("emploi : python short_scenario.py <scénario.toml>")
    SCENARIO = Path(sys.argv.pop())
    unittest.main(verbosity=2)
