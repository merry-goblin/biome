# SPDX-License-Identifier: MIT
"""Le vrai programme, lancé comme par un utilisateur (tranche T0.12, C15).

Les tests C++ appellent la bibliothèque sans lancer de processus ; ce module vérifie le reste : le
code de sortie exact, les deux scénarios témoins de ``scenarios/selfcheck/``, la ligne citée pour un
scénario mal écrit, un dossier dont le nom a un accent et une espace, des sorties en UTF-8.

ctest le lance sous le nom ``headless:temoins`` et donne, dans l'environnement :
``BIOME_HEADLESS`` (le programme), ``BIOME_TEST_RACINE`` (les sources) et ``BIOME_TEST_TRAVAIL``
(un dossier où écrire).
"""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

# Un message d'échec peut contenir un accent que la console de Windows ne sait pas écrire.
for _stream in (sys.stdout, sys.stderr):
    _stream.reconfigure(errors="backslashreplace")  # type: ignore[union-attr]

PROGRAM = os.environ["BIOME_HEADLESS"]
SCENARIOS = Path(os.environ["BIOME_TEST_RACINE"]) / "scenarios"
WORK_DIRECTORY = Path(os.environ["BIOME_TEST_TRAVAIL"])

#: Il arrête un programme bloqué ; il ne mesure pas la vitesse.
TIMEOUT_S = 50


def read_verdict(file: Path) -> dict:
    """``verdict.toml`` en textes : clés du début, puis listes ``criteria`` et ``seeds``.

    Python 3.10 n'a pas de lecteur de TOML ; le format de ce fichier est fixé octet pour octet.
    """
    verdict: dict = {"criteria": [], "seeds": []}
    block = verdict
    for line in file.read_text(encoding="utf-8").splitlines():
        if line in ("[[criteria]]", "[[seeds]]"):
            block = {}
            verdict[line.strip("[]")].append(block)
        elif line:
            key, value = line.split(" = ", 1)
            block[key] = value
    return verdict


class SelfChecks(unittest.TestCase):
    """Chaque test a son dossier, effacé à la fin même après un échec."""

    maxDiff = None

    def setUp(self) -> None:
        self.directory = Path(tempfile.mkdtemp(prefix="temoins-", dir=WORK_DIRECTORY)) / "été à Biome"
        self.directory.mkdir()
        self.addCleanup(shutil.rmtree, self.directory.parent, ignore_errors=True)

    def run_program(self, *arguments: str) -> subprocess.CompletedProcess[str]:
        """Lance le programme depuis le dossier du test ; sorties lues en UTF-8."""
        return subprocess.run(
            [PROGRAM, *arguments],
            cwd=self.directory,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            encoding="utf-8",
            timeout=TIMEOUT_S,
            check=False,
        )

    def check_verdict(self, file: Path, passed: bool, expected: list[tuple]) -> None:
        """Le verdict de chaque critère, et vingt graines simulées, toutes différentes."""
        verdict = read_verdict(file)
        self.assertEqual(verdict["passed"], "true" if passed else "false")
        actual = [
            (criterion["metric"].strip('"'), criterion["condition"].strip('"'),
             criterion["passed"] == "true")
            for criterion in verdict["criteria"]
        ]
        self.assertEqual(actual, expected)
        # Le dernier critère dépend de la graine : certaines le remplissent, d'autres non.
        self.assertIn(int(verdict["criteria"][-1]["passed_seeds"]), range(5, 15))
        seeds = verdict["seeds"]
        self.assertEqual(len(seeds), 20)
        self.assertEqual({seed["rejections"] for seed in seeds}, {"0"})
        # Deux graines confondues, dont une réduite à 32 bits, donneraient le même monde.
        self.assertEqual(len({seed["hash"] for seed in seeds}), 20)

    def test_temoin_qui_reussit(self) -> None:
        # Sans --output : dans « runs », sous le dossier courant.
        outcome = self.run_program("run", str(SCENARIOS / "selfcheck" / "pass.toml"), "--threads", "2")
        self.assertEqual((outcome.returncode, outcome.stderr), (0, ""))
        self.assertEqual(outcome.stdout.splitlines()[-1], "VERDICT reussi")
        self.check_verdict(
            self.directory / "runs" / "selfcheck_pass" / "verdict.toml",
            True,
            [
                ("total_energy", "equal_to", True),
                ("particles", "at_least", True),
                ("particles", "at_most", True),
                ("particles_outside_world", "equal_to", True),
                ("particles", "equal_to", True),
                ("reservoir_energy", "at_least", True),
            ],
        )

    def test_temoin_qui_echoue(self) -> None:
        output = self.directory / "mes résultats"
        outcome = self.run_program(
            "run", str(SCENARIOS / "selfcheck" / "fail.toml"), "--threads", "2",
            "--output", str(output),
        )
        self.assertEqual((outcome.returncode, outcome.stderr), (1, ""))
        self.assertEqual(outcome.stdout.splitlines()[-1], "VERDICT echoue")
        self.assertIn("été à Biome/mes résultats/selfcheck_fail", outcome.stdout)
        self.check_verdict(
            output / "selfcheck_fail" / "verdict.toml",
            False,
            [
                ("total_energy", "equal_to", False),
                ("total_energy", "equal_to", True),
                ("particles", "at_least", False),
                ("particles", "at_most", False),
                ("particles", "at_most", True),
                ("reservoir_energy", "at_least", False),
            ],
        )

    def test_scenario_mal_forme(self) -> None:
        scenario = self.directory / "scénario faux.toml"
        scenario.write_text('[scenario]\nname = "faux"\nduration_s = 1,5\n', encoding="utf-8")
        outcome = self.run_program("run", str(scenario), "--threads", "2")
        self.assertEqual((outcome.returncode, outcome.stdout), (2, ""))
        self.assertIn(f"{scenario.as_posix()}:3: ", outcome.stderr)
        self.assertEqual([path.name for path in self.directory.iterdir()], [scenario.name])


if __name__ == "__main__":
    unittest.main()
