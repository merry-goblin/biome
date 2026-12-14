# SPDX-License-Identifier: MIT
"""Refus par défaut et robustesse de ``garde_chemins.py`` (T0.3, interface E, critères C18 et C22).

Toute entrée illisible, tout argument invalide et toute panne refusent
l'appel (code 2, ligne ``BLOQUE`` sur la sortie d'erreur), et rien n'est
jamais écrit sur la sortie standard. Les cas sont joués dans le processus des
tests et, pour ceux qui dépendent du processus (arguments, encodages, import),
comme de vrais processus.
"""

from __future__ import annotations

import json
import shutil
import unittest
from unittest import mock

import commun

garde = commun.importer("garde_chemins")
SCRIPT = commun.script("hooks/garde_chemins")
RL = commun.RACINE_FICTIVE
ROLES = ("implementeur", "redacteur-tests")
LECTURE_AUTORISEE = commun.entree_hook("Read", {"file_path": "README.md"})

#: Entrées illisibles (C18) : refusées pour les deux rôles.
ENTREES_ILLISIBLES = (
    ("non JSON", b"pas du JSON"),
    ("vide", b""),
    ("tableau JSON", b"[]"),
    ("tableau d'objets", json.dumps([{"tool_name": "Read", "tool_input": {"file_path": "README.md"}}]).encode()),
    ("nombre JSON", b"3"),
    ("chaîne JSON", b"\"Read\""),
    ("null", b"null"),
    ("objet sans tool_name", json.dumps({"tool_input": {"file_path": "README.md"}}).encode()),
    ("tool_name nombre", json.dumps({"tool_name": 42, "tool_input": {"file_path": "README.md"}}).encode()),
    ("tool_name null", json.dumps({"tool_name": None, "tool_input": {}}).encode()),
    ("tool_name liste", json.dumps({"tool_name": ["Write"], "tool_input": {"file_path": "x"}}).encode()),
    ("Write sans file_path", commun.entree_hook("Write", {"content": "x"})),
    ("Write file_path non textuel", commun.entree_hook("Write", {"file_path": 3})),
    ("Write sans tool_input", commun.entree_hook("Write")),
    ("Write tool_input chaîne", commun.entree_hook("Write", "conception/x.md")),
    ("Write tool_input liste", commun.entree_hook("Write", ["conception/x.md"])),
    ("Edit sans file_path", commun.entree_hook("Edit", {"old_string": "a", "new_string": "b"})),
    ("NotebookEdit sans notebook_path", commun.entree_hook("NotebookEdit", {"new_source": "x"})),
    ("Bash sans command", commun.entree_hook("Bash", {"description": "x"})),
    ("Bash command non textuelle", commun.entree_hook("Bash", {"command": ["ls"]})),
    ("PowerShell sans command", commun.entree_hook("PowerShell", {"description": "x"})),
    ("PowerShell command null", commun.entree_hook("PowerShell", {"command": None})),
)
#: Arguments invalides (C18), avec une entrée qui serait autorisée.
ARGUMENTS_INVALIDES = (
    ("rôle inconnu", ["--role", "relecteur"]),
    ("rôle vide", ["--role", ""]),
    ("--role absent", []),
    ("--role sans valeur", ["--role"]),
    ("option inconnue", ["--role", "implementeur", "--inconnue"]),
    ("argument positionnel", ["--role", "implementeur", "x"]),
    ("-h", ["-h"]),
    ("--help", ["--help"]),
    ("--help avec rôle", ["--role", "redacteur-tests", "--help"]),
)


def appeler(argv: list[str], entree: bytes) -> commun.Appel:
    try:
        return commun.appeler_main(garde, argv, entree)
    except BaseException as exc:  # noqa: BLE001 - main ne doit jamais lever
        raise AssertionError(f"main a levé {type(exc).__name__} : {exc!r}") from exc


