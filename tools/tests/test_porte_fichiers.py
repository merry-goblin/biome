# SPDX-License-Identifier: MIT
"""Contrôle des fichiers gelés depuis la porte : ``check_porte2.py fichiers`` et ``commit``
(T0.3, interfaces D et H, critères C10, C11, C12, C14, invariants de ``verifier_fichiers``).

Chaque test construit un dépôt git sous le dossier de travail : branche
``main`` avec un état initial, branche de tranche ``tranche/T9.1-essai``,
commit de la porte, puis commit qui inscrit ``porte2_commit`` dans la fiche
``conception/07 Tranches/T9.1 - Essai.md``. Le script est lancé comme un
processus, avec l'interpréteur des tests.
"""

from __future__ import annotations

import re
import unittest

import commun

cp = commun.importer("check_porte2")
SCRIPT = commun.script("check_porte2")

BRANCHE = "tranche/T9.1-essai"
FICHE = "conception/07 Tranches/T9.1 - Essai.md"

ETAT_INITIAL = {
    "CMakeLists.txt": "# SPDX-License-Identifier: MIT\nproject(essai)\n",
    "CMakePresets.json": "{\"version\": 6}\n",
    "vcpkg.json": "{\"name\": \"essai\"}\n",
    "cmake/Module.cmake": "# module\n",
    "cmake/Autre.cmake": "# autre module\n",
    "libs/core/CMakeLists.txt": "alife_add_brick(core COUCHE 0)\n",
    "libs/core/src/version.cpp": "// source\n",
    "libs/core/include/alife/core/version.hpp": "// en-tête public\n",
    "libs/core/tests/test_version.cpp": "// test\n",
    "libs/core/tests/test_autre.cpp": "// autre test\n",
    "scenarios/p0/particules.toml": "[scenario]\n",
    "tools/outil.py": "# outil\n",
    "tools/tests/test_x.py": "# test d'outil\n",
    "README.md": "# Essai\n",
}


def texte_fiche(commit: str = "", exceptions: str = "") -> str:
    """Fiche de tranche ; ``exceptions`` est le texte YAML qui suit ``porte2_exceptions:``."""
    return (
        "---\n"
        "tags: [tranche]\n"
        "tranche: T9.1\n"
        f"porte2_commit: {commit}\n"
        f"porte2_exceptions:{exceptions}\n"
        "porte3:\n"
        "---\n"
        "# T9.1 — Essai\n"
    )


def exceptions_bloc(*motifs: str) -> str:
    return "".join(f"\n  - {m}" for m in motifs)


def exceptions_en_ligne(*motifs: str) -> str:
    return " [" + ", ".join(f'"{m}"' for m in motifs) + "]"


class Porte:
    """Dépôt de test arrivé juste après le commit qui inscrit la porte dans la fiche."""

    def __init__(self, nom: str, exceptions: str = "", inscrire: bool = True, commit_court: bool = False) -> None:
        self.depot = commun.DepotGit(commun.dossier_neuf("porte_fichiers", nom))
        self.depot.ecrire(ETAT_INITIAL)
        self.initial = self.depot.commit("état initial")
        self.depot.basculer(BRANCHE, creer=True)
        self.depot.ecrire({FICHE: texte_fiche("", exceptions)})
        self.porte = self.depot.commit("tests validés (porte)")
        if inscrire:
            valeur = self.porte[:10] if commit_court else self.porte
            self.depot.ecrire({FICHE: texte_fiche(valeur, exceptions)})
            self.depot.commit("porte inscrite dans la fiche")

    @property
    def dossier(self):
        return self.depot.dossier

    def changer(self, fichiers: dict[str, str] | None = None, supprimer: tuple[str, ...] = ()) -> str:
        if fichiers:
            self.depot.ecrire(fichiers)
        for relatif in supprimer:
            self.depot.supprimer_fichier(relatif)
        return self.depot.commit("changement après la porte")

    def lancer(self, *args: str, cwd=None) -> commun.Resultat:
        return commun.lancer_python(SCRIPT, *args, cwd=cwd or self.dossier)

    def fichiers(self, *args: str) -> commun.Resultat:
        return self.lancer("fichiers", "--depot", str(self.dossier), *args)


