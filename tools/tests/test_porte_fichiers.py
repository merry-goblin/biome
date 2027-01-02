# SPDX-License-Identifier: MIT
"""Contrôle des fichiers gelés depuis la porte : ``check_gate.py files`` et ``commit``
(T0.3, interfaces D et H, critères C10, C11, C12, C14, invariants de ``check_files`` ;
T1.1, critère C4 : tests ``test_C4_T11_…`` ; T1.3, critères C13 et C14 : classe
``MalformedArguments``).

Chaque test construit un dépôt git sous le dossier de travail : branche
``main`` avec un état initial, branche de tranche ``tranche/T9.1-essai``,
commit de la porte, puis commit qui inscrit ``porte2_commit`` dans la fiche
``conception/07 Tranches/T9.1 - Essai.md``. Le script est lancé comme un
processus, avec l'interpréteur des tests.
"""

from __future__ import annotations

import re
import unittest

import common

gate_tool = common.import_tool("check_gate")
SCRIPT = common.script("check_gate")

BRANCH = "tranche/T9.1-essai"
NOTE = "conception/07 Tranches/T9.1 - Essai.md"

INITIAL_STATE = {
    "CMakeLists.txt": "# SPDX-License-Identifier: MIT\nproject(essai)\n",
    "CMakePresets.json": "{\"version\": 6}\n",
    "vcpkg.json": "{\"name\": \"essai\"}\n",
    "cmake/Module.cmake": "# module\n",
    "cmake/Autre.cmake": "# autre module\n",
    "libs/core/CMakeLists.txt": "alife_add_brick(core LAYER 0)\n",
    "libs/core/src/version.cpp": "// source\n",
    "libs/core/include/alife/core/version.hpp": "// en-tête public\n",
    "libs/core/tests/test_version.cpp": "// test\n",
    "libs/core/tests/test_autre.cpp": "// autre test\n",
    "scenarios/p0/particles.toml": "[scenario]\n",
    "tools/outil.py": "# outil\n",
    "tools/tests/test_x.py": "# test d'outil\n",
    "README.md": "# Essai\n",
}


def note_text(commit: str = "", exemptions: str = "") -> str:
    """Fiche de tranche ; ``exemptions`` est le texte YAML qui suit ``porte2_exceptions:``."""
    return (
        "---\n"
        "tags: [tranche]\n"
        "tranche: T9.1\n"
        f"porte2_commit: {commit}\n"
        f"porte2_exceptions:{exemptions}\n"
        "porte3:\n"
        "---\n"
        "# T9.1 — Essai\n"
    )


def block_exemptions(*patterns: str) -> str:
    return "".join(f"\n  - {m}" for m in patterns)


def inline_exemptions(*patterns: str) -> str:
    return " [" + ", ".join(f'"{m}"' for m in patterns) + "]"


class GatedRepository:
    """Dépôt de test arrivé juste après le commit qui inscrit la porte dans la fiche."""

    def __init__(self, name: str, exemptions: str = "", register: bool = True, short_commit: bool = False) -> None:
        self.repository = common.GitRepository(common.fresh_directory("porte_fichiers", name))
        self.repository.write_files(INITIAL_STATE)
        self.initial = self.repository.commit("état initial")
        self.repository.switch(BRANCH, create=True)
        self.repository.write_files({NOTE: note_text("", exemptions)})
        self.gate = self.repository.commit("tests validés (porte)")
        if register:
            value = self.gate[:10] if short_commit else self.gate
            self.repository.write_files({NOTE: note_text(value, exemptions)})
            self.repository.commit("porte inscrite dans la fiche")

    @property
    def directory(self):
        return self.repository.directory

    def change(self, files: dict[str, str] | None = None, to_remove: tuple[str, ...] = ()) -> str:
        if files:
            self.repository.write_files(files)
        for relative_path in to_remove:
            self.repository.remove_file(relative_path)
        return self.repository.commit("changement après la porte")

    def run(self, *args: str, cwd=None) -> common.Result:
        return common.run_python(SCRIPT, *args, cwd=cwd or self.directory)

    def files(self, *args: str) -> common.Result:
        return self.run("files", "--repository", str(self.directory), *args)


def violations(res: common.Result) -> list[tuple[str, str]]:
    """Lignes ``VIOLATION <statut> <chemin>`` de la sortie, dans l'ordre."""
    result = []
    for line in res.output.splitlines():
        if line.startswith("VIOLATION "):
            _, status, path = line.rstrip("\r").split(" ", 2)
            result.append((status, path))
    return result


