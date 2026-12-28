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
for _flux in (sys.stdout, sys.stderr):
    _flux.reconfigure(errors="backslashreplace")  # type: ignore[union-attr]

PROGRAMME = os.environ["BIOME_HEADLESS"]
SCENARIOS = Path(os.environ["BIOME_TEST_RACINE"]) / "scenarios"
TRAVAIL = Path(os.environ["BIOME_TEST_TRAVAIL"])

#: Il arrête un programme bloqué ; il ne mesure pas la vitesse.
DELAI_S = 50


def lire_verdict(fichier: Path) -> dict:
    """``verdict.toml`` en textes : clés du début, puis listes ``criteria`` et ``seeds``.

    Python 3.10 n'a pas de lecteur de TOML ; le format de ce fichier est fixé octet pour octet.
    """
    verdict: dict = {"criteria": [], "seeds": []}
    bloc = verdict
    for ligne in fichier.read_text(encoding="utf-8").splitlines():
        if ligne in ("[[criteria]]", "[[seeds]]"):
            bloc = {}
            verdict[ligne.strip("[]")].append(bloc)
        elif ligne:
            cle, valeur = ligne.split(" = ", 1)
            bloc[cle] = valeur
    return verdict


class Temoins(unittest.TestCase):
    """Chaque test a son dossier, effacé à la fin même après un échec."""

    maxDiff = None

    def setUp(self) -> None:
        self.dossier = Path(tempfile.mkdtemp(prefix="temoins-", dir=TRAVAIL)) / "été à Biome"
        self.dossier.mkdir()
        self.addCleanup(shutil.rmtree, self.dossier.parent, ignore_errors=True)

    def lancer(self, *arguments: str) -> subprocess.CompletedProcess[str]:
        """Lance le programme depuis le dossier du test ; sorties lues en UTF-8."""
        return subprocess.run(
            [PROGRAMME, *arguments],
            cwd=self.dossier,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            encoding="utf-8",
            timeout=DELAI_S,
            check=False,
        )

    def verifier_verdict(self, fichier: Path, reussi: bool, attendus: list[tuple]) -> None:
        """Le verdict de chaque critère, et vingt graines simulées, toutes différentes."""
        verdict = lire_verdict(fichier)
        self.assertEqual(verdict["passed"], "true" if reussi else "false")
        obtenus = [
            (critere["metric"].strip('"'), critere["condition"].strip('"'),
             critere["passed"] == "true")
            for critere in verdict["criteria"]
        ]
        self.assertEqual(obtenus, attendus)
        # Le dernier critère dépend de la graine : certaines le remplissent, d'autres non.
        self.assertIn(int(verdict["criteria"][-1]["passed_seeds"]), range(5, 15))
        graines = verdict["seeds"]
        self.assertEqual(len(graines), 20)
        self.assertEqual({graine["rejections"] for graine in graines}, {"0"})
        # Deux graines confondues, dont une réduite à 32 bits, donneraient le même monde.
        self.assertEqual(len({graine["hash"] for graine in graines}), 20)

    def test_temoin_qui_reussit(self) -> None:
        # Sans --output : dans « runs », sous le dossier courant.
        issue = self.lancer("run", str(SCENARIOS / "selfcheck" / "pass.toml"), "--threads", "2")
        self.assertEqual((issue.returncode, issue.stderr), (0, ""))
        self.assertEqual(issue.stdout.splitlines()[-1], "VERDICT reussi")
        self.verifier_verdict(
            self.dossier / "runs" / "selfcheck_pass" / "verdict.toml",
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
        sortie = self.dossier / "mes résultats"
        issue = self.lancer(
            "run", str(SCENARIOS / "selfcheck" / "fail.toml"), "--threads", "2",
            "--output", str(sortie),
        )
        self.assertEqual((issue.returncode, issue.stderr), (1, ""))
        self.assertEqual(issue.stdout.splitlines()[-1], "VERDICT echoue")
        self.assertIn("été à Biome/mes résultats/selfcheck_fail", issue.stdout)
        self.verifier_verdict(
            sortie / "selfcheck_fail" / "verdict.toml",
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
        scenario = self.dossier / "scénario faux.toml"
        scenario.write_text('[scenario]\nname = "faux"\nduration_s = 1,5\n', encoding="utf-8")
        issue = self.lancer("run", str(scenario), "--threads", "2")
        self.assertEqual((issue.returncode, issue.stdout), (2, ""))
        self.assertIn(f"{scenario.as_posix()}:3: ", issue.stderr)
        self.assertEqual([chemin.name for chemin in self.dossier.iterdir()], [scenario.name])


if __name__ == "__main__":
    unittest.main()
