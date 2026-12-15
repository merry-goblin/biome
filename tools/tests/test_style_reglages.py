# SPDX-License-Identifier: MIT
"""Réglages de formatage et d'analyse hors de la racine (T0.14, interface F2, critère C11).

``verifier_style.reglages_hors_racine`` (fonction pure) et la commande
``verifier_style.py format`` lancée comme processus dans des dépôts git de
test, avec un outil de formatage introuvable : le contrôle des réglages vient
en premier, avant la recherche de l'outil. Les fichiers de réglages sont créés
dans les dépôts de test, jamais versionnés dans ce dépôt (le contrôle de
format de la CI les signalerait).
"""

from __future__ import annotations

import unittest

import commun

style = commun.importer("verifier_style")
SCRIPT = commun.script("verifier_style")
OUTIL_INTROUVABLE = "clang-format-introuvable-biome"
CPP = "// SPDX-License-Identifier: MIT\nint f();\n"
REGLAGE = "# réglage d'essai\n"


def lignes(res: commun.Resultat, prefixe: str) -> list[str]:
    """Lignes des deux sorties qui commencent par ``prefixe`` (sortie standard, puis sortie d'erreur)."""
    return [l.rstrip("\r") for l in (res.sortie + "\n" + res.erreur).splitlines() if l.startswith(prefixe)]


class ReglagesHorsRacine(unittest.TestCase):
    """C11 : table de ``reglages_hors_racine`` et commande ``format``."""

    def test_C11_table_reglages_hors_racine(self):
        """C11 : les trois lignes de la table de l'interface F2."""
        cas = (
            ([".clang-format", ".clang-tidy", "libs/core/src/a.cpp"], []),
            (["libs/core/.clang-tidy", "apps/x/src/.clang-format", "_clang-format", "libs/a/_clang-tidy",
              "sandbox/p/.clang-format", "docs/clang-format.md", "libs/b/.Clang-Format"],
             ["_clang-format", "apps/x/src/.clang-format", "libs/a/_clang-tidy", "libs/b/.Clang-Format",
              "libs/core/.clang-tidy"]),
            (["libs/core/.clang-tidy", "libs/core/.clang-tidy", ".Clang-Tidy"], [".Clang-Tidy", "libs/core/.clang-tidy"]),
        )
        for suivis, attendu in cas:
            with self.subTest(suivis=suivis):
                self.assertEqual(style.reglages_hors_racine(suivis), attendu)

    def depot(self, nom: str, suivis: dict[str, str], non_suivis: dict[str, str] | None = None) -> commun.DepotGit:
        depot = commun.DepotGit(commun.dossier_neuf("style_reglages", nom))
        depot.ecrire({"libs/core/src/a.cpp": CPP, **suivis})
        depot.commit("état")
        if non_suivis:
            depot.ecrire(non_suivis)
        return depot

    def format(self, depot: commun.DepotGit) -> commun.Resultat:
        return commun.lancer_python(SCRIPT, "format", "--depot", str(depot.dossier), "--outil", OUTIL_INTROUVABLE)

    def test_C11_reglage_de_sous_dossier(self):
        """C11 : libs/core/.clang-tidy suivi → code 1, ligne REGLAGES libs/core/.clang-tidy, puis une ligne ECHEC."""
        depot = self.depot("un", {".clang-format": REGLAGE, "libs/core/.clang-tidy": REGLAGE})
        res = self.format(depot)
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(lignes(res, "REGLAGES "), ["REGLAGES libs/core/.clang-tidy"], res.resume())
        self.assertTrue(lignes(res, "ECHEC"), "ligne ECHEC absente\n" + res.resume())
        self.assertEqual(lignes(res, "FORMAT "), [], res.resume())

    def test_C11_deux_reglages_tries(self):
        """C11 : avec en plus apps/x/.clang-format → deux lignes REGLAGES triées, avant la ligne ECHEC."""
        depot = self.depot("deux", {".clang-format": REGLAGE, "libs/core/.clang-tidy": REGLAGE,
                                    "apps/x/.clang-format": REGLAGE})
        res = self.format(depot)
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(lignes(res, "REGLAGES "), ["REGLAGES apps/x/.clang-format", "REGLAGES libs/core/.clang-tidy"],
                         res.resume())
        self.assertTrue(lignes(res, "ECHEC"), "ligne ECHEC absente\n" + res.resume())
        # « puis une ligne ECHEC » : dans le flux qui porte les lignes REGLAGES, ECHEC vient après.
        for flux in (res.sortie, res.erreur):
            contenu = [l.rstrip("\r") for l in flux.splitlines()]
            if any(l.startswith("REGLAGES ") for l in contenu) and any(l.startswith("ECHEC") for l in contenu):
                dernier_reglage = max(i for i, l in enumerate(contenu) if l.startswith("REGLAGES "))
                premier_echec = min(i for i, l in enumerate(contenu) if l.startswith("ECHEC"))
                self.assertLess(dernier_reglage, premier_echec, res.resume())

    def test_C11_reglages_admis(self):
        """C11 : réglages à la racine, sandbox/p/.clang-format suivi, libs/b/.clang-tidy non suivi → code 2, aucune ligne REGLAGES."""
        depot = self.depot("admis", {".clang-format": REGLAGE, ".clang-tidy": REGLAGE, "sandbox/p/.clang-format": REGLAGE},
                           {"libs/b/.clang-tidy": REGLAGE})
        res = self.format(depot)
        self.assertEqual(res.code, 2, res.resume())
        self.assertEqual(lignes(res, "REGLAGES "), [], res.resume())

    def test_F2_nom_hors_casse_et_tiret_bas(self):
        """Interface F2 : _clang-format à la racine et .Clang-Tidy (autre casse) à la racine sont signalés, triés."""
        depot = self.depot("casse", {"_clang-format": REGLAGE, ".Clang-Tidy": REGLAGE})
        res = self.format(depot)
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(lignes(res, "REGLAGES "), ["REGLAGES .Clang-Tidy", "REGLAGES _clang-format"], res.resume())