def output_lines(res: common.Result) -> list[str]:
    return [line.rstrip("\r") for line in res.output.splitlines() if line.strip()]


class FrozenFilesDetected(unittest.TestCase):
    """C10 : tout changement d'un fichier gelé après la porte est détecté."""

    CHANGES = (
        ("test modifié", {"libs/core/tests/test_version.cpp": "// test affaibli\n"}, (), [("M", "libs/core/tests/test_version.cpp")]),
        ("test ajouté", {"libs/core/tests/test_nouveau.cpp": "// nouveau\n"}, (), [("A", "libs/core/tests/test_nouveau.cpp")]),
        ("test supprimé", None, ("libs/core/tests/test_autre.cpp",), [("D", "libs/core/tests/test_autre.cpp")]),
        ("CMakeLists.txt modifié", {"libs/core/CMakeLists.txt": "# vide\n"}, (), [("M", "libs/core/CMakeLists.txt")]),
        (".cmake modifié", {"cmake/Module.cmake": "# changé\n"}, (), [("M", "cmake/Module.cmake")]),
        ("CMakePresets.json modifié", {"CMakePresets.json": "{}\n"}, (), [("M", "CMakePresets.json")]),
        ("vcpkg.json modifié", {"vcpkg.json": "{}\n"}, (), [("M", "vcpkg.json")]),
        ("scénario modifié", {"scenarios/p0/particles.toml": "[autre]\n"}, (), [("M", "scenarios/p0/particles.toml")]),
        ("script de contrôle modifié", {"tools/outil.py": "# changé\n"}, (), [("M", "tools/outil.py")]),
    )

    def test_C10_chaque_changement_seul(self):
        """C10 : modifier, ajouter, supprimer un test, modifier CMakeLists.txt, .cmake, presets, vcpkg.json : code 1, chemin cité."""
        for i, (name, files, removed, expected) in enumerate(self.CHANGES):
            with self.subTest(changement=name):
                gated = GatedRepository(f"c10_{i}")
                gated.change(files, removed)
                res = gated.files()
                self.assertEqual(res.code, 1, res.summary())
                self.assertEqual(violations(res), expected, res.summary())

    def test_C10_renommage_d_un_test(self):
        """C10 : renommer un fichier de test : une suppression et un ajout, code 1."""
        gated = GatedRepository("c10_renommage")
        gated.repository.git("mv", "libs/core/tests/test_autre.cpp", "libs/core/tests/test_renomme.cpp")
        gated.repository.commit("renommage")
        res = gated.files()
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(violations(res), [("D", "libs/core/tests/test_autre.cpp"),
                                           ("A", "libs/core/tests/test_renomme.cpp")], res.summary())

    def test_C10_tous_les_changements_ensemble_tries(self):
        """C10 : tous les changements ensemble : chaque chemin cité, lignes triées par chemin."""
        gated = GatedRepository("c10_ensemble")
        all_expected: list[tuple[str, str]] = []
        for _, files, removed, expected in self.CHANGES:
            if files:
                gated.repository.write_files(files)
            for relative_path in removed:
                gated.repository.remove_file(relative_path)
            all_expected.extend(expected)
        gated.repository.write_files({"libs/core/src/version.cpp": "// libre\n"})
        gated.repository.commit("plusieurs changements")
        res = gated.files()
        self.assertEqual(res.code, 1, res.summary())
        found = violations(res)
        self.assertEqual(sorted(found), sorted(all_expected), res.summary())
        self.assertEqual([c for _, c in found], sorted(c for _, c in found), "lignes non triées par chemin")

    def test_C10_chemin_accentue_avec_espaces(self):
        """Interface D : un chemin accentué ou avec espaces est cité tel quel (UTF-8, sans guillemets)."""
        gated = GatedRepository("c10_accents")
        path = "libs/core/tests/test données été.cpp"
        gated.change({path: "// test\n"})
        res = gated.files()
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(violations(res), [("A", path)], res.summary())

    def test_C10_plusieurs_commits_apres_la_porte(self):
        """Interface D : on compare l'état de la porte à celui de la cible, quel que soit le nombre de commits."""
        gated = GatedRepository("c10_commits")
        gated.change({"README.md": "# un\n"})
        gated.change({"cmake/Autre.cmake": "# changé\n"})
        gated.change({"README.md": "# deux\n"})
        res = gated.files()
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(violations(res), [("M", "cmake/Autre.cmake")], res.summary())


