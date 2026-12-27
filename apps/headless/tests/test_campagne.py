# SPDX-License-Identifier: MIT
"""``tools/campagne.py`` avec le vrai ``biome-headless`` (tranche T0.13, C12), sur un petit dépôt d'essai.

``outils:campagne`` joue chaque situation avec de faux programmes. Ce module vérifie que le script et le vrai programme
se comprennent : les options, le ``verdict.toml``, les codes, les messages. Seul ``cmake`` est faux : rien n'est
compilé.

ctest le lance sous le nom ``headless:campagne`` et donne, dans l'environnement : ``BIOME_HEADLESS`` (le programme),
``BIOME_TEST_RACINE`` (les sources) et ``BIOME_TEST_TRAVAIL`` (un dossier où écrire).
"""

from __future__ import annotations

import contextlib
import io
import os
import platform
import re
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(os.environ["BIOME_TEST_RACINE"]) / "tools" / "tests"))
import commun  # noqa: E402

ca = commun.importer("campagne")

PROGRAMME = os.environ["BIOME_HEADLESS"]

#: Dépose ce que CMake écrirait sur son compilateur, et dit que tout va bien.
FAUX_CMAKE = r'''
import os, sys
if "-B" in sys.argv:
    dossier = os.path.join(sys.argv[sys.argv.index("-B") + 1], "CMakeFiles", "3.31.6")
    os.makedirs(dossier, exist_ok=True)
    with open(os.path.join(dossier, "CMakeCXXCompiler.cmake"), "w", encoding="utf-8") as fichier:
        fichier.write('set(CMAKE_CXX_COMPILER_ID "Faux")\nset(CMAKE_CXX_COMPILER_VERSION "1.2.3")\n')
'''


def scenario(nom: str, graines: str, nombre: int, au_plus: int) -> str:
    return (f'[scenario]\nnom = "{nom}"\nduree_s = 0.1\ngraines = {graines}\n\n[monde]\ntype = "particules"\n'
            f"taille_m = [12, 10]\nenergie_totale_j = 2000\n\n[population_initiale]\nnombre = {nombre}\n"
            f'energie_max_j = 4\n\n[[criteres]]\nmetrique = "particules"\ncondition = "au_plus"\nvaleur = {au_plus}\n')


class VraiProgramme(unittest.TestCase):
    """Le script appelé directement, le programme lancé pour de bon."""

    maxDiff = None

    def setUp(self) -> None:
        self.base = Path(tempfile.mkdtemp(prefix="campagne-", dir=commun.TRAVAIL)).resolve()
        self.addCleanup(commun.supprimer, self.base)
        commun.ecrire(self.base, {"cmake.py": FAUX_CMAKE, "vcpkg/scripts/buildsystems/vcpkg.cmake": ""})
        environnement = mock.patch.dict(os.environ, commun.environnement({"VCPKG_ROOT": str(self.base / "vcpkg")}))
        environnement.start()
        self.addCleanup(environnement.stop)
        dossier = self.base / "dépôt à essais"
        dossier.mkdir()
        self.depot = commun.DepotGit(dossier)
        self.depot.ecrire({
            ".gitignore": "/build/\n",
            "scenarios/graines/jeu.toml": "graines = [5, 9223372036854775807, 2]\n",
            "scenarios/p0/essai.toml": scenario("p0_essai", '"jeu"', 40, 40),
            "scenarios/vitesse/foule.toml": scenario("petite_foule", "[1]", 300, 300),
        })
        self.depot.commit("dépôt d'essai")

    def mener(self, nom: str) -> tuple[int, Path, str]:
        """Le code, le dossier de la campagne et son rapport."""
        sortie = self.base / nom
        with contextlib.redirect_stdout(io.TextIOWrapper(io.BytesIO(), encoding="utf-8")):
            code = ca.mener(self.depot.dossier, sortie, cmake=[sys.executable, "-ISB", str(self.base / "cmake.py")],
                            programme=[PROGRAMME], processeurs=2, tours=1)
        campagne = next(chemin for chemin in sortie.iterdir() if chemin.is_dir())
        return code, campagne, (campagne / "rapport.md").read_text(encoding="utf-8")

    def test_C12_de_la_premiere_campagne_a_la_regression(self) -> None:
        """C12 : sans référence, le rapport donne la table ; recopiée, tout est conforme ; un chiffre changé se voit."""
        code, campagne, rapport = self.mener("premiere")
        self.assertEqual(code, 0, rapport)
        self.assertIn("sans référence", rapport)
        table = re.search(r'^\[p0_essai\]\n(?:\d+ = "0x[0-9a-f]{16}"\n)+', rapport, re.MULTILINE)
        self.assertIsNotNone(table, rapport)
        verdict = (campagne / "scenarios" / "p0_essai" / "verdict.toml").read_text(encoding="utf-8")
        etats = re.findall(r'^graine = (\d+)\nhash = "(0x[0-9a-f]{16})"$', verdict, re.MULTILINE)
        self.assertEqual([graine for graine, _ in etats], ["5", "9223372036854775807", "2"])
        self.assertEqual(re.findall(r'(\d+) = "(\w+)"', table.group()), etats)
        self.assertTrue((campagne / "scenarios" / "p0_essai" / "5" / "schema.csv").is_file())
        mesures = ca.lire_historique((campagne.parent / "historique.csv").read_text(encoding="utf-8"))
        self.assertEqual([(mesure.scenario, mesure.threads) for mesure in mesures],
                         [("petite_foule", 1), ("petite_foule", 2)])

        reference = f"scenarios/reference/hashes-{platform.system().lower()}.toml"
        self.depot.ecrire({reference: table.group()})
        code, _, rapport = self.mener("conforme")
        self.assertEqual(code, 0, rapport)
        self.assertNotIn("sans référence", rapport)

        dernier = table.group().rstrip('"\n')[-1]
        self.depot.ecrire({reference: table.group().rstrip('"\n')[:-1] + ("1" if dernier == "0" else "0") + '"\n'})
        code, _, rapport = self.mener("regression")
        self.assertEqual(code, 1, rapport)
        self.assertIn(table.group(), rapport)

    def test_C12_scenarios_echoue_et_mal_ecrit(self) -> None:
        """C12 : un scénario échoué, un autre mal écrit : la dernière ligne que le programme en dit est rapportée."""
        self.depot.ecrire({"scenarios/p0/echoue.toml": scenario("p0_echoue", "[1]", 40, 39),
                           "scenarios/p0/faux.toml": '[scenario]\nnom = "p0_faux"\nduree_s = 1,5\n'})
        code, _, rapport = self.mener("campagnes")
        self.assertEqual(code, 1, rapport)
        self.assertIn("VERDICT echoue", rapport)
        self.assertIn("scenarios/p0/faux.toml:3: ", rapport)


if __name__ == "__main__":
    unittest.main()
