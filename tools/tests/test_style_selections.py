# SPDX-License-Identifier: MIT
"""Sélections et contrôle des inclusions de ``tools/check_style.py`` (T0.3, interface F,
critère C20, invariant de ``select_for_tidy``, codes de sortie de ``tidy``).
"""

from __future__ import annotations

import sys
import unittest

import common

style = common.import_tool("check_style")
SCRIPT = common.script("check_style")

#: Table de ``select_for_format`` (interface F).
FORMAT_INPUT = (
    "libs/core/src/version.cpp", "libs/core/include/alife/core/version.hpp", "libs/core/tests/test_version.cpp",
    "libs/core/src/detail.h", "libs/core/src/impl.ipp", "apps/x/main.cpp", "tools/tests/projects/a/src/a.cpp",
    "sandbox/proto/p.cpp", "README.md", "cmake/AlifeBrick.cmake",
)
EXPECTED_FORMAT = sorted((
    "libs/core/src/version.cpp", "libs/core/include/alife/core/version.hpp", "libs/core/tests/test_version.cpp",
    "libs/core/src/detail.h", "libs/core/src/impl.ipp", "apps/x/main.cpp", "tools/tests/projects/a/src/a.cpp",
))

#: Fichiers suivis du dépôt fictif de la table de ``select_for_tidy``.
TIDY_TRACKED = (
    "libs/core/src/version.cpp", "libs/core/src/autre.cpp", "libs/core/src/interne.hpp",
    "libs/core/include/alife/core/version.hpp", "libs/core/tests/test_version.cpp", "libs/core/bench/b.cpp",
    "libs/spatial/src/grille.cpp", "libs/spatial/include/alife/spatial/grille.hpp",
    "apps/headless/src/main.cpp", "apps/headless/main.cpp", "apps/headless/tests/t.cpp",
    "README.md", "cmake/AlifeBrick.cmake", "sandbox/p.cpp", "tools/tests/projects/a/src/a.cpp",
)
ALL_CORE_CPP = ["libs/core/src/autre.cpp", "libs/core/src/version.cpp"]

#: Table de ``forbidden_includes`` (interface F).
FORBIDDEN = (
    '#include "../src/interne.hpp"',
    '#include "../../bas/src/x.hpp"',
    '#include "bas/src/x.hpp"',
    "#include <libs/core/src/x.hpp>",
    '#include "/home/a/x.hpp"',
    '#include "C:/x.hpp"',
    '  #  include "../x.hpp"',
)
FORBIDDEN_INCLUDES = ("../src/interne.hpp", "../../bas/src/x.hpp", "bas/src/x.hpp", "libs/core/src/x.hpp",
                      "/home/a/x.hpp", "C:/x.hpp", "../x.hpp")
ACCEPTED = (
    '#include "alife/core/version.hpp"',
    "#include <vector>",
    '#include "interne.hpp"',
    "#include <catch2/catch_test_macros.hpp>",
    '#include "srcfoo/x.hpp"',
    '// #include "../x.hpp"',
)


