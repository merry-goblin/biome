# SPDX-License-Identifier: MIT
"""Nom court derrière un segment coupé par « : » dans un jeton de commande (T0.15, règle S12, critère C5).

``guard_paths.py`` appelé dans le processus des tests (``main(argv, raw_input)``),
avec Bash puis PowerShell. Racines RW ``C:\\depot\\biome`` et RL
``/depot/biome`` ; la table vient de la fiche « T0.15 - Dette des
garde-fous », section 1, « Tables de référence des blocages », lignes S12.
"""

from __future__ import annotations

import unittest

import common

guard = common.import_tool("guard_paths")
LINUX_ROOT = common.FAKE_ROOT
WINDOWS_ROOT = common.FAKE_WINDOWS_ROOT
IMPLEMENTER = "implementeur"
TEST_WRITER = "redacteur-tests"
TOOLS = ("Bash", "PowerShell")

#: Implémenteur, racine RW, « à refuser » (raison « nom court ») : (commande, jeton cité tel qu'écrit).
IMPLEMENTER_REJECTED = (
    ("echo x > C:\\depot\\biome\\a:b\\..\\VCPKG~1.JSO.", "C:\\depot\\biome\\a:b\\..\\VCPKG~1.JSO."),
    ("echo x > .\\a:b\\..\\VCPKG~1.JSO.", ".\\a:b\\..\\VCPKG~1.JSO."),
    ("cat C:\\depot\\biome\\a:b\\..\\CMAKEL~1.TXT.", "C:\\depot\\biome\\a:b\\..\\CMAKEL~1.TXT."),
    ("cp x C:/depot/biome/x:y/../VCPKG~1.JSO.", "C:/depot/biome/x:y/../VCPKG~1.JSO."),
    ("echo x > C:\\depot\\biome\\VCPKG~1.JSO::$DATA", "C:\\depot\\biome\\VCPKG~1.JSO::$DATA"),
)
#: Implémenteur, racine RW, « à autoriser ».
IMPLEMENTER_ALLOWED = (
    "git show HEAD~1:tools/tests/common.py",
    "git show HEAD~1:libs/core/src/version.cpp",
)
#: Rédacteur, racines RL et RW, « à refuser » (raison « nom court ») et « à autoriser ».
TEST_WRITER_REJECTED = ("git show HEAD:libs/X~1/a",)
TEST_WRITER_ALLOWED = (
    "git show HEAD~1:tools/tests/common.py",
    "git show HEAD~1:libs/core/include/alife/core/version.hpp",
    "git diff HEAD~1:tools/tests HEAD:tools/tests",
)

#: Noms courts de fichiers gelés suivis d'un point final (invariant S12).
SHORT_NAMES = ("VCPKG~1.JSO.", "CMAKEL~1.TXT.", "CMAKEP~1.JSO.")
LETTERS = "abcdefghijklmnopqrstuvwxyz"


def call_hook(role: str, tool: str, command: str, root: str) -> common.Call:
    return common.call_main(guard, ["--role", role, "--root", root],
                            common.hook_stdin(tool, {"command": command}))


def reason(message: str) -> str:
    first_line = message.splitlines()[0] if message else ""
    return first_line.split(" : ", 1)[1] if " : " in first_line else ""


