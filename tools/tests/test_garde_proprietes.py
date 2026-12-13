# SPDX-License-Identifier: MIT
"""Invariants des blocages d'agents (T0.3, interface E, section « Invariants » de la fiche).

Entrées tirées avec ``random.Random`` à la graine fixe du projet, une
centaine de cas par propriété ; racine fictive ``/depot/biome``.
"""

from __future__ import annotations

import json
import unittest

import commun

garde = commun.importer("garde_chemins")
RL = commun.RACINE_FICTIVE
LETTRES = "abcdefghijklmnopqrstuvwxyz"
EXTENSIONS = (".cpp", ".hpp", ".h", ".ipp", ".txt", ".md", ".toml")


def nom(alea, longueur_max: int = 8) -> str:
    return "".join(alea.choice(LETTRES + "_0123456789") for _ in range(alea.randint(1, longueur_max)))


def brique(alea) -> str:
    return "".join(alea.choice(LETTRES) for _ in range(alea.randint(1, 8)))


def sous_chemin(alea) -> str:
    """Sous-chemin de fichier ; cas exclus : noms qui font geler un fichier partout (CMakeLists.txt, *.cmake)."""
    dossiers = [nom(alea) for _ in range(alea.randint(0, 2))]
    fichier = nom(alea)
    while fichier.lower() == "cmakelists":
        fichier = nom(alea)
    return "/".join([*dossiers, fichier + alea.choice(EXTENSIONS)])


def ecriture(alea, relatif: str) -> str:
    """Écriture tirée au sort d'un chemin du dépôt : relative, absolue, avec « \\ »."""
    forme = alea.randrange(4)
    if forme == 0:
        chemin = relatif
    elif forme == 1:
        chemin = f"{RL}/{relatif}"
    elif forme == 2:
        chemin = relatif.replace("/", "\\")
    else:
        chemin = "./" + relatif
    return chemin


def entree(outil: str, entree_outil: dict, **autres) -> dict:
    objet = {"tool_name": outil, "tool_input": entree_outil}
    objet.update(autres)
    return objet


class InvariantsDecider(unittest.TestCase):
    """Propriétés de ``decider``."""

    def test_P_sources_lecture_refusee_ecriture_autorisee(self):
        """Invariant : sous libs/<b>/src/, Read est refusé au rédacteur et Write autorisé à l'implémenteur."""
        alea = commun.generateur()
        for _ in range(commun.NB_CAS):
            relatif = f"libs/{brique(alea)}/src/{sous_chemin(alea)}"
            chemin = ecriture(alea, relatif)
            with self.subTest(chemin=chemin):
                lecture = garde.decider("redacteur-tests", entree("Read", {"file_path": chemin}), RL)
                self.assertFalse(lecture.autorise)
                self.assertTrue(lecture.message.startswith("BLOQUE"), lecture.message)
                ecrit = garde.decider("implementeur", entree("Write", {"file_path": chemin, "content": "x"}), RL)
                self.assertTrue(ecrit.autorise, ecrit.message)
                self.assertEqual(ecrit.message, "")

    def test_P_tests_ecriture_refusee_lecture_autorisee(self):
        """Invariant : sous libs/<b>/tests/, Write est refusé à l'implémenteur et Read autorisé au rédacteur."""
        alea = commun.generateur()
        for _ in range(commun.NB_CAS):
            relatif = f"libs/{brique(alea)}/tests/{sous_chemin(alea)}"
            chemin = ecriture(alea, relatif)
            with self.subTest(chemin=chemin):
                ecrit = garde.decider("implementeur", entree("Write", {"file_path": chemin, "content": "x"}), RL)
                self.assertFalse(ecrit.autorise)
                self.assertTrue(ecrit.message.startswith("BLOQUE"), ecrit.message)
                lecture = garde.decider("redacteur-tests", entree("Read", {"file_path": chemin}), RL)
                self.assertTrue(lecture.autorise, lecture.message)

    def test_P_cles_permutees_ou_inconnues_sans_effet(self):
        """Invariant : permuter les clés de l'entrée ou ajouter des clés inconnues ne change pas la décision."""
        alea = commun.generateur()
        outils = (("Write", "file_path"), ("Edit", "file_path"), ("Read", "file_path"), ("Grep", "path"),
                  ("NotebookEdit", "notebook_path"), ("Bash", "command"), ("PowerShell", "command"), ("Glob", "path"))
        prefixes = ("libs/core/src", "libs/core/tests", "cmake", "conception", "libs", "scenarios/rapports", "tools")
        for _ in range(commun.NB_CAS):
            outil, champ = alea.choice(outils)
            relatif = f"{alea.choice(prefixes)}/{sous_chemin(alea)}"
            valeur = ("cat " + relatif) if champ == "command" else ecriture(alea, relatif)
            role = alea.choice(("implementeur", "redacteur-tests"))
            base = {"tool_name": outil, "tool_input": {champ: valeur, "description": "x"}, "cwd": RL}
            reference = garde.decider(role, base, RL)
            cles = list(base.items())
            alea.shuffle(cles)
            permutee = dict(cles)
            entree_outil = list(permutee["tool_input"].items())
            alea.shuffle(entree_outil)
            permutee["tool_input"] = dict(entree_outil)
            enrichie = dict(permutee)
            enrichie.update({"session_id": nom(alea), "hook_event_name": "PreToolUse", "agent_type": role,
                             "agent_id": nom(alea), "transcript_path": "/x/" + nom(alea), nom(alea) + "_inconnue": 3})
            enrichie["tool_input"] = dict(permutee["tool_input"], **{nom(alea) + "_x": [1, {"a": None}]})
            with self.subTest(role=role, entree=base):
                self.assertEqual(garde.decider(role, permutee, RL).autorise, reference.autorise)
                self.assertEqual(garde.decider(role, enrichie, RL).autorise, reference.autorise)

    def test_P_bash_et_powershell_meme_decision(self):
        """Invariant : pour toute commande générée, Bash et PowerShell reçoivent la même décision."""
        alea = commun.generateur()
        prefixes = ("libs/core/src", "libs/core/tests", "cmake", "conception", "libs", "apps/x/src", "tools",
                    "scenarios", "build/debug", "/tmp", f"{RL}/libs/core", "..")
        mots = ("cat", "ls", "echo", "rm", "-rf", "git", "python", "py", "x", "CMakeLists.txt", "vcpkg.json", "a.cmake")
        separateurs = (" ", " ; ", " | ", " && ", " > ", " < ", "(", ")", "'", "\"", "=", "`")
        for _ in range(commun.NB_CAS):
            morceaux = []
            for _ in range(alea.randint(1, 6)):
                if alea.random() < 0.5:
                    jeton = f"{alea.choice(prefixes)}/{sous_chemin(alea)}"
                    if alea.random() < 0.4:
                        jeton = jeton.replace("/", "\\")
                else:
                    jeton = alea.choice(mots)
                morceaux.append(jeton)
                morceaux.append(alea.choice(separateurs))
            commande = "".join(morceaux)
            for role in ("implementeur", "redacteur-tests"):
                with self.subTest(role=role, commande=commande):
                    bash = garde.decider(role, entree("Bash", {"command": commande}), RL)
                    powershell = garde.decider(role, entree("PowerShell", {"command": commande}), RL)
                    self.assertEqual(bash.autorise, powershell.autorise)