def violations(res: commun.Resultat) -> list[tuple[str, str]]:
    """Lignes ``VIOLATION <statut> <chemin>`` de la sortie, dans l'ordre."""
    resultat = []
    for ligne in res.sortie.splitlines():
        if ligne.startswith("VIOLATION "):
            _, statut, chemin = ligne.rstrip("\r").split(" ", 2)
            resultat.append((statut, chemin))
    return resultat


def lignes(res: commun.Resultat) -> list[str]:
    return [ligne.rstrip("\r") for ligne in res.sortie.splitlines() if ligne.strip()]


class FichiersGelesDetectes(unittest.TestCase):
    """C10 : tout changement d'un fichier gelé après la porte est détecté."""

    CHANGEMENTS = (
        ("test modifié", {"libs/core/tests/test_version.cpp": "// test affaibli\n"}, (), [("M", "libs/core/tests/test_version.cpp")]),
        ("test ajouté", {"libs/core/tests/test_nouveau.cpp": "// nouveau\n"}, (), [("A", "libs/core/tests/test_nouveau.cpp")]),
        ("test supprimé", None, ("libs/core/tests/test_autre.cpp",), [("D", "libs/core/tests/test_autre.cpp")]),
        ("CMakeLists.txt modifié", {"libs/core/CMakeLists.txt": "# vide\n"}, (), [("M", "libs/core/CMakeLists.txt")]),
        (".cmake modifié", {"cmake/Module.cmake": "# changé\n"}, (), [("M", "cmake/Module.cmake")]),
        ("CMakePresets.json modifié", {"CMakePresets.json": "{}\n"}, (), [("M", "CMakePresets.json")]),
        ("vcpkg.json modifié", {"vcpkg.json": "{}\n"}, (), [("M", "vcpkg.json")]),
        ("scénario modifié", {"scenarios/p0/particules.toml": "[autre]\n"}, (), [("M", "scenarios/p0/particules.toml")]),
        ("script de contrôle modifié", {"tools/outil.py": "# changé\n"}, (), [("M", "tools/outil.py")]),
    )

    def test_C10_chaque_changement_seul(self):
        """C10 : modifier, ajouter, supprimer un test, modifier CMakeLists.txt, .cmake, presets, vcpkg.json : code 1, chemin cité."""
        for i, (nom, fichiers, supprimes, attendu) in enumerate(self.CHANGEMENTS):
            with self.subTest(changement=nom):
                porte = Porte(f"c10_{i}")
                porte.changer(fichiers, supprimes)
                res = porte.fichiers()
                self.assertEqual(res.code, 1, res.resume())
                self.assertEqual(violations(res), attendu, res.resume())

    def test_C10_renommage_d_un_test(self):
        """C10 : renommer un fichier de test : une suppression et un ajout, code 1."""
        porte = Porte("c10_renommage")
        porte.depot.git("mv", "libs/core/tests/test_autre.cpp", "libs/core/tests/test_renomme.cpp")
        porte.depot.commit("renommage")
        res = porte.fichiers()
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(violations(res), [("D", "libs/core/tests/test_autre.cpp"),
                                           ("A", "libs/core/tests/test_renomme.cpp")], res.resume())

    def test_C10_tous_les_changements_ensemble_tries(self):
        """C10 : tous les changements ensemble : chaque chemin cité, lignes triées par chemin."""
        porte = Porte("c10_ensemble")
        attendus: list[tuple[str, str]] = []
        for _, fichiers, supprimes, attendu in self.CHANGEMENTS:
            if fichiers:
                porte.depot.ecrire(fichiers)
            for relatif in supprimes:
                porte.depot.supprimer_fichier(relatif)
            attendus.extend(attendu)
        porte.depot.ecrire({"libs/core/src/version.cpp": "// libre\n"})
        porte.depot.commit("plusieurs changements")
        res = porte.fichiers()
        self.assertEqual(res.code, 1, res.resume())
        trouves = violations(res)
        self.assertEqual(sorted(trouves), sorted(attendus), res.resume())
        self.assertEqual([c for _, c in trouves], sorted(c for _, c in trouves), "lignes non triées par chemin")

    def test_C10_chemin_accentue_avec_espaces(self):
        """Interface D : un chemin accentué ou avec espaces est cité tel quel (UTF-8, sans guillemets)."""
        porte = Porte("c10_accents")
        chemin = "libs/core/tests/test données été.cpp"
        porte.changer({chemin: "// test\n"})
        res = porte.fichiers()
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(violations(res), [("A", chemin)], res.resume())

    def test_C10_plusieurs_commits_apres_la_porte(self):
        """Interface D : on compare l'état de la porte à celui de la cible, quel que soit le nombre de commits."""
        porte = Porte("c10_commits")
        porte.changer({"README.md": "# un\n"})
        porte.changer({"cmake/Autre.cmake": "# changé\n"})
        porte.changer({"README.md": "# deux\n"})
        res = porte.fichiers()
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(violations(res), [("M", "cmake/Autre.cmake")], res.resume())