class RefusParDefaut(unittest.TestCase):
    """C18 : entrée, outil ou arguments illisibles : refus ; outils non concernés : autorisés."""

    def verifier_refus(self, appel: commun.Appel) -> None:
        self.assertEqual(appel.code, 2, appel.message)
        self.assertEqual(appel.sortie, b"")
        self.assertTrue(appel.message.startswith("BLOQUE"), appel.message)

    def test_C18_entrees_illisibles(self):
        """C18 : entrée non JSON, tableau, sans tool_name, tool_name non textuel, champ manquant : 2 et BLOQUE."""
        for role in ROLES:
            for nom, entree in ENTREES_ILLISIBLES:
                with self.subTest(role=role, cas=nom):
                    self.verifier_refus(appeler(["--role", role, "--racine", RL], entree))

    def test_C18_champ_manquant_outil_concerne_par_role(self):
        """C18 : Read sans file_path textuel est refusé au rédacteur (outil concerné) ; l'implémenteur ne l'examine pas : 0."""
        appel = appeler(["--role", "redacteur-tests", "--racine", RL], commun.entree_hook("Read", {"offset": 1}))
        self.verifier_refus(appel)
        appel = appeler(["--role", "redacteur-tests", "--racine", RL],
                        commun.entree_hook("Read", {"file_path": None}))
        self.verifier_refus(appel)
        # Pour l'implémenteur, Read n'est pas un outil concerné : son entrée n'est pas examinée.
        appel = appeler(["--role", "implementeur", "--racine", RL], commun.entree_hook("Read", {"offset": 1}))
        self.assertEqual(appel.code, 0, appel.message)
        self.assertEqual(appel.sortie + appel.erreur, b"")

    def test_C18_arguments_invalides(self):
        """C18 : rôle inconnu, --role absent, option inconnue, -h, --help : 2 et BLOQUE, sans lever."""
        for nom, argv in ARGUMENTS_INVALIDES:
            with self.subTest(cas=nom):
                self.verifier_refus(appeler(argv, LECTURE_AUTORISEE))

    def test_C18_arguments_invalides_processus(self):
        """C18 : les mêmes arguments invalides, script lancé comme processus : code 2, BLOQUE, sortie standard vide."""
        for nom, argv in ARGUMENTS_INVALIDES:
            with self.subTest(cas=nom):
                res = commun.lancer_python(SCRIPT, *argv, entree=LECTURE_AUTORISEE)
                self.assertEqual(res.code, 2, res.resume())
                self.assertEqual(res.sortie_octets, b"", res.resume())
                self.assertTrue(res.erreur.startswith("BLOQUE"), res.resume())

    def test_C18_monitor_toujours_refuse(self):
        """C18 : Monitor, avec une entrée quelconque, pour chacun des deux rôles : 2."""
        entrees = (commun.entree_hook("Monitor", {"command": "ls"}), commun.entree_hook("Monitor", {}),
                   commun.entree_hook("Monitor"), commun.entree_hook("Monitor", "x"),
                   commun.entree_hook("Monitor", {"command": "cat README.md", "path": "conception"}))
        for role in ROLES:
            for entree in entrees:
                with self.subTest(role=role, entree=entree):
                    self.verifier_refus(appeler(["--role", role, "--racine", RL], entree))

    def test_C18_outil_non_concerne_et_ecriture_hors_depot(self):
        """C18 : outil non concerné (WebSearch) : 0 ; écriture hors du dépôt (/tmp/x.cpp) : 0 ; rien d'écrit."""
        for role in ROLES:
            for nom, entree in (("WebSearch", commun.entree_hook("WebSearch", {"query": "libs/core/src cmake"})),
                                ("Write /tmp/x.cpp", commun.entree_hook("Write", {"file_path": "/tmp/x.cpp", "content": "x"}))):
                with self.subTest(role=role, cas=nom):
                    appel = appeler(["--role", role, "--racine", RL], entree)
                    self.assertEqual(appel.code, 0, appel.message)
                    self.assertEqual(appel.sortie + appel.erreur, b"")

    def test_E_cles_inconnues_sans_effet(self):
        """Interface E : les champs fournis par Claude Code (session_id, agent_type…) et le cwd absent sont sans effet."""
        entree = commun.entree_hook("Write", {"file_path": "conception/x.md", "content": "x"}, cwd=None,
                                    transcript_path="/x", agent_type="implementeur", agent_id="a1",
                                    permission_mode="default", tool_use_id="t1")
        appel = appeler(["--role", "implementeur", "--racine", RL], entree)
        self.assertEqual(appel.code, 0, appel.message)
        entree = commun.entree_hook("Write", {"file_path": "cmake/x.cmake", "content": "x"}, agent_type="autre")
        self.verifier_refus(appeler(["--role", "implementeur", "--racine", RL], entree))


