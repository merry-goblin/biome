# SPDX-License-Identifier: MIT
"""Conseil du refus lié à ``--full-diff`` (T0.15, règle S13, critère C6).

``garde_chemins.py --role redacteur-tests`` appelé dans le processus des tests
(``main(argv, entree)``), avec Bash puis PowerShell, racine RL
``/depot/biome``, sans ``cwd``. La table vient de la fiche « T0.15 - Dette des
garde-fous », section 1, « Tables de référence des blocages », table S13. La
décision (refus) ne change pas ; seul le conseil donné dans la raison change.
"""

from __future__ import annotations

import re
import unittest

import commun

garde = commun.importer("garde_chemins")
ROLE = "redacteur-tests"
RL = commun.RACINE_FICTIVE
OUTILS = ("Bash", "PowerShell")
CONSEIL_FULL_DIFF = "retirer --full-diff"
#: Morceaux du conseil général des sous-commandes de git, inchangé (interface S13).
CONSEIL_GENERAL = ("écrire le dossier précis après", "<révision>:<chemin>")

#: Table S13 : (commande, sous-commande citée, la raison contient « retirer --full-diff »).
TABLE_S13 = (
    ("git log --full-diff --oneline -- tools/tests/; git show HEAD", "git show", False),
    ("git log -p --full-diff", "git log", False),
    ("git log -p --full-diff -- libs/core/tests/", "git log", True),
    ("git show --full-diff HEAD:libs/core/include/x.hpp", "git show", True),
)


def appeler(outil: str, commande: str) -> commun.Appel:
    return commun.appeler_main(garde, ["--role", ROLE, "--racine", RL],
                               commun.entree_hook(outil, {"command": commande}))


def decouper(message: str, outil: str) -> tuple[str | None, str]:
    """(texte cité, raison) de la ligne ``BLOQUE [redacteur-tests] <outil> <cité> : <raison>``."""
    premiere = message.splitlines()[0] if message else ""
    trouve = re.match(rf"^BLOQUE \[{re.escape(ROLE)}\] {re.escape(outil)} (.*?) : (.*)$", premiere)
    return (trouve.group(1), trouve.group(2)) if trouve else (None, "")


class ConseilFullDiff(unittest.TestCase):
    """C6 : refus, citation et conseil de chaque commande de la table S13."""

    def test_C6_table_S13(self):
        """C6 : chaque commande est refusée (2, une ligne BLOQUE), cite la sous-commande indiquée, et sa raison contient
        « retirer --full-diff » seulement si --full-diff suit cette sous-commande et qu'elle serait explicite sans lui."""
        for outil in OUTILS:
            for commande, cite, full_diff in TABLE_S13:
                with self.subTest(outil=outil, commande=commande):
                    appel = appeler(outil, commande)
                    self.assertEqual(appel.code, 2, appel.message)
                    self.assertEqual(appel.sortie, b"", "rien sur la sortie standard")
                    self.assertEqual(len(appel.message.splitlines()), 1, appel.message)
                    cite_obtenu, raison = decouper(appel.message, outil)
                    self.assertEqual(cite_obtenu, cite, appel.message)
                    if full_diff:
                        self.assertIn(CONSEIL_FULL_DIFF, raison, appel.message)
                    else:
                        self.assertNotIn(CONSEIL_FULL_DIFF, raison, appel.message)

    def test_S13_conseil_general_sinon(self):
        """Interface S13 : sans le conseil sur --full-diff, la raison donne le conseil général des sous-commandes de git
        (dossier précis après « -- », ou <révision>:<chemin>), inchangé."""
        for outil in OUTILS:
            for commande, _, full_diff in TABLE_S13:
                if full_diff:
                    continue
                with self.subTest(outil=outil, commande=commande):
                    _, raison = decouper(appeler(outil, commande).message, outil)
                    for morceau in CONSEIL_GENERAL:
                        self.assertIn(morceau, raison)


if __name__ == "__main__":
    unittest.main(verbosity=2)