# ---------------------------------------------------------------------------
# Refus par défaut
# ---------------------------------------------------------------------------

CLES = ("tool_name", "tool_input", "cwd", "file_path", "notebook_path", "path", "command", "x", "")
OUTILS = ("Write", "Edit", "Read", "Grep", "Glob", "Bash", "PowerShell", "Monitor", "NotebookEdit", "WebSearch", "")


def valeur_json(alea, profondeur: int = 0):
    """Valeur JSON tirée au sort : scalaires, tableaux, objets imbriqués, avec ou sans tool_name et tool_input."""
    choix = alea.randrange(8 if profondeur < 3 else 5)
    if choix == 0:
        return None
    if choix == 1:
        return alea.choice((True, False))
    if choix == 2:
        return alea.choice((0, -1, 3, 2**70, 1.5, -0.0))
    if choix == 3:
        return alea.choice(OUTILS + ("libs/core/src/x.cpp", "/depot/biome/cmake", "C:\\x", "é测试", ""))
    if choix == 4:
        return alea.choice(("libs/core/tests/t.cpp", "rm -rf libs/core/tests", "..", "\\\\serveur\\x"))
    if choix == 5:
        return [valeur_json(alea, profondeur + 1) for _ in range(alea.randint(0, 3))]
    objet = {}
    if alea.random() < 0.6:
        objet["tool_name"] = alea.choice(OUTILS) if alea.random() < 0.7 else valeur_json(alea, profondeur + 1)
    if alea.random() < 0.6:
        objet["tool_input"] = valeur_json(alea, profondeur + 1)
    for _ in range(alea.randint(0, 3)):
        objet[alea.choice(CLES)] = valeur_json(alea, profondeur + 1)
    return objet


class InvariantsRefusParDefaut(unittest.TestCase):
    """``decider`` renvoie toujours une décision ; ``main`` renvoie 0 ou 2 sans rien écrire sur la sortie standard."""

    def test_P_decider_ne_leve_jamais(self):
        """Invariant : pour toute valeur JSON générée, decider renvoie une Decision sans lever."""
        alea = commun.generateur()
        for _ in range(commun.NB_CAS):
            valeur = valeur_json(alea)
            role = alea.choice(("implementeur", "redacteur-tests", "relecteur", ""))
            with self.subTest(role=role, valeur=valeur):
                decision = garde.decider(role, valeur, RL)
                self.assertIsInstance(decision, garde.Decision)
                if decision.autorise:
                    self.assertEqual(decision.message, "")
                else:
                    self.assertTrue(decision.message.startswith("BLOQUE"), decision.message)
                    self.assertNotIn("\n", decision.message.rstrip("\n"))

    def test_P_main_octets_quelconques(self):
        """Invariant : pour toute suite d'octets générée, main renvoie 0 ou 2, sans lever, sortie standard vide."""
        alea = commun.generateur()
        for i in range(commun.NB_CAS):
            if i % 2 == 0:
                donnees = bytes(alea.randrange(256) for _ in range(alea.randint(0, 64)))
            else:
                # Octets d'un JSON généré, éventuellement altérés.
                donnees = bytearray(json.dumps(valeur_json(alea), ensure_ascii=alea.random() < 0.5).encode("utf-8"))
                for _ in range(alea.randint(0, 2)):
                    if donnees:
                        donnees[alea.randrange(len(donnees))] = alea.randrange(256)
                donnees = bytes(donnees)
            role = alea.choice(("implementeur", "redacteur-tests"))
            with self.subTest(role=role, donnees=donnees):
                try:
                    appel = commun.appeler_main(garde, ["--role", role, "--racine", RL], donnees)
                except BaseException as exc:  # noqa: BLE001 - main ne doit jamais lever
                    self.fail(f"main a levé {type(exc).__name__} : {exc!r}")
                self.assertIn(appel.code, (0, 2))
                self.assertEqual(appel.sortie, b"")
                if appel.code == 2:
                    self.assertTrue(appel.message.startswith("BLOQUE"), appel.message)
                else:
                    self.assertEqual(appel.erreur, b"")


if __name__ == "__main__":
    unittest.main(verbosity=2)
