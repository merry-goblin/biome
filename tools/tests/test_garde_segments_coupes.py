# SPDX-License-Identifier: MIT
"""Nom court derrière un segment coupé par « : » dans un jeton de commande (T0.15, règle S12, critère C5).

``garde_chemins.py`` appelé dans le processus des tests (``main(argv, entree)``),
avec Bash puis PowerShell. Racines RW ``C:\\depot\\biome`` et RL
``/depot/biome`` ; la table vient de la fiche « T0.15 - Dette des
garde-fous », section 1, « Tables de référence des blocages », lignes S12.
"""

from __future__ import annotations

import unittest

import commun

garde = commun.importer("garde_chemins")
RL = commun.RACINE_FICTIVE
RW = commun.RACINE_FICTIVE_WINDOWS
IMPL = "implementeur"
RED = "redacteur-tests"
OUTILS = ("Bash", "PowerShell")

#: Implémenteur, racine RW, « à refuser » (raison « nom court ») : (commande, jeton cité tel qu'écrit).
IMPL_REFUSEES = (
    ("echo x > C:\\depot\\biome\\a:b\\..\\VCPKG~1.JSO.", "C:\\depot\\biome\\a:b\\..\\VCPKG~1.JSO."),
    ("echo x > .\\a:b\\..\\VCPKG~1.JSO.", ".\\a:b\\..\\VCPKG~1.JSO."),
    ("cat C:\\depot\\biome\\a:b\\..\\CMAKEL~1.TXT.", "C:\\depot\\biome\\a:b\\..\\CMAKEL~1.TXT."),
    ("cp x C:/depot/biome/x:y/../VCPKG~1.JSO.", "C:/depot/biome/x:y/../VCPKG~1.JSO."),
    ("echo x > C:\\depot\\biome\\VCPKG~1.JSO::$DATA", "C:\\depot\\biome\\VCPKG~1.JSO::$DATA"),
)
#: Implémenteur, racine RW, « à autoriser ».
IMPL_AUTORISEES = (
    "git show HEAD~1:tools/tests/commun.py",
    "git show HEAD~1:libs/core/src/version.cpp",
)
#: Rédacteur, racines RL et RW, « à refuser » (raison « nom court ») et « à autoriser ».
RED_REFUSEES = ("git show HEAD:libs/X~1/a",)
RED_AUTORISEES = (
    "git show HEAD~1:tools/tests/commun.py",
    "git show HEAD~1:libs/core/include/alife/core/version.hpp",
    "git diff HEAD~1:tools/tests HEAD:tools/tests",
)

#: Noms courts de fichiers gelés suivis d'un point final (invariant S12).
NOMS_COURTS = ("VCPKG~1.JSO.", "CMAKEL~1.TXT.", "CMAKEP~1.JSO.")
LETTRES = "abcdefghijklmnopqrstuvwxyz"


def appeler(role: str, outil: str, commande: str, racine: str) -> commun.Appel:
    return commun.appeler_main(garde, ["--role", role, "--racine", racine],
                               commun.entree_hook(outil, {"command": commande}))


def raison(message: str) -> str:
    premiere = message.splitlines()[0] if message else ""
    return premiere.split(" : ", 1)[1] if " : " in premiere else ""


