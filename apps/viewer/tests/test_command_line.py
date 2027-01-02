# SPDX-License-Identifier: MIT
"""La ligne de commande du vrai ``biome-viewer`` (tranches T1.2 et T1.3, C12) : ce qui ne demande pas de carte.

Les tests C++ vérifient la lecture des arguments ; ce module vérifie le reste : le code de sortie
exact, et sur quelle sortie le texte est écrit. Rien ici ne dépend de la machine. Pour le prouver,
chaque commande est lancée avec une interface graphique qui n'existe pas ; SDL refuse alors toute
carte.

ctest le lance sous le nom ``biome-viewer:command_line`` et donne ``BIOME_VIEWER`` (le programme),
``BIOME_TEST_ROOT`` (les sources, donc ``scenarios/``) et ``BIOME_TEST_WORK_DIR`` (un dossier où
écrire).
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

PROGRAM = os.environ["BIOME_VIEWER"]
SCENARIOS = Path(os.environ["BIOME_TEST_ROOT"]) / "scenarios"
WORK_DIRECTORY = Path(os.environ["BIOME_TEST_WORK_DIR"])

#: Il arrête un programme bloqué ; il ne mesure pas la vitesse.
TIMEOUT_S = 50

#: Variable lue par SDL à la création du GPU ; une interface inconnue la fait échouer.
WITHOUT_GPU = {**os.environ, "SDL_GPU_DRIVER": "aucune"}
#: De même, avec des fenêtres en mémoire : SDL démarre sur une machine sans écran.
OFFSCREEN = {**WITHOUT_GPU, "SDL_VIDEO_DRIVER": "offscreen"}
#: Et avec un système de fenêtres qui n'existe pas : SDL ne démarre pas du tout.
WITHOUT_SDL = {**WITHOUT_GPU, "SDL_VIDEO_DRIVER": "aucun"}

#: Un scénario juste. Ligne 3 : sa durée ; ligne 8 : sa taille.
SCENARIO = """[scenario]
name = "essai"
duration_s = 1
seeds = [1]

[world]
type = "particles"
size_m = [8, 8]
total_energy_j = 100

