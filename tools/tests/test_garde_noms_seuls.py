# SPDX-License-Identifier: MIT
"""Option « noms seuls » accompagnée d'une option de contenu (T0.15, règle A5, critères C1 et C2).

``recherche_recursive_implicite`` (fonction pure) et ``garde_chemins.py --role
redacteur-tests`` appelé dans le processus des tests (``main(argv, entree)``),
avec Bash puis PowerShell. Racine fictive RL ``/depot/biome`` ; les tables
viennent de la fiche « T0.15 - Dette des garde-fous », section 1, interface A5
et « Tables de référence des blocages ».

La correction de l'attente de ``"git log -p --shortstat"`` dans
``test_garde_fonctions.py`` (critère C1) est faite dans ce module-là ; ce
module-ci reprend la table A5 entière.
"""

from __future__ import annotations

import re
import unittest

import commun

garde = commun.importer("garde_chemins")
ROLE = "redacteur-tests"
RL = commun.RACINE_FICTIVE
OUTILS = ("Bash", "PowerShell")
#: Dossiers courants de la ligne A5 de la table de référence : sans cwd, puis RL/libs/core/tests.
CWDS = (None, f"{RL}/libs/core/tests")

#: Table A5 de ``recherche_recursive_implicite`` : commande → résultat attendu.
TABLE_A5 = {
    "git log -p --stat": "git log",
    "git log -p --shortstat": "git log",
    "git log --stat -p -3 origin/main": "git log",
    "git log --name-only -U3": "git log",
    "git show --stat -p HEAD": "git show",
    "git show --name-only --patch HEAD": "git show",
    "git show --numstat -u": "git show",
    "git diff --stat -p origin/main": "git diff",
    "git diff --numstat -U5": "git diff",
    "git diff --name-status --word-diff": "git diff",
    "git show --stat HEAD": None,
    "git diff --stat": None,
    "git diff --numstat": None,
    "git show --name-status HEAD": None,
    "git log --stat -5": None,
    "git diff --name-only main": None,
    "git log -p --stat -- libs/core/tests/": None,
    "git show --stat -p HEAD -- tools/tests/": None,
    "git diff --stat; echo -p": None,
    "git diff --stat && git log -p": "git log",
}

#: Blocage A5 « à refuser » : (commande, sous-commande citée).
A5_REFUSEES = (
    ("git log -p --stat", "git log"),
    ("git log -p --shortstat", "git log"),
    ("git show --stat -p HEAD", "git show"),
    ("git diff --stat -p origin/main", "git diff"),
)
#: Blocage A5 « à autoriser ».
A5_AUTORISEES = (
    "git show --stat HEAD",
    "git diff --stat",
    "git log --stat -5",
    "git log -p --stat -- libs/core/tests/",
)

#: Options « noms seuls » (T0.14, OPTIONS_GIT_NOMS_SEULS) et options de contenu générées (invariant A5).
NOMS_SEULS = ("--stat", "--shortstat", "--numstat", "--name-only", "--name-status")
SOUS_COMMANDES = ("show", "diff", "log")


def appeler(outil: str, commande: str, cwd: str | None = None) -> commun.Appel:
    return commun.appeler_main(garde, ["--role", ROLE, "--racine", RL],
                               commun.entree_hook(outil, {"command": commande}, cwd=cwd))


def citation(message: str, outil: str) -> str | None:
    """Texte cité dans la ligne ``BLOQUE [redacteur-tests] <outil> <cité> : <raison>``."""
    premiere = message.splitlines()[0] if message else ""
    trouve = re.match(rf"^BLOQUE \[{re.escape(ROLE)}\] {re.escape(outil)} (.*?) : ", premiere)
    return trouve.group(1) if trouve else None


def option_de_contenu(alea) -> str:
    sorte = alea.randrange(4)
    if sorte == 0:
        return "-p"
    if sorte == 1:
        return "--patch"
    if sorte == 2:
        return "-u"
    return f"-U{alea.randint(0, 20)}"


def revision(alea) -> list[str]:
    sorte = alea.randrange(4)
    if sorte == 0:
        return []
    if sorte == 1:
        return ["HEAD"]
    if sorte == 2:
        return [f"HEAD~{alea.randint(1, 30)}"]
    return ["main"]


