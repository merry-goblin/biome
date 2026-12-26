# SPDX-License-Identifier: MIT
"""Le vrai programme, lancé comme par un utilisateur (tranche T0.12, C15).

Les tests C++ appellent la bibliothèque sans lancer de processus ; ce module vérifie le reste : le
code de sortie exact, les deux scénarios témoins de ``scenarios/temoins/``, la ligne citée pour un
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
    """``verdict.toml`` en textes : clés du début, puis listes ``criteres`` et ``graines``.

    Python 3.10 n'a pas de lecteur de TOML ; le format de ce fichier est fixé octet pour octet.
    """
    verdict: dict = {"criteres": [], "graines": []}
    bloc = verdict
    for ligne in fichier.read_text(encoding="utf-8").splitlines():
        if ligne in ("[[criteres]]", "[[graines]]"):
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
        self.assertEqual(verdict["reussi"], "true" if reussi else "false")
        obtenus = [
            (critere["metrique"].strip('"'), critere["condition"].strip('"'),
             critere["reussi"] == "true")
            for critere in verdict["criteres"]
        ]
        self.assertEqual(obtenus, attendus)
        # Le dernier critère dépend de la graine : certaines le remplissent, d'autres non.
        self.assertIn(int(verdict["criteres"][-1]["graines_reussies"]), range(5, 15))
        graines = verdict["graines"]
        self.assertEqual(len(graines), 20)
        self.assertEqual({graine["refus"] for graine in graines}, {"0"})
        # Deux graines confondues, dont une réduite à 32 bits, donneraient le même monde.
        self.assertEqual(len({graine["hash"] for graine in graines}), 20)

    def test_temoin_qui_reussit(self) -> None:
        # Sans --sortie : dans « runs », sous le dossier courant.
        issue = self.lancer("run", str(SCENARIOS / "temoins" / "reussi.toml"), "--threads", "2")
        self.assertEqual((issue.returncode, issue.stderr), (0, ""))
        self.assertEqual(issue.stdout.splitlines()[-1], "VERDICT reussi")
        self.verifier_verdict(
            self.dossier / "runs" / "temoin_reussi" / "verdict.toml",
            True,
            [
                ("energie_totale", "constant_a", True),
                ("particules", "au_moins", True),
                ("particules", "au_plus", True),
                ("particules_hors_monde", "constant_a", True),
                ("particules", "constant_a", True),
                ("energie_reservoir", "au_moins", True),
            ],
        )

    def test_temoin_qui_echoue(self) -> None:
        sortie = self.dossier / "mes résultats"
        issue = self.lancer(
            "run", str(SCENARIOS / "temoins" / "echoue.toml"), "--threads", "2",
            "--sortie", str(sortie),
        )
        self.assertEqual((issue.returncode, issue.stderr), (1, ""))
        self.assertEqual(issue.stdout.splitlines()[-1], "VERDICT echoue")
        self.assertIn("été à Biome/mes résultats/temoin_echoue", issue.stdout)
        self.verifier_verdict(
            sortie / "temoin_echoue" / "verdict.toml",
            False,
            [
                ("energie_totale", "constant_a", False),
                ("energie_totale", "constant_a", True),
                ("particules", "au_moins", False),
                ("particules", "au_plus", False),
                ("particules", "au_plus", True),
                ("energie_reservoir", "au_moins", False),
            ],
        )

    def test_scenario_mal_forme(self) -> None:
        scenario = self.dossier / "scénario faux.toml"
        scenario.write_text('[scenario]\nnom = "faux"\nduree_s = 1,5\n', encoding="utf-8")
        issue = self.lancer("run", str(scenario), "--threads", "2")
        self.assertEqual((issue.returncode, issue.stdout), (2, ""))
        self.assertIn(f"{scenario.as_posix()}:3: ", issue.stderr)
        self.assertEqual([chemin.name for chemin in self.dossier.iterdir()], [scenario.name])


if __name__ == "__main__":
    unittest.main()
