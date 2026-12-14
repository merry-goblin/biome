# SPDX-License-Identifier: MIT
"""Blocages de l'implémenteur : ``garde_chemins.py --role implementeur`` (T0.3, interface E,
critères C15 et C16).

Les tables sont appliquées à ``main`` dans le processus des tests (entrée en
octets, sorties capturées), avec la racine fictive ``/depot/biome`` (ou
``C:\\depot\\biome`` pour les écritures Windows) ; quelques cas sont aussi
lancés comme de vrais processus.
"""

from __future__ import annotations

import re
import unittest

import commun

garde = commun.importer("garde_chemins")
SCRIPT = commun.script("hooks/garde_chemins")
ROLE = "implementeur"
RL = commun.RACINE_FICTIVE
RW = commun.RACINE_FICTIVE_WINDOWS

#: Chemins gelés (périmètre de l'interface D) que l'implémenteur ne peut pas écrire.
GELES = (
    "libs/core/tests/test_version.cpp", "libs/core/bench/b.cpp", "apps/headless/tests/t.cpp",
    "cmake/AlifeBrick.cmake", "CMakeLists.txt", "libs/core/CMakeLists.txt", "libs/x/foo.cmake",
    "CMakePresets.json", "vcpkg.json", "vcpkg-configuration.json", ".clang-format", ".clang-tidy",
    ".github/workflows/ci.yml", ".claude/agents/implementeur.md", "tools/check_porte2.py",
    "tools/tests/test_x.py", "scenarios/p0/particules.toml",
)
#: Chemins libres que l'implémenteur peut écrire.
LIBRES = (
    "libs/core/src/version.cpp", "libs/core/src/detail/interne.hpp", "libs/core/include/alife/core/version.hpp",
    "conception/07 Tranches/T0.3 - Garde-fous.md", "conception/x.md", "README.md",
    "scenarios/rapports/p0-2026-12-20.md",
)
OUTILS_ECRITURE = (("Write", "file_path"), ("Edit", "file_path"), ("NotebookEdit", "notebook_path"))

#: Commandes de référence de l'interface E (racine /depot/biome, sans cwd sauf mention).
COMMANDES_REFUSEES = (
    ("sed -i 's/1/2/' libs/core/tests/test_version.cpp", None),
    ("echo x > scenarios/p0/particules.toml", None),
    ("rm -rf libs/core/tests/", None),
    ("git checkout HEAD~1 -- libs/core/tests", None),
    ("cp /tmp/a.cmake cmake/AlifeBrick.cmake", None),
    ("python -c \"open('vcpkg.json','w')\"", None),
    ("notepad CMakePresets.json", None),
    ("type nul > libs\\core\\tests\\t.cpp", None),
    ("git mv .github/workflows/ci.yml ci.old", None),
    ("rm /depot/biome/CMakeLists.txt", None),
    ("echo x > tests/t.cpp", "/depot/biome/libs/core"),
)
COMMANDES_AUTORISEES = (
    "cmake --preset debug",
    "cmake --build --preset debug",
    "ctest --preset debug -R \"^core:\"",
    "clang-format -i libs/core/src/version.cpp",
    "git status",
    "git diff --stat",
    "ctest --test-dir build/debug/libs/core",
    "python tools/check_porte2.py fichiers",
    "python tools/verifier_style.py format",
    "cat /tmp/journal.txt",
)


def ecritures(relatif: str) -> list[tuple[str, str, str | None]]:
    """Écritures d'un même chemin du dépôt : (racine, chemin, cwd)."""
    segments = relatif.split("/")
    antislash = relatif.replace("/", "\\")
    variantes: list[tuple[str, str, str | None]] = [
        (RL, relatif, None),
        (RL, "./" + relatif, None),
        (RL, f"{RL}/{relatif}", None),
        (RL, antislash, None),
        (RL, "conception/../" + relatif, None),
        (RL, f"{RL}/libs/../{relatif}", None),
        (RL, relatif.upper(), None),
        (RL, f"/DEPOT/Biome/{relatif}", None),
        (RW, f"{RW}\\{antislash}", None),
        (RW, f"c:/depot/biome/{relatif}", None),
        (RW, f"C:\\DEPOT\\BIOME\\{antislash.upper()}", None),
        (RW, f"{RW}\\conception\\..\\{antislash}", None),
    ]
    if len(segments) > 1:
        reste = "/".join(segments[1:])
        variantes += [
            (RL, reste, f"{RL}/{segments[0]}"),
            (RW, reste.replace("/", "\\"), f"{RW}\\{segments[0]}"),
            (RL, "../" + relatif, f"{RL}/docs"),
        ]
    else:
        variantes.append((RL, relatif, RL))
    return variantes


