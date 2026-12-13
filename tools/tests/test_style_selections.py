# SPDX-License-Identifier: MIT
"""Sélections et contrôle des inclusions de ``tools/verifier_style.py`` (T0.3, interface F,
critère C20, invariant de ``selectionner_pour_tidy``, codes de sortie de ``tidy``).
"""

from __future__ import annotations

import sys
import unittest

import commun

vs = commun.importer("verifier_style")
SCRIPT = commun.script("verifier_style")

#: Table de ``selectionner_pour_format`` (interface F).
ENTREE_FORMAT = (
    "libs/core/src/version.cpp", "libs/core/include/alife/core/version.hpp", "libs/core/tests/test_version.cpp",
    "libs/core/src/detail.h", "libs/core/src/impl.ipp", "apps/x/main.cpp", "tools/tests/projets/a/src/a.cpp",
    "sandbox/proto/p.cpp", "README.md", "cmake/AlifeBrick.cmake",
)
ATTENDU_FORMAT = sorted((
    "libs/core/src/version.cpp", "libs/core/include/alife/core/version.hpp", "libs/core/tests/test_version.cpp",
    "libs/core/src/detail.h", "libs/core/src/impl.ipp", "apps/x/main.cpp", "tools/tests/projets/a/src/a.cpp",
))

#: Fichiers suivis du dépôt fictif de la table de ``selectionner_pour_tidy``.
SUIVIS_TIDY = (
    "libs/core/src/version.cpp", "libs/core/src/autre.cpp", "libs/core/src/interne.hpp",
    "libs/core/include/alife/core/version.hpp", "libs/core/tests/test_version.cpp", "libs/core/bench/b.cpp",
    "libs/spatial/src/grille.cpp", "libs/spatial/include/alife/spatial/grille.hpp",
    "apps/headless/src/main.cpp", "apps/headless/main.cpp", "apps/headless/tests/t.cpp",
    "README.md", "cmake/AlifeBrick.cmake", "sandbox/p.cpp", "tools/tests/projets/a/src/a.cpp",
)
TOUS_CPP_CORE = ["libs/core/src/autre.cpp", "libs/core/src/version.cpp"]

#: Table de ``inclusions_interdites`` (interface F).
INTERDITES = (
    '#include "../src/interne.hpp"',
    '#include "../../bas/src/x.hpp"',
    '#include "bas/src/x.hpp"',
    "#include <libs/core/src/x.hpp>",
    '#include "/home/a/x.hpp"',
    '#include "C:/x.hpp"',
    '  #  include "../x.hpp"',
)
INCLUS_INTERDITS = ("../src/interne.hpp", "../../bas/src/x.hpp", "bas/src/x.hpp", "libs/core/src/x.hpp",
                    "/home/a/x.hpp", "C:/x.hpp", "../x.hpp")
