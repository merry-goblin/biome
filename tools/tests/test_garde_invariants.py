# SPDX-License-Identifier: MIT
"""Invariants des nouvelles règles de blocage (T0.14, section « Invariants » de la fiche).

Entrées tirées avec ``random.Random(20261209)`` (graine fixe du projet, jamais
l'horloge), une centaine de cas par propriété. Racine RL ``/depot/biome`` sauf
mention ; RW ``C:\\depot\\biome`` ; RP ``C:\\Projets perso\\biome-principal``.
Cas exclus explicitement : noms de fichiers qui font geler un fichier partout
(``CMakeLists.txt``, ``*.cmake``) et segments générés en forme de nom court
(sauf quand la propriété en insère un).
"""

from __future__ import annotations

import unittest

import commun

garde = commun.importer("garde_chemins")
RL = commun.RACINE_FICTIVE
RW = commun.RACINE_FICTIVE_WINDOWS
RP = "C:\\Projets perso\\biome-principal"
LETTRES = "abcdefghijklmnopqrstuvwxyz"
EXTENSIONS = (".cpp", ".hpp", ".h", ".txt", ".md", ".toml")

#: Mots et chemins autorisés au rédacteur (tirés de la ligne C4 de la table de référence).
MOTS_C4 = ("grep", "-rn", "-c", "-n", "version", "src", "ctest", "--preset", "debug", "-R", "\"^core:\"",
           "cmake", "--build", "git", "status", "log", "--oneline", "-5", "--stat", "HEAD~1", "--",
           "libs/core/include", "libs/core/tests", "libs/core/include/alife/core/version.hpp",
           "tools/tests/test_garde_redacteur.py", "python", "-B",
           "HEAD:libs/core/include/alife/core/version.hpp")
COMMANDES_C4 = (
    "grep -rn version libs/core/include",
    "grep -rn version libs/core/tests",
    "rg version libs/core/tests",
    "git grep version -- libs/core/include",
    "git show HEAD:libs/core/include/alife/core/version.hpp",
    "git diff --stat",
    "git diff -- libs/core/tests",
    "git diff HEAD~1 -- libs/core/tests",
    "git show --stat HEAD",
    "git log --oneline -5",
    "git status",
    "grep -rn src libs/core/include",
    "grep -c version libs/core/include/alife/core/version.hpp",
    "ctest --preset debug -R \"^core:\"",
    "cmake --build --preset debug",
    "python -B tools/tests/test_garde_redacteur.py",
)


def nom(alea, longueur_max: int = 8) -> str:
    return "".join(alea.choice(LETTRES + "_0123456789") for _ in range(alea.randint(1, longueur_max)))


def brique(alea) -> str:
    return "".join(alea.choice(LETTRES) for _ in range(alea.randint(1, 8)))


def fichier(alea) -> str:
    base = nom(alea)
    while base.lower() == "cmakelists":
        base = nom(alea)
    return base + alea.choice(EXTENSIONS)


def sous_chemin(alea) -> str:
    return "/".join([*(nom(alea) for _ in range(alea.randint(0, 2))), fichier(alea)])


def appeler(role: str, racine: str, outil: str, entree_outil: dict) -> int:
    appel = commun.appeler_main(garde, ["--role", role, "--racine", racine],
                                commun.entree_hook(outil, entree_outil))
    if appel.sortie:
        raise AssertionError("sortie standard non vide")
    return appel.code


def write_impl(racine: str, chemin: str) -> int:
    return appeler("implementeur", racine, "Write", {"file_path": chemin, "content": "x"})


def read_red(racine: str, chemin: str) -> int:
    return appeler("redacteur-tests", racine, "Read", {"file_path": chemin})


def chemin_relatif(alea) -> tuple[str, int, int]:
    """Chemin relatif sous libs/<b>/src/, libs/<b>/tests/, cmake/ ou conception/, avec les codes attendus
    (Write de l'implémenteur, Read du rédacteur) selon les règles de T0.3."""
    sorte = alea.randrange(4)
    if sorte == 0:
        return f"libs/{brique(alea)}/src/{sous_chemin(alea)}", 0, 2
    if sorte == 1:
        return f"libs/{brique(alea)}/tests/{sous_chemin(alea)}", 2, 0
    if sorte == 2:
        return f"cmake/{sous_chemin(alea)}", 2, 0
    return f"conception/{sous_chemin(alea)}", 0, 0


