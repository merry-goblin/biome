# SPDX-License-Identifier: MIT
"""Mots nus de l'implémenteur terminés par une fin de segment Windows (T0.15, règle S10, critères C3 et C4).

``jetons_de_chemin`` (fonction pure) et ``garde_chemins.py --role
implementeur`` appelé dans le processus des tests (``main(argv, entree)``),
avec Bash puis PowerShell, racines RL ``/depot/biome`` et RW
``C:\\depot\\biome``. Les tables viennent de la fiche « T0.15 - Dette des
garde-fous », section 1, interface S10 et « Tables de référence des
blocages ». Les cas de T0.3 (``test_E_jetons_de_chemin``) et de T0.14 (C5)
restent vérifiés par leurs propres modules, inchangés.
"""

from __future__ import annotations

import unittest

import commun

garde = commun.importer("garde_chemins")
ROLE = "implementeur"
RL = commun.RACINE_FICTIVE
RW = commun.RACINE_FICTIVE_WINDOWS
OUTILS = ("Bash", "PowerShell")
RACINES = (RL, RW)

#: Table S10 de ``jetons_de_chemin`` : commande → jetons examinés.
TABLE_S10 = {
    "Set-Content vcpkg.json. x": ["vcpkg.json."],
    "Set-Content vcpkg.json::$DATA x": ["vcpkg.json::$DATA"],
    "notepad CMakeLists.txt:$DATA": ["CMakeLists.txt:$DATA"],
    "type X.CMAKE:zone": ["X.CMAKE:zone"],
    "edit .clang-tidy..": [".clang-tidy.."],
    "python -B -c \"open('vcpkg.json.','w')\"": ["vcpkg.json."],
    "Set-Content notes.txt. x": [],
    "ctest -R \"^core:\"": [],
    "git show HEAD~1": [],
    "echo vcpkg.json.bak": [],
}

#: Cas déduits de la règle S10 (forme sans fins : suffixe retiré à partir du premier « : » si ce qui le précède
#: n'est pas vide, puis points et espaces finaux retirés ; casse ignorée).
REGLE_S10 = {
    "type VCPKG.JSON.": ["VCPKG.JSON."],
    "type vcpkg.json:": ["vcpkg.json:"],
    "type CMakePresets.json.::$DATA": ["CMakePresets.json.::$DATA"],
    "type .clang-format:zone:$DATA": [".clang-format:zone:$DATA"],
    "type vcpkg-configuration.json...": ["vcpkg-configuration.json..."],
    "Set-Content notes.txt::$DATA x": [],
    "Set-Content notes.txt:zone x": [],
    "echo CMakeLists.txt.old": [],
}

#: Blocage S10 « à refuser » : (commande, jeton cité tel qu'écrit).
S10_REFUSEES = (
    ("Set-Content vcpkg.json. x", "vcpkg.json."),
    ("Set-Content vcpkg.json::$DATA x", "vcpkg.json::$DATA"),
    ("Set-Content CMakeLists.txt::$DATA x", "CMakeLists.txt::$DATA"),
    ("cat CMakePresets.json.", "CMakePresets.json."),
    ("python -B -c \"open('vcpkg.json.','w')\"", "vcpkg.json."),
)
#: Blocage S10 « à autoriser ».
S10_AUTORISEES = (
    "Set-Content notes.txt. x",
    "ctest --preset debug -R \"^core:\"",
    "git show HEAD~1:libs/core/src/version.cpp",
    "python -B tools/check_porte2.py fichiers",
)

#: NOMS_EXAMINES (T0.3) ; « .cmake » est une fin de nom : un nom de base tiré le précède (voir l'invariant).
NOMS_EXAMINES = ("CMakeLists.txt", "CMakePresets.json", "vcpkg.json", "vcpkg-configuration.json", ".clang-format",
                 ".clang-tidy", ".cmake")
LETTRES = "abcdefghijklmnopqrstuvwxyz"


def appeler(outil: str, commande: str, racine: str) -> commun.Appel:
    return commun.appeler_main(garde, ["--role", ROLE, "--racine", racine],
                               commun.entree_hook(outil, {"command": commande, "description": "essai"}))


def nom(alea) -> str:
    return "".join(alea.choice(LETTRES) for _ in range(alea.randint(1, 8)))