class Selections(unittest.TestCase):
    """C20 : tables de l'interface F."""

    def test_C20_selectionner_pour_format(self):
        """C20 : select_for_format garde les sept fichiers C++ hors sandbox/, triés."""
        self.assertEqual(style.select_for_format(FORMAT_INPUT), EXPECTED_FORMAT)
        self.assertEqual(style.select_for_format(list(reversed(FORMAT_INPUT)) + list(FORMAT_INPUT)),
                         EXPECTED_FORMAT)

    def test_F_selectionner_pour_inclusions(self):
        """Interface F : parmi les fichiers de select_for_format, ceux sous libs/ et apps/."""
        expected = [c for c in EXPECTED_FORMAT if c.startswith(("libs/", "apps/"))]
        self.assertEqual(style.select_for_includes(FORMAT_INPUT), expected)

    def test_C20_selectionner_pour_tidy(self):
        """C20 : table de select_for_tidy (source, en-tête public ou privé, application, rien, non suivi)."""
        cases = (
            (["libs/core/src/version.cpp"], ["libs/core/src/version.cpp"]),
            (["libs/core/include/alife/core/version.hpp"], ALL_CORE_CPP),
            (["libs/core/src/interne.hpp"], ALL_CORE_CPP),
            (["apps/headless/src/main.cpp"], ["apps/headless/src/main.cpp"]),
            (["apps/headless/main.cpp"], ["apps/headless/main.cpp"]),
            (["libs/core/tests/test_version.cpp"], []),
            (["libs/core/bench/b.cpp"], []),
            (["README.md"], []),
            (["cmake/AlifeBrick.cmake"], []),
            (["sandbox/p.cpp"], []),
            (["tools/tests/projects/a/src/a.cpp"], []),
            (["apps/headless/tests/t.cpp"], []),
            (["libs/core/src/nouveau.cpp"], []),
            (["libs/core/tests/test_version.cpp", "libs/core/bench/b.cpp", "README.md", "cmake/AlifeBrick.cmake",
              "sandbox/p.cpp", "tools/tests/projects/a/src/a.cpp"], []),
        )
        for modified, expected in cases:
            with self.subTest(modified=modified):
                self.assertEqual(style.select_for_tidy(modified, TIDY_TRACKED), expected)

    def test_C20_inclusions_interdites(self):
        """C20 : les inclusions interdites de la table sont signalées avec leur numéro de ligne, les autres acceptées."""
        lines = ["// SPDX-License-Identifier: MIT"]
        expected = []
        for forbidden_line, included, accepted in zip(FORBIDDEN, FORBIDDEN_INCLUDES, ACCEPTED + ("",)):
            lines.append(forbidden_line)
            expected.append((len(lines), included))
            lines.append(accepted)
        text = "\n".join(lines) + "\n"
        self.assertEqual(style.forbidden_includes(text), expected)
        self.assertEqual(style.forbidden_includes("\n".join(ACCEPTED) + "\n"), [])
        self.assertEqual(style.forbidden_includes(""), [])

    def test_C20_inclusions_interdites_une_par_une(self):
        """C20 : chaque ligne de la table, seule : interdite en ligne 1, ou acceptée."""
        for forbidden_line, included in zip(FORBIDDEN, FORBIDDEN_INCLUDES):
            with self.subTest(line=forbidden_line):
                self.assertEqual(style.forbidden_includes(forbidden_line + "\n"), [(1, included)])
        for accepted in ACCEPTED:
            with self.subTest(line=accepted):
                self.assertEqual(style.forbidden_includes(accepted + "\n"), [])


class TidyInvariant(unittest.TestCase):
    """Invariant de ``select_for_tidy``."""

    def test_P_selectionner_pour_tidy(self):
        """Invariant : seulement des .cpp suivis sous libs/*/src/ ou apps/ hors tests, triés, sans doublon, indépendants de l'ordre."""
        dice = common.random_generator()
        pool = TIDY_TRACKED + ("libs/core/src/non_suivi.cpp", "apps/viewer/src/v.cpp", "libs/x/src/y.hpp",
                               "apps/headless/include/h.hpp", "libs/core/tests/a.hpp")
        for _ in range(common.CASE_COUNT):
            tracked = dice.sample(TIDY_TRACKED, dice.randint(0, len(TIDY_TRACKED)))
            modified = [dice.choice(pool) for _ in range(dice.randint(0, 8))]
            result = style.select_for_tidy(modified, tracked)
            shuffled = list(modified)
            dice.shuffle(shuffled)
            shuffled_tracked = list(tracked)
            dice.shuffle(shuffled_tracked)
            with self.subTest(modified=modified, tracked=tracked):
                self.assertEqual(result, sorted(set(result)))
                for path in result:
                    self.assertIn(path, tracked)
                    self.assertTrue(path.endswith(".cpp"), path)
                    segments = path.split("/")
                    in_libs_src = len(segments) >= 4 and segments[0] == "libs" and segments[2] == "src"
                    in_apps = len(segments) >= 3 and segments[0] == "apps" and segments[2] != "tests"
                    self.assertTrue(in_libs_src or in_apps, path)
                self.assertEqual(style.select_for_tidy(shuffled, shuffled_tracked), result)


