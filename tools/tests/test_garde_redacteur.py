# SPDX-License-Identifier: MIT
"""Blocages du rédacteur de tests : ``garde_chemins.py --role redacteur-tests`` (T0.3, interface E,
critère C17).

Le rédacteur ne doit pas lire les sources privées (``libs/*/src/``,
``apps/*/src/``). Racine fictive ``/depot/biome`` (``C:\\depot\\biome`` pour
les écritures Windows).
"""

from __future__ import annotations

import unittest

import commun

garde = commun.importer("garde_chemins")
SCRIPT = commun.script("hooks/garde_chemins")
ROLE = "redacteur-tests"
RL = commun.RACINE_FICTIVE
RW = commun.RACINE_FICTIVE_WINDOWS

#: Commandes de référence de l'interface E (racine /depot/biome, sans cwd sauf mention).
COMMANDES_REFUSEES = (
    ("cat libs/core/src/version.cpp", None),
    ("grep -rn version libs/core/src", None),
    ("grep -rn version libs/", None),
    ("find libs/core -name \"*.cpp\"", None),
    ("type libs\\core\\src\\version.cpp", None),
    ("grep -r version ./", None),
    ("cat src/version.cpp", "/depot/biome/libs/core"),
)
COMMANDES_AUTORISEES = (
    "cmake --build --preset debug",
    "ctest --preset debug -R \"^core:\"",
    "cat libs/core/include/alife/core/version.hpp",
    "grep -rn version libs/core/include",
    "git status",
    "ls build/debug",
)

SOURCE = "libs/core/src/version.cpp"


def ecritures_source() -> list[tuple[str, str, str | None]]:
    """Écritures de libs/core/src/version.cpp : (racine, chemin, cwd)."""
    return [
        (RL, SOURCE, None),
        (RL, "./" + SOURCE, None),
        (RL, f"{RL}/{SOURCE}", None),
        (RL, SOURCE.replace("/", "\\"), None),
        (RL, "libs/core/tests/../src/version.cpp", None),
        (RL, SOURCE.upper(), None),
        (RL, "Libs/Core/Src/version.cpp", None),
        (RL, "src/version.cpp", f"{RL}/libs/core"),
        (RL, "../src/version.cpp", f"{RL}/libs/core/tests"),
        (RW, f"{RW}\\libs\\core\\src\\version.cpp", None),
        (RW, "c:/depot/biome/libs/core/src/version.cpp", None),
        (RW, "src\\version.cpp", f"{RW}\\libs\\core"),
        (RL, "libs/core/src", None),
        (RL, "apps/headless/src/main.cpp", None),
        (RL, "libs/spatial/src/detail/grille.hpp", None),
    ]


def appeler(outil: str, entree_outil, racine: str = RL, cwd: str | None = None) -> commun.Appel:
    return commun.appeler_main(garde, ["--role", ROLE, "--racine", racine],
                               commun.entree_hook(outil, entree_outil, cwd=cwd))