class CeQuiResteLibre(unittest.TestCase):
    """C11 : les changements hors du périmètre gelé passent."""

    def verifier_ok(self, porte: Porte) -> None:
        res = porte.fichiers()
        self.assertEqual(res.code, 0, res.resume())
        self.assertEqual(violations(res), [], res.resume())
        self.assertTrue(any(ligne.startswith("OK") for ligne in lignes(res)), res.resume())

    def test_C11_changements_libres(self):
        """C11 : modifier src/, un en-tête public, la fiche, ajouter un rapport de scénarios : code 0, ligne OK."""
        cas = (
            ("src", lambda porte: {"libs/core/src/version.cpp": "// changé\n"}),
            ("en-tête public", lambda porte: {"libs/core/include/alife/core/version.hpp": "// changé\n"}),
            ("fiche", lambda porte: {FICHE: texte_fiche(porte.porte) + "\n## 3. Implémentation\n"}),
            ("rapport", lambda porte: {"scenarios/rapports/p0-2026-12-20.md": "# rapport\n"}),
        )
        for i, (nom, fichiers) in enumerate(cas):
            with self.subTest(changement=nom):
                porte = Porte(f"c11_{i}")
                porte.changer(fichiers(porte))
                self.verifier_ok(porte)

    def test_C11_test_modifie_puis_restaure(self):
        """C11 : modifier puis restaurer à l'identique un fichier de test : code 0 (on compare des états)."""
        porte = Porte("c11_restaure")
        porte.changer({"libs/core/tests/test_version.cpp": "// affaibli\n"})
        porte.changer({"libs/core/tests/test_version.cpp": ETAT_INITIAL["libs/core/tests/test_version.cpp"]})
        self.verifier_ok(porte)

    def test_C11_aucun_changement(self):
        """C11 : aucun commit après l'inscription de la porte : code 0."""
        self.verifier_ok(Porte("c11_rien"))