ACCEPTEES = (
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
        """C20 : selectionner_pour_format garde les sept fichiers C++ hors sandbox/, triés."""
        self.assertEqual(vs.selectionner_pour_format(ENTREE_FORMAT), ATTENDU_FORMAT)
        self.assertEqual(vs.selectionner_pour_format(list(reversed(ENTREE_FORMAT)) + list(ENTREE_FORMAT)),
                         ATTENDU_FORMAT)

    def test_F_selectionner_pour_inclusions(self):
        """Interface F : parmi les fichiers de selectionner_pour_format, ceux sous libs/ et apps/."""
        attendu = [c for c in ATTENDU_FORMAT if c.startswith(("libs/", "apps/"))]
        self.assertEqual(vs.selectionner_pour_inclusions(ENTREE_FORMAT), attendu)

    def test_C20_selectionner_pour_tidy(self):
        """C20 : table de selectionner_pour_tidy (source, en-tête public ou privé, application, rien, non suivi)."""
        cas = (
            (["libs/core/src/version.cpp"], ["libs/core/src/version.cpp"]),
            (["libs/core/include/alife/core/version.hpp"], TOUS_CPP_CORE),
            (["libs/core/src/interne.hpp"], TOUS_CPP_CORE),
            (["apps/headless/src/main.cpp"], ["apps/headless/src/main.cpp"]),
            (["apps/headless/main.cpp"], ["apps/headless/main.cpp"]),
            (["libs/core/tests/test_version.cpp"], []),
            (["libs/core/bench/b.cpp"], []),
            (["README.md"], []),
            (["cmake/AlifeBrick.cmake"], []),
            (["sandbox/p.cpp"], []),
            (["tools/tests/projets/a/src/a.cpp"], []),
            (["apps/headless/tests/t.cpp"], []),
            (["libs/core/src/nouveau.cpp"], []),
            (["libs/core/tests/test_version.cpp", "libs/core/bench/b.cpp", "README.md", "cmake/AlifeBrick.cmake",
              "sandbox/p.cpp", "tools/tests/projets/a/src/a.cpp"], []),
        )
        for modifies, attendu in cas:
            with self.subTest(modifies=modifies):
                self.assertEqual(vs.selectionner_pour_tidy(modifies, SUIVIS_TIDY), attendu)

    def test_C20_inclusions_interdites(self):
        """C20 : les inclusions interdites de la table sont signalées avec leur numéro de ligne, les autres acceptées."""
        lignes = ["// SPDX-License-Identifier: MIT"]
        attendu = []
        for interdite, inclus, acceptee in zip(INTERDITES, INCLUS_INTERDITS, ACCEPTEES + ("",)):
            lignes.append(interdite)
            attendu.append((len(lignes), inclus))
            lignes.append(acceptee)
        texte = "\n".join(lignes) + "\n"
        self.assertEqual(vs.inclusions_interdites(texte), attendu)
        self.assertEqual(vs.inclusions_interdites("\n".join(ACCEPTEES) + "\n"), [])
        self.assertEqual(vs.inclusions_interdites(""), [])

    def test_C20_inclusions_interdites_une_par_une(self):
        """C20 : chaque ligne de la table, seule : interdite en ligne 1, ou acceptée."""
        for interdite, inclus in zip(INTERDITES, INCLUS_INTERDITS):
            with self.subTest(ligne=interdite):
                self.assertEqual(vs.inclusions_interdites(interdite + "\n"), [(1, inclus)])
        for acceptee in ACCEPTEES:
            with self.subTest(ligne=acceptee):
                self.assertEqual(vs.inclusions_interdites(acceptee + "\n"), [])


class InvariantTidy(unittest.TestCase):
    """Invariant de ``selectionner_pour_tidy``."""

    def test_P_selectionner_pour_tidy(self):
        """Invariant : seulement des .cpp suivis sous libs/*/src/ ou apps/ hors tests, triés, sans doublon, indépendants de l'ordre."""
        alea = commun.generateur()
        reservoir = SUIVIS_TIDY + ("libs/core/src/non_suivi.cpp", "apps/viewer/src/v.cpp", "libs/x/src/y.hpp",
                                   "apps/headless/include/h.hpp", "libs/core/tests/a.hpp")
        for _ in range(commun.NB_CAS):
            suivis = alea.sample(SUIVIS_TIDY, alea.randint(0, len(SUIVIS_TIDY)))
            modifies = [alea.choice(reservoir) for _ in range(alea.randint(0, 8))]
            resultat = vs.selectionner_pour_tidy(modifies, suivis)
            melange = list(modifies)
            alea.shuffle(melange)
            suivis_melanges = list(suivis)
            alea.shuffle(suivis_melanges)
            with self.subTest(modifies=modifies, suivis=suivis):
                self.assertEqual(resultat, sorted(set(resultat)))
                for chemin in resultat:
                    self.assertIn(chemin, suivis)
                    self.assertTrue(chemin.endswith(".cpp"), chemin)
                    segments = chemin.split("/")
                    sous_libs_src = len(segments) >= 4 and segments[0] == "libs" and segments[2] == "src"
                    sous_apps = len(segments) >= 3 and segments[0] == "apps" and segments[2] != "tests"
                    self.assertTrue(sous_libs_src or sous_apps, chemin)
                self.assertEqual(vs.selectionner_pour_tidy(melange, suivis_melanges), resultat)


class CommandeInclusions(unittest.TestCase):
    """C20 : ``verifier_style.py inclusions`` sur des dépôts de test."""

    def depot(self, nom: str, fichiers: dict[str, str]) -> commun.DepotGit:
        depot = commun.DepotGit(commun.dossier_neuf("style_selections", nom))
        depot.ecrire(fichiers)
        depot.commit("état")
        return depot

    BASE = {
        "libs/bas/include/alife/bas/a.hpp": "// SPDX-License-Identifier: MIT\n#pragma once\n",
        "libs/haut/src/h.cpp": "// SPDX-License-Identifier: MIT\n#include \"alife/bas/a.hpp\"\n#include <vector>\n",
        "tools/tests/projets/p/src/x.cpp": "#include \"../../autre/src/y.hpp\"\n",
        "sandbox/proto/p.cpp": "#include \"../../libs/bas/src/z.hpp\"\n",
    }

    def test_C20_commande_inclusions_conforme(self):
        """C20 : aucune inclusion interdite sous libs/ ou apps/ (hors de ces dossiers, sans effet) : code 0."""
        depot = self.depot("conforme", self.BASE)
        res = commun.lancer_python(SCRIPT, "inclusions", "--depot", str(depot.dossier))
        self.assertEqual(res.code, 0, res.resume())
        self.assertNotIn("INCLUSION", res.sortie, res.resume())

    def test_C20_commande_inclusions_interdite(self):
        """C20 : une inclusion interdite sous libs/ : code 1 et une ligne INCLUSION <chemin>:<ligne> <fichier inclus>."""
        fichiers = dict(self.BASE)
        fichiers["libs/haut/src/mauvais.cpp"] = ("// SPDX-License-Identifier: MIT\n#include <vector>\n"
                                                 "#include \"../../bas/src/interne.hpp\"\n")
        depot = self.depot("interdite", fichiers)
        res = commun.lancer_python(SCRIPT, "inclusions", "--depot", str(depot.dossier))
        self.assertEqual(res.code, 1, res.resume())
        lignes = [l.rstrip("\r") for l in res.sortie.splitlines() if l.startswith("INCLUSION")]
        self.assertEqual(lignes, ["INCLUSION libs/haut/src/mauvais.cpp:3 ../../bas/src/interne.hpp"], res.resume())

    def test_F_commande_inclusions_fichier_non_suivi_ignore(self):
        """Interface F : un fichier C++ non suivi par git n'est pas contrôlé."""
        depot = self.depot("non_suivi", self.BASE)
        depot.ecrire({"apps/x/src/n.cpp": "#include \"../../../libs/bas/src/z.hpp\"\n"})
        res = commun.lancer_python(SCRIPT, "inclusions", "--depot", str(depot.dossier))
        self.assertEqual(res.code, 0, res.resume())


class CommandeTidy(unittest.TestCase):
    """Interface F : codes de sortie de ``verifier_style.py tidy`` (sans lancer clang-tidy)."""

    def preparer(self, nom: str) -> tuple[commun.DepotGit, commun.Path]:
        depot = commun.DepotGit(commun.dossier_neuf("style_selections", nom, "depot"))
        depot.ecrire({"README.md": "# essai\n", "libs/core/src/a.cpp": "int a();\n"})
        depot.commit("base")
        build = commun.dossier_neuf("style_selections", nom, "build")
        return depot, build

    def test_F_tidy_aucune_unite(self):
        """Interface F : aucune unité de compilation modifiée depuis la base : OK, code 0."""
        depot, build = self.preparer("tidy_rien")
        (build / "compile_commands.json").write_text("[]\n", encoding="utf-8")
        depot.ecrire({"README.md": "# changé\n", "libs/core/tests/t.cpp": "int t();\n"})
        depot.commit("changements sans unité")
        res = commun.lancer_python(SCRIPT, "tidy", "--build", str(build), "--depot", str(depot.dossier),
                                   "--base", "HEAD~1", "--outil", sys.executable)
        self.assertEqual(res.code, 0, res.resume())
        self.assertTrue(any(l.startswith("OK") for l in res.sortie.splitlines()), res.resume())

    def test_F_tidy_erreurs(self):
        """Interface F : compile_commands.json absent, révision inconnue, outil introuvable, pas un dépôt : code 2."""
        depot, build = self.preparer("tidy_erreurs")
        depot.ecrire({"libs/core/src/a.cpp": "int a();\nint b();\n"})
        depot.commit("source modifiée")
        avec = commun.dossier_neuf("style_selections", "tidy_erreurs", "build_avec")
        (avec / "compile_commands.json").write_text("[]\n", encoding="utf-8")
        pas_un_depot = commun.dossier_neuf("style_selections", "tidy_erreurs", "pas_un_depot")
        env = commun.environnement({"GIT_CEILING_DIRECTORIES": str(pas_un_depot.parent)})
        cas = (
            ("compile_commands.json absent", ("--build", str(build), "--base", "HEAD~1", "--outil", sys.executable)),
            ("révision inconnue", ("--build", str(avec), "--base", "revision-inexistante", "--outil", sys.executable)),
            ("outil introuvable", ("--build", str(avec), "--base", "HEAD~1", "--outil", "outil-introuvable-biome")),
        )
        for nom, args in cas:
            with self.subTest(cas=nom):
                res = commun.lancer_python(SCRIPT, "tidy", "--depot", str(depot.dossier), *args, env=env)
                self.assertEqual(res.code, 2, res.resume())
        with self.subTest(cas="pas un dépôt git"):
            res = commun.lancer_python(SCRIPT, "inclusions", "--depot", str(pas_un_depot), env=env)
            self.assertEqual(res.code, 2, res.resume())


if __name__ == "__main__":
    unittest.main(verbosity=2)
