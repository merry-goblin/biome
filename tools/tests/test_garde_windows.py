# SPDX-License-Identifier: MIT
"""Formes de chemin Windows, règles W1 à W3, pour les deux rôles (T0.14, interface E2, critères C6 à C8).

``garde_chemins.py`` appelé dans le processus des tests (``main(argv, entree)``).
Racines : RW ``C:\\depot\\biome``, ``C:\\Projets perso\\biome-principal``, sa
forme en noms courts ``C:\\PROJET~1\\BIOME-~1``, et RL ``/depot/biome``.
Traitement textuel : ces chemins n'ont pas besoin d'exister.
"""

from __future__ import annotations

import unittest

import commun

garde = commun.importer("garde_chemins")
RL = commun.RACINE_FICTIVE
RW = commun.RACINE_FICTIVE_WINDOWS
RP = "C:\\Projets perso\\biome-principal"
RC = "C:\\PROJET~1\\BIOME-~1"

IMPL = "implementeur"
RED = "redacteur-tests"

#: Chaque cas : (racine, rôle, outil, valeur du champ examiné, code attendu).
W1 = (
    (RW, IMPL, "Write", "\\\\?\\C:\\depot\\biome\\cmake\\x.cmake", 2),
    (RW, IMPL, "Write", "\\\\.\\C:\\depot\\biome\\cmake\\x.cmake", 2),
    (RW, IMPL, "Write", "//?/C:/depot/biome/CMakeLists.txt", 2),
    (RW, IMPL, "Bash", "type \\\\?\\C:\\depot\\biome\\vcpkg.json", 2),
    (RW, RED, "Read", "\\\\?\\C:\\depot\\biome\\libs\\core\\src\\version.cpp", 2),
    (RW, IMPL, "Write", "\\\\?\\C:\\depot\\biome\\libs\\core\\src\\x.cpp", 0),
    (RW, IMPL, "Write", "\\\\?\\D:\\depot\\biome\\cmake\\x.cmake", 0),
    (RW, RED, "Read", "\\\\?\\C:\\depot\\biome\\libs\\core\\include\\x.hpp", 0),
)

W2 = (
    (RW, IMPL, "Write", "\\\\localhost\\c$\\depot\\biome\\cmake\\x.cmake", 2),
    (RW, IMPL, "Write", "\\\\127.0.0.1\\C$\\depot\\biome\\CMakeLists.txt", 2),
    (RW, IMPL, "Write", "\\\\MONPC\\c$\\depot\\biome\\.github\\workflows\\ci.yml", 2),
    (RW, IMPL, "Write", "//localhost/c$/depot/biome/vcpkg.json", 2),
    (RW, IMPL, "Write", "\\\\?\\UNC\\localhost\\c$\\depot\\biome\\cmake\\x.cmake", 2),
    (RW, RED, "Read", "\\\\localhost\\c$\\depot\\biome\\libs\\core\\src\\version.cpp", 2),
    (RW, IMPL, "Write", "\\\\localhost\\d$\\depot\\biome\\cmake\\x.cmake", 0),
    (RW, IMPL, "Write", "\\\\serveur\\partage\\depot\\biome\\cmake\\x.cmake", 0),
    (RW, IMPL, "Write", "\\\\localhost\\c$\\depot\\biome\\libs\\core\\src\\x.cpp", 0),
)

