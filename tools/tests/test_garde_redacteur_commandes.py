# SPDX-License-Identifier: MIT
"""Commandes du rédacteur de tests : règles R1 à R3 (T0.14, interface E2, critères C1 à C4).

``garde_chemins.py --role redacteur-tests``, appelé dans le processus des tests
(``main(argv, entree)``), avec Bash puis PowerShell. Racine fictive
``/depot/biome`` (RL), sans ``cwd`` sauf mention ; les tables viennent de la
fiche « T0.14 - Ajustements des agents », section 1, « Tables de référence ».

Quand plusieurs règles refusent la même commande (par exemple
``grep -rn version libs`` : R1 pour ``libs``, R3 pour ``grep``), la
spécification ne dit pas laquelle est citée : chaque cas donne donc
l'ensemble des citations admises, toutes « en cause » selon la spécification.
"""

from __future__ import annotations

import re
import unittest

import commun

garde = commun.importer("garde_chemins")
ROLE = "redacteur-tests"
RL = commun.RACINE_FICTIVE
OUTILS = ("Bash", "PowerShell")

#: R1 « à refuser » : (commande, cwd, citations admises).
R1_REFUSEES = (
    ("grep -rn version libs", None, {"libs", "grep"}),
    ("grep -rn version apps", None, {"apps", "grep"}),
    ("grep -rn version .", None, {".", "grep"}),
    ("ls libs", None, {"libs"}),
    ("find . -name \"*.hpp\"", None, {"."}),
    ("python libs/core/src/outil.py", None, {"libs/core/src/outil.py"}),
    ("grep -rn version ..", f"{RL}/libs/core/tests", {".."}),
    # Depuis libs, chaque jeton nu désigne libs/<x>, un ancêtre de sources : tous sont en cause.
    ("grep -rn version core", f"{RL}/libs", {"grep", "-rn", "version", "core"}),
)

#: R2 « à refuser » : (commande, cwd).
R2_REFUSEES = (
    ("git show HEAD:libs/core/src/version.cpp", None),
    ("git show HEAD~1:apps/headless/src/main.cpp", None),
    ("git cat-file -p main:libs/core/src/version.cpp", None),
    ("git show HEAD:libs", None),
    ("git show HEAD:./src/version.cpp", f"{RL}/libs/core"),
)

#: R2 « à refuser » où seule R2 refuse : le jeton entier est cité (interface E2, « Citation »).
R2_CITATION = (
    ("git show HEAD:libs/core/src/version.cpp", None, "HEAD:libs/core/src/version.cpp"),
    ("git show HEAD~1:apps/headless/src/main.cpp", None, "HEAD~1:apps/headless/src/main.cpp"),
    ("git cat-file -p main:libs/core/src/version.cpp", None, "main:libs/core/src/version.cpp"),
    ("git show HEAD:./src/version.cpp", f"{RL}/libs/core", "HEAD:./src/version.cpp"),
)

#: R3 « à refuser » : (commande, cwd, citations admises). Le nom de la recherche est cité ;
#: depuis libs, R1 refuse aussi chaque jeton nu (voir l'en-tête du module).
R3_REFUSEES = (
    ("git grep version", None, {"git grep"}),
    ("git grep -n version", f"{RL}/libs", {"git grep", "git", "grep", "-n", "version"}),
    ("grep -r version", None, {"grep"}),
    ("grep -Rn version", None, {"grep"}),
    ("grep --recursive version", None, {"grep"}),
    ("rg version", None, {"rg"}),
    ("git show HEAD", None, {"git show"}),
    ("git diff main", None, {"git diff"}),
    ("git log -p", None, {"git log"}),
    ("ls build/debug && grep -rn version", None, {"grep"}),
    ("grep -rn version", f"{RL}/libs/core", {"grep"}),
)

#: C4 « à autoriser » : (commande, cwd).
C4_AUTORISEES = (
    ("grep -rn version libs/core/include", None),
    ("grep -rn version libs/core/tests", None),
    ("grep -rn version ./include", f"{RL}/libs/core"),
    ("grep -rn version", f"{RL}/libs/core/tests"),
    ("rg version libs/core/tests", None),
    ("git grep version -- libs/core/include", None),
    ("git show HEAD:libs/core/include/alife/core/version.hpp", None),
    ("git diff --stat", None),
    ("git diff -- libs/core/tests", None),
    ("git diff HEAD~1 -- libs/core/tests", None),
    ("git show --stat HEAD", None),
    ("git log --oneline -5", None),
    ("git status", None),
    ("grep -rn src libs/core/include", None),
    ("grep -c version libs/core/include/alife/core/version.hpp", None),
    ("ctest --preset debug -R \"^core:\"", None),
    ("cmake --build --preset debug", None),
    ("python -B tools/tests/test_garde_redacteur.py", None),
)


def appeler(outil: str, commande: str, cwd: str | None = None) -> commun.Appel:
    return commun.appeler_main(garde, ["--role", ROLE, "--racine", RL],
                               commun.entree_hook(outil, {"command": commande}, cwd=cwd))


def citation(message: str, outil: str) -> str | None:
    """Texte cité dans la ligne ``BLOQUE [redacteur-tests] <outil> <cité> : <raison>``."""
    premiere = message.splitlines()[0] if message else ""
    trouve = re.match(rf"^BLOQUE \[{re.escape(ROLE)}\] {re.escape(outil)} (.*?) : ", premiere)
    return trouve.group(1) if trouve else None


