# SPDX-License-Identifier: MIT
"""Périmètre gelé de ``tools/check_porte2.py`` (T0.3, interface D, critère C9, invariants).

Fonctions pures : ``normaliser_chemin``, ``correspond``, ``est_protege``.
Les tables viennent de la fiche (table de C9) et des docstrings du squelette.
"""

from __future__ import annotations

import unittest

import commun

cp = commun.importer("check_porte2")

#: Table de C9 : chemins gelés.
GELES = (
    "libs/core/tests/test_version.cpp", "libs/core/tests/CMakeLists.txt", "libs/core/bench/b.cpp",
    "apps/headless/tests/t.cpp", "scenarios/p0/particules.toml", "scenarios/graines/reference_20.toml",
    "scenarios", "tools/check_porte2.py", "tools/tests/test_x.py", "tools/hooks/garde_chemins.py",
    "cmake/AlifeBrick.cmake", "cmake", "CMakeLists.txt", "libs/core/CMakeLists.txt", "apps/CMakeLists.txt",
    "libs/x/foo.cmake", "CMakePresets.json", "vcpkg.json", "vcpkg-configuration.json", ".clang-format",
    ".clang-tidy", ".github/workflows/ci.yml", ".claude/agents/implementeur.md",
    ".claude/skills/tranche/SKILL.md", "./libs/core/src/../tests/t.cpp",
)
#: Table de C9 : chemins libres.
LIBRES = (
    "libs/core/src/version.cpp", "libs/core/src/tests_internes.cpp", "libs/testsuite/src/x.cpp",
    "libs/core/include/alife/core/version.hpp", "libs/core/README.md", "libs/core/CLAUDE.md",
    "conception/07 Tranches/T0.3 - Garde-fous.md", "scenarios/rapports/p0-2026-12-20.md", "README.md",
    "CLAUDE.md", "LICENSE", ".gitignore", "sandbox/proto/main.cpp", "apps/viewer/src/main.cpp",
    "CMakeLists.txt.bak", "docs/cmake.md", "build/debug/libs/core/tests/x.cpp",
)
#: Table de C9 : gelés seulement avec ignorer_casse.
GELES_AVEC_CASSE_IGNOREE = ("LIBS/Core/Tests/x.cpp", "cmakelists.txt", "Scenarios/p0/a.toml")
#: Table de C9 : gelé avec ou sans ignorer_casse (le « \\ » est toujours un séparateur).
GELE_AVEC_ANTISLASH = "libs\\core\\tests\\x.cpp"


def variante_casse(chemin: str) -> str:
    """Alterne majuscules et minuscules lettre par lettre."""
    return "".join(c.upper() if i % 2 == 0 else c.lower() for i, c in enumerate(chemin))


class TablesC9(unittest.TestCase):
    """Table de C9 appliquée à ``est_protege``."""

    def test_C9_chemins_geles(self):
        """C9 : est_protege répond vrai pour chaque chemin de la table « gelés »."""
        for chemin in GELES:
            with self.subTest(chemin=chemin):
                self.assertTrue(cp.est_protege(chemin))

    def test_C9_chemins_libres(self):
        """C9 : est_protege répond faux pour chaque chemin de la table « libres »."""
        for chemin in LIBRES:
            with self.subTest(chemin=chemin):
                self.assertFalse(cp.est_protege(chemin))
                self.assertFalse(cp.est_protege(chemin, ignorer_casse=True))

    def test_C9_variantes_avec_ignorer_casse(self):
        """C9 : avec ignorer_casse, les variantes de casse et à « \\ » des chemins gelés sont gelées."""
        for chemin in GELES:
            for variante in (chemin.upper(), chemin.lower(), variante_casse(chemin), chemin.replace("/", "\\"),
                             variante_casse(chemin).replace("/", "\\")):
                with self.subTest(chemin=chemin, variante=variante):
                    self.assertTrue(cp.est_protege(variante, ignorer_casse=True))

    def test_C9_geles_seulement_avec_ignorer_casse(self):
        """C9 : LIBS/Core/Tests/x.cpp, cmakelists.txt, Scenarios/p0/a.toml : gelés avec ignorer_casse seulement."""
        for chemin in GELES_AVEC_CASSE_IGNOREE:
            with self.subTest(chemin=chemin):
                self.assertFalse(cp.est_protege(chemin))
                self.assertTrue(cp.est_protege(chemin, ignorer_casse=True))

    def test_C9_antislash_toujours_separateur(self):
        """C9 : libs\\core\\tests\\x.cpp est gelé avec ou sans ignorer_casse."""
        self.assertTrue(cp.est_protege(GELE_AVEC_ANTISLASH))
        self.assertTrue(cp.est_protege(GELE_AVEC_ANTISLASH, ignorer_casse=True))