class PanneEtEncodage(unittest.TestCase):
    """C22 : refus en cas de panne ; encodage UTF-8 forcé."""

    def test_C22a_exception_dans_decider(self):
        """C22 (a) : decider qui lève une exception : main renvoie 2, ligne BLOQUE, sans lever."""
        for erreur in (RuntimeError("panne"), KeyError("x"), RecursionError()):
            with self.subTest(erreur=type(erreur).__name__):
                with mock.patch.object(garde, "decider", side_effect=erreur):
                    appel = appeler(["--role", "implementeur", "--racine", RL], LECTURE_AUTORISEE)
                self.assertEqual(appel.code, 2, appel.message)
                self.assertEqual(appel.sortie, b"")
                self.assertTrue(appel.message.startswith("BLOQUE"), appel.message)

    def test_C22b_script_seul_sans_check_porte2(self):
        """C22 (b) : script copié seul (check_porte2 inatteignable), entrée autorisée ailleurs : 2 et BLOQUE."""
        # Contrôle : avec check_porte2 atteignable, la même entrée est autorisée.
        res = commun.lancer_python(SCRIPT, "--role", "implementeur", "--racine", RL, entree=LECTURE_AUTORISEE)
        self.assertEqual(res.code, 0, "contrôle : la lecture de README.md doit être autorisée\n" + res.resume())
        dossier = commun.dossier_neuf("garde_refus", "seul", "hooks")
        copie = dossier / "garde_chemins.py"
        shutil.copyfile(SCRIPT, copie)
        env = commun.environnement(retirer=("PYTHONPATH", "PYTHONHOME", "PYTHONSTARTUP"))
        for role in ROLES:
            with self.subTest(role=role):
                res = commun.lancer_python(copie, "--role", role, "--racine", RL, entree=LECTURE_AUTORISEE,
                                           cwd=dossier, env=env)
                self.assertEqual(res.code, 2, res.resume())
                self.assertEqual(res.sortie_octets, b"", res.resume())
                self.assertTrue(res.erreur.startswith("BLOQUE"), res.resume())

    def test_C22c_entree_pas_utf8(self):
        """C22 (c) : entrée qui n'est pas de l'UTF-8 valide : 2 (dans le processus et comme processus)."""
        entrees = (
            b'{"tool_name": "Read", "tool_input": {"file_path": "README\xff.md"}}',
            b'{"tool_name": "Read", "tool_input": {"file_path": "conception/donn\xe9es.md"}}',
            b"\xc3\x28",
        )
        for entree in entrees:
            with self.subTest(entree=entree, mode="fonction"):
                appel = appeler(["--role", "implementeur", "--racine", RL], entree)
                self.assertEqual(appel.code, 2, appel.message)
                self.assertEqual(appel.sortie, b"")
                self.assertTrue(appel.message.startswith("BLOQUE"), appel.message)
            with self.subTest(entree=entree, mode="processus"):
                res = commun.lancer_python(SCRIPT, "--role", "redacteur-tests", "--racine", RL, entree=entree)
                self.assertEqual(res.code, 2, res.resume())
                self.assertEqual(res.sortie_octets, b"", res.resume())

    def test_C22d_encodage_force_utf8(self):
        """C22 (d) : avec PYTHONIOENCODING=cp1252 et PYTHONUTF8=0, chemins accentués et chinois traités en UTF-8."""
        env = commun.environnement({"PYTHONIOENCODING": "cp1252", "PYTHONUTF8": "0"})
        gele = "libs/core/tests/données_测试.cpp"
        libre = "conception/données_测试.md"

        def entree(chemin: str, echappee: bool) -> bytes:
            objet = {"tool_name": "Write", "tool_input": {"file_path": chemin, "content": "é"}}
            return json.dumps(objet, ensure_ascii=echappee).encode("utf-8")

        for echappee in (False, True):
            with self.subTest(chemin=gele, echappee=echappee):
                donnees = entree(gele, echappee)
                if echappee:
                    self.assertIn(b"\\u", donnees)
                else:
                    self.assertIn("测试".encode("utf-8"), donnees)
                res = commun.lancer_python(SCRIPT, "--role", "implementeur", "--racine", RL, entree=donnees, env=env)
                self.assertEqual(res.code, 2, res.resume())
                self.assertEqual(res.sortie_octets, b"", res.resume())
                self.assertIn(gele, res.erreur_octets.decode("utf-8"), res.resume())
                self.assertTrue(res.erreur.startswith("BLOQUE"), res.resume())
            with self.subTest(chemin=libre, echappee=echappee):
                res = commun.lancer_python(SCRIPT, "--role", "implementeur", "--racine", RL,
                                           entree=entree(libre, echappee), env=env)
                self.assertEqual(res.code, 0, res.resume())
                self.assertEqual(res.sortie_octets, b"", res.resume())