class WhatStaysUnfrozen(unittest.TestCase):
    """C11 : les changements hors du périmètre gelé passent."""

    def check_ok(self, gated: GatedRepository) -> None:
        res = gated.files()
        self.assertEqual(res.code, 0, res.summary())
        self.assertEqual(violations(res), [], res.summary())
        self.assertTrue(any(line.startswith("OK") for line in output_lines(res)), res.summary())

    def test_C11_changements_libres(self):
        """C11 : modifier src/, un en-tête public, la fiche, ajouter un rapport de scénarios : code 0, ligne OK."""
        cases = (
            ("src", lambda gated: {"libs/core/src/version.cpp": "// changé\n"}),
            ("en-tête public", lambda gated: {"libs/core/include/alife/core/version.hpp": "// changé\n"}),
            ("fiche", lambda gated: {NOTE: note_text(gated.gate) + "\n## 3. Implémentation\n"}),
            ("rapport", lambda gated: {"scenarios/rapports/p0-2026-12-20.md": "# rapport\n"}),
        )
        for i, (name, files) in enumerate(cases):
            with self.subTest(changement=name):
                gated = GatedRepository(f"c11_{i}")
                gated.change(files(gated))
                self.check_ok(gated)

    def test_C11_test_modifie_puis_restaure(self):
        """C11 : modifier puis restaurer à l'identique un fichier de test : code 0 (on compare des états)."""
        gated = GatedRepository("c11_restaure")
        gated.change({"libs/core/tests/test_version.cpp": "// affaibli\n"})
        gated.change({"libs/core/tests/test_version.cpp": INITIAL_STATE["libs/core/tests/test_version.cpp"]})
        self.check_ok(gated)

    def test_C11_aucun_changement(self):
        """C11 : aucun commit après l'inscription de la porte : code 0."""
        self.check_ok(GatedRepository("c11_rien"))


class Exemptions(unittest.TestCase):
    """C12 : exceptions déclarées dans la fiche au commit de la porte (interface H)."""

    def test_C12_exception_a_la_porte_bloc(self):
        """C12 : fichier gelé couvert par porte2_exceptions (liste en bloc) dans la fiche à la porte : code 0."""
        gated = GatedRepository("c12_bloc", block_exemptions("cmake/Module.cmake", "CMakeLists.txt"))
        gated.change({"cmake/Module.cmake": "# changé\n", "CMakeLists.txt": "# changé\n"})
        res = gated.files()
        self.assertEqual(res.code, 0, res.summary())
        self.assertEqual(violations(res), [])

    def test_C12_exception_a_la_porte_en_ligne_avec_motif(self):
        """Interface H : liste en ligne, motif entre guillemets : couvre les fichiers qu'il désigne, pas les autres."""
        gated = GatedRepository("c12_ligne", inline_exemptions("cmake/*.cmake", "tools/outil.py"))
        gated.change({"cmake/Module.cmake": "# changé\n", "cmake/Autre.cmake": "# changé\n",
                      "tools/outil.py": "# changé\n", "vcpkg.json": "{}\n"})
        res = gated.files()
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(violations(res), [("M", "vcpkg.json")], res.summary())

    def test_C12_exception_ajoutee_apres_la_porte(self):
        """C12 : la même exception ajoutée à la fiche après la porte est sans effet : code 1."""
        gated = GatedRepository("c12_apres")
        gated.change({NOTE: note_text(gated.gate, block_exemptions("cmake/Module.cmake")),
                      "cmake/Module.cmake": "# changé\n"})
        res = gated.files()
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(violations(res), [("M", "cmake/Module.cmake")], res.summary())

    def test_C12_exception_sur_un_test_sans_effet(self):
        """C12 : une exception qui vise un fichier de test est sans effet : code 1."""
        cases = (
            ("test de brique", block_exemptions("libs/core/tests/test_version.cpp"),
             {"libs/core/tests/test_version.cpp": "// affaibli\n"}, [("M", "libs/core/tests/test_version.cpp")]),
            ("test d'outil", block_exemptions("tools/**"),
             {"tools/tests/test_x.py": "# affaibli\n", "tools/outil.py": "# changé\n"}, [("M", "tools/tests/test_x.py")]),
            ("motif large", inline_exemptions("**"),
             {"libs/core/tests/test_autre.cpp": "// affaibli\n", "cmake/Module.cmake": "# changé\n"},
             [("M", "libs/core/tests/test_autre.cpp")]),
        )
        for i, (name, exemptions, files, expected) in enumerate(cases):
            with self.subTest(case=name):
                gated = GatedRepository(f"c12_test_{i}", exemptions)
                gated.change(files)
                res = gated.files()
                self.assertEqual(res.code, 1, res.summary())
                self.assertEqual(violations(res), expected, res.summary())