class NormalisationEtMotifs(unittest.TestCase):
    """Exemples des docstrings de ``normaliser_chemin`` et ``correspond`` (interface D)."""

    def test_D_normaliser_chemin_exemples(self):
        """Interface D : forme normale d'un chemin (séparateurs, « . », « .. », « / » final, racine)."""
        exemples = {
            "./libs//core/src/../tests/": "libs/core/tests",
            "libs\\core\\tests\\t.cpp": "libs/core/tests/t.cpp",
            "": "",
            ".": "",
            "./": "",
            "a/./b/": "a/b",
            "a/b/..": "a",
            "../x": "../x",
            "a/../../x": "../x",
            "Libs/Core": "Libs/Core",
            "conception/07 Tranches/T0.3 - Garde-fous.md": "conception/07 Tranches/T0.3 - Garde-fous.md",
        }
        for entree, attendu in exemples.items():
            with self.subTest(entree=entree):
                self.assertEqual(cp.normaliser_chemin(entree), attendu)

    def test_D_correspond_syntaxe_des_motifs(self):
        """Interface D : « ** » couvre zéro segment ou plus, « * » et « ? » ne franchissent pas « / », ancrage à la racine."""
        cas = (
            ("libs/core/tests/x.cpp", "libs/*/tests/**", True),
            ("libs/core/tests", "libs/*/tests/**", True),
            ("build/debug/libs/core/tests/x", "libs/*/tests/**", False),
            ("libs/a/b/tests/x.cpp", "libs/*/tests/**", False),
            ("scenarios", "scenarios/**", True),
            ("scenarios/p0/a/b.toml", "scenarios/**", True),
            ("scenariosx/a", "scenarios/**", False),
            ("CMakeLists.txt", "**/CMakeLists.txt", True),
            ("a/b/c/CMakeLists.txt", "**/CMakeLists.txt", True),
            ("CMakeLists.txt.bak", "**/CMakeLists.txt", False),
            ("xCMakeLists.txt", "**/CMakeLists.txt", False),
            ("libs/x/foo.cmake", "**/*.cmake", True),
            ("libs/x/foo_cmake", "**/*.cmake", False),
            ("a.cpp", "?.cpp", True),
            ("ab.cpp", "?.cpp", False),
            ("a/b", "a?b", False),
            ("a/b", "a*b", False),
            ("a/b/c", "a/**/c", True),
            ("a/c", "a/**/c", True),
            ("a/xc", "a/**/c", False),
            ("./libs/core/src/../tests/t.cpp", "libs/*/tests/**", True),
            ("libs\\core\\tests\\t.cpp", "libs/*/tests/**", True),
        )
        for chemin, motif, attendu in cas:
            with self.subTest(chemin=chemin, motif=motif):
                self.assertEqual(cp.correspond(chemin, motif), attendu)

    def test_D_correspond_ignorer_casse(self):
        """Interface D : avec ignorer_casse, la comparaison ignore la casse ; sinon elle la respecte."""
        self.assertFalse(cp.correspond("LIBS/core/TESTS/x.cpp", "libs/*/tests/**"))
        self.assertTrue(cp.correspond("LIBS/core/TESTS/x.cpp", "libs/*/tests/**", ignorer_casse=True))

    def test_D_motifs_publies(self):
        """Interface D : périmètre gelé, exclusions et motifs sans exception tels que publiés (ADR-0041)."""
        self.assertEqual(set(cp.MOTIFS_PROTEGES), {
            "libs/*/tests/**", "libs/*/bench/**", "apps/*/tests/**", "scenarios/**", "tools/**", "cmake/**",
            "**/CMakeLists.txt", "**/*.cmake", "CMakePresets.json", "vcpkg.json", "vcpkg-configuration.json",
            ".clang-format", ".clang-tidy", ".github/**", ".claude/**"})
        self.assertEqual(set(cp.MOTIFS_NON_PROTEGES), {"scenarios/rapports/**"})
        self.assertEqual(set(cp.MOTIFS_SANS_EXCEPTION), {
            "libs/*/tests/**", "libs/*/bench/**", "apps/*/tests/**", "tools/tests/**"})