def dossier_precis(alea) -> str:
    """Dossier précis écrit avec « / », sans motif ni chemin « magique »."""
    lettres = "abcdefghijklmnopqrstuvwxyz"
    nom = "".join(alea.choice(lettres) for _ in range(alea.randint(1, 8)))
    return alea.choice((f"libs/{nom}/tests/", f"libs/{nom}/include", f"tools/{nom}/", f"conception/{nom}",
                        f"scenarios/{nom}/x.toml"))


class FonctionA5(unittest.TestCase):
    """C1 : ``recherche_recursive_implicite`` donne les résultats de la table A5."""

    def test_C1_table_A5(self):
        """C1 : chaque entrée de la table A5 (option de contenu avec une option « noms seuls », dossier précis, autre segment)."""
        for commande, attendu in TABLE_A5.items():
            with self.subTest(commande=commande):
                self.assertEqual(garde.recherche_recursive_implicite(commande), attendu)


class BlocageA5(unittest.TestCase):
    """C2 : blocage du rédacteur, sans cwd et avec le cwd RL/libs/core/tests, Bash puis PowerShell."""

    def test_C2_a_refuser(self):
        """C2 : chaque commande A5 « à refuser » donne 2 et une seule ligne BLOQUE qui cite git log, git show ou git diff."""
        for outil in OUTILS:
            for cwd in CWDS:
                for commande, cite in A5_REFUSEES:
                    with self.subTest(outil=outil, cwd=cwd, commande=commande):
                        appel = appeler(outil, commande, cwd)
                        self.assertEqual(appel.code, 2, appel.message)
                        self.assertEqual(appel.sortie, b"", "rien sur la sortie standard")
                        self.assertEqual(len(appel.message.splitlines()), 1, "une seule ligne BLOQUE\n" + appel.message)
                        self.assertRegex(appel.message, rf"^BLOQUE \[{ROLE}\] {outil} ", appel.message)
                        self.assertEqual(citation(appel.message, outil), cite, appel.message)

    def test_C2_a_autoriser(self):
        """C2 : chaque commande A5 « à autoriser » donne 0, rien d'écrit."""
        for outil in OUTILS:
            for cwd in CWDS:
                for commande in A5_AUTORISEES:
                    with self.subTest(outil=outil, cwd=cwd, commande=commande):
                        appel = appeler(outil, commande, cwd)
                        self.assertEqual(appel.code, 0, appel.message)
                        self.assertEqual(appel.sortie + appel.erreur, b"", "rien d'écrit")


class InvariantA5(unittest.TestCase):
    """Invariant A5, entrées tirées avec la graine du projet (``commun.generateur()``)."""

    def test_P_option_de_contenu_ajoutee(self):
        """git <show|diff|log> <options « noms seuls »> [révision], sans « -- » : ajouter une option de contenu (-p, --patch,
        -u, -U<n>) à une place tirée après la sous-commande rend la recherche non nulle et fait refuser le rédacteur
        depuis la racine ; ajouter ensuite « -- <dossier précis> » la rend nulle."""
        alea = commun.generateur()
        for numero in range(commun.NB_CAS):
            sous_commande = alea.choice(SOUS_COMMANDES)
            options = [alea.choice(NOMS_SEULS) for _ in range(alea.randint(1, 2))]
            if sous_commande == "log" and alea.random() < 0.3:
                options.append(f"-{alea.randint(1, 9)}")
            suite = options + revision(alea)
            alea.shuffle(suite)
            base = " ".join(["git", sous_commande, *suite])
            position = alea.randint(0, len(suite))
            avec = " ".join(["git", sous_commande, *suite[:position], option_de_contenu(alea), *suite[position:]])
            borne = avec + " -- " + dossier_precis(alea)
            attendu = f"git {sous_commande}"
            with self.subTest(cas=numero, base=base, avec=avec, borne=borne):
                self.assertIsNone(garde.recherche_recursive_implicite(base), "précondition : « noms seuls » seuls")
                self.assertEqual(garde.recherche_recursive_implicite(avec), attendu)
                for outil in OUTILS:
                    appel = appeler(outil, avec)
                    self.assertEqual(appel.code, 2, appel.message)
                    self.assertEqual(citation(appel.message, outil), attendu, appel.message)
                self.assertIsNone(garde.recherche_recursive_implicite(borne))


if __name__ == "__main__":
    unittest.main(verbosity=2)