class EdgeCases(unittest.TestCase):
    """C14 : cas limites du contrôle, sous-commande ``commit``, arguments."""

    def test_C14_branche_hors_tranche(self):
        """C14 : branche hors tranche : code 0 et SANS OBJET ; commit n'écrit rien."""
        gated = GatedRepository("c14_hors_tranche")
        gated.repository.switch("main")
        res = gated.files()
        self.assertEqual(res.code, 0, res.summary())
        self.assertTrue(output_lines(res) and output_lines(res)[0].startswith("SANS OBJET"), res.summary())
        res = gated.run("commit", "--repository", str(gated.directory))
        self.assertEqual(res.code, 0, res.summary())
        self.assertEqual(res.output.strip(), "", res.summary())
        for branch in ("main", "exploration/E1-essai", "tranches/T1.3-essai"):
            with self.subTest(branch=branch):
                res = gated.files("--branch", branch)
                self.assertEqual(res.code, 0, res.summary())
                self.assertTrue(output_lines(res) and output_lines(res)[0].startswith("SANS OBJET"), res.summary())

    def test_C4_T11_nom_de_branche_vide(self):
        """T1.1, C4 : --branch vide ou fait de blancs : code 2, une ligne ERREUR qui cite --branch, rien sur la sortie
        standard ; même si la branche courante, elle, est une branche de tranche."""
        gated = GatedRepository("c4_t11_vide")
        for subcommand in ("files", "commit"):
            for branch in ("", " ", " \t "):
                with self.subTest(subcommand=subcommand, branch=branch):
                    res = gated.run(subcommand, "--repository", str(gated.directory), "--branch", branch)
                    self.assertEqual(res.code, 2, res.summary())
                    self.assertEqual(res.output_bytes, b"", res.summary())
                    self.assertRegex(res.error_output, r"\AERREUR [^\r\n]*--branch[^\r\n]*\r?\n\Z", res.summary())

    def test_C4_T11_branche_nommee_hors_tranche(self):
        """T1.1, C4 : docs/x et main restent hors tranche : code 0 ; files écrit SANS OBJET, commit rien."""
        gated = GatedRepository("c4_t11_hors_tranche")
        for branch in ("docs/x", "main"):
            with self.subTest(branch=branch):
                res = gated.files("--branch", branch)
                self.assertEqual(res.code, 0, res.summary())
                self.assertTrue(res.output.startswith("SANS OBJET"), res.summary())
                res = gated.run("commit", "--repository", str(gated.directory), "--branch", branch)
                self.assertEqual((res.code, res.output_bytes), (0, b""), res.summary())

    def test_C14_porte_absente_de_la_fiche(self):
        """C14 : branche de tranche dont la fiche n'a pas de porte2_commit (vide ou absent) : code 1, ECHEC."""
        gated = GatedRepository("c14_vide", register=False)
        res = gated.files()
        self.assertEqual(res.code, 1, res.summary())
        self.assertTrue(any(line.startswith("ECHEC") for line in output_lines(res)), res.summary())
        gated.change({NOTE: "---\ntags: [tranche]\ntranche: T9.1\n---\n# T9.1\n"})
        res = gated.files()
        self.assertEqual(res.code, 1, res.summary())
        self.assertTrue(any(line.startswith("ECHEC") for line in output_lines(res)), res.summary())
        res = gated.run("commit", "--repository", str(gated.directory))
        self.assertEqual(res.code, 1, res.summary())

    def test_C14_porte_non_ancetre_de_la_cible(self):
        """C14 : commit de la porte qui n'est pas un ancêtre de la cible : code 1, ECHEC."""
        gated = GatedRepository("c14_non_ancetre", register=False)
        gated.repository.switch("main")
        gated.repository.write_files({"README.md": "# ailleurs\n"})
        elsewhere = gated.repository.commit("commit hors de la branche")
        gated.repository.switch(BRANCH)
        gated.change({NOTE: note_text(elsewhere)})
        for subcommand in ("files", "commit"):
            with self.subTest(subcommand=subcommand):
                res = gated.run(subcommand, "--repository", str(gated.directory))
                self.assertEqual(res.code, 1, res.summary())
                self.assertTrue(any(line.startswith("ECHEC") for line in output_lines(res)), res.summary())

    def test_C14_commit_inconnu(self):
        """C14 : porte2_commit qui ne désigne aucun commit, ou cible inconnue : code 2, ERREUR sur la sortie d'erreur."""
        gated = GatedRepository("c14_inconnu", register=False)
        gated.change({NOTE: note_text("deadbeef" * 5)})
        res = gated.files()
        self.assertEqual(res.code, 2, res.summary())
        self.assertTrue(res.error_output.lstrip().startswith("ERREUR"), res.summary())
        other_gated = GatedRepository("c14_cible_inconnue")
        res = other_gated.files("--head", "revision-inexistante")
        self.assertEqual(res.code, 2, res.summary())
        self.assertTrue(res.error_output.lstrip().startswith("ERREUR"), res.summary())

    def test_C14_fiche_introuvable_ou_ambigue(self):
        """C14 : fiche introuvable (branche sans fiche, --note inexistante) ou ambiguë : code 2, ERREUR."""
        gated = GatedRepository("c14_fiche")
        cases = (("branche sans fiche", ("--branch", "tranche/T9.9-inconnue")),
                 ("--note inexistante", ("--note", "conception/07 Tranches/T9.9 - Absente.md")))
        for name, args in cases:
            with self.subTest(case=name):
                res = gated.files(*args)
                self.assertEqual(res.code, 2, res.summary())
                self.assertTrue(res.error_output.lstrip().startswith("ERREUR"), res.summary())
        gated.change({"conception/07 Tranches/T9.1 - Doublon.md": note_text(gated.gate)})
        with self.subTest(case="fiche ambiguë"):
            res = gated.files()
            self.assertEqual(res.code, 2, res.summary())
            self.assertTrue(res.error_output.lstrip().startswith("ERREUR"), res.summary())

    def test_C14_commit_ecrit_le_hash_complet_seul(self):
        """C14 : commit écrit le hash complet de la porte, seul, même si la fiche donne un hash court."""
        gated = GatedRepository("c14_commit", short_commit=True)
        res = gated.run("commit", "--repository", str(gated.directory))
        self.assertEqual(res.code, 0, res.summary())
        self.assertEqual(res.output.split(), [gated.gate], res.summary())
        self.assertRegex(gated.gate, r"^[0-9a-f]{40}$")

    def test_D_fiche_branche_et_cible_explicites(self):
        """Interface D : --note, --branch et --head désignent la fiche et la révision contrôlée."""
        gated = GatedRepository("d_explicite")
        head = gated.change({"libs/core/tests/test_version.cpp": "// affaibli\n"})
        gated.repository.switch("main")
        expected = [("M", "libs/core/tests/test_version.cpp")]
        for name, args in (("--note", ("--note", NOTE, "--head", BRANCH)),
                           ("--branch", ("--branch", BRANCH, "--head", head)),
                           ("refs/heads/", ("--branch", "refs/heads/" + BRANCH, "--head", head[:12]))):
            with self.subTest(option=name):
                res = gated.files(*args)
                self.assertEqual(res.code, 1, res.summary())
                self.assertEqual(violations(res), expected, res.summary())
        with self.subTest(option="commit avec --branch"):
            res = gated.run("commit", "--repository", str(gated.directory), "--branch", BRANCH, "--head", head)
            self.assertEqual(res.code, 0, res.summary())
            self.assertEqual(res.output.split(), [gated.gate])

    def test_D_cible_anterieure_aux_changements(self):
        """Interface D : la cible est la révision contrôlée ; l'arbre de travail et HEAD n'en font pas partie."""
        gated = GatedRepository("d_cible")
        before = gated.repository.hash("HEAD")
        gated.change({"vcpkg.json": "{}\n"})
        gated.repository.write_files({"cmake/Module.cmake": "# non committé\n"})
        res = gated.files("--head", before)
        self.assertEqual(res.code, 0, res.summary())
        res = gated.files()
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(violations(res), [("M", "vcpkg.json")], res.summary())

    def test_D_depot_par_defaut_dossier_courant(self):
        """Interface D : sans --repository, le dépôt est le dossier courant."""
        gated = GatedRepository("d_courant")
        gated.change({"cmake/Module.cmake": "# changé\n"})
        res = gated.run("files", cwd=gated.directory)
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(violations(res), [("M", "cmake/Module.cmake")], res.summary())

    def test_D_erreurs_d_usage_et_d_environnement(self):
        """Interface D : arguments invalides, dossier qui n'est pas un dépôt, git absent : code 2, ERREUR."""
        gated = GatedRepository("d_erreurs")
        not_a_repository = common.fresh_directory("porte_fichiers", "pas_un_depot")
        cases = (
            ("sans sous-commande", ()),
            ("sous-commande inconnue", ("inconnue",)),
            ("--note et --branch ensemble", ("files", "--repository", str(gated.directory), "--note", NOTE,
                                               "--branch", BRANCH)),
            ("option inconnue", ("files", "--repository", str(gated.directory), "--inconnue")),
            ("pas un dépôt git", ("files", "--repository", str(not_a_repository), "--branch", BRANCH)),
        )
        # git ne cherche pas de dépôt au-dessus du dossier de travail (qui est dans le build du dépôt Biome).
        env = common.environment({"GIT_CEILING_DIRECTORIES": str(not_a_repository.parent)})
        for name, args in cases:
            with self.subTest(case=name):
                res = common.run_python(SCRIPT, *args, cwd=gated.directory, env=env)
                self.assertEqual(res.code, 2, res.summary())
                self.assertIn("ERREUR", res.error_output, res.summary())
        with self.subTest(case="git absent"):
            empty = common.fresh_directory("porte_fichiers", "path_vide")
            env = common.environment({"PATH": str(empty)})
            res = common.run_python(SCRIPT, "files", "--repository", str(gated.directory), env=env)
            self.assertEqual(res.code, 2, res.summary())
            self.assertIn("ERREUR", res.error_output, res.summary())