class Exceptions(unittest.TestCase):
    """C12 : exceptions déclarées dans la fiche au commit de la porte (interface H)."""

    def test_C12_exception_a_la_porte_bloc(self):
        """C12 : fichier gelé couvert par porte2_exceptions (liste en bloc) dans la fiche à la porte : code 0."""
        porte = Porte("c12_bloc", exceptions_bloc("cmake/Module.cmake", "CMakeLists.txt"))
        porte.changer({"cmake/Module.cmake": "# changé\n", "CMakeLists.txt": "# changé\n"})
        res = porte.fichiers()
        self.assertEqual(res.code, 0, res.resume())
        self.assertEqual(violations(res), [])

    def test_C12_exception_a_la_porte_en_ligne_avec_motif(self):
        """Interface H : liste en ligne, motif entre guillemets : couvre les fichiers qu'il désigne, pas les autres."""
        porte = Porte("c12_ligne", exceptions_en_ligne("cmake/*.cmake", "tools/outil.py"))
        porte.changer({"cmake/Module.cmake": "# changé\n", "cmake/Autre.cmake": "# changé\n",
                       "tools/outil.py": "# changé\n", "vcpkg.json": "{}\n"})
        res = porte.fichiers()
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(violations(res), [("M", "vcpkg.json")], res.resume())

    def test_C12_exception_ajoutee_apres_la_porte(self):
        """C12 : la même exception ajoutée à la fiche après la porte est sans effet : code 1."""
        porte = Porte("c12_apres")
        porte.changer({FICHE: texte_fiche(porte.porte, exceptions_bloc("cmake/Module.cmake")),
                       "cmake/Module.cmake": "# changé\n"})
        res = porte.fichiers()
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(violations(res), [("M", "cmake/Module.cmake")], res.resume())

    def test_C12_exception_sur_un_test_sans_effet(self):
        """C12 : une exception qui vise un fichier de test est sans effet : code 1."""
        cas = (
            ("test de brique", exceptions_bloc("libs/core/tests/test_version.cpp"),
             {"libs/core/tests/test_version.cpp": "// affaibli\n"}, [("M", "libs/core/tests/test_version.cpp")]),
            ("test d'outil", exceptions_bloc("tools/**"),
             {"tools/tests/test_x.py": "# affaibli\n", "tools/outil.py": "# changé\n"}, [("M", "tools/tests/test_x.py")]),
            ("motif large", exceptions_en_ligne("**"),
             {"libs/core/tests/test_autre.cpp": "// affaibli\n", "cmake/Module.cmake": "# changé\n"},
             [("M", "libs/core/tests/test_autre.cpp")]),
        )
        for i, (nom, exceptions, fichiers, attendu) in enumerate(cas):
            with self.subTest(cas=nom):
                porte = Porte(f"c12_test_{i}", exceptions)
                porte.changer(fichiers)
                res = porte.fichiers()
                self.assertEqual(res.code, 1, res.resume())
                self.assertEqual(violations(res), attendu, res.resume())


