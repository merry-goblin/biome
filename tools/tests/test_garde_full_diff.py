# SPDX-License-Identifier: MIT
"""Conseil du refus lié à ``--full-diff`` (T0.15, règle S13, critère C6).

``garde_chemins.py --role redacteur-tests`` appelé dans le processus des tests
(``main(argv, raw_input)``), avec Bash puis PowerShell, racine RL
``/depot/biome``, sans ``cwd``. La table vient de la fiche « T0.15 - Dette des
garde-fous », section 1, « Tables de référence des blocages », table S13. La
décision (refus) ne change pas ; seul le conseil donné dans la raison change.
"""

from __future__ import annotations

import re
import unittest

import commun

guard = commun.import_tool("garde_chemins")
ROLE = "redacteur-tests"
LINUX_ROOT = commun.FAKE_ROOT
TOOLS = ("Bash", "PowerShell")
FULL_DIFF_ADVICE = "retirer --full-diff"
#: Morceaux du conseil général des sous-commandes de git, inchangé (interface S13).
GENERAL_ADVICE = ("écrire le dossier précis après", "<révision>:<chemin>")

#: Table S13 : (commande, sous-commande citée, la raison contient « retirer --full-diff »).
S13_TABLE = (
    ("git log --full-diff --oneline -- tools/tests/; git show HEAD", "git show", False),
    ("git log -p --full-diff", "git log", False),
    ("git log -p --full-diff -- libs/core/tests/", "git log", True),
    ("git show --full-diff HEAD:libs/core/include/x.hpp", "git show", True),
)


def call_hook(tool: str, command: str) -> commun.Call:
    return commun.call_main(guard, ["--role", ROLE, "--racine", LINUX_ROOT],
                            commun.hook_stdin(tool, {"command": command}))


def split(message: str, tool: str) -> tuple[str | None, str]:
    """(texte cité, raison) de la ligne ``BLOQUE [redacteur-tests] <outil> <cité> : <raison>``."""
    first_line = message.splitlines()[0] if message else ""
    found = re.match(rf"^BLOQUE \[{re.escape(ROLE)}\] {re.escape(tool)} (.*?) : (.*)$", first_line)
    return (found.group(1), found.group(2)) if found else (None, "")


class FullDiffAdvice(unittest.TestCase):
    """C6 : refus, citation et conseil de chaque commande de la table S13."""

    def test_C6_table_S13(self):
        """C6 : chaque commande est refusée (2, une ligne BLOQUE), cite la sous-commande indiquée, et sa raison contient
        « retirer --full-diff » seulement si --full-diff suit cette sous-commande et qu'elle serait explicite sans lui."""
        for tool in TOOLS:
            for command, quoted, full_diff in S13_TABLE:
                with self.subTest(tool=tool, command=command):
                    call = call_hook(tool, command)
                    self.assertEqual(call.code, 2, call.message)
                    self.assertEqual(call.output, b"", "rien sur la sortie standard")
                    self.assertEqual(len(call.message.splitlines()), 1, call.message)
                    actual_quoted, reason = split(call.message, tool)
                    self.assertEqual(actual_quoted, quoted, call.message)
                    if full_diff:
                        self.assertIn(FULL_DIFF_ADVICE, reason, call.message)
                    else:
                        self.assertNotIn(FULL_DIFF_ADVICE, reason, call.message)

    def test_S13_conseil_general_sinon(self):
        """Interface S13 : sans le conseil sur --full-diff, la raison donne le conseil général des sous-commandes de git
        (dossier précis après « -- », ou <révision>:<chemin>), inchangé."""
        for tool in TOOLS:
            for command, _, full_diff in S13_TABLE:
                if full_diff:
                    continue
                with self.subTest(tool=tool, command=command):
                    _, reason = split(call_hook(tool, command).message, tool)
                    for piece in GENERAL_ADVICE:
                        self.assertIn(piece, reason)


if __name__ == "__main__":
    unittest.main(verbosity=2)