class MalformedArguments(unittest.TestCase):
    """T1.3, C13 et C14 : un nom de branche ou une fiche mal écrits sont des erreurs, jamais « hors tranche »."""

    #: Ils commencent par ``tranche/``, sans suivre ``tranche/T<palier>.<n>-<nom>``.
    MALFORMED_BRANCHES = ("tranche/T1.1", "tranche/sans-identifiant", "tranche/T0.3-", "Tranche/T1.1-x",
                          "TRANCHE/T1.1-x", "refs/heads/tranche/T1.1", "refs/heads/Tranche/T1.1-x", "tranche/")

    def check_rejected(self, res: common.Result, *cited: str) -> None:
        """Code 2, rien sur la sortie standard, une seule ligne ``ERREUR`` qui cite ces textes."""
        self.assertEqual(res.code, 2, res.summary())
        self.assertEqual(res.output_bytes, b"", res.summary())
        self.assertRegex(res.error_output, r"\AERREUR [^\r\n]*\r?\n\Z", res.summary())
        for text in cited:
            self.assertIn(text, res.error_output, res.summary())

    def check_branch_rejected(self, res: common.Result, branch: str) -> None:
        """De même ; l'erreur cite ce nom, et la forme attendue, avec ses champs entre chevrons."""
        self.check_rejected(res, branch)
        self.assertRegex(res.error_output, r"tranche/T<\w+>\.<\w+>-<\w+>", res.summary())

    def test_C13_T13_branche_mal_nommee(self):
        """C13 : --branch mal formé : l'erreur cite le nom et la forme attendue, pour files et pour commit ; même si la
        branche courante, elle, est une vraie branche de tranche."""
        gated = GatedRepository("c13_t13_option")
        for subcommand in ("files", "commit"):
            for branch in self.MALFORMED_BRANCHES:
                with self.subTest(subcommand=subcommand, branch=branch):
                    self.check_branch_rejected(
                        gated.run(subcommand, "--repository", str(gated.directory), "--branch", branch), branch)

    def test_C13_T13_branche_courante_mal_nommee(self):
        """C13 : de même quand le nom est celui de la branche courante."""
        gated = GatedRepository("c13_t13_courante")
        for branch in ("tranche/T9.1", "tranche/essai"):
            gated.repository.switch(branch, create=True)
            for subcommand in ("files", "commit"):
                with self.subTest(subcommand=subcommand, branch=branch):
                    self.check_branch_rejected(gated.run(subcommand, "--repository", str(gated.directory)), branch)

    def test_C13_T13_autres_branches(self):
        """C13 : ce qui ne commence pas par tranche/ reste hors tranche, code 0 ; une branche bien nommée est toujours
        contrôlée."""
        gated = GatedRepository("c13_t13_autres")
        for branch in ("tranches/T1.3-x", "docs/x", "main", "docs/tranche/T1.1", "tranche"):
            with self.subTest(branch=branch):
                res = gated.files("--branch", branch)
                self.assertEqual((res.code, res.error_bytes), (0, b""), res.summary())
                self.assertTrue(res.output.startswith("SANS OBJET"), res.summary())
                res = gated.run("commit", "--repository", str(gated.directory), "--branch", branch)
                self.assertEqual((res.code, res.output_bytes), (0, b""), res.summary())
        res = gated.files("--branch", BRANCH)
        self.assertEqual(res.code, 0, res.summary())
        self.assertTrue(res.output.startswith("OK"), res.summary())

    def test_C14_T13_fiche_vide(self):
        """C14 : --note vide, fait de blancs, ou qui désigne la racine du dépôt : l'erreur cite --note, pour files et
        pour commit."""
        gated = GatedRepository("c14_t13")
        for subcommand in ("files", "commit"):
            for note in ("", " ", " \t ", ".", "./", "conception/.."):
                with self.subTest(subcommand=subcommand, note=note):
                    self.check_rejected(
                        gated.run(subcommand, "--repository", str(gated.directory), "--note", note), "--note")


