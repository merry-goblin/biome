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

campaign_tool = commun.import_tool("campagne")

PROGRAM = os.environ["BIOME_HEADLESS"]

#: Dépose ce que CMake écrirait sur son compilateur, et dit que tout va bien.
FAKE_CMAKE = r'''
import os, sys
if "-B" in sys.argv:
    dossier = os.path.join(sys.argv[sys.argv.index("-B") + 1], "CMakeFiles", "3.31.6")
    os.makedirs(dossier, exist_ok=True)
    with open(os.path.join(dossier, "CMakeCXXCompiler.cmake"), "w", encoding="utf-8") as fichier:
        fichier.write('set(CMAKE_CXX_COMPILER_ID "Faux")\nset(CMAKE_CXX_COMPILER_VERSION "1.2.3")\n')
'''


def scenario_text(name: str, seeds: str, count: int, at_most: int) -> str:
    return (f'[scenario]\nname = "{name}"\nduration_s = 0.1\nseeds = {seeds}\n\n[world]\ntype = "particles"\n'
            f"size_m = [12, 10]\ntotal_energy_j = 2000\n\n[initial_population]\ncount = {count}\n"
            f'max_energy_j = 4\n\n[[criteria]]\nmetric = "particles"\ncondition = "at_most"\nvalue = {at_most}\n')


class RealProgram(unittest.TestCase):
    """Le script appelé directement, le programme lancé pour de bon."""

    maxDiff = None

    def setUp(self) -> None:
        self.base = Path(tempfile.mkdtemp(prefix="campagne-", dir=commun.WORK_DIRECTORY)).resolve()
        self.addCleanup(commun.remove, self.base)
        commun.write_files(self.base, {"cmake.py": FAKE_CMAKE, "vcpkg/scripts/buildsystems/vcpkg.cmake": ""})
        environment = mock.patch.dict(os.environ, commun.environment({"VCPKG_ROOT": str(self.base / "vcpkg")}))
        environment.start()
        self.addCleanup(environment.stop)
        directory = self.base / "dépôt à essais"
        directory.mkdir()
        self.repository = commun.GitRepository(directory)
        self.repository.write_files({
            ".gitignore": "/build/\n",
            "scenarios/seeds/jeu.toml": "seeds = [5, 9223372036854775807, 2]\n",
            "scenarios/p0/essai.toml": scenario_text("p0_essai", '"jeu"', 40, 40),
            "scenarios/vitesse/foule.toml": scenario_text("petite_foule", "[1]", 300, 300),
        })
        self.repository.commit("dépôt d'essai")

    def run_campaign(self, name: str) -> tuple[int, Path, str]:
        """Le code, le dossier de la campagne et son rapport."""
        output = self.base / name
        with contextlib.redirect_stdout(io.TextIOWrapper(io.BytesIO(), encoding="utf-8")):
            code = campaign_tool.run_campaign(self.repository.directory, output, cmake=[sys.executable, "-ISB", str(self.base / "cmake.py")],
                                              program=[PROGRAM], processeurs=2, rounds=1)
        campaign = next(path for path in output.iterdir() if path.is_dir())
        return code, campaign, (campaign / "rapport.md").read_text(encoding="utf-8")

    def test_C12_de_la_premiere_campagne_a_la_regression(self) -> None:
        """C12 : sans référence, le rapport donne la table ; recopiée, tout est conforme ; un chiffre changé se voit."""
        code, campaign, report = self.run_campaign("premiere")
        self.assertEqual(code, 0, report)
        self.assertIn("sans référence", report)
        table = re.search(r'^\[p0_essai\]\n(?:\d+ = "0x[0-9a-f]{16}"\n)+', report, re.MULTILINE)
        self.assertIsNotNone(table, report)
        verdict = (campaign / "scenarios" / "p0_essai" / "verdict.toml").read_text(encoding="utf-8")
        states = re.findall(r'^seed = (\d+)\nhash = "(0x[0-9a-f]{16})"$', verdict, re.MULTILINE)
        self.assertEqual([seed for seed, _ in states], ["5", "9223372036854775807", "2"])
        self.assertEqual(re.findall(r'(\d+) = "(\w+)"', table.group()), states)
        self.assertTrue((campaign / "scenarios" / "p0_essai" / "5" / "schema.csv").is_file())
        measurements = campaign_tool.read_history((campaign.parent / "historique.csv").read_text(encoding="utf-8"))
        self.assertEqual([(measurement.scenario, measurement.threads) for measurement in measurements],
                         [("petite_foule", 1), ("petite_foule", 2)])

        reference = f"scenarios/reference/hashes-{platform.system().lower()}.toml"
        self.repository.write_files({reference: table.group()})
        code, _, report = self.run_campaign("conforme")
        self.assertEqual(code, 0, report)
        self.assertNotIn("sans référence", report)

        last = table.group().rstrip('"\n')[-1]
        self.repository.write_files({reference: table.group().rstrip('"\n')[:-1] + ("1" if last == "0" else "0") + '"\n'})
        code, _, report = self.run_campaign("regression")
        self.assertEqual(code, 1, report)
        self.assertIn(table.group(), report)

    def test_C12_scenarios_echoue_et_mal_ecrit(self) -> None:
        """C12 : un scénario échoué, un autre mal écrit : la dernière ligne que le programme en dit est rapportée."""
        self.repository.write_files({"scenarios/p0/echoue.toml": scenario_text("p0_echoue", "[1]", 40, 39),
                                     "scenarios/p0/faux.toml": '[scenario]\nname = "p0_faux"\nduration_s = 1,5\n'})
        code, _, report = self.run_campaign("campagnes")
        self.assertEqual(code, 1, report)
        self.assertIn("VERDICT echoue", report)
        self.assertIn("scenarios/p0/faux.toml:3: ", report)


if __name__ == "__main__":
    unittest.main()
