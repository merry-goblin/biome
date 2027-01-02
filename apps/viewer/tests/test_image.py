# SPDX-License-Identifier: MIT
"""La mire dessinée par le vrai ``biome-viewer``, sans fenêtre, relue pixel par pixel (tranche T1.2, C12).

``biome-viewer --image`` dessine la mire dans un fichier BMP ; les couleurs attendues sont celles de
la table M de la fiche, section 1, comparées exactement. Le fichier est lu ici octet par octet,
sans bibliothèque d'images. La table M a deux lignes de plus depuis la tranche T1.3 (C12) : un
pixel juste au-dedans et un juste au-dehors du coin du sol en bas à droite.

ctest le lance sous le nom ``biome-viewer:image`` et donne ``BIOME_VIEWER`` (le programme) et
``BIOME_TEST_WORK_DIR`` (un dossier où écrire). Rien ne s'ignore ici : sans carte utilisable, même
logicielle, ce module échoue (T1.3). Sous Linux, ``mesa-vulkan-drivers`` en donne une.
"""

from __future__ import annotations

import os
import shutil
import struct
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
CODE_NO_GPU = 5

WIDTH, HEIGHT = 640, 480
HEADER_SIZE = 54

OUTSIDE = (12, 14, 12)
GROUND = (32, 36, 32)
#: Table M : pixel (x, y depuis le coin en haut à gauche), ce qui s'y trouve, couleur (rouge, vert, bleu).
TABLE_M = [
    ((5, 5), "hors du monde", OUTSIDE),
    ((634, 474), "hors du monde", OUTSIDE),
    ((13, 9), "hors du monde", OUTSIDE),
    ((320, 240), "sol", GROUND),
    ((18, 14), "sol", GROUND),
    ((621, 465), "sol", GROUND),
    ((627, 471), "hors du monde", OUTSIDE),
    ((168, 354), "particule 1", (40, 80, 200)),
    ((180, 342), "particule 1, à 17 px du centre", (40, 80, 200)),
    ((190, 354), "sol, à 22 px du centre de la 1", GROUND),
    ((472, 354), "particule 2", (240, 200, 40)),
    ((308, 126), "particule 3", (90, 110, 160)),
    ((339, 126), "particule 4", (240, 200, 40)),
    ((330, 126), "la 4 au-dessus de la 3", (240, 200, 40)),
]


def run_program(directory: Path, file: str) -> subprocess.CompletedProcess[str]:
    """``biome-viewer --image <file>``, lancé depuis ce dossier ; sorties lues en UTF-8."""
    return subprocess.run(
        [PROGRAM, "--image", file],
        cwd=directory,
        stdin=subprocess.DEVNULL,
        capture_output=True,
        encoding="utf-8",
        timeout=TIMEOUT_S,
        check=False,
    )


class Image(unittest.TestCase):
    """Chaque test a son dossier, effacé à la fin même après un échec."""

    def setUp(self) -> None:
        self.directory = Path(tempfile.mkdtemp(prefix="image-", dir=WORK_DIRECTORY))
        self.addCleanup(shutil.rmtree, self.directory, ignore_errors=True)

    def draw(self, file: str) -> bytes:
        outcome = run_program(self.directory, file)
        self.assertEqual(outcome.returncode, 0, outcome.stdout + outcome.stderr)
        # Un nom vide est un défaut : on ne saurait pas quelle carte a dessiné.
        self.assertRegex(outcome.stdout, r"(?m)^Carte : [^\s,]", "le nom de la carte doit être écrit")
        return (self.directory / file).read_bytes()

    def test_C12_format_du_fichier(self) -> None:
        """C12 : BMP de 640 × 480, 24 bits, non compressé, en-tête de 54 octets, lignes de bas en haut."""
        contents = self.draw("mire.bmp")
        self.assertEqual(contents[:2], b"BM")
        self.assertEqual(len(contents), HEADER_SIZE + 3 * WIDTH * HEIGHT)
        file_size, _, offset = struct.unpack_from("<III", contents, 2)
        self.assertEqual((file_size, offset), (len(contents), HEADER_SIZE))
        header_size, width, height, planes, bits, compression = struct.unpack_from("<IiiHHI", contents, 14)
        # Une hauteur positive dit que la première ligne du fichier est celle du bas.
        self.assertEqual((header_size, width, height), (40, WIDTH, HEIGHT))
        self.assertEqual((planes, bits, compression), (1, 24, 0))

    def test_C12_table_M(self) -> None:
        """C12 : les quatorze pixels de la table M ont exactement leur couleur. Un nom de fichier accentué, avec une
        espace, est accepté."""
        contents = self.draw("mire d'été.bmp")
        self.assertEqual(len(contents), HEADER_SIZE + 3 * WIDTH * HEIGHT)
        for (x, y), place, expected in TABLE_M:
            with self.subTest(pixel=(x, y), place=place):
                # Une ligne de 1 920 octets est déjà un multiple de 4 : pas de remplissage.
                start = HEADER_SIZE + 3 * (WIDTH * (HEIGHT - 1 - y) + x)
                blue, green, red = contents[start:start + 3]
                self.assertEqual((red, green, blue), expected)

    def test_C12_fichier_impossible_a_ecrire(self) -> None:
        """C12 : un dossier qui n'existe pas : code 4 et raison sur la sortie d'erreur, pas le code 5 d'une carte
        absente, qui cacherait l'échec."""
        outcome = run_program(self.directory, "absent/mire.bmp")
        self.assertEqual(outcome.returncode, 4, outcome.stdout + outcome.stderr)
        self.assertNotEqual(outcome.stderr.strip(), "")

    def test_C12_T13_sans_carte_la_mire_echoue(self) -> None:
        """T1.3, C12 : sans carte utilisable, ce module échoue, et dit le code du programme ; il ne s'ignore pas. Il est
        relancé ici sur un seul de ses tests, avec une interface graphique qui n'existe pas."""
        outcome = subprocess.run(
            [sys.executable, "-B", __file__, "Image.test_C12_format_du_fichier"],
            cwd=self.directory,
            env={**os.environ, "SDL_GPU_DRIVER": "aucune", "PYTHONIOENCODING": "utf-8"},
            stdin=subprocess.DEVNULL,
            capture_output=True,
            encoding="utf-8",
            errors="replace",
            timeout=TIMEOUT_S,
            check=False,
        )
        self.assertEqual(outcome.returncode, 1, outcome.stdout + outcome.stderr)
        self.assertIn(f"{CODE_NO_GPU} != 0", outcome.stderr)
        self.assertNotIn("skipped", outcome.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