class CasLimites(unittest.TestCase):
    """C14 : cas limites du contrôle, sous-commande ``commit``, arguments."""

    def test_C14_branche_hors_tranche(self):
        """C14 : branche hors tranche : code 0 et SANS OBJET ; commit n'écrit rien."""
        porte = Porte("c14_hors_tranche")
        porte.depot.basculer("main")
        res = porte.fichiers()
        self.assertEqual(res.code, 0, res.resume())
        self.assertTrue(lignes(res) and lignes(res)[0].startswith("SANS OBJET"), res.resume())
        res = porte.lancer("commit", "--depot", str(porte.dossier))
        self.assertEqual(res.code, 0, res.resume())
        self.assertEqual(res.sortie.strip(), "", res.resume())
        for branche in ("main", "exploration/E1-essai", "tranche/sans-identifiant"):
            with self.subTest(branche=branche):
                res = porte.fichiers("--branche", branche)
                self.assertEqual(res.code, 0, res.resume())
                self.assertTrue(lignes(res) and lignes(res)[0].startswith("SANS OBJET"), res.resume())

    def test_C14_porte_absente_de_la_fiche(self):
        """C14 : branche de tranche dont la fiche n'a pas de porte2_commit (vide ou absent) : code 1, ECHEC."""
        porte = Porte("c14_vide", inscrire=False)
        res = porte.fichiers()
        self.assertEqual(res.code, 1, res.resume())
        self.assertTrue(any(ligne.startswith("ECHEC") for ligne in lignes(res)), res.resume())
        porte.changer({FICHE: "---\ntags: [tranche]\ntranche: T9.1\n---\n# T9.1\n"})
        res = porte.fichiers()
        self.assertEqual(res.code, 1, res.resume())
        self.assertTrue(any(ligne.startswith("ECHEC") for ligne in lignes(res)), res.resume())
        res = porte.lancer("commit", "--depot", str(porte.dossier))
        self.assertEqual(res.code, 1, res.resume())

    def test_C14_porte_non_ancetre_de_la_cible(self):
        """C14 : commit de la porte qui n'est pas un ancêtre de la cible : code 1, ECHEC."""
        porte = Porte("c14_non_ancetre", inscrire=False)
        porte.depot.basculer("main")
        porte.depot.ecrire({"README.md": "# ailleurs\n"})
        ailleurs = porte.depot.commit("commit hors de la branche")
        porte.depot.basculer(BRANCHE)
        porte.changer({FICHE: texte_fiche(ailleurs)})
        for sous_commande in ("fichiers", "commit"):
            with self.subTest(sous_commande=sous_commande):
                res = porte.lancer(sous_commande, "--depot", str(porte.dossier))
                self.assertEqual(res.code, 1, res.resume())
                self.assertTrue(any(ligne.startswith("ECHEC") for ligne in lignes(res)), res.resume())

    def test_C14_commit_inconnu(self):
        """C14 : porte2_commit qui ne désigne aucun commit, ou cible inconnue : code 2, ERREUR sur la sortie d'erreur."""
        porte = Porte("c14_inconnu", inscrire=False)
        porte.changer({FICHE: texte_fiche("deadbeef" * 5)})
        res = porte.fichiers()
        self.assertEqual(res.code, 2, res.resume())
        self.assertTrue(res.erreur.lstrip().startswith("ERREUR"), res.resume())
        porte2 = Porte("c14_cible_inconnue")
        res = porte2.fichiers("--cible", "revision-inexistante")
        self.assertEqual(res.code, 2, res.resume())
        self.assertTrue(res.erreur.lstrip().startswith("ERREUR"), res.resume())

    def test_C14_fiche_introuvable_ou_ambigue(self):
        """C14 : fiche introuvable (branche sans fiche, --fiche inexistante) ou ambiguë : code 2, ERREUR."""
        porte = Porte("c14_fiche")
        cas = (("branche sans fiche", ("--branche", "tranche/T9.9-inconnue")),
               ("--fiche inexistante", ("--fiche", "conception/07 Tranches/T9.9 - Absente.md")))
        for nom, args in cas:
            with self.subTest(cas=nom):
                res = porte.fichiers(*args)
                self.assertEqual(res.code, 2, res.resume())
                self.assertTrue(res.erreur.lstrip().startswith("ERREUR"), res.resume())
        porte.changer({"conception/07 Tranches/T9.1 - Doublon.md": texte_fiche(porte.porte)})
        with self.subTest(cas="fiche ambiguë"):
            res = porte.fichiers()
            self.assertEqual(res.code, 2, res.resume())
            self.assertTrue(res.erreur.lstrip().startswith("ERREUR"), res.resume())

    def test_C14_commit_ecrit_le_hash_complet_seul(self):
        """C14 : commit écrit le hash complet de la porte, seul, même si la fiche donne un hash court."""
        porte = Porte("c14_commit", commit_court=True)
        res = porte.lancer("commit", "--depot", str(porte.dossier))
        self.assertEqual(res.code, 0, res.resume())
        self.assertEqual(res.sortie.split(), [porte.porte], res.resume())
        self.assertRegex(porte.porte, r"^[0-9a-f]{40}$")

    def test_D_fiche_branche_et_cible_explicites(self):
        """Interface D : --fiche, --branche et --cible désignent la fiche et la révision contrôlée."""
        porte = Porte("d_explicite")
        tete = porte.changer({"libs/core/tests/test_version.cpp": "// affaibli\n"})
        porte.depot.basculer("main")
        attendu = [("M", "libs/core/tests/test_version.cpp")]
        for nom, args in (("--fiche", ("--fiche", FICHE, "--cible", BRANCHE)),
                          ("--branche", ("--branche", BRANCHE, "--cible", tete)),
                          ("refs/heads/", ("--branche", "refs/heads/" + BRANCHE, "--cible", tete[:12]))):
            with self.subTest(option=nom):
                res = porte.fichiers(*args)
                self.assertEqual(res.code, 1, res.resume())
                self.assertEqual(violations(res), attendu, res.resume())
        with self.subTest(option="commit avec --branche"):
            res = porte.lancer("commit", "--depot", str(porte.dossier), "--branche", BRANCHE, "--cible", tete)
            self.assertEqual(res.code, 0, res.resume())
            self.assertEqual(res.sortie.split(), [porte.porte])

    def test_D_cible_anterieure_aux_changements(self):
        """Interface D : la cible est la révision contrôlée ; l'arbre de travail et HEAD n'en font pas partie."""
        porte = Porte("d_cible")
        avant = porte.depot.hash("HEAD")
        porte.changer({"vcpkg.json": "{}\n"})
        porte.depot.ecrire({"cmake/Module.cmake": "# non committé\n"})
        res = porte.fichiers("--cible", avant)
        self.assertEqual(res.code, 0, res.resume())
        res = porte.fichiers()
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(violations(res), [("M", "vcpkg.json")], res.resume())

    def test_D_depot_par_defaut_dossier_courant(self):
        """Interface D : sans --depot, le dépôt est le dossier courant."""
        porte = Porte("d_courant")
        porte.changer({"cmake/Module.cmake": "# changé\n"})
        res = porte.lancer("fichiers", cwd=porte.dossier)
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(violations(res), [("M", "cmake/Module.cmake")], res.resume())

    def test_D_erreurs_d_usage_et_d_environnement(self):
        """Interface D : arguments invalides, dossier qui n'est pas un dépôt, git absent : code 2, ERREUR."""
        porte = Porte("d_erreurs")
        pas_un_depot = commun.dossier_neuf("porte_fichiers", "pas_un_depot")
        cas = (
            ("sans sous-commande", ()),
            ("sous-commande inconnue", ("inconnue",)),
            ("--fiche et --branche ensemble", ("fichiers", "--depot", str(porte.dossier), "--fiche", FICHE,
                                               "--branche", BRANCHE)),
            ("option inconnue", ("fichiers", "--depot", str(porte.dossier), "--inconnue")),
            ("pas un dépôt git", ("fichiers", "--depot", str(pas_un_depot), "--branche", BRANCHE)),
        )
        # git ne cherche pas de dépôt au-dessus du dossier de travail (qui est dans le build du dépôt Biome).
        env = commun.environnement({"GIT_CEILING_DIRECTORIES": str(pas_un_depot.parent)})
        for nom, args in cas:
            with self.subTest(cas=nom):
                res = commun.lancer_python(SCRIPT, *args, cwd=porte.dossier, env=env)
                self.assertEqual(res.code, 2, res.resume())
                self.assertIn("ERREUR", res.erreur, res.resume())
        with self.subTest(cas="git absent"):
            vide = commun.dossier_neuf("porte_fichiers", "path_vide")
            env = commun.environnement({"PATH": str(vide)})
            res = commun.lancer_python(SCRIPT, "fichiers", "--depot", str(porte.dossier), env=env)
            self.assertEqual(res.code, 2, res.resume())
            self.assertIn("ERREUR", res.erreur, res.resume())