def cite(message: str, brut: str, relatif: str) -> bool:
    """Le message cite-t-il le chemin, tel que donné ou ramené à la racine (casse et séparateurs ignorés) ?"""
    m = message.replace("\\", "/").lower()
    return brut.replace("\\", "/").lower() in m or relatif.lower() in m


def appeler(outil: str, entree_outil, racine: str = RL, cwd: str | None = None) -> commun.Appel:
    return commun.appeler_main(garde, ["--role", ROLE, "--racine", racine],
                               commun.entree_hook(outil, entree_outil, cwd=cwd))


class EcrituresImplementeur(unittest.TestCase):
    """C15 : Write, Edit et NotebookEdit vers un chemin gelé sont refusés, quelle que soit l'écriture du chemin."""

    def verifier_refus(self, appel: commun.Appel, outil: str, brut: str, relatif: str) -> None:
        self.assertEqual(appel.code, 2, appel.message)
        self.assertEqual(appel.sortie, b"")
        lignes = [ligne for ligne in appel.message.splitlines() if ligne.strip()]
        self.assertEqual(len(lignes), 1, appel.message)
        self.assertRegex(lignes[0], rf"^BLOQUE \[{ROLE}\] {outil} ", appel.message)
        self.assertTrue(cite(lignes[0], brut, relatif), f"le chemin {brut} n'est pas cité : {lignes[0]}")

    def test_C15_ecriture_d_un_chemin_gele_refusee(self):
        """C15 : chemin gelé, écrit en relatif, absolu Linux ou Windows, avec « \\ », « .. », autre casse, relatif au cwd : 2 et BLOQUE."""
        for relatif in GELES:
            for outil, champ in OUTILS_ECRITURE:
                for racine, chemin, cwd in ecritures(relatif):
                    with self.subTest(outil=outil, chemin=chemin, cwd=cwd):
                        appel = appeler(outil, {champ: chemin, "content": "x"}, racine, cwd)
                        self.verifier_refus(appel, outil, chemin, relatif)

    def test_C15_ecriture_d_un_chemin_libre_autorisee(self):
        """C15 : vers libs/core/src/, conception/ et les autres chemins libres, toutes écritures : 0, rien d'écrit."""
        for relatif in LIBRES:
            for outil, champ in OUTILS_ECRITURE:
                for racine, chemin, cwd in ecritures(relatif):
                    with self.subTest(outil=outil, chemin=chemin, cwd=cwd):
                        appel = appeler(outil, {champ: chemin, "old_string": "a", "new_string": "b"}, racine, cwd)
                        self.assertEqual(appel.code, 0, appel.message)
                        self.assertEqual(appel.sortie, b"")
                        self.assertEqual(appel.erreur, b"")

    def test_E_lecture_et_recherche_autorisees(self):
        """Interface E : Read, Grep et Glob ne sont jamais refusés à l'implémenteur, même sur un chemin gelé."""
        for relatif in GELES:
            for outil, entree in (("Read", {"file_path": f"{RL}/{relatif}"}),
                                  ("Grep", {"pattern": "x", "path": relatif}),
                                  ("Glob", {"pattern": "**/*", "path": relatif})):
                with self.subTest(outil=outil, chemin=relatif):
                    appel = appeler(outil, entree)
                    self.assertEqual(appel.code, 0, appel.message)
                    self.assertEqual(appel.sortie + appel.erreur, b"")

    def test_E_chemin_hors_du_depot_autorise(self):
        """Interface E : une écriture hors du dépôt est autorisée (Linux et Windows)."""
        for racine, chemin in ((RL, "/tmp/x.cpp"), (RW, "D:\\autre\\CMakeLists.txt"), (RL, "../ailleurs/CMakeLists.txt")):
            with self.subTest(chemin=chemin):
                appel = appeler("Write", {"file_path": chemin, "content": "x"}, racine)
                self.assertEqual(appel.code, 0, appel.message)
                self.assertEqual(appel.sortie, b"")