class SegmentsCoupes(unittest.TestCase):
    """C5 : chaque cas des deux lignes S12 donne le résultat indiqué ; un refus dû au nom court le dit."""

    def verifier_refus_nom_court(self, appel: commun.Appel, role: str, outil: str) -> None:
        self.assertEqual(appel.code, 2, appel.message)
        self.assertEqual(appel.sortie, b"", "rien sur la sortie standard")
        self.assertEqual(len(appel.message.splitlines()), 1, appel.message)
        self.assertRegex(appel.message, rf"^BLOQUE \[{role}\] {outil} ", appel.message)
        self.assertIn("nom court", raison(appel.message), appel.message)

    def verifier_autorise(self, appel: commun.Appel) -> None:
        self.assertEqual(appel.code, 0, appel.message)
        self.assertEqual(appel.sortie + appel.erreur, b"", "rien d'écrit")

    def test_C5_implementeur_a_refuser(self):
        """C5 : segment coupé (« a:b », « x:y ») puis nom court suivi d'un point, et VCPKG~1.JSO::$DATA (inchangé) : 2,
        raison « nom court »."""
        for outil in OUTILS:
            for commande, _ in IMPL_REFUSEES:
                with self.subTest(outil=outil, commande=commande):
                    self.verifier_refus_nom_court(appeler(IMPL, outil, commande, RW), IMPL, outil)

    def test_S12_implementeur_jeton_cite_tel_qu_ecrit(self):
        """Interface S12 (règle de citation de T0.3, inchangée) : la ligne BLOQUE cite le jeton de chemin tel qu'écrit."""
        for outil in OUTILS:
            for commande, jeton in IMPL_REFUSEES:
                with self.subTest(outil=outil, commande=commande):
                    appel = appeler(IMPL, outil, commande, RW)
                    self.assertTrue(appel.message.startswith(f"BLOQUE [{IMPL}] {outil} {jeton} : "), appel.message)

    def test_C5_implementeur_a_autoriser(self):
        """C5 : HEAD~1:<chemin> (révision prise pour un segment coupé) reste admis à l'implémenteur."""
        for outil in OUTILS:
            for commande in IMPL_AUTORISEES:
                with self.subTest(outil=outil, commande=commande):
                    self.verifier_autorise(appeler(IMPL, outil, commande, RW))

    def test_C5_redacteur(self):
        """C5 : rédacteur, RL et RW : HEAD:libs/X~1/a refusé (nom court) ; HEAD~1:<chemin public>, git diff de deux
        <révision>:<chemin> admis."""
        for racine in (RL, RW):
            for outil in OUTILS:
                for commande in RED_REFUSEES:
                    with self.subTest(racine=racine, outil=outil, commande=commande):
                        self.verifier_refus_nom_court(appeler(RED, outil, commande, racine), RED, outil)
                for commande in RED_AUTORISEES:
                    with self.subTest(racine=racine, outil=outil, commande=commande):
                        self.verifier_autorise(appeler(RED, outil, commande, racine))


class InvariantS12(unittest.TestCase):
    """Invariant S12, entrées tirées avec la graine du projet (``commun.generateur()``)."""

    def test_P_segment_coupe_insere(self):
        """Pour un nom court de fichier gelé suivi d'un point final, insérer avant lui un segment <nom>:<nom> suivi de
        « .. » (noms tirés, sans « $ ») ne change pas la décision de l'implémenteur pour « echo x > <chemin> » (RW) :
        refus. Préfixes tirés : racine RW (avec « \\ » ou « / »), « .\\ » ou « ./ », éventuellement un dossier tiré ;
        jamais de chemin nu, où « <lettre>:<nom> » serait lu comme un lecteur."""
        alea = commun.generateur()
        for numero in range(commun.NB_CAS):
            court = alea.choice(NOMS_COURTS)
            sep = alea.choice(("\\", "/"))
            prefixe = alea.choice(("C:\\depot\\biome", "C:/depot/biome", "c:\\DEPOT\\Biome", "."))
            dossiers = [prefixe.replace("\\", sep)]
            if alea.random() < 0.3:
                dossiers.append("".join(alea.choice(LETTRES) for _ in range(alea.randint(1, 8))))
            coupe = "".join(alea.choice(LETTRES) for _ in range(alea.randint(1, 8))) + ":" + "".join(
                alea.choice(LETTRES) for _ in range(alea.randint(1, 8)))
            sans = sep.join([*dossiers, court])
            avec = sep.join([*dossiers, coupe, "..", court])
            for outil in OUTILS:
                with self.subTest(cas=numero, outil=outil, sans=sans, avec=avec):
                    self.assertEqual(appeler(IMPL, outil, f"echo x > {sans}", RW).code, 2, "précondition : refus")
                    self.assertEqual(appeler(IMPL, outil, f"echo x > {avec}", RW).code, 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