class PureFunctions(unittest.TestCase):
    """Fonctions pures de lecture des fiches et de décision (docstrings de l'interface D)."""

    def test_D_identifiant_tranche(self):
        """Interface D : identifiant de tranche extrait du nom de branche, None pour une autre branche."""
        cases = {
            "tranche/T0.3-garde-fous": "T0.3",
            "refs/heads/tranche/T0.3-garde-fous": "T0.3",
            "tranche/T12.10-x": "T12.10",
            "main": None,
            "": None,
            "exploration/E1-x": None,
            "tranche/sans-identifiant": None,
            "tranche/T0.3-": None,
            "tranche/T0-x": None,
            "tranche/T0.3": None,
            "tranches/T0.3-x": None,
        }
        for branch, expected in cases.items():
            with self.subTest(branch=branch):
                self.assertEqual(gate_tool.slice_id(branch), expected)

    def test_D_lire_champ(self):
        """Interface D : champ simple de l'en-tête ; "" s'il est vide, None s'il manque ou sans en-tête."""
        note = "---\ntranche: T0.3\nporte2_commit: \"abc123\"\nvide:\nblancs:   \n---\n# Titre\napres: x\n"
        self.assertEqual(gate_tool.read_field(note, "tranche"), "T0.3")
        self.assertEqual(gate_tool.read_field(note, "porte2_commit"), "abc123")
        self.assertEqual(gate_tool.read_field(note, "vide"), "")
        self.assertEqual(gate_tool.read_field(note, "blancs"), "")
        self.assertIsNone(gate_tool.read_field(note, "absent"))
        self.assertIsNone(gate_tool.read_field(note, "apres"))
        self.assertIsNone(gate_tool.read_field("# Titre\nporte2_commit: abc\n", "porte2_commit"))

    def test_H_lire_liste(self):
        """Interface H : liste en ligne ou en bloc, guillemets retirés, champ vide ou absent : liste vide."""
        t03_front_matter = (
            "---\ntags: [tranche]\nporte2_commit:\nporte2_exceptions:\n  - CMakeLists.txt\n"
            "  - cmake/AlifeBrick.cmake\n  - \"*.md\"\n  - '.github/workflows/ci.yml'\nporte3:\n---\n# T\n")
        self.assertEqual(gate_tool.read_list(t03_front_matter, "porte2_exceptions"),
                         ["CMakeLists.txt", "cmake/AlifeBrick.cmake", "*.md", ".github/workflows/ci.yml"])
        self.assertEqual(gate_tool.read_list(t03_front_matter, "tags"), ["tranche"])
        inline_items = "---\nporte2_exceptions: [cmake/x.cmake, \"tools/**\" ,  'vcpkg.json']\n---\n"
        self.assertEqual(gate_tool.read_list(inline_items, "porte2_exceptions"),
                         ["cmake/x.cmake", "tools/**", "vcpkg.json"])
        self.assertEqual(gate_tool.read_list("---\nporte2_exceptions:\nporte3:\n---\n", "porte2_exceptions"), [])
        self.assertEqual(gate_tool.read_list("---\nporte2_exceptions: []\n---\n", "porte2_exceptions"), [])
        self.assertEqual(gate_tool.read_list("---\nautre: x\n---\n", "porte2_exceptions"), [])
        self.assertEqual(gate_tool.read_list("# sans en-tête\n", "porte2_exceptions"), [])

    def test_D_verifier_fichiers_exemples(self):
        """Interface D : violations triées par chemin ; exceptions sans effet sur un test ; casse respectée."""
        changes = [("M", "vcpkg.json"), ("A", "libs/core/tests/t.cpp"), ("M", "libs/core/src/a.cpp"),
                   ("D", "cmake/Module.cmake"), ("M", "scenarios/rapports/r.md"), ("M", "LIBS/core/tests/t.cpp")]
        self.assertEqual(gate_tool.check_files(changes, ["cmake/*.cmake", "libs/core/tests/t.cpp"]),
                         [gate_tool.Violation("A", "libs/core/tests/t.cpp"), gate_tool.Violation("M", "vcpkg.json")])
        self.assertEqual(gate_tool.check_files([], ["**"]), [])