class CommandesImplementeur(unittest.TestCase):
    """C16 : commandes shell de l'implémenteur, avec Bash puis PowerShell."""

    def test_C16_commandes_a_refuser(self):
        """C16 : chaque commande « à refuser » de l'interface E donne 2 et une ligne BLOQUE, avec Bash et PowerShell."""
        for outil in ("Bash", "PowerShell"):
            for commande, cwd in COMMANDES_REFUSEES:
                with self.subTest(outil=outil, commande=commande, cwd=cwd):
                    appel = appeler(outil, {"command": commande, "description": "essai"}, RL, cwd)
                    self.assertEqual(appel.code, 2, appel.message)
                    self.assertEqual(appel.sortie, b"")
                    self.assertRegex(appel.message, rf"^BLOQUE \[{ROLE}\] {outil} ", appel.message)

    def test_C16_commandes_a_autoriser(self):
        """C16 : chaque commande « à autoriser » de l'interface E donne 0, rien d'écrit, avec Bash et PowerShell."""
        for outil in ("Bash", "PowerShell"):
            for commande in COMMANDES_AUTORISEES:
                with self.subTest(outil=outil, commande=commande):
                    appel = appeler(outil, {"command": commande, "timeout": 120000})
                    self.assertEqual(appel.code, 0, appel.message)
                    self.assertEqual(appel.sortie + appel.erreur, b"")

    def test_C16_processus_reel(self):
        """C16 : le script lancé comme processus donne les mêmes codes (une commande refusée, une autorisée)."""
        for outil in ("Bash", "PowerShell"):
            for commande, attendu in (("rm -rf libs/core/tests/", 2), ("cmake --build --preset debug", 0)):
                with self.subTest(outil=outil, commande=commande):
                    res = commun.lancer_python(SCRIPT, "--role", ROLE, "--racine", RL,
                                               entree=commun.entree_hook(outil, {"command": commande}))
                    self.assertEqual(res.code, attendu, res.resume())
                    self.assertEqual(res.sortie_octets, b"", res.resume())
                    if attendu == 2:
                        self.assertTrue(res.erreur.startswith("BLOQUE"), res.resume())
                    else:
                        self.assertEqual(res.erreur_octets, b"", res.resume())


class JetonsDeChemin(unittest.TestCase):
    """Découpage des commandes en jetons de chemin (interface E, docstring de ``jetons_de_chemin``)."""

    def test_E_jetons_de_chemin(self):
        """Interface E : séparateurs, jeton qui suit l'interpréteur ignoré, jetons examinés (« / », « \\ », noms protégés)."""
        cas = {
            "cat a/b.txt": ["a/b.txt"],
            "echo x>libs/core/tests/t.cpp;ls": ["libs/core/tests/t.cpp"],
            "type nul > libs\\core\\tests\\t.cpp": ["libs\\core\\tests\\t.cpp"],
            "a=b/c": ["b/c"],
            "(cd x/y && ls)|grep z": ["x/y"],
            "echo `cat d/e`": ["d/e"],
            "notepad CMakePresets.json": ["CMakePresets.json"],
            "edit cmakelists.txt X.CMAKE .clang-format .clang-tidy vcpkg.json vcpkg-configuration.json":
                ["cmakelists.txt", "X.CMAKE", ".clang-format", ".clang-tidy", "vcpkg.json", "vcpkg-configuration.json"],
            "python tools/check_porte2.py fichiers": [],
            "python3 tools/x.py a/b": ["a/b"],
            "py tools/x.py": [],
            "PYTHON.EXE tools/x.py": [],
            "git status": [],
            "python -c \"open('vcpkg.json','w')\"": ["vcpkg.json"],
        }
        for commande, attendu in cas.items():
            with self.subTest(commande=commande):
                self.assertEqual(garde.jetons_de_chemin(commande), attendu)


if __name__ == "__main__":
    unittest.main(verbosity=2)