def casse(alea, texte: str) -> str:
    return "".join(c.upper() if alea.random() < 0.5 else c.lower() for c in texte)


def fin(alea) -> str:
    """Fin de segment Windows tirée parmi celles de l'invariant S10."""
    sorte = alea.randrange(7)
    if sorte == 0:
        return "."
    if sorte == 1:
        return ".."
    if sorte == 2:
        return "::$DATA"
    if sorte == 3:
        return ":$DATA"
    if sorte == 4:
        return ":" + nom(alea)
    if sorte == 5:
        return f":{nom(alea)}:$DATA"
    return ".::$DATA"


class FonctionS10(unittest.TestCase):
    """C3 : ``jetons_de_chemin``."""

    def test_C3_table_S10(self):
        """C3 : chaque entrée de la table S10 (point final, flux NTFS, suffixe nommé, casse, mot ordinaire, HEAD~1)."""
        for commande, attendu in TABLE_S10.items():
            with self.subTest(commande=commande):
                self.assertEqual(garde.jetons_de_chemin(commande), attendu)

    def test_S10_regle_forme_sans_fins(self):
        """Interface S10 : autres fins (« : » final, « .::$DATA », « :<nom>:$DATA », points multiples, casse) ; un nom
        ordinaire avec une fin, ou un nom protégé suivi d'une extension, n'est pas examiné."""
        for commande, attendu in REGLE_S10.items():
            with self.subTest(commande=commande):
                self.assertEqual(garde.jetons_de_chemin(commande), attendu)


class BlocageS10(unittest.TestCase):
    """C4 : blocage de l'implémenteur, racines RL et RW, Bash puis PowerShell."""

    def test_C4_a_refuser(self):
        """C4 : chaque commande S10 « à refuser » donne 2 et une seule ligne BLOQUE qui cite le jeton tel qu'écrit."""
        for racine in RACINES:
            for outil in OUTILS:
                for commande, jeton in S10_REFUSEES:
                    with self.subTest(racine=racine, outil=outil, commande=commande):
                        appel = appeler(outil, commande, racine)
                        self.assertEqual(appel.code, 2, appel.message)
                        self.assertEqual(appel.sortie, b"", "rien sur la sortie standard")
                        self.assertEqual(len(appel.message.splitlines()), 1, appel.message)
                        self.assertTrue(appel.message.startswith(f"BLOQUE [{ROLE}] {outil} {jeton} : "),
                                        appel.message)

    def test_C4_a_autoriser(self):
        """C4 : chaque commande S10 « à autoriser » donne 0, rien d'écrit."""
        for racine in RACINES:
            for outil in OUTILS:
                for commande in S10_AUTORISEES:
                    with self.subTest(racine=racine, outil=outil, commande=commande):
                        appel = appeler(outil, commande, racine)
                        self.assertEqual(appel.code, 0, appel.message)
                        self.assertEqual(appel.sortie + appel.erreur, b"", "rien d'écrit")


class InvariantS10(unittest.TestCase):
    """Invariant S10, entrées tirées avec la graine du projet (``commun.generateur()``)."""

    def test_P_fins_d_un_mot_nu(self):
        """Pour chaque nom de NOMS_EXAMINES (casse tirée) et une fin tirée (., .., ::$DATA, :$DATA, :<nom>,
        :<nom>:$DATA, .::$DATA), le mot nu est examiné et « Set-Content <mot> x » est refusé à l'implémenteur
        (RL et RW, Bash et PowerShell). « .cmake » étant une fin de nom, il est précédé d'un nom de base tiré."""
        alea = commun.generateur()
        for numero in range(commun.NB_CAS):
            protege = NOMS_EXAMINES[numero % len(NOMS_EXAMINES)]
            if protege == ".cmake":
                protege = nom(alea) + protege
            mot = casse(alea, protege) + fin(alea)
            commande = f"Set-Content {mot} x"
            with self.subTest(cas=numero, commande=commande):
                self.assertEqual(garde.jetons_de_chemin(commande), [mot])
                for racine in RACINES:
                    for outil in OUTILS:
                        appel = appeler(outil, commande, racine)
                        self.assertEqual(appel.code, 2, f"{racine} {outil} : {appel.message}")


if __name__ == "__main__":
    unittest.main(verbosity=2)