class FonctionsDeChemin(unittest.TestCase):
    """``racine_par_defaut`` et ``chemin_dans_depot`` (docstrings de l'interface E)."""

    def test_E_racine_par_defaut(self):
        """Interface E : la racine par défaut est deux dossiers au-dessus du script, c'est-à-dire le dépôt."""
        self.assertEqual(commun.Path(garde.racine_par_defaut()).resolve(), commun.RACINE)

    def test_E_chemin_dans_depot(self):
        """Interface E : chemin absolu ou relatif ramené à la racine, Linux et Windows, hors dépôt : None."""
        rw = commun.RACINE_FICTIVE_WINDOWS
        cas = (
            (("/depot/biome/libs/core/tests/x.cpp", RL, None), "libs/core/tests/x.cpp"),
            (("/depot/biome", RL, None), ""),
            (("/DEPOT/Biome/cmake/a.cmake", RL, None), "cmake/a.cmake"),
            (("/tmp/x", RL, None), None),
            (("C:\\depot\\biome\\cmake\\a.cmake", rw, None), "cmake/a.cmake"),
            (("c:/DEPOT/biome/cmake/a.cmake", rw, None), "cmake/a.cmake"),
            (("D:\\depot\\biome\\cmake\\a.cmake", rw, None), None),
            (("\\\\serveur\\partage\\x", rw, None), None),
            (("tests/t.cpp", RL, "/depot/biome/libs/core"), "libs/core/tests/t.cpp"),
            (("tests\\t.cpp", rw, "C:\\depot\\biome\\libs\\core"), "libs/core/tests/t.cpp"),
            (("x.cpp", RL, "/ailleurs"), None),
            (("libs/core/x.cpp", RL, None), "libs/core/x.cpp"),
            (("../x", RL, None), None),
            (("libs/../..", RL, None), None),
            (("libs\\core\\..\\x", RL, None), "libs/x"),
            (("./Libs/Core", RL, None), "Libs/Core"),
        )
        for (chemin, racine, cwd), attendu in cas:
            with self.subTest(chemin=chemin, racine=racine, cwd=cwd):
                self.assertEqual(garde.chemin_dans_depot(chemin, racine, cwd), attendu)


if __name__ == "__main__":
    unittest.main(verbosity=2)