class CutSegments(unittest.TestCase):
    """C5 : chaque cas des deux lignes S12 donne le résultat indiqué ; un refus dû au nom court le dit."""

    def check_short_name_rejected(self, call: common.Call, role: str, tool: str) -> None:
        self.assertEqual(call.code, 2, call.message)
        self.assertEqual(call.output, b"", "rien sur la sortie standard")
        self.assertEqual(len(call.message.splitlines()), 1, call.message)
        self.assertRegex(call.message, rf"^BLOQUE \[{role}\] {tool} ", call.message)
        self.assertIn("nom court", reason(call.message), call.message)

    def check_allowed(self, call: common.Call) -> None:
        self.assertEqual(call.code, 0, call.message)
        self.assertEqual(call.output + call.error_output, b"", "rien d'écrit")

    def test_C5_implementeur_a_refuser(self):
        """C5 : segment coupé (« a:b », « x:y ») puis nom court suivi d'un point, et VCPKG~1.JSO::$DATA (inchangé) : 2,
        raison « nom court »."""
        for tool in TOOLS:
            for command, _ in IMPLEMENTER_REJECTED:
                with self.subTest(tool=tool, command=command):
                    self.check_short_name_rejected(call_hook(IMPLEMENTER, tool, command, WINDOWS_ROOT), IMPLEMENTER,
                                                   tool)

    def test_S12_implementeur_jeton_cite_tel_qu_ecrit(self):
        """Interface S12 (règle de citation de T0.3, inchangée) : la ligne BLOQUE cite le jeton de chemin tel qu'écrit."""
        for tool in TOOLS:
            for command, token in IMPLEMENTER_REJECTED:
                with self.subTest(tool=tool, command=command):
                    call = call_hook(IMPLEMENTER, tool, command, WINDOWS_ROOT)
                    self.assertTrue(call.message.startswith(f"BLOQUE [{IMPLEMENTER}] {tool} {token} : "), call.message)

    def test_C5_implementeur_a_autoriser(self):
        """C5 : HEAD~1:<chemin> (révision prise pour un segment coupé) reste admis à l'implémenteur."""
        for tool in TOOLS:
            for command in IMPLEMENTER_ALLOWED:
                with self.subTest(tool=tool, command=command):
                    self.check_allowed(call_hook(IMPLEMENTER, tool, command, WINDOWS_ROOT))

    def test_C5_redacteur(self):
        """C5 : rédacteur, RL et RW : HEAD:libs/X~1/a refusé (nom court) ; HEAD~1:<chemin public>, git diff de deux
        <révision>:<chemin> admis."""
        for root in (LINUX_ROOT, WINDOWS_ROOT):
            for tool in TOOLS:
                for command in TEST_WRITER_REJECTED:
                    with self.subTest(root=root, tool=tool, command=command):
                        self.check_short_name_rejected(call_hook(TEST_WRITER, tool, command, root), TEST_WRITER, tool)
                for command in TEST_WRITER_ALLOWED:
                    with self.subTest(root=root, tool=tool, command=command):
                        self.check_allowed(call_hook(TEST_WRITER, tool, command, root))


class S12Invariant(unittest.TestCase):
    """Invariant S12, entrées tirées avec la graine du projet (``common.random_generator()``)."""

    def test_P_segment_coupe_insere(self):
        """Pour un nom court de fichier gelé suivi d'un point final, insérer avant lui un segment <nom>:<nom> suivi de
        « .. » (noms tirés, sans « $ ») ne change pas la décision de l'implémenteur pour « echo x > <chemin> » (RW) :
        refus. Préfixes tirés : racine RW (avec « \\ » ou « / »), « .\\ » ou « ./ », éventuellement un dossier tiré ;
        jamais de chemin nu, où « <lettre>:<nom> » serait lu comme un lecteur."""
        dice = common.random_generator()
        for number in range(common.CASE_COUNT):
            short = dice.choice(SHORT_NAMES)
            separator = dice.choice(("\\", "/"))
            prefix = dice.choice(("C:\\depot\\biome", "C:/depot/biome", "c:\\DEPOT\\Biome", "."))
            directories = [prefix.replace("\\", separator)]
            if dice.random() < 0.3:
                directories.append("".join(dice.choice(LETTERS) for _ in range(dice.randint(1, 8))))
            cut_segment = "".join(dice.choice(LETTERS) for _ in range(dice.randint(1, 8))) + ":" + "".join(
                dice.choice(LETTERS) for _ in range(dice.randint(1, 8)))
            without = separator.join([*directories, short])
            with_cut_segment = separator.join([*directories, cut_segment, "..", short])
            for tool in TOOLS:
                with self.subTest(case=number, tool=tool, without=without, with_cut_segment=with_cut_segment):
                    self.assertEqual(call_hook(IMPLEMENTER, tool, f"echo x > {without}", WINDOWS_ROOT).code, 2,
                                     "précondition : refus")
                    self.assertEqual(call_hook(IMPLEMENTER, tool, f"echo x > {with_cut_segment}", WINDOWS_ROOT).code, 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
