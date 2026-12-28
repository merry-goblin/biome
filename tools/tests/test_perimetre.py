# SPDX-License-Identifier: MIT
"""Périmètre gelé de ``tools/check_porte2.py`` (T0.3, interface D, critère C9, invariants).

Fonctions pures : ``normaliser_chemin``, ``correspond``, ``est_protege``.
Les tables viennent de la fiche (table de C9) et des docstrings du squelette.
"""

from __future__ import annotations

import unittest

import commun

gate_tool = commun.import_tool("check_porte2")

#: Table de C9 : chemins gelés.
FROZEN = (
    "libs/core/tests/test_version.cpp", "libs/core/tests/CMakeLists.txt", "libs/core/bench/b.cpp",
    "apps/headless/tests/t.cpp", "scenarios/p0/particules.toml", "scenarios/graines/reference_20.toml",
    "scenarios", "tools/check_porte2.py", "tools/tests/test_x.py", "tools/hooks/garde_chemins.py",
    "cmake/AlifeBrick.cmake", "cmake", "CMakeLists.txt", "libs/core/CMakeLists.txt", "apps/CMakeLists.txt",
    "libs/x/foo.cmake", "CMakePresets.json", "vcpkg.json", "vcpkg-configuration.json", ".clang-format",
    ".clang-tidy", ".github/workflows/ci.yml", ".claude/agents/implementeur.md",
    ".claude/skills/tranche/SKILL.md", "./libs/core/src/../tests/t.cpp",
)
#: Table de C9 : chemins libres.
UNFROZEN = (
    "libs/core/src/version.cpp", "libs/core/src/tests_internes.cpp", "libs/testsuite/src/x.cpp",
    "libs/core/include/alife/core/version.hpp", "libs/core/README.md", "libs/core/CLAUDE.md",
    "conception/07 Tranches/T0.3 - Garde-fous.md", "scenarios/rapports/p0-2026-12-20.md", "README.md",
    "CLAUDE.md", "LICENSE", ".gitignore", "sandbox/proto/main.cpp", "apps/viewer/src/main.cpp",
    "CMakeLists.txt.bak", "docs/cmake.md", "build/debug/libs/core/tests/x.cpp",
)
#: Table de C9 : gelés seulement avec ignorer_casse.
FROZEN_IGNORING_CASE = ("LIBS/Core/Tests/x.cpp", "cmakelists.txt", "Scenarios/p0/a.toml")
#: Table de C9 : gelé avec ou sans ignorer_casse (le « \\ » est toujours un séparateur).
FROZEN_WITH_BACKSLASH = "libs\\core\\tests\\x.cpp"


def case_variant(path: str) -> str:
    """Alterne majuscules et minuscules lettre par lettre."""
    return "".join(c.upper() if i % 2 == 0 else c.lower() for i, c in enumerate(path))


class C9Tables(unittest.TestCase):
    """Table de C9 appliquée à ``est_protege``."""

    def test_C9_chemins_geles(self):
        """C9 : est_protege répond vrai pour chaque chemin de la table « gelés »."""
        for path in FROZEN:
            with self.subTest(path=path):
                self.assertTrue(gate_tool.is_frozen(path))

    def test_C9_chemins_libres(self):
        """C9 : est_protege répond faux pour chaque chemin de la table « libres »."""
        for path in UNFROZEN:
            with self.subTest(path=path):
                self.assertFalse(gate_tool.is_frozen(path))
                self.assertFalse(gate_tool.is_frozen(path, ignore_case=True))

    def test_C9_variantes_avec_ignorer_casse(self):
        """C9 : avec ignorer_casse, les variantes de casse et à « \\ » des chemins gelés sont gelées."""
        for path in FROZEN:
            for variant in (path.upper(), path.lower(), case_variant(path), path.replace("/", "\\"),
                            case_variant(path).replace("/", "\\")):
                with self.subTest(path=path, variant=variant):
                    self.assertTrue(gate_tool.is_frozen(variant, ignore_case=True))

    def test_C9_geles_seulement_avec_ignorer_casse(self):
        """C9 : LIBS/Core/Tests/x.cpp, cmakelists.txt, Scenarios/p0/a.toml : gelés avec ignorer_casse seulement."""
        for path in FROZEN_IGNORING_CASE:
            with self.subTest(path=path):
                self.assertFalse(gate_tool.is_frozen(path))
                self.assertTrue(gate_tool.is_frozen(path, ignore_case=True))

    def test_C9_antislash_toujours_separateur(self):
        """C9 : libs\\core\\tests\\x.cpp est gelé avec ou sans ignorer_casse."""
        self.assertTrue(gate_tool.is_frozen(FROZEN_WITH_BACKSLASH))
        self.assertTrue(gate_tool.is_frozen(FROZEN_WITH_BACKSLASH, ignore_case=True))