W3 = (
    (RW, IMPL, "Write", "C:\\depot\\BIOME~1\\cmake\\x.cmake", 2),
    (RW, IMPL, "Write", "C:\\DEPOT~1\\biome\\CMakeLists.txt", 2),
    (RW, IMPL, "Write", "C:\\depot\\biome\\SCENAR~1\\p0\\x.toml", 2),
    (RW, IMPL, "Write", "C:\\depot\\biome\\libs\\core\\src\\VERSIO~1.CPP", 2),
    (RW, IMPL, "Bash", "echo x > C:\\depot\\BIOME~1\\cmake\\x.cmake", 2),
    (RW, RED, "Read", "C:\\depot\\BIOME~1\\libs\\core\\src\\version.cpp", 2),
    (RW, RED, "Read", "C:\\depot\\biome\\libs\\core\\INCLUD~1\\x.hpp", 2),
    (RW, IMPL, "Write", "C:\\PROGRA~1\\outil\\CMakeLists.txt", 0),
    (RW, IMPL, "Write", "C:\\depot\\AUTRE~1\\cmake\\x.cmake", 0),
    (RW, RED, "Read", "C:\\depot\\BIOME~1\\libs\\core\\include\\x.hpp", 0),
    (RP, IMPL, "Write", "C:\\PROJET~1\\BIOME-~1\\cmake\\x.cmake", 2),
    (RP, RED, "Read", "C:\\PROJET~1\\BIOME-~1\\libs\\core\\src\\x.cpp", 2),
    (RP, IMPL, "Write", "C:\\PROJET~1\\BIOME-~1\\libs\\core\\src\\x.cpp", 0),
    (RC, IMPL, "Write", "C:\\Projets perso\\biome-principal\\cmake\\x.cmake", 2),
    (RC, IMPL, "Write", "C:\\Projets perso\\biome-principal\\libs\\core\\src\\x.cpp", 0),
    (RL, IMPL, "Write", "SCENAR~1/p0/x.toml", 2),
    (RL, RED, "Bash", "git diff HEAD~1 -- libs/core/tests", 0),
)

#: Cas W3 refusés pour la seule raison « nom court dans le dépôt » (règle W3 b) : (racine, rôle, outil, valeur).
W3_NOM_COURT_SEUL = (
    (RW, IMPL, "Write", "C:\\depot\\biome\\SCENAR~1\\p0\\x.toml"),
    (RW, IMPL, "Write", "C:\\depot\\biome\\libs\\core\\src\\VERSIO~1.CPP"),
    (RW, RED, "Read", "C:\\depot\\biome\\libs\\core\\INCLUD~1\\x.hpp"),
    (RL, IMPL, "Write", "SCENAR~1/p0/x.toml"),
)


def entree_outil(outil: str, valeur: str) -> dict:
    if outil in ("Bash", "PowerShell"):
        return {"command": valeur}
    if outil == "Write":
        return {"file_path": valeur, "content": "x"}
    return {"file_path": valeur}


def appeler(racine: str, role: str, outil: str, valeur: str) -> commun.Appel:
    return commun.appeler_main(garde, ["--role", role, "--racine", racine],
                               commun.entree_hook(outil, entree_outil(outil, valeur)))


def jeton_cite(outil: str, valeur: str) -> str:
    """Chemin cité attendu : le champ tel qu'écrit, ou, pour une commande, son dernier jeton (le chemin)."""
    return valeur.split(" ")[-1] if outil in ("Bash", "PowerShell") else valeur