# ---------------------------------------------------------------------------
# Invariants de check_files (propriétés)
# ---------------------------------------------------------------------------

PATHS = ("libs/core/tests/t.cpp", "libs/core/bench/b.cpp", "apps/a/tests/t.cpp", "tools/tests/test_y.py",
         "tools/outil.py", "cmake/A.cmake", "libs/core/CMakeLists.txt", "CMakeLists.txt", "vcpkg.json",
         "CMakePresets.json", ".github/workflows/ci.yml", ".claude/agents/x.md", "scenarios/p0/s.toml",
         "scenarios/rapports/r.md", "libs/core/src/a.cpp", "libs/core/include/alife/core/a.hpp",
         "README.md", "conception/x.md", "libs/x/y.cmake", ".clang-tidy")
EXEMPTIONS = ("cmake/**", "**/CMakeLists.txt", "vcpkg.json", "tools/**", "libs/*/tests/**", "**", "*.json",
              ".github/**", "scenarios/p0/*", "libs/core/bench/b.cpp")
STATUSES = ("A", "M", "D", "T")


def random_changes(dice) -> list[tuple[str, str]]:
    paths = dice.sample(PATHS, dice.randint(0, len(PATHS)))
    return [(dice.choice(STATUSES), c) for c in paths]


class CheckFilesInvariants(unittest.TestCase):
    """Monotonie et cohérence de ``check_files``."""

    def test_P_ajouter_une_exception_n_ajoute_aucune_violation(self):
        """Invariant : ajouter une exception n'ajoute jamais de violation."""
        dice = common.random_generator()
        for _ in range(common.CASE_COUNT):
            changes = random_changes(dice)
            exemptions = dice.sample(EXEMPTIONS, dice.randint(0, 3))
            extra = dice.choice(EXEMPTIONS)
            before = set(gate_tool.check_files(changes, exemptions))
            after = set(gate_tool.check_files(changes, exemptions + [extra]))
            with self.subTest(changes=changes, exemptions=exemptions, extra=extra):
                self.assertLessEqual(after, before)

    def test_P_retirer_un_changement_n_ajoute_aucune_violation(self):
        """Invariant : retirer un changement n'ajoute jamais de violation."""
        dice = common.random_generator()
        for _ in range(common.CASE_COUNT):
            changes = random_changes(dice)
            if not changes:
                continue
            exemptions = dice.sample(EXEMPTIONS, dice.randint(0, 3))
            fewer_changes = list(changes)
            del fewer_changes[dice.randrange(len(fewer_changes))]
            with self.subTest(changes=changes, exemptions=exemptions):
                self.assertLessEqual(set(gate_tool.check_files(fewer_changes, exemptions)),
                                     set(gate_tool.check_files(changes, exemptions)))

    def test_P_violations_sur_chemins_geles_presents(self):
        """Invariant : chaque violation porte sur un chemin gelé présent dans les changements ; triées par chemin."""
        dice = common.random_generator()
        for _ in range(common.CASE_COUNT):
            changes = random_changes(dice)
            exemptions = dice.sample(EXEMPTIONS, dice.randint(0, 3))
            result = gate_tool.check_files(changes, exemptions)
            with self.subTest(changes=changes, exemptions=exemptions):
                for violation in result:
                    self.assertIn((violation.status, violation.path), changes)
                    self.assertTrue(gate_tool.is_frozen(violation.path))
                self.assertEqual([v.path for v in result], sorted(v.path for v in result))

    def test_P_violation_sur_un_test_subsiste(self):
        """Invariant : une violation sur un chemin de test subsiste quelles que soient les exceptions."""
        dice = common.random_generator()
        tests = ("libs/core/tests/t.cpp", "libs/core/bench/b.cpp", "apps/a/tests/t.cpp", "tools/tests/test_y.py")
        for _ in range(common.CASE_COUNT):
            changes = random_changes(dice)
            exemptions = dice.sample(EXEMPTIONS, dice.randint(0, len(EXEMPTIONS)))
            expected = {(s, c) for s, c in changes if c in tests}
            actual = {(v.status, v.path) for v in gate_tool.check_files(changes, exemptions)}
            with self.subTest(changes=changes, exemptions=exemptions):
                self.assertLessEqual(expected, actual)


if __name__ == "__main__":
    unittest.main(verbosity=2)
