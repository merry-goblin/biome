# SPDX-License-Identifier: MIT
"""Réglages de formatage et d'analyse hors de la racine (T0.14, interface F2, critère C11).

``check_style.settings_outside_root`` (fonction pure) et la commande
``check_style.py format`` lancée comme processus dans des dépôts git de
test, avec un outil de formatage introuvable : le contrôle des réglages vient
en premier, avant la recherche de l'outil. Les fichiers de réglages sont créés
dans les dépôts de test, jamais versionnés dans ce dépôt (le contrôle de
format de la CI les signalerait).
"""

from __future__ import annotations

import unittest

import common

style = common.import_tool("check_style")
SCRIPT = common.script("check_style")
MISSING_TOOL = "clang-format-introuvable-biome"
CPP = "// SPDX-License-Identifier: MIT\nint f();\n"
SETTINGS_TEXT = "# réglage d'essai\n"


def lines(res: common.Result, prefix: str) -> list[str]:
    """Lignes des deux sorties qui commencent par ``prefix`` (sortie standard, puis sortie d'erreur)."""
    return [l.rstrip("\r") for l in (res.output + "\n" + res.error_output).splitlines() if l.startswith(prefix)]


class SettingsOutsideRoot(unittest.TestCase):
    """C11 : table de ``settings_outside_root`` et commande ``format``."""

    def test_C11_table_reglages_hors_racine(self):
        """C11 : les trois lignes de la table de l'interface F2."""
        cases = (
            ([".clang-format", ".clang-tidy", "libs/core/src/a.cpp"], []),
            (["libs/core/.clang-tidy", "apps/x/src/.clang-format", "_clang-format", "libs/a/_clang-tidy",
              "sandbox/p/.clang-format", "docs/clang-format.md", "libs/b/.Clang-Format"],
             ["_clang-format", "apps/x/src/.clang-format", "libs/a/_clang-tidy", "libs/b/.Clang-Format",
              "libs/core/.clang-tidy"]),
            (["libs/core/.clang-tidy", "libs/core/.clang-tidy", ".Clang-Tidy"], [".Clang-Tidy", "libs/core/.clang-tidy"]),
        )
        for tracked, expected in cases:
            with self.subTest(tracked=tracked):
                self.assertEqual(style.settings_outside_root(tracked), expected)

    def repository(self, name: str, tracked: dict[str, str],
                   untracked: dict[str, str] | None = None) -> common.GitRepository:
        repository = common.GitRepository(common.fresh_directory("style_reglages", name))
        repository.write_files({"libs/core/src/a.cpp": CPP, **tracked})
        repository.commit("état")
        if untracked:
            repository.write_files(untracked)
        return repository

    def run_format(self, repository: common.GitRepository) -> common.Result:
        return common.run_python(SCRIPT, "format", "--repository", str(repository.directory), "--tool", MISSING_TOOL)

    def test_C11_reglage_de_sous_dossier(self):
        """C11 : libs/core/.clang-tidy suivi → code 1, ligne REGLAGES libs/core/.clang-tidy, puis une ligne ECHEC."""
        repository = self.repository("un", {".clang-format": SETTINGS_TEXT, "libs/core/.clang-tidy": SETTINGS_TEXT})
        res = self.run_format(repository)
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(lines(res, "REGLAGES "), ["REGLAGES libs/core/.clang-tidy"], res.summary())
        self.assertTrue(lines(res, "ECHEC"), "ligne ECHEC absente\n" + res.summary())
        self.assertEqual(lines(res, "FORMAT "), [], res.summary())

    def test_C11_deux_reglages_tries(self):
        """C11 : avec en plus apps/x/.clang-format → deux lignes REGLAGES triées, avant la ligne ECHEC."""
        repository = self.repository("deux", {".clang-format": SETTINGS_TEXT, "libs/core/.clang-tidy": SETTINGS_TEXT,
                                              "apps/x/.clang-format": SETTINGS_TEXT})
        res = self.run_format(repository)
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(lines(res, "REGLAGES "), ["REGLAGES apps/x/.clang-format", "REGLAGES libs/core/.clang-tidy"],
                         res.summary())
        self.assertTrue(lines(res, "ECHEC"), "ligne ECHEC absente\n" + res.summary())
        # « puis une ligne ECHEC » : dans le flux qui porte les lignes REGLAGES, ECHEC vient après.
        for stream in (res.output, res.error_output):
            content = [l.rstrip("\r") for l in stream.splitlines()]
            if any(l.startswith("REGLAGES ") for l in content) and any(l.startswith("ECHEC") for l in content):
                last_settings = max(i for i, l in enumerate(content) if l.startswith("REGLAGES "))
                first_failure = min(i for i, l in enumerate(content) if l.startswith("ECHEC"))
                self.assertLess(last_settings, first_failure, res.summary())

    def test_C11_reglages_admis(self):
        """C11 : réglages à la racine, sandbox/p/.clang-format suivi, libs/b/.clang-tidy non suivi → code 2, aucune ligne REGLAGES."""
        repository = self.repository("admis", {".clang-format": SETTINGS_TEXT, ".clang-tidy": SETTINGS_TEXT, "sandbox/p/.clang-format": SETTINGS_TEXT},
                                     {"libs/b/.clang-tidy": SETTINGS_TEXT})
        res = self.run_format(repository)
        self.assertEqual(res.code, 2, res.summary())
        self.assertEqual(lines(res, "REGLAGES "), [], res.summary())

    def test_F2_nom_hors_casse_et_tiret_bas(self):
        """Interface F2 : _clang-format à la racine et .Clang-Tidy (autre casse) à la racine sont signalés, triés."""
        repository = self.repository("casse", {"_clang-format": SETTINGS_TEXT, ".Clang-Tidy": SETTINGS_TEXT})
        res = self.run_format(repository)
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(lines(res, "REGLAGES "), ["REGLAGES .Clang-Tidy", "REGLAGES _clang-format"], res.summary())