[[criteria]]
metric = "particles"
condition = "equal_to"
value = 0
"""


class CommandLine(unittest.TestCase):
    """Chaque test a son dossier, effacé à la fin même après un échec."""

    def setUp(self) -> None:
        self.directory = Path(tempfile.mkdtemp(prefix="command-line-", dir=WORK_DIRECTORY))
        self.addCleanup(shutil.rmtree, self.directory, ignore_errors=True)

    def run_program(self, *arguments: str, env: dict[str, str] = WITHOUT_GPU) -> subprocess.CompletedProcess[str]:
        """Lance le programme sans carte utilisable ; sorties lues en UTF-8."""
        return subprocess.run(
            [PROGRAM, *arguments],
            cwd=self.directory,
            env=env,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            encoding="utf-8",
            timeout=TIMEOUT_S,
            check=False,
        )

    def test_C12_aide(self) -> None:
        """C12 : ``--help`` écrit l'aide sur la sortie standard, rien sur la sortie d'erreur, et rend 0."""
        outcome = self.run_program("--help")
        self.assertEqual((outcome.returncode, outcome.stderr), (0, ""))
        for option in ("--measure", "--image", "--help"):
            self.assertIn(option, outcome.stdout)

    def test_C12_T13_aide(self) -> None:
        """T1.3 : l'aide affichée dit comment ouvrir un scénario, accent compris."""
        outcome = self.run_program("--help")
        self.assertEqual((outcome.returncode, outcome.stderr), (0, ""))
        self.assertIn("biome-viewer <scénario.toml>", outcome.stdout)

    def test_C12_arguments_refuses(self) -> None:
        """C12 : arguments refusés : la raison et ``--help`` sur la sortie d'erreur, rien sur la sortie standard, code 2.

        L'argument accentué prouve aussi que le programme reçoit de l'UTF-8, sous Windows compris."""
        cases = [
            (["--vitesse"], "--vitesse"),
            (["-été.toml"], "-été.toml"),
            (["--image"], "--image"),
            (["--image", ""], "--image"),
            (["--image", "--measure"], "--image"),
            (["--help", "--help"], "--help"),
            (["--measure", "--image", "mire.bmp"], "--"),
        ]
        for arguments, cited in cases:
            with self.subTest(arguments=arguments):
                outcome = self.run_program(*arguments)
                self.assertEqual((outcome.returncode, outcome.stdout), (2, ""), outcome.stderr)
                self.assertIn(cited, outcome.stderr)
                self.assertIn("--help", outcome.stderr)
        self.assertEqual(list(self.directory.iterdir()), [], "aucun fichier ne doit être écrit")

    def test_C12_aucune_carte(self) -> None:
        """C12 : ``--image`` sans carte utilisable rend 5, et dit pourquoi sur la sortie d'erreur."""
        outcome = self.run_program("--image", "mire.bmp")
        self.assertEqual(outcome.returncode, 5, outcome.stdout + outcome.stderr)
        self.assertNotEqual(outcome.stderr.strip(), "")

    def check_rejected(self, file: str, starts: list[str]) -> None:
        """Ce scénario est refusé : code 2, et une ligne par faute, qui commence comme prévu. SDL ne pouvant pas
        démarrer, un autre code dirait que le programme a essayé avant de lire le fichier."""
        outcome = self.run_program(file, env=WITHOUT_SDL)
        self.assertEqual((outcome.returncode, outcome.stdout), (2, ""), outcome.stderr)
        lines = outcome.stderr.splitlines()
        self.assertEqual(len(lines), len(starts), outcome.stderr)
        for line, start in zip(lines, starts):
            self.assertTrue(line.startswith(start) and len(line) > len(start), f"{line!r} ne commence pas par {start!r}")
        # Les arguments sont justes : renvoyer à l'aide égarerait.
        self.assertNotIn("--help", outcome.stderr)

    def test_C12_T13_scenario_refuse(self) -> None:
        """T1.3, C12 : un scénario faux rend 2, sans démarrer SDL ; chaque faute a sa ligne, avec le fichier et la ligne
        en cause. Le nom du fichier a des accents et une espace."""
        name = "scénario d'été.toml"
        faulty = SCENARIO.replace("duration_s = 1", "duration_s = -1").replace("[8, 8]", "8")
        (self.directory / name).write_text(faulty, encoding="utf-8")
        self.check_rejected(name, [f"{name}:3: scenario.duration_s : ", f"{name}:8: world.size_m : "])

    def test_C12_T13_scenario_absent(self) -> None:
        """T1.3, C12 : un fichier absent, ou un dossier à sa place, rend 2 ; une seule faute, qui cite le chemin."""
        (self.directory / "dossier.toml").mkdir()
        for name in ("absent.toml", "dossier.toml"):
            with self.subTest(file=name):
                self.check_rejected(name, [f"{name}: fichier : "])

    def test_C12_T13_scenario_juste_sans_carte(self) -> None:
        """T1.3, C12 : un scénario juste est lu, puis la fenêtre demandée : sans carte utilisable, code 5, et la raison
        sur la sortie d'erreur. Ceux du dépôt qu'Alexandre ouvrira, et un fichier au nom accentué."""
        named = self.directory / "été à Biome" / "scénario n° 1.toml"
        named.parent.mkdir()
        named.write_text(SCENARIO, encoding="utf-8")
        for file in (SCENARIOS / "p1" / "calendar.toml", SCENARIOS / "p0" / "particles.toml",
                     SCENARIOS / "selfcheck" / "pass.toml", named):
            with self.subTest(file=file.name):
                outcome = self.run_program(str(file), env=OFFSCREEN)
                self.assertEqual(outcome.returncode, 5, outcome.stdout + outcome.stderr)
                self.assertNotEqual(outcome.stderr.strip(), "")


if __name__ == "__main__":
    unittest.main(verbosity=2)