class FonctionsPures(unittest.TestCase):
    """Fonctions pures de lecture des fiches et de décision (docstrings de l'interface D)."""

    def test_D_identifiant_tranche(self):
        """Interface D : identifiant de tranche extrait du nom de branche, None pour une autre branche."""
        cas = {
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
        for branche, attendu in cas.items():
            with self.subTest(branche=branche):
                self.assertEqual(cp.identifiant_tranche(branche), attendu)

    def test_D_lire_champ(self):
        """Interface D : champ simple de l'en-tête ; "" s'il est vide, None s'il manque ou sans en-tête."""
        fiche = "---\ntranche: T0.3\nporte2_commit: \"abc123\"\nvide:\nblancs:   \n---\n# Titre\napres: x\n"
        self.assertEqual(cp.lire_champ(fiche, "tranche"), "T0.3")
        self.assertEqual(cp.lire_champ(fiche, "porte2_commit"), "abc123")
        self.assertEqual(cp.lire_champ(fiche, "vide"), "")
        self.assertEqual(cp.lire_champ(fiche, "blancs"), "")
        self.assertIsNone(cp.lire_champ(fiche, "absent"))
        self.assertIsNone(cp.lire_champ(fiche, "apres"))
        self.assertIsNone(cp.lire_champ("# Titre\nporte2_commit: abc\n", "porte2_commit"))

    def test_H_lire_liste(self):
        """Interface H : liste en ligne ou en bloc, guillemets retirés, champ vide ou absent : liste vide."""
        en_tete_t03 = (
            "---\ntags: [tranche]\nporte2_commit:\nporte2_exceptions:\n  - CMakeLists.txt\n"
            "  - cmake/AlifeBrick.cmake\n  - \"*.md\"\n  - '.github/workflows/ci.yml'\nporte3:\n---\n# T\n")
        self.assertEqual(cp.lire_liste(en_tete_t03, "porte2_exceptions"),
                         ["CMakeLists.txt", "cmake/AlifeBrick.cmake", "*.md", ".github/workflows/ci.yml"])
        self.assertEqual(cp.lire_liste(en_tete_t03, "tags"), ["tranche"])
        en_ligne = "---\nporte2_exceptions: [cmake/x.cmake, \"tools/**\" ,  'vcpkg.json']\n---\n"
        self.assertEqual(cp.lire_liste(en_ligne, "porte2_exceptions"), ["cmake/x.cmake", "tools/**", "vcpkg.json"])
        self.assertEqual(cp.lire_liste("---\nporte2_exceptions:\nporte3:\n---\n", "porte2_exceptions"), [])
        self.assertEqual(cp.lire_liste("---\nporte2_exceptions: []\n---\n", "porte2_exceptions"), [])
        self.assertEqual(cp.lire_liste("---\nautre: x\n---\n", "porte2_exceptions"), [])
        self.assertEqual(cp.lire_liste("# sans en-tête\n", "porte2_exceptions"), [])

    def test_D_verifier_fichiers_exemples(self):
        """Interface D : violations triées par chemin ; exceptions sans effet sur un test ; casse respectée."""
        changements = [("M", "vcpkg.json"), ("A", "libs/core/tests/t.cpp"), ("M", "libs/core/src/a.cpp"),
                       ("D", "cmake/Module.cmake"), ("M", "scenarios/rapports/r.md"), ("M", "LIBS/core/tests/t.cpp")]
        self.assertEqual(cp.verifier_fichiers(changements, ["cmake/*.cmake", "libs/core/tests/t.cpp"]),
                         [cp.Violation("A", "libs/core/tests/t.cpp"), cp.Violation("M", "vcpkg.json")])
        self.assertEqual(cp.verifier_fichiers([], ["**"]), [])


# ---------------------------------------------------------------------------
# Invariants de verifier_fichiers (propriétés)
# ---------------------------------------------------------------------------

CHEMINS = ("libs/core/tests/t.cpp", "libs/core/bench/b.cpp", "apps/a/tests/t.cpp", "tools/tests/test_y.py",
           "tools/outil.py", "cmake/A.cmake", "libs/core/CMakeLists.txt", "CMakeLists.txt", "vcpkg.json",
           "CMakePresets.json", ".github/workflows/ci.yml", ".claude/agents/x.md", "scenarios/p0/s.toml",
           "scenarios/rapports/r.md", "libs/core/src/a.cpp", "libs/core/include/alife/core/a.hpp",
           "README.md", "conception/x.md", "libs/x/y.cmake", ".clang-tidy")
EXCEPTIONS = ("cmake/**", "**/CMakeLists.txt", "vcpkg.json", "tools/**", "libs/*/tests/**", "**", "*.json",
              ".github/**", "scenarios/p0/*", "libs/core/bench/b.cpp")
STATUTS = ("A", "M", "D", "T")


def changements_aleatoires(alea) -> list[tuple[str, str]]:
    chemins = alea.sample(CHEMINS, alea.randint(0, len(CHEMINS)))
    return [(alea.choice(STATUTS), c) for c in chemins]


class InvariantsVerifierFichiers(unittest.TestCase):
    """Monotonie et cohérence de ``verifier_fichiers``."""

    def test_P_ajouter_une_exception_n_ajoute_aucune_violation(self):
        """Invariant : ajouter une exception n'ajoute jamais de violation."""
        alea = commun.generateur()
        for _ in range(commun.NB_CAS):
            changements = changements_aleatoires(alea)
            exceptions = alea.sample(EXCEPTIONS, alea.randint(0, 3))
            en_plus = alea.choice(EXCEPTIONS)
            avant = set(cp.verifier_fichiers(changements, exceptions))
            apres = set(cp.verifier_fichiers(changements, exceptions + [en_plus]))
            with self.subTest(changements=changements, exceptions=exceptions, en_plus=en_plus):
                self.assertLessEqual(apres, avant)

    def test_P_retirer_un_changement_n_ajoute_aucune_violation(self):
        """Invariant : retirer un changement n'ajoute jamais de violation."""
        alea = commun.generateur()
        for _ in range(commun.NB_CAS):
            changements = changements_aleatoires(alea)
            if not changements:
                continue
            exceptions = alea.sample(EXCEPTIONS, alea.randint(0, 3))
            moins = list(changements)
            del moins[alea.randrange(len(moins))]
            with self.subTest(changements=changements, exceptions=exceptions):
                self.assertLessEqual(set(cp.verifier_fichiers(moins, exceptions)),
                                     set(cp.verifier_fichiers(changements, exceptions)))

    def test_P_violations_sur_chemins_geles_presents(self):
        """Invariant : chaque violation porte sur un chemin gelé présent dans les changements ; triées par chemin."""
        alea = commun.generateur()
        for _ in range(commun.NB_CAS):
            changements = changements_aleatoires(alea)
            exceptions = alea.sample(EXCEPTIONS, alea.randint(0, 3))
            resultat = cp.verifier_fichiers(changements, exceptions)
            with self.subTest(changements=changements, exceptions=exceptions):
                for violation in resultat:
                    self.assertIn((violation.statut, violation.chemin), changements)
                    self.assertTrue(cp.est_protege(violation.chemin))
                self.assertEqual([v.chemin for v in resultat], sorted(v.chemin for v in resultat))

    def test_P_violation_sur_un_test_subsiste(self):
        """Invariant : une violation sur un chemin de test subsiste quelles que soient les exceptions."""
        alea = commun.generateur()
        tests = ("libs/core/tests/t.cpp", "libs/core/bench/b.cpp", "apps/a/tests/t.cpp", "tools/tests/test_y.py")
        for _ in range(commun.NB_CAS):
            changements = changements_aleatoires(alea)
            exceptions = alea.sample(EXCEPTIONS, alea.randint(0, len(EXCEPTIONS)))
            attendus = {(s, c) for s, c in changements if c in tests}
            obtenus = {(v.statut, v.chemin) for v in cp.verifier_fichiers(changements, exceptions)}
            with self.subTest(changements=changements, exceptions=exceptions):
                self.assertLessEqual(attendus, obtenus)


if __name__ == "__main__":
    unittest.main(verbosity=2)