class SettingsInvariants(unittest.TestCase):
    """Invariant : résultat trié, sans doublon, indépendant de l'ordre, sans réglage admis."""

    def test_P_reglages_hors_racine(self):
        """Trié, sans doublon, indépendant de l'ordre des entrées ; jamais .clang-format ni .clang-tidy de la racine,
        jamais un chemin sous sandbox/ ; chaque élément est une entrée dont le dernier segment est un nom de réglage."""
        dice = common.random_generator()
        names = (".clang-format", "_clang-format", ".clang-tidy", "_clang-tidy", ".Clang-Format", "_CLANG-TIDY",
                 "clang-format.md", "a.cpp", "CMakeLists.txt", ".clang-format.bak")
        directories = ("", "", "libs/core/", "libs/core/src/", "apps/x/", "sandbox/", "sandbox/p/", "docs/",
                       "tools/tests/projects/a/", "libs/sandbox/")
        settings_names = {n.lower() for n in style.SETTINGS_NAMES}
        for number in range(common.CASE_COUNT):
            inputs = [dice.choice(directories) + dice.choice(names) for _ in range(dice.randint(0, 12))]
            inputs += [dice.choice(inputs)] if inputs and dice.random() < 0.5 else []
            result = style.settings_outside_root(inputs)
            shuffled = list(inputs)
            dice.shuffle(shuffled)
            with self.subTest(case=number, inputs=inputs):
                self.assertEqual(result, sorted(set(result)))
                self.assertEqual(style.settings_outside_root(shuffled), result)
                self.assertNotIn(".clang-format", result)
                self.assertNotIn(".clang-tidy", result)
                self.assertFalse([c for c in result if c.startswith("sandbox/")])
                for path in result:
                    self.assertIn(path, inputs)
                    self.assertIn(path.split("/")[-1].lower(), settings_names)


if __name__ == "__main__":
    unittest.main(verbosity=2)
