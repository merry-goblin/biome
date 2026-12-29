# SPDX-License-Identifier: MIT
"""Vérification du formatage : ``check_style.py format`` (T0.3, interface F, critère C19).

Ce module n'est enregistré dans ctest que si la configuration a désigné ou
trouvé un clang-format (``BIOME_CLANG_FORMAT``). S'il est enregistré et que
l'outil désigné est introuvable, il échoue au lieu de s'ignorer.

Les fichiers de test sont assez simples pour que toute version de
clang-format les juge de la même façon avec le ``.clang-format`` du projet.
"""

from __future__ import annotations

import shutil
import unittest

import common

SCRIPT = common.script("check_style")

WELL_FORMATTED = {
    "libs/a/src/bon.cpp": "// SPDX-License-Identifier: MIT\nint f();\n",
    "libs/a/include/alife/a/bon.hpp": "// SPDX-License-Identifier: MIT\n#pragma once\n\nint g();\n",
    "apps/x/main.h": "// SPDX-License-Identifier: MIT\n#pragma once\n\nint h();\n",
}
MISFORMATTED = "// SPDX-License-Identifier: MIT\nint   f( ) ;\n"


def tool() -> str:
    return common.CLANG_FORMAT


class Formatting(unittest.TestCase):
    """C19 : fichiers C++ suivis bien ou mal formatés, sandbox/, outil introuvable."""

    @classmethod
    def setUpClass(cls):
        if not tool() or shutil.which(tool()) is None:
            raise AssertionError(f"clang-format désigné introuvable : {tool()!r}")

    def repository(self, name: str, files: dict[str, str]) -> common.GitRepository:
        repository = common.GitRepository(common.fresh_directory("style_format", name))
        repository.write_files({".clang-format": (common.ROOT / ".clang-format").read_bytes()})
        repository.write_files(files)
        repository.commit("état")
        return repository

    def run_format(self, repository: common.GitRepository, *args: str) -> common.Result:
        return common.run_python(SCRIPT, "format", "--repository", str(repository.directory), "--tool", tool(), *args)

    def test_C19_fichiers_bien_formates(self):
        """C19 : des fichiers bien formatés donnent 0 ; un fichier mal formaté sous sandbox/ ou non suivi est ignoré."""
        files = dict(WELL_FORMATTED)
        files["sandbox/proto/p.cpp"] = MISFORMATTED
        repository = self.repository("bien", files)
        repository.write_files({"libs/a/src/non_suivi.cpp": MISFORMATTED})
        res = self.run_format(repository)
        self.assertEqual(res.code, 0, res.summary())
        self.assertNotIn("FORMAT ", res.output, res.summary())

    def test_C19_fichier_mal_formate(self):
        """C19 : un fichier C++ suivi mal formaté donne 1 et une ligne FORMAT qui le cite (et lui seul)."""
        for path in ("libs/a/src/mauvais.cpp", "libs/a/include/alife/a/mauvais.hpp", "apps/x/src/m.ipp",
                     "tools/tests/projects/p/src/m.cpp"):
            with self.subTest(path=path):
                files = dict(WELL_FORMATTED)
                files[path] = MISFORMATTED
                repository = self.repository("mauvais_" + path.replace("/", "_"), files)
                res = self.run_format(repository)
                self.assertEqual(res.code, 1, res.summary())
                lines = [l.rstrip("\r") for l in res.output.splitlines() if l.startswith("FORMAT ")]
                self.assertEqual(lines, [f"FORMAT {path}"], res.summary())

    def test_C19_outil_introuvable(self):
        """C19 : un outil introuvable donne 2."""
        repository = self.repository("introuvable", WELL_FORMATTED)
        res = common.run_python(SCRIPT, "format", "--repository", str(repository.directory), "--tool",
                                "clang-format-introuvable-biome")
        self.assertEqual(res.code, 2, res.summary())


if __name__ == "__main__":
    unittest.main(verbosity=2)