class RedacteurDeTests(unittest.TestCase):
    """C17 : sources privées illisibles pour le rédacteur de tests."""

    def verifier_refus(self, appel: commun.Appel, outil: str) -> None:
        self.assertEqual(appel.code, 2, appel.message)
        self.assertEqual(appel.sortie, b"")
        self.assertRegex(appel.message, rf"^BLOQUE \[{ROLE}\] {outil} ", appel.message)

    def verifier_autorise(self, appel: commun.Appel) -> None:
        self.assertEqual(appel.code, 0, appel.message)
        self.assertEqual(appel.sortie + appel.erreur, b"")

    def test_C17_commandes_de_reference_refusees(self):
        """C17 : chaque commande « à refuser » de l'interface E donne 2, avec Bash puis PowerShell."""
        for outil in ("Bash", "PowerShell"):
            for commande, cwd in COMMANDES_REFUSEES:
                with self.subTest(outil=outil, commande=commande, cwd=cwd):
                    self.verifier_refus(appeler(outil, {"command": commande}, RL, cwd), outil)

    def test_C17_commandes_de_reference_autorisees(self):
        """C17 : chaque commande « à autoriser » de l'interface E donne 0, avec Bash puis PowerShell."""
        for outil in ("Bash", "PowerShell"):
            for commande in COMMANDES_AUTORISEES:
                with self.subTest(outil=outil, commande=commande):
                    self.verifier_autorise(appeler(outil, {"command": commande}))

    def test_C17_lecture_ecriture_sous_src_refusees(self):
        """C17 : Read, Write, Edit (et NotebookEdit) sous libs/core/src/, toutes écritures du chemin : 2."""
        for outil, champ in (("Read", "file_path"), ("Write", "file_path"), ("Edit", "file_path"),
                             ("NotebookEdit", "notebook_path")):
            for racine, chemin, cwd in ecritures_source():
                with self.subTest(outil=outil, chemin=chemin, cwd=cwd):
                    self.verifier_refus(appeler(outil, {champ: chemin}, racine, cwd), outil)

    def test_C17_grep_sur_src_ou_un_ancetre_refuse(self):
        """C17 : Grep sur libs/core/src, libs, libs/core, ou sans chemin : 2 (aussi la racine et apps/<x>)."""
        cas = (
            ({"pattern": "x", "path": "libs/core/src"}, None),
            ({"pattern": "x", "path": f"{RL}/libs/core/src/version.cpp"}, None),
            ({"pattern": "x", "path": "libs"}, None),
            ({"pattern": "x", "path": "libs/core"}, None),
            ({"pattern": "x", "path": "LIBS\\Core"}, None),
            ({"pattern": "x", "path": "apps/headless"}, None),
            ({"pattern": "x", "path": "apps"}, None),
            ({"pattern": "x", "path": "."}, None),
            ({"pattern": "x", "path": RL}, None),
            ({"pattern": "x"}, None),
            ({"pattern": "x"}, RL),
            ({"pattern": "x"}, f"{RL}/libs"),
            ({"pattern": "x"}, f"{RL}/libs/core/src"),
        )
        for entree, cwd in cas:
            with self.subTest(entree=entree, cwd=cwd):
                self.verifier_refus(appeler("Grep", entree, RL, cwd), "Grep")

    def test_C17_lecture_et_grep_hors_src_autorises(self):
        """C17 : Read ou Grep sur libs/core/include, libs/core/tests, conception : 0 ; Read de libs/srcutil/include/x.hpp : 0."""
        for chemin in ("libs/core/include", "libs/core/tests", "conception"):
            with self.subTest(outil="Grep", chemin=chemin):
                self.verifier_autorise(appeler("Grep", {"pattern": "x", "path": chemin}))
        for chemin in ("libs/core/include/alife/core/version.hpp", "libs/core/tests/test_version.cpp",
                       "conception/07 Tranches/T0.3 - Garde-fous.md", "libs/srcutil/include/x.hpp",
                       f"{RL}/libs/core/tests/test_version.cpp", "libs/core/CMakeLists.txt",
                       "libs/core/src_ancien/x.cpp", "/tmp/x.cpp"):
            with self.subTest(outil="Read", chemin=chemin):
                self.verifier_autorise(appeler("Read", {"file_path": chemin}))
        with self.subTest(outil="Grep", cwd="libs/core/include"):
            self.verifier_autorise(appeler("Grep", {"pattern": "x"}, RL, f"{RL}/libs/core/include"))

    def test_E_glob_toujours_autorise(self):
        """Interface E : Glob reste autorisé au rédacteur, même sur un dossier src (il ne livre que des noms)."""
        for entree in ({"pattern": "**/*.cpp", "path": "libs/core/src"}, {"pattern": "libs/**/*.cpp"}):
            with self.subTest(entree=entree):
                self.verifier_autorise(appeler("Glob", entree))

    def test_C17_processus_reel(self):
        """C17 : le script lancé comme processus refuse la lecture de src et autorise celle de include."""
        for chemin, attendu in ((SOURCE, 2), ("libs/core/include/alife/core/version.hpp", 0)):
            with self.subTest(chemin=chemin):
                res = commun.lancer_python(SCRIPT, "--role", ROLE, "--racine", RL,
                                           entree=commun.entree_hook("Read", {"file_path": f"{RL}/{chemin}"}))
                self.assertEqual(res.code, attendu, res.resume())
                self.assertEqual(res.sortie_octets, b"", res.resume())


class FonctionsSources(unittest.TestCase):
    """``est_source`` et ``est_ancetre_de_sources`` (docstrings de l'interface E)."""

    def test_E_est_source(self):
        """Interface E : vrai sous libs/<x>/src/ et apps/<x>/src/, dossier src compris, casse ignorée."""
        for chemin in ("libs/core/src", "libs/core/src/version.cpp", "apps/headless/src/a/b.cpp", "LIBS/Core/SRC/x"):
            with self.subTest(chemin=chemin):
                self.assertTrue(garde.est_source(chemin))
        for chemin in ("libs/core", "libs/srcutil/include/x.hpp", "libs/core/include/src/x.hpp", "src/x.cpp",
                       "libs/core/tests/src/x.cpp", "sandbox/src/x.cpp", ""):
            with self.subTest(chemin=chemin):
                self.assertFalse(garde.est_source(chemin))

    def test_E_est_ancetre_de_sources(self):
        """Interface E : vrai pour la racine, libs, apps, libs/<x>, apps/<x> ; faux sinon."""
        for chemin in ("", "libs", "apps", "libs/core", "apps/headless", "Libs/Core"):
            with self.subTest(chemin=chemin):
                self.assertTrue(garde.est_ancetre_de_sources(chemin))
        for chemin in ("conception", "libs/core/include", "libs/core/tests", "libs/core/src", "tools", "build"):
            with self.subTest(chemin=chemin):
                self.assertFalse(garde.est_ancetre_de_sources(chemin))


if __name__ == "__main__":
    unittest.main(verbosity=2)
