# SPDX-License-Identifier: MIT
"""La ligne de commande du vrai ``biome-viewer`` (tranche T1.2, C12) : ce qui ne demande pas de carte graphique.

Les tests C++ vérifient la lecture des arguments (C10) ; ce module vérifie le reste : le code de
sortie exact, et sur quelle sortie le texte est écrit. Il ne sort jamais avec le code 77
(« Skipped ») : rien ici ne dépend de la machine. Pour le prouver, chaque commande est lancée avec
une interface graphique qui n'existe pas ; SDL refuse alors toute carte.

ctest le lance sous le nom ``biome-viewer:command_line`` et donne ``BIOME_VIEWER`` (le programme) et
``BIOME_TEST_WORK_DIR`` (un dossier où écrire).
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
WORK_DIRECTORY = Path(os.environ["BIOME_TEST_WORK_DIR"])

#: Il arrête un programme bloqué ; il ne mesure pas la vitesse.
TIMEOUT_S = 50

#: Variable lue par SDL à la création du GPU ; une interface inconnue la fait échouer.
WITHOUT_GPU = {**os.environ, "SDL_GPU_DRIVER": "aucune"}


class CommandLine(unittest.TestCase):
    """Chaque test a son dossier, effacé à la fin même après un échec."""

    def setUp(self) -> None:
        self.directory = Path(tempfile.mkdtemp(prefix="command-line-", dir=WORK_DIRECTORY))
        self.addCleanup(shutil.rmtree, self.directory, ignore_errors=True)

    def run_program(self, *arguments: str) -> subprocess.CompletedProcess[str]:
        """Lance le programme sans carte utilisable ; sorties lues en UTF-8."""
        return subprocess.run(
            [PROGRAM, *arguments],
            cwd=self.directory,
            env=WITHOUT_GPU,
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

    def test_C12_arguments_refuses(self) -> None:
        """C12 : arguments refusés : la raison et ``--help`` sur la sortie d'erreur, rien sur la sortie standard, code 2.

        L'argument accentué prouve aussi que le programme reçoit de l'UTF-8, sous Windows compris."""
        cases = [
            (["--vitesse"], "--vitesse"),
            (["été.toml"], "été.toml"),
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
        """C12 : ``--image`` sans carte utilisable rend 5, le code que ``biome-viewer:image`` traduit en « Skipped »,
        et dit pourquoi sur la sortie d'erreur."""
        outcome = self.run_program("--image", "mire.bmp")
        self.assertEqual(outcome.returncode, 5, outcome.stdout + outcome.stderr)
        self.assertNotEqual(outcome.stderr.strip(), "")


if __name__ == "__main__":
    unittest.main(verbosity=2)
