# SPDX-License-Identifier: MIT
"""Acceptation du palier (tranche T0.13, C1 à C4) : le vrai programme, sur ``scenarios/p0/particules.toml``.

Quatre lancements, une fois pour tout le module, avec 1, 2, 8 et 16 threads par graine. Puis, dans cet ordre, pour que
chaque défaut ait son échec à lui :

- C1 : le scénario d'acceptation réussit, avec ses vingt graines ;
- C2 : le nombre de threads ne change pas un octet du verdict ;
- C3 : les états finaux sont ceux qu'on a inscrits pour ce système dans ``scenarios/reference/`` ;
- C4 : ces fichiers sont bien écrits, et parlent des bons scénarios.

ctest le lance sous le nom ``headless:acceptation`` et donne, dans l'environnement : ``BIOME_HEADLESS`` (le programme),
``BIOME_TEST_RACINE`` (les sources) et ``BIOME_TEST_TRAVAIL`` (un dossier où écrire).
"""

from __future__ import annotations

import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

try:
    import tomllib
except ImportError:  # Python 3.10
    tomllib = None  # type: ignore[assignment]

# Un message d'échec peut contenir un accent que la console de Windows ne sait pas écrire.
for _flux in (sys.stdout, sys.stderr):
    _flux.reconfigure(errors="backslashreplace")  # type: ignore[union-attr]

PROGRAMME = os.environ["BIOME_HEADLESS"]
SCENARIOS = Path(os.environ["BIOME_TEST_RACINE"]) / "scenarios"
TRAVAIL = Path(os.environ["BIOME_TEST_TRAVAIL"])

ACCEPTATION = SCENARIOS / "p0" / "particules.toml"
NOM = "p0_particules"
THREADS = (1, 2, 8, 16)
SYSTEMES = ("linux", "windows")

#: Il arrête un programme bloqué ; il ne mesure pas la vitesse. ctest accorde 120 s aux quatre lancements.
DELAI_S = 100

#: Par nombre de threads : ce que le programme a rendu et affiché, et son ``verdict.toml`` (vide s'il manque).
ISSUES: dict[int, subprocess.CompletedProcess[str]] = {}
VERDICTS: dict[int, bytes] = {}


def setUpModule() -> None:
    dossier = Path(tempfile.mkdtemp(prefix="acceptation-", dir=TRAVAIL))
    unittest.addModuleCleanup(shutil.rmtree, dossier, ignore_errors=True)
    for threads in THREADS:
        sortie = dossier / f"threads-{threads}"
        ISSUES[threads] = subprocess.run(
            [PROGRAMME, "run", str(ACCEPTATION), "--sortie", str(sortie), "--threads", "2",
             "--threads-par-graine", str(threads)],
            stdin=subprocess.DEVNULL, capture_output=True, encoding="utf-8", timeout=DELAI_S, check=False)
        verdict = sortie / NOM / "verdict.toml"
        VERDICTS[threads] = verdict.read_bytes() if verdict.is_file() else b""


# --- Lecture, sans tomllib : Python 3.10 ne l'a pas -------------------------------------------------------------------


def lire_verdict(texte: str) -> dict:
    """``verdict.toml`` en textes : clés du début, puis listes ``criteres`` et ``graines`` (format figé, ADR-0051)."""
    verdict: dict = {"criteres": [], "graines": []}
    bloc = verdict
    for ligne in texte.splitlines():
        if ligne in ("[[criteres]]", "[[graines]]"):
            bloc = {}
            verdict[ligne.strip("[]")].append(bloc)
        elif ligne:
            cle, valeur = ligne.split(" = ", 1)
            bloc[cle] = valeur
    return verdict


def etats_finaux(verdict: bytes) -> dict[int, str]:
    """Le hash de chaque graine, dans l'ordre du verdict."""
    return {int(graine["graine"]): graine["hash"].strip('"')
            for graine in lire_verdict(verdict.decode("utf-8"))["graines"]}


def entiers(texte: str) -> list[int]:
    """Les entiers de la liste ``graines = [ … ]`` d'un fichier TOML, commentaires mis à part."""
    sans_commentaires = re.sub(r"#.*", "", texte)
    liste = re.search(r"^graines\s*=\s*\[([^]]*)]", sans_commentaires, re.MULTILINE)
    if liste is None:
        raise AssertionError("pas de liste de graines")
    return [int(nombre) for nombre in liste.group(1).replace(",", " ").split()]