class CommandesDuRedacteur(unittest.TestCase):
    """C1 à C4 : commandes Bash et PowerShell du rédacteur de tests."""

    def verifier_refus(self, appel: commun.Appel, outil: str) -> str | None:
        self.assertEqual(appel.code, 2, appel.message)
        self.assertEqual(appel.sortie, b"", "rien sur la sortie standard")
        self.assertRegex(appel.message, rf"^BLOQUE \[{ROLE}\] {outil} ", appel.message)
        self.assertEqual(len(appel.message.splitlines()), 1, "une seule ligne BLOQUE\n" + appel.message)
        return citation(appel.message, outil)

    def verifier_autorise(self, appel: commun.Appel) -> None:
        self.assertEqual(appel.code, 0, appel.message)
        self.assertEqual(appel.sortie + appel.erreur, b"", "rien d'écrit")

    def test_C1_jetons_nus_refuses(self):
        """C1 (R1) : chaque commande « à refuser » donne 2 et une ligne BLOQUE qui cite le jeton en cause."""
        for outil in OUTILS:
            for commande, cwd, admises in R1_REFUSEES:
                with self.subTest(outil=outil, commande=commande, cwd=cwd):
                    cite = self.verifier_refus(appeler(outil, commande, cwd), outil)
                    self.assertIn(cite, admises, f"citation inattendue : {cite!r}")

    def test_C2_revision_chemin_refuses(self):
        """C2 (R2) : chaque commande <révision>:<chemin> « à refuser » donne 2."""
        for outil in OUTILS:
            for commande, cwd in R2_REFUSEES:
                with self.subTest(outil=outil, commande=commande, cwd=cwd):
                    self.verifier_refus(appeler(outil, commande, cwd), outil)

    def test_C2_revision_chemin_public_autorise(self):
        """C2 (R2) : git show HEAD:libs/core/include/alife/core/version.hpp donne 0, rien d'écrit."""
        for outil in OUTILS:
            with self.subTest(outil=outil):
                self.verifier_autorise(appeler(outil, "git show HEAD:libs/core/include/alife/core/version.hpp"))

    def test_E2_revision_chemin_jeton_entier_cite(self):
        """Interface E2 (citation) : pour R2, la ligne BLOQUE cite le jeton entier, tel qu'écrit."""
        for outil in OUTILS:
            for commande, cwd, jeton in R2_CITATION:
                with self.subTest(outil=outil, commande=commande, cwd=cwd):
                    self.assertEqual(self.verifier_refus(appeler(outil, commande, cwd), outil), jeton)

    def test_E2_revision_chemin_partie_vide_ignoree(self):
        """Interface E2 (R2) : une partie vide après « : » est ignorée (^core:, HEAD: suivi d'un chemin public)."""
        for outil in OUTILS:
            for commande in ("ctest --preset debug -R \"^core:\"", "ctest -R ^core: --preset debug"):
                with self.subTest(outil=outil, commande=commande):
                    self.verifier_autorise(appeler(outil, commande))

    def test_E2_revision_chemin_depuis_la_racine_et_le_cwd(self):
        """Interface E2 (R2) : la partie après « : » est ramenée depuis la racine ET depuis le cwd."""
        for outil in OUTILS:
            # Depuis la racine : libs/core/src/x.cpp ; depuis le cwd (libs/core/include) : chemin public.
            with self.subTest(outil=outil, sens="racine"):
                self.verifier_refus(appeler(outil, "git show HEAD:libs/core/src/x.cpp -- ./alife",
                                            f"{RL}/libs/core/include"), outil)
            # Depuis le cwd seulement : ./src/x.cpp sous libs/core.
            with self.subTest(outil=outil, sens="cwd"):
                self.verifier_refus(appeler(outil, "git show HEAD:./src/x.cpp", f"{RL}/libs/core"), outil)
            # Ni l'un ni l'autre : chemin public depuis les deux.
            with self.subTest(outil=outil, sens="aucun"):
                self.verifier_autorise(appeler(outil, "git show HEAD:./alife/core/version.hpp",
                                               f"{RL}/libs/core/include"))

    def test_C3_recherche_recursive_implicite_refusee(self):
        """C3 (R3) : chaque commande « à refuser » donne 2, et la ligne BLOQUE cite le nom de la recherche."""
        for outil in OUTILS:
            for commande, cwd, admises in R3_REFUSEES:
                with self.subTest(outil=outil, commande=commande, cwd=cwd):
                    cite = self.verifier_refus(appeler(outil, commande, cwd), outil)
                    self.assertIn(cite, admises, f"citation inattendue : {cite!r}")

    def test_C4_travail_normal_autorise(self):
        """C4 : chaque commande de la ligne C4 donne 0, rien d'écrit, avec Bash puis PowerShell."""
        for outil in OUTILS:
            for commande, cwd in C4_AUTORISEES:
                with self.subTest(outil=outil, commande=commande, cwd=cwd):
                    self.verifier_autorise(appeler(outil, commande, cwd))

    def test_E2_jeton_apres_interpreteur_examine(self):
        """Interface E2 (R1) : le jeton qui suit un interpréteur est examiné pour le rédacteur (pas pour l'implémenteur)."""
        for outil in OUTILS:
            for commande in ("python3 apps/headless/src/main.py", "py -3 libs/core/src/x.py", "python libs"):
                with self.subTest(outil=outil, commande=commande):
                    self.verifier_refus(appeler(outil, commande), outil)


if __name__ == "__main__":
    unittest.main(verbosity=2)