def jeton_interdit(alea) -> str:
    sorte = alea.randrange(7)
    if sorte == 0:
        return "."
    if sorte == 1:
        return "libs"
    if sorte == 2:
        return "apps"
    if sorte == 3:
        return f"libs/{brique(alea)}"
    if sorte == 4:
        return f"apps/{brique(alea)}"
    if sorte == 5:
        return f"libs/{brique(alea)}/src/{sous_chemin(alea)}"
    return f"HEAD:libs/{brique(alea)}/src/{fichier(alea)}"


def abreviation(alea, segment: str) -> str:
    """Nom court plausible d'un segment : 1 à 6 premiers caractères, en majuscules, sans espaces ni points, ~, un chiffre."""
    lettres = segment.upper().replace(" ", "").replace(".", "")
    return lettres[:alea.randint(1, 6)] + "~" + str(alea.randint(1, 9))


def nom_court_genere(alea) -> str:
    alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-"
    tete = "".join(alea.choice(alphabet) for _ in range(alea.randint(1, 6)))
    queue = "~" + str(alea.randint(1, 99))
    if alea.random() < 0.5:
        queue += "." + "".join(alea.choice("ABCDEFGHIJKLMNOPQRSTUVWXYZ") for _ in range(alea.randint(0, 3)))
    return tete + queue


class InvariantsRedacteur(unittest.TestCase):
    """Rédacteur, monotonie."""

    def test_P_monotonie_jeton_interdit_ajoute(self):
        """Ajouter un jeton interdit (., libs, apps, libs/<b>, apps/<b>, libs/<b>/src/…, HEAD:libs/<b>/src/…) à une commande
        faite de mots autorisés la fait refuser, avec Bash et avec PowerShell."""
        alea = commun.generateur()
        for numero in range(commun.NB_CAS):
            if alea.random() < 0.5:
                base = alea.choice(COMMANDES_C4)
            else:
                base = " ".join(alea.choice(MOTS_C4) for _ in range(alea.randint(1, 6)))
            commande = base + " " + jeton_interdit(alea)
            for outil in ("Bash", "PowerShell"):
                with self.subTest(cas=numero, outil=outil, commande=commande):
                    self.assertEqual(appeler("redacteur-tests", RL, outil, {"command": commande}), 2)


class InvariantsImplementeur(unittest.TestCase):
    """Implémenteur, options de l'interpréteur."""

    def test_P_options_simples_sans_effet(self):
        """Insérer des options simples (-B, -u, -I, -E, -OO, -s, -W ignore, -X utf8) entre python et le script ne change pas la décision."""
        alea = commun.generateur()
        scripts = ("tools/x.py", "tools/check_porte2.py", "cmake/outil.py", "libs/core/src/gen.py", "conception/a.py",
                   "x.py", "/tmp/outil.py")
        arguments = ("fichiers", "format", "-v", "cmake/AlifeBrick.cmake", "libs/core/tests/t.cpp",
                     "libs/core/src/x.cpp", "conception/x.md", "vcpkg.json", "build/debug", "CMakePresets.json")
        options = ("-B", "-u", "-I", "-E", "-OO", "-s", "-W ignore", "-X utf8")
        nb_differents = 0
        for numero in range(commun.NB_CAS):
            script = alea.choice(scripts)
            args = [alea.choice(arguments) for _ in range(alea.randint(0, 3))]
            inserees = [alea.choice(options) for _ in range(alea.randint(1, 4))]
            simple = " ".join(["python", script, *args])
            avec = " ".join(["python", *inserees, script, *args])
            attendu = appeler("implementeur", RL, "Bash", {"command": simple})
            nb_differents += attendu == 2
            with self.subTest(cas=numero, simple=simple, avec=avec):
                self.assertEqual(appeler("implementeur", RL, "Bash", {"command": avec}), attendu)
        # Cas non dégénérés : des refus et des autorisations parmi les commandes tirées.
        self.assertGreater(nb_differents, 0)
        self.assertLess(nb_differents, commun.NB_CAS)


