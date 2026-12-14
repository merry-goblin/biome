# SPDX-License-Identifier: MIT
"""Vérification du formatage : ``verifier_style.py format`` (T0.3, interface F, critère C19).

Ce module n'est enregistré dans ctest que si la configuration a désigné ou
trouvé un clang-format (``BIOME_CLANG_FORMAT``). S'il est enregistré et que
l'outil désigné est introuvable, il échoue au lieu de s'ignorer.

Les fichiers de test sont assez simples pour que toute version de
clang-format les juge de la même façon avec le ``.clang-format`` du projet.
"""

from __future__ import annotations

import shutil
import unittest

import commun

SCRIPT = commun.script("verifier_style")

BIEN_FORMATES = {
    "libs/a/src/bon.cpp": "// SPDX-License-Identifier: MIT\nint f();\n",
    "libs/a/include/alife/a/bon.hpp": "// SPDX-License-Identifier: MIT\n#pragma once\n\nint g();\n",
    "apps/x/main.h": "// SPDX-License-Identifier: MIT\n#pragma once\n\nint h();\n",
}
MAL_FORMATE = "// SPDX-License-Identifier: MIT\nint   f( ) ;\n"


def outil() -> str:
    return commun.CLANG_FORMAT


class Formatage(unittest.TestCase):
    """C19 : fichiers C++ suivis bien ou mal formatés, sandbox/, outil introuvable."""

    @classmethod
    def setUpClass(cls):
        if not outil() or shutil.which(outil()) is None:
            raise AssertionError(f"clang-format désigné introuvable : {outil()!r}")

    def depot(self, nom: str, fichiers: dict[str, str]) -> commun.DepotGit:
        depot = commun.DepotGit(commun.dossier_neuf("style_format", nom))
        depot.ecrire({".clang-format": (commun.RACINE / ".clang-format").read_bytes()})
        depot.ecrire(fichiers)
        depot.commit("état")
        return depot

    def format(self, depot: commun.DepotGit, *args: str) -> commun.Resultat:
        return commun.lancer_python(SCRIPT, "format", "--depot", str(depot.dossier), "--outil", outil(), *args)

    def test_C19_fichiers_bien_formates(self):
        """C19 : des fichiers bien formatés donnent 0 ; un fichier mal formaté sous sandbox/ ou non suivi est ignoré."""
        fichiers = dict(BIEN_FORMATES)
        fichiers["sandbox/proto/p.cpp"] = MAL_FORMATE
        depot = self.depot("bien", fichiers)
        depot.ecrire({"libs/a/src/non_suivi.cpp": MAL_FORMATE})
        res = self.format(depot)
        self.assertEqual(res.code, 0, res.resume())
        self.assertNotIn("FORMAT ", res.sortie, res.resume())

    def test_C19_fichier_mal_formate(self):
        """C19 : un fichier C++ suivi mal formaté donne 1 et une ligne FORMAT qui le cite (et lui seul)."""
        for chemin in ("libs/a/src/mauvais.cpp", "libs/a/include/alife/a/mauvais.hpp", "apps/x/src/m.ipp",
                       "tools/tests/projets/p/src/m.cpp"):
            with self.subTest(chemin=chemin):
                fichiers = dict(BIEN_FORMATES)
                fichiers[chemin] = MAL_FORMATE
                depot = self.depot("mauvais_" + chemin.replace("/", "_"), fichiers)
                res = self.format(depot)
                self.assertEqual(res.code, 1, res.resume())
                lignes = [l.rstrip("\r") for l in res.sortie.splitlines() if l.startswith("FORMAT ")]
                self.assertEqual(lignes, [f"FORMAT {chemin}"], res.resume())

    def test_C19_outil_introuvable(self):
        """C19 : un outil introuvable donne 2."""
        depot = self.depot("introuvable", BIEN_FORMATES)
        res = commun.lancer_python(SCRIPT, "format", "--depot", str(depot.dossier), "--outil",
                                   "clang-format-introuvable-biome")
        self.assertEqual(res.code, 2, res.resume())


if __name__ == "__main__":
    unittest.main(verbosity=2)