class NormalizationAndPatterns(unittest.TestCase):
    """Exemples des docstrings de ``normaliser_chemin`` et ``correspond`` (interface D)."""

    def test_D_normaliser_chemin_exemples(self):
        """Interface D : forme normale d'un chemin (séparateurs, « . », « .. », « / » final, racine)."""
        examples = {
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
        for raw_path, expected in examples.items():
            with self.subTest(raw_path=raw_path):
                self.assertEqual(gate_tool.normalize_path(raw_path), expected)

    def test_D_correspond_syntaxe_des_motifs(self):
        """Interface D : « ** » couvre zéro segment ou plus, « * » et « ? » ne franchissent pas « / », ancrage à la racine."""
        cases = (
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
        for path, pattern, expected in cases:
            with self.subTest(path=path, pattern=pattern):
                self.assertEqual(gate_tool.matches(path, pattern), expected)

    def test_D_correspond_ignorer_casse(self):
        """Interface D : avec ignorer_casse, la comparaison ignore la casse ; sinon elle la respecte."""
        self.assertFalse(gate_tool.matches("LIBS/core/TESTS/x.cpp", "libs/*/tests/**"))
        self.assertTrue(gate_tool.matches("LIBS/core/TESTS/x.cpp", "libs/*/tests/**", ignore_case=True))

    def test_D_motifs_publies(self):
        """Interface D : périmètre gelé, exclusions et motifs sans exception tels que publiés (ADR-0041)."""
        self.assertEqual(set(gate_tool.FROZEN_PATTERNS), {
            "libs/*/tests/**", "libs/*/bench/**", "apps/*/tests/**", "scenarios/**", "tools/**", "cmake/**",
            "**/CMakeLists.txt", "**/*.cmake", "CMakePresets.json", "vcpkg.json", "vcpkg-configuration.json",
            ".clang-format", ".clang-tidy", ".github/**", ".claude/**"})
        self.assertEqual(set(gate_tool.UNFROZEN_PATTERNS), {"scenarios/rapports/**"})
        self.assertEqual(set(gate_tool.NEVER_EXEMPT_PATTERNS), {
            "libs/*/tests/**", "libs/*/bench/**", "apps/*/tests/**", "tools/tests/**"})


# ---------------------------------------------------------------------------
# Invariants (propriétés), entrées tirées avec la graine fixe du projet
# ---------------------------------------------------------------------------

SEGMENTS = ("libs", "apps", "core", "spatial", "tests", "src", "bench", "include", "cmake", "scenarios",
            "rapports", "tools", "hooks", ".github", ".claude", "CMakeLists.txt", "x.cmake", "a.cpp",
            "vcpkg.json", "CMakePresets.json", ".clang-format", "README.md", "p0", "sandbox", "build")
EXTRA_PATTERNS = ("libs/*/src/**", "?ibs/**", "**/*.md", "*", "**", "libs/**/tests/*.cpp")


def canonical_path(dice) -> str:
    return "/".join(dice.choice(SEGMENTS) for _ in range(dice.randint(1, 5)))


def equivalent_spelling(dice, path: str) -> str:
    """Autre écriture du même chemin : « ./ » en tête, « // », « x/../ », « \\ » à la place de « / »."""
    segments = path.split("/")
    position = dice.randint(0, len(segments) - 1)
    segments.insert(position, "x/..")
    result = "/".join(segments)
    if dice.random() < 0.5:
        result = "./" + result
    if "/" in result and dice.random() < 0.5:
        i = dice.choice([k for k, c in enumerate(result) if c == "/"])
        result = result[:i] + "//" + result[i + 1:]
    if dice.random() < 0.5:
        result = "".join("\\" if c == "/" and dice.random() < 0.6 else c for c in result)
    return result


def random_case(dice, path: str) -> str:
    return "".join(c.upper() if dice.random() < 0.5 else c.lower() for c in path)


class NormalizationInvariants(unittest.TestCase):
    """Propriétés de ``normaliser_chemin``, ``correspond`` et ``est_protege``."""

    def test_P_normaliser_idempotente(self):
        """Invariant : normaliser_chemin est idempotente."""
        dice = commun.random_generator()
        bricks = SEGMENTS + (".", "..", "", "a b", "é")
        for _ in range(commun.CASE_COUNT):
            path = "".join(dice.choice(bricks) + dice.choice(("/", "\\", "//")) for _ in range(dice.randint(0, 6)))
            # Cas exclu : chemin absolu (le contrat porte sur des chemins relatifs).
            path = path.lstrip("/\\")
            with self.subTest(path=path):
                once = gate_tool.normalize_path(path)
                self.assertEqual(gate_tool.normalize_path(once), once)

    def test_P_ecritures_equivalentes_meme_resultat(self):
        """Invariant : est_protege et correspond donnent le même résultat pour des écritures équivalentes."""
        dice = commun.random_generator()
        patterns = gate_tool.FROZEN_PATTERNS + EXTRA_PATTERNS
        for _ in range(commun.CASE_COUNT):
            path = canonical_path(dice)
            other = equivalent_spelling(dice, path)
            with self.subTest(path=path, other=other):
                self.assertEqual(gate_tool.normalize_path(other), gate_tool.normalize_path(path))
                self.assertEqual(gate_tool.is_frozen(other), gate_tool.is_frozen(path))
                for pattern in patterns:
                    self.assertEqual(gate_tool.matches(other, pattern), gate_tool.matches(path, pattern), pattern)

    def test_P_variantes_de_casse_avec_ignorer_casse(self):
        """Invariant : avec ignorer_casse, toute variante de casse donne le même résultat."""
        dice = commun.random_generator()
        patterns = gate_tool.FROZEN_PATTERNS + EXTRA_PATTERNS
        for _ in range(commun.CASE_COUNT):
            path = canonical_path(dice)
            other = random_case(dice, path)
            with self.subTest(path=path, other=other):
                self.assertEqual(gate_tool.is_frozen(other, ignore_case=True), gate_tool.is_frozen(path, ignore_case=True))
                for pattern in patterns:
                    self.assertEqual(gate_tool.matches(other, pattern, ignore_case=True),
                                     gate_tool.matches(path, pattern, ignore_case=True), pattern)


if __name__ == "__main__":
    unittest.main(verbosity=2)