class InvariantsReglages(unittest.TestCase):
    """Invariant : résultat trié, sans doublon, indépendant de l'ordre, sans réglage admis."""

    def test_P_reglages_hors_racine(self):
        """Trié, sans doublon, indépendant de l'ordre des entrées ; jamais .clang-format ni .clang-tidy de la racine,
        jamais un chemin sous sandbox/ ; chaque élément est une entrée dont le dernier segment est un nom de réglage."""
        alea = commun.generateur()
        noms = (".clang-format", "_clang-format", ".clang-tidy", "_clang-tidy", ".Clang-Format", "_CLANG-TIDY",
                "clang-format.md", "a.cpp", "CMakeLists.txt", ".clang-format.bak")
        dossiers = ("", "", "libs/core/", "libs/core/src/", "apps/x/", "sandbox/", "sandbox/p/", "docs/",
                    "tools/tests/projets/a/", "libs/sandbox/")
        noms_reglages = {n.lower() for n in style.NOMS_REGLAGES}
        for numero in range(commun.NB_CAS):
            entrees = [alea.choice(dossiers) + alea.choice(noms) for _ in range(alea.randint(0, 12))]
            entrees += [alea.choice(entrees)] if entrees and alea.random() < 0.5 else []
            resultat = style.reglages_hors_racine(entrees)
            melange = list(entrees)
            alea.shuffle(melange)
            with self.subTest(cas=numero, entrees=entrees):
                self.assertEqual(resultat, sorted(set(resultat)))
                self.assertEqual(style.reglages_hors_racine(melange), resultat)
                self.assertNotIn(".clang-format", resultat)
                self.assertNotIn(".clang-tidy", resultat)
                self.assertFalse([c for c in resultat if c.startswith("sandbox/")])
                for chemin in resultat:
                    self.assertIn(chemin, entrees)
                    self.assertIn(chemin.split("/")[-1].lower(), noms_reglages)


if __name__ == "__main__":
    unittest.main(verbosity=2)