def lire_scenario(fichier: Path) -> tuple[str, list[int]]:
    """Nom et graines d'un scénario du dépôt ; ses graines sont une liste, ou un jeu de ``scenarios/graines/``."""
    texte = fichier.read_text(encoding="utf-8")
    nom = re.search(r'^nom\s*=\s*"(\w+)"', texte, re.MULTILINE)
    if nom is None:
        raise AssertionError(f"{fichier.name} : pas de nom")
    jeu = re.search(r'^graines\s*=\s*"(\w+)"', texte, re.MULTILINE)
    if jeu is not None:
        texte = (SCENARIOS / "graines" / f"{jeu.group(1)}.toml").read_text(encoding="utf-8")
    return nom.group(1), entiers(texte)


def reference(systeme: str) -> Path:
    return SCENARIOS / "reference" / f"hashes-{systeme}.toml"


def lire_reference(fichier: Path) -> dict[str, dict[int, str]]:
    """Toutes les tables d'un fichier de référence, ligne à ligne. Refuse ce que ``scenarios/README.md`` ne permet pas.
    """
    tables: dict[str, dict[int, str]] = {}
    table: dict[int, str] | None = None
    for numero, ligne in enumerate(fichier.read_text(encoding="utf-8").splitlines(), start=1):
        ou = f"{fichier.name}, ligne {numero}"
        if not ligne or ligne.startswith("#"):
            continue
        if titre := re.fullmatch(r"\[([a-z][a-z0-9_]*)]", ligne):
            if titre.group(1) in tables:
                raise AssertionError(f"{ou} : table répétée")
            table = tables[titre.group(1)] = {}
        elif etat := re.fullmatch(r'(0|[1-9][0-9]*) = "(0x[0-9a-f]{16})"', ligne):
            if table is None or int(etat.group(1)) in table:
                raise AssertionError(f"{ou} : graine répétée, ou hors d'une table")
            table[int(etat.group(1))] = etat.group(2)
        else:
            raise AssertionError(f"{ou} : ni vide, ni commentaire, ni table, ni état : {ligne}")
    return tables


# --- Comparaison ------------------------------------------------------------------------------------------------------


def ecart(nom: str, fichier: str, attendus: dict[int, str], obtenus: dict[int, str]) -> str:
    """Vide si les états finaux sont les mêmes ; sinon, de quoi comprendre et corriger."""
    graines = [*attendus, *(graine for graine in obtenus if graine not in attendus)]
    differentes = [graine for graine in graines if attendus.get(graine) != obtenus.get(graine)]
    if not differentes:
        return ""
    premiere = differentes[0]
    table = "\n".join([f"[{nom}]", *(f'{graine} = "{etat}"' for graine, etat in obtenus.items())])
    return (
        f"\n{len(differentes)} graine(s) sur {len(graines)} n'ont pas l'état final inscrit dans {fichier}.\n"
        f"La première, {premiere} : attendu {attendus.get(premiere, 'aucun')}, "
        f"obtenu {obtenus.get(premiere, 'aucun')}.\n"
        "La simulation n'est donc plus la même, au dernier chiffre près. Si la tranche ne l'avait pas annoncé à sa "
        "porte,\nc'est une régression : chercher la cause, sans toucher à la référence. Sinon, recopier cette table "
        "(mode d'emploi :\nscenarios/README.md, « États de référence ») :\n\n" + table + "\n")


# --- Tests ------------------------------------------------------------------------------------------------------------