class InvariantsWindows(unittest.TestCase):
    """Windows, formes équivalentes et noms courts."""

    def test_P_formes_equivalentes(self):
        """Pour un chemin du dépôt, C:\\depot\\biome\\…, \\\\?\\C:\\…, \\\\.\\C:\\…, \\\\<hôte>\\c$\\…, \\\\?\\UNC\\<hôte>\\c$\\…
        (avec \\ ou /) donnent les mêmes décisions (Write de l'implémenteur, Read du rédacteur)."""
        alea = commun.generateur()
        for numero in range(commun.NB_CAS):
            relatif, attendu_impl, attendu_red = chemin_relatif(alea)
            arriere = relatif.replace("/", "\\")
            hote = alea.choice(("localhost", "127.0.0.1", "".join(alea.choice(LETTRES.upper() + "0123456789-")
                                                                    for _ in range(alea.randint(1, 12)))))
            # Un hôte généré ne doit pas commencer par « - » ni s'écrire « ? » ou « . » (préfixes).
            hote = hote.lstrip("-") or "PC"
            formes = [
                f"C:\\depot\\biome\\{arriere}",
                f"\\\\?\\C:\\depot\\biome\\{arriere}",
                f"\\\\.\\C:\\depot\\biome\\{arriere}",
                f"\\\\{hote}\\c$\\depot\\biome\\{arriere}",
                f"\\\\?\\UNC\\{hote}\\c$\\depot\\biome\\{arriere}",
            ]
            formes += [forme.replace("\\", "/") for forme in formes]
            for forme in formes:
                with self.subTest(cas=numero, forme=forme):
                    self.assertEqual(write_impl(RW, forme), attendu_impl)
                    self.assertEqual(read_red(RW, forme), attendu_red)

    def test_P_noms_courts_de_la_racine(self):
        """Remplacer un segment de la racine C:\\Projets perso\\biome-principal par une abréviation (dans le chemin, puis
        dans la racine donnée au blocage) ne change pas la décision."""
        alea = commun.generateur()
        segments = ("Projets perso", "biome-principal")
        for numero in range(commun.NB_CAS):
            relatif, attendu_impl, attendu_red = chemin_relatif(alea)
            arriere = relatif.replace("/", "\\")
            long = f"{RP}\\{arriere}"
            abreges = list(segments)
            remplace = alea.randrange(2)
            abreges[remplace] = abreviation(alea, segments[remplace])
            racine_courte = "C:\\" + "\\".join(abreges)
            court = f"{racine_courte}\\{arriere}"
            with self.subTest(cas=numero, chemin=court, racine=RP):
                self.assertEqual(write_impl(RP, court), attendu_impl)
                self.assertEqual(read_red(RP, court), attendu_red)
            with self.subTest(cas=numero, chemin=long, racine=racine_courte):
                self.assertEqual(write_impl(racine_courte, long), attendu_impl)
                self.assertEqual(read_red(racine_courte, long), attendu_red)

    def test_P_nom_court_dans_le_depot_refuse(self):
        """Insérer un segment en forme de nom court dans la partie relative d'un chemin du dépôt fait refuser
        Write (implémenteur) et Read (rédacteur)."""
        alea = commun.generateur()
        for numero in range(commun.NB_CAS):
            relatif, _, _ = chemin_relatif(alea)
            morceaux = relatif.split("/")
            morceaux.insert(alea.randrange(len(morceaux)), nom_court_genere(alea))
            avec = "/".join(morceaux)
            formes = ((RL, avec), (RL, f"{RL}/{avec}"), (RW, "C:\\depot\\biome\\" + avec.replace("/", "\\")))
            for racine, chemin in formes:
                with self.subTest(cas=numero, racine=racine, chemin=chemin):
                    self.assertEqual(write_impl(racine, chemin), 2)
                    self.assertEqual(read_red(racine, chemin), 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