class IncludesCommand(unittest.TestCase):
    """C20 : ``check_style.py includes`` sur des dépôts de test."""

    def repository(self, name: str, files: dict[str, str]) -> common.GitRepository:
        repository = common.GitRepository(common.fresh_directory("style_selections", name))
        repository.write_files(files)
        repository.commit("état")
        return repository

    BASE = {
        "libs/bas/include/alife/bas/a.hpp": "// SPDX-License-Identifier: MIT\n#pragma once\n",
        "libs/haut/src/h.cpp": "// SPDX-License-Identifier: MIT\n#include \"alife/bas/a.hpp\"\n#include <vector>\n",
        "tools/tests/projects/p/src/x.cpp": "#include \"../../autre/src/y.hpp\"\n",
        "sandbox/proto/p.cpp": "#include \"../../libs/bas/src/z.hpp\"\n",
    }

    def test_C20_commande_inclusions_conforme(self):
        """C20 : aucune inclusion interdite sous libs/ ou apps/ (hors de ces dossiers, sans effet) : code 0."""
        repository = self.repository("conforme", self.BASE)
        res = common.run_python(SCRIPT, "includes", "--repository", str(repository.directory))
        self.assertEqual(res.code, 0, res.summary())
        self.assertNotIn("INCLUSION", res.output, res.summary())

    def test_C20_commande_inclusions_interdite(self):
        """C20 : une inclusion interdite sous libs/ : code 1 et une ligne INCLUSION <chemin>:<ligne> <fichier inclus>."""
        files = dict(self.BASE)
        files["libs/haut/src/mauvais.cpp"] = ("// SPDX-License-Identifier: MIT\n#include <vector>\n"
                                              "#include \"../../bas/src/interne.hpp\"\n")
        repository = self.repository("interdite", files)
        res = common.run_python(SCRIPT, "includes", "--repository", str(repository.directory))
        self.assertEqual(res.code, 1, res.summary())
        lines = [l.rstrip("\r") for l in res.output.splitlines() if l.startswith("INCLUSION")]
        self.assertEqual(lines, ["INCLUSION libs/haut/src/mauvais.cpp:3 ../../bas/src/interne.hpp"], res.summary())

    def test_F_commande_inclusions_fichier_non_suivi_ignore(self):
        """Interface F : un fichier C++ non suivi par git n'est pas contrôlé."""
        repository = self.repository("non_suivi", self.BASE)
        repository.write_files({"apps/x/src/n.cpp": "#include \"../../../libs/bas/src/z.hpp\"\n"})
        res = common.run_python(SCRIPT, "includes", "--repository", str(repository.directory))
        self.assertEqual(res.code, 0, res.summary())


class TidyCommand(unittest.TestCase):
    """Interface F : codes de sortie de ``check_style.py tidy`` (sans lancer clang-tidy)."""

    def prepare(self, name: str) -> tuple[common.GitRepository, common.Path]:
        repository = common.GitRepository(common.fresh_directory("style_selections", name, "depot"))
        repository.write_files({"README.md": "# essai\n", "libs/core/src/a.cpp": "int a();\n"})
        repository.commit("base")
        build = common.fresh_directory("style_selections", name, "build")
        return repository, build

    def test_F_tidy_aucune_unite(self):
        """Interface F : aucune unité de compilation modifiée depuis la base : OK, code 0."""
        repository, build = self.prepare("tidy_rien")
        (build / "compile_commands.json").write_text("[]\n", encoding="utf-8")
        repository.write_files({"README.md": "# changé\n", "libs/core/tests/t.cpp": "int t();\n"})
        repository.commit("changements sans unité")
        res = common.run_python(SCRIPT, "tidy", "--build", str(build), "--repository", str(repository.directory),
                                "--base", "HEAD~1", "--tool", sys.executable)
        self.assertEqual(res.code, 0, res.summary())
        self.assertTrue(any(l.startswith("OK") for l in res.output.splitlines()), res.summary())

    def test_F_tidy_erreurs(self):
        """Interface F : compile_commands.json absent, révision inconnue, outil introuvable, pas un dépôt : code 2."""
        repository, build = self.prepare("tidy_erreurs")
        repository.write_files({"libs/core/src/a.cpp": "int a();\nint b();\n"})
        repository.commit("source modifiée")
        with_commands = common.fresh_directory("style_selections", "tidy_erreurs", "build_avec")
        (with_commands / "compile_commands.json").write_text("[]\n", encoding="utf-8")
        not_a_repository = common.fresh_directory("style_selections", "tidy_erreurs", "pas_un_depot")
        env = common.environment({"GIT_CEILING_DIRECTORIES": str(not_a_repository.parent)})
        cases = (
            ("compile_commands.json absent", ("--build", str(build), "--base", "HEAD~1", "--tool", sys.executable)),
            ("révision inconnue", ("--build", str(with_commands), "--base", "revision-inexistante", "--tool",
                                   sys.executable)),
            ("outil introuvable", ("--build", str(with_commands), "--base", "HEAD~1", "--tool",
                                   "outil-introuvable-biome")),
        )
        for name, args in cases:
            with self.subTest(case=name):
                res = common.run_python(SCRIPT, "tidy", "--repository", str(repository.directory), *args, env=env)
                self.assertEqual(res.code, 2, res.summary())
        with self.subTest(case="pas un dépôt git"):
            res = common.run_python(SCRIPT, "includes", "--repository", str(not_a_repository), env=env)
            self.assertEqual(res.code, 2, res.summary())


if __name__ == "__main__":
    unittest.main(verbosity=2)