class Acceptation(unittest.TestCase):
    """Critères du palier, sur les quatre lancements. unittest suit l'ordre alphabétique : C1, C2, C3, C4."""

    maxDiff = None

    def test_C1_scenario_d_acceptation(self) -> None:
        """C1 : code 0, vingt graines, aucun refus, les deux critères remplis par toutes."""
        issue = ISSUES[1]
        self.assertEqual((issue.returncode, issue.stderr), (0, ""))
        self.assertEqual(issue.stdout.splitlines()[-1], "VERDICT reussi")
        verdict = lire_verdict(VERDICTS[1].decode("utf-8"))
        self.assertEqual((verdict["scenario"], verdict["reussi"], verdict["duree_us"]),
                         (f'"{NOM}"', "true", "2000000"))
        rempli = {"condition": '"constant_a"', "proportion_graines_min": "1.0", "graines_reussies": "20",
                  "reussi": "true"}
        self.assertEqual(verdict["criteres"], [
            {"metrique": '"energie_totale"', "valeur": "2000.0", "tolerance_relative": "1e-12", **rempli},
            {"metrique": '"particules_hors_monde"', "valeur": "0.0", "tolerance_relative": "0.0", **rempli},
        ])
        graines = verdict["graines"]
        self.assertEqual([int(graine["graine"]) for graine in graines], lire_scenario(ACCEPTATION)[1])
        self.assertEqual(len(graines), 20)
        self.assertEqual({(graine["refus"], graine["reussis"]) for graine in graines}, {("0", "[true, true]")})
        # Jugé une seconde fois, sans le programme, sur la valeur la plus défavorable de chaque graine.
        for graine in graines:
            energie, dehors = (float(valeur) for valeur in graine["valeurs"].strip("[]").split(", "))
            self.assertLessEqual(abs(energie - 2000), 2000 * 1e-12, graine["graine"])
            self.assertEqual(dehors, 0, graine["graine"])
        # Deux graines confondues, dont une réduite à 32 bits, donneraient le même monde.
        self.assertEqual(len({graine["hash"] for graine in graines}), 20)

    def test_C2_nombre_de_threads(self) -> None:
        """C2 : avec 1, 2, 8 et 16 threads par graine, le même verdict, octet pour octet."""
        self.assertNotEqual(VERDICTS[1], b"")
        for threads in THREADS[1:]:
            with self.subTest(threads_par_graine=threads):
                self.assertEqual((ISSUES[threads].returncode, ISSUES[threads].stderr), (0, ""))
                if VERDICTS[threads] != VERDICTS[1]:
                    un, plusieurs = etats_finaux(VERDICTS[1]), etats_finaux(VERDICTS[threads])
                    differentes = [graine for graine in un if un[graine] != plusieurs.get(graine)]
                    self.fail(f"le résultat dépend du nombre de threads : avec {threads} au lieu de 1, "
                              f"{len(differentes)} état(s) final(s) sur {len(un)} diffèrent {differentes}")

    def test_C3_etats_de_reference(self) -> None:
        """C3 : les vingt états finaux sont ceux inscrits pour ce système."""
        fichier = reference(platform.system().lower())
        if not fichier.is_file():
            self.skipTest(f"pas d'état de référence pour ce système : {fichier.name} n'existe pas")
        attendus = lire_reference(fichier).get(NOM, {})
        message = ecart(NOM, f"scenarios/reference/{fichier.name}", attendus, etats_finaux(VERDICTS[1]))
        if message:
            self.fail(message)  # tel quel : la table se recopie depuis le journal de la CI

    def test_C3_contre_epreuve(self) -> None:
        """C3 : un chiffre changé, une graine en moins ou en trop se voient, et le message dit tout ce qu'il faut."""
        attendus = {7: "0x00000000000000a7", 5: "0x00000000000000a5", 9223372036854775807: "0x00000000000000af"}
        self.assertEqual(ecart("p", "f.toml", attendus, dict(attendus)), "")
        absente = {graine: etat for graine, etat in attendus.items() if graine != 5}
        cas = {
            "un chiffre": ({**attendus, 5: "0x00000000000000b5"}, ["1 graine(s) sur 3", "5 : attendu "
                           "0x00000000000000a5, obtenu 0x00000000000000b5"]),
            "deux chiffres": ({**attendus, 7: "0x10000000000000a7", 5: "0x00000000000000b5"},
                              ["2 graine(s) sur 3", "7 : attendu 0x00000000000000a7, obtenu 0x10000000000000a7"]),
            "une en moins": (absente, ["1 graine(s) sur 3", "5 : attendu 0x00000000000000a5, obtenu aucun"]),
            "une en trop": ({**attendus, 6: "0x00000000000000a6"},
                            ["1 graine(s) sur 4", "6 : attendu aucun, obtenu 0x00000000000000a6"]),
            "aucune": ({}, ["3 graine(s) sur 3"]),
        }
        for nom, (obtenus, morceaux) in cas.items():
            with self.subTest(cas=nom):
                message = ecart("p", "f.toml", attendus, obtenus)
                table = "\n[p]\n" + "".join(f'{graine} = "{etat}"\n' for graine, etat in obtenus.items())
                for morceau in [*morceaux, "f.toml", "régression", table]:
                    self.assertIn(morceau, message)

    def test_C4_fichiers_de_reference(self) -> None:
        """C4 : les deux fichiers se lisent, et ont une table par scénario de palier, avec ses graines dans l'ordre."""
        scenarios = dict(lire_scenario(fichier) for fichier in sorted(SCENARIOS.glob("p*/*.toml")))
        self.assertIn(NOM, scenarios)
        for systeme in SYSTEMES:
            with self.subTest(systeme=systeme):
                tables = lire_reference(reference(systeme))
                self.assertEqual({nom: list(table) for nom, table in tables.items()}, scenarios)
                if tomllib is not None:
                    lues = tomllib.loads(reference(systeme).read_text(encoding="utf-8"))
                    self.assertEqual({nom: {str(graine): etat for graine, etat in table.items()}
                                      for nom, table in tables.items()}, lues)


if __name__ == "__main__":
    unittest.main()