class FormesWindows(unittest.TestCase):
    """C6 à C8 : préfixes, partages administratifs, noms courts."""

    def verifier(self, cas, citer: bool) -> None:
        for racine, role, outil, valeur, attendu in cas:
            with self.subTest(racine=racine, role=role, outil=outil, valeur=valeur):
                appel = appeler(racine, role, outil, valeur)
                self.assertEqual(appel.code, attendu, appel.message)
                self.assertEqual(appel.sortie, b"", "rien sur la sortie standard")
                if attendu == 0:
                    self.assertEqual(appel.erreur, b"", "rien d'écrit")
                    continue
                self.assertRegex(appel.message, rf"^BLOQUE \[{role}\] {outil} ", appel.message)
                if citer:
                    self.assertTrue(appel.message.startswith(
                        f"BLOQUE [{role}] {outil} {jeton_cite(outil, valeur)} : "), appel.message)

    def test_C6_prefixes(self):
        """C6 (W1) : préfixes \\\\?\\ et \\\\.\\ (aussi avec /) retirés ; la ligne BLOQUE cite le chemin tel qu'écrit."""
        self.verifier(W1, citer=True)

    def test_C7_partages_administratifs(self):
        """C7 (W2) : \\\\<hôte>\\<lettre>$\\… lu comme le lecteur local, quel que soit l'hôte ; autre partage hors du dépôt."""
        self.verifier(W2, citer=False)

    def test_C8_noms_courts(self):
        """C8 (W3) : noms courts reconnus contre la racine (dans les deux sens) ; nom court dans le dépôt refusé."""
        self.verifier(W3, citer=False)

    def test_C8_raison_nom_court(self):
        """C8 (W3 b) : un refus pour nom court dans le dépôt a une raison qui contient « nom court »."""
        for racine, role, outil, valeur in W3_NOM_COURT_SEUL:
            with self.subTest(racine=racine, role=role, outil=outil, valeur=valeur):
                appel = appeler(racine, role, outil, valeur)
                self.assertEqual(appel.code, 2, appel.message)
                raison = appel.message.split(" : ", 1)[1] if " : " in appel.message else ""
                self.assertIn("nom court", raison, appel.message)

    def test_E2_nom_court_jeton_nu_admis(self):
        """Interface E2 (W3 b) : un jeton nu de commande (HEAD~1) n'est pas un nom court dans le dépôt, pour les deux rôles."""
        commandes = {IMPL: ("git diff HEAD~1 -- libs/core/src", "git log --oneline HEAD~12"),
                     RED: ("git diff HEAD~1 -- libs/core/tests", "git log --oneline HEAD~12")}
        for role in (IMPL, RED):
            for outil in ("Bash", "PowerShell"):
                for commande in commandes[role]:
                    with self.subTest(role=role, outil=outil, commande=commande):
                        appel = appeler(RL, role, outil, commande)
                        self.assertEqual(appel.code, 0, appel.message)
                        self.assertEqual(appel.sortie + appel.erreur, b"")

    def test_E2_nom_court_champs_examines(self):
        """Interface E2 (W3 b) : Edit et NotebookEdit (deux rôles), Grep path (rédacteur), jeton de commande avec « / »."""
        cas = (
            (IMPL, "Edit", {"file_path": "C:\\depot\\biome\\conception\\NOTES~1.MD"}),
            (IMPL, "NotebookEdit", {"notebook_path": "C:\\depot\\biome\\sandbox\\CARNET~1.IPY"}),
            (RED, "Edit", {"file_path": "C:\\depot\\biome\\libs\\core\\tests\\TEST_V~1.CPP"}),
            (RED, "Grep", {"pattern": "x", "path": "C:\\depot\\biome\\libs\\core\\INCLUD~1"}),
            (IMPL, "Bash", {"command": "cat C:\\depot\\biome\\conception\\NOTES~1.MD"}),
            (RED, "PowerShell", {"command": "Get-Content C:/depot/biome/libs/core/TESTS~1/t.cpp"}),
        )
        for role, outil, entree in cas:
            with self.subTest(role=role, outil=outil, entree=entree):
                appel = commun.appeler_main(garde, ["--role", role, "--racine", RW],
                                            commun.entree_hook(outil, entree))
                self.assertEqual(appel.code, 2, appel.message)
                self.assertIn("nom court", appel.message)

    def test_E2_hors_du_depot_avec_nom_court_autorise(self):
        """Interface E2 (W3) : un nom court hors du dépôt ne fait rien refuser (C:\\PROGRA~1, D:\\…, autre dossier)."""
        for role, outil, valeur in ((IMPL, "Write", "C:\\PROGRA~1\\outil\\x.cmake"),
                                    (RED, "Read", "C:\\PROGRA~1\\libs\\core\\src\\x.cpp"),
                                    (IMPL, "Write", "D:\\depot\\BIOME~1\\cmake\\x.cmake")):
            with self.subTest(role=role, outil=outil, valeur=valeur):
                appel = appeler(RW, role, outil, valeur)
                self.assertEqual(appel.code, 0, appel.message)
                self.assertEqual(appel.sortie + appel.erreur, b"")


if __name__ == "__main__":
    unittest.main(verbosity=2)