# ---------------------------------------------------------------------------
# Invariants (propriétés), entrées tirées avec la graine fixe du projet
# ---------------------------------------------------------------------------

SEGMENTS = ("libs", "apps", "core", "spatial", "tests", "src", "bench", "include", "cmake", "scenarios",
            "rapports", "tools", "hooks", ".github", ".claude", "CMakeLists.txt", "x.cmake", "a.cpp",
            "vcpkg.json", "CMakePresets.json", ".clang-format", "README.md", "p0", "sandbox", "build")
MOTIFS_EN_PLUS = ("libs/*/src/**", "?ibs/**", "**/*.md", "*", "**", "libs/**/tests/*.cpp")


def chemin_canonique(alea) -> str:
    return "/".join(alea.choice(SEGMENTS) for _ in range(alea.randint(1, 5)))


def ecriture_equivalente(alea, chemin: str) -> str:
    """Autre écriture du même chemin : « ./ » en tête, « // », « x/../ », « \\ » à la place de « / »."""
    segments = chemin.split("/")
    position = alea.randint(0, len(segments) - 1)
    segments.insert(position, "x/..")
    resultat = "/".join(segments)
    if alea.random() < 0.5:
        resultat = "./" + resultat
    if "/" in resultat and alea.random() < 0.5:
        i = alea.choice([k for k, c in enumerate(resultat) if c == "/"])
        resultat = resultat[:i] + "//" + resultat[i + 1:]
    if alea.random() < 0.5:
        resultat = "".join("\\" if c == "/" and alea.random() < 0.6 else c for c in resultat)
    return resultat


def casse_aleatoire(alea, chemin: str) -> str:
    return "".join(c.upper() if alea.random() < 0.5 else c.lower() for c in chemin)


class InvariantsNormalisation(unittest.TestCase):
    """Propriétés de ``normaliser_chemin``, ``correspond`` et ``est_protege``."""

    def test_P_normaliser_idempotente(self):
        """Invariant : normaliser_chemin est idempotente."""
        alea = commun.generateur()
        briques = SEGMENTS + (".", "..", "", "a b", "é")
        for _ in range(commun.NB_CAS):
            chemin = "".join(alea.choice(briques) + alea.choice(("/", "\\", "//")) for _ in range(alea.randint(0, 6)))
            # Cas exclu : chemin absolu (le contrat porte sur des chemins relatifs).
            chemin = chemin.lstrip("/\\")
            with self.subTest(chemin=chemin):
                une_fois = cp.normaliser_chemin(chemin)
                self.assertEqual(cp.normaliser_chemin(une_fois), une_fois)

    def test_P_ecritures_equivalentes_meme_resultat(self):
        """Invariant : est_protege et correspond donnent le même résultat pour des écritures équivalentes."""
        alea = commun.generateur()
        motifs = cp.MOTIFS_PROTEGES + MOTIFS_EN_PLUS
        for _ in range(commun.NB_CAS):
            chemin = chemin_canonique(alea)
            autre = ecriture_equivalente(alea, chemin)
            with self.subTest(chemin=chemin, autre=autre):
                self.assertEqual(cp.normaliser_chemin(autre), cp.normaliser_chemin(chemin))
                self.assertEqual(cp.est_protege(autre), cp.est_protege(chemin))
                for motif in motifs:
                    self.assertEqual(cp.correspond(autre, motif), cp.correspond(chemin, motif), motif)

    def test_P_variantes_de_casse_avec_ignorer_casse(self):
        """Invariant : avec ignorer_casse, toute variante de casse donne le même résultat."""
        alea = commun.generateur()
        motifs = cp.MOTIFS_PROTEGES + MOTIFS_EN_PLUS
        for _ in range(commun.NB_CAS):
            chemin = chemin_canonique(alea)
            autre = casse_aleatoire(alea, chemin)
            with self.subTest(chemin=chemin, autre=autre):
                self.assertEqual(cp.est_protege(autre, ignorer_casse=True), cp.est_protege(chemin, ignorer_casse=True))
                for motif in motifs:
                    self.assertEqual(cp.correspond(autre, motif, ignorer_casse=True),
                                     cp.correspond(chemin, motif, ignorer_casse=True), motif)


if __name__ == "__main__":
    unittest.main(verbosity=2)
