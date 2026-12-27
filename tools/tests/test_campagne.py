# SPDX-License-Identifier: MIT
"""Campagne sur un ordinateur : ``tools/campagne.py`` (T0.13, critères C9 à C12).

Aucune compilation, aucun vrai ``biome-headless`` : un seul script, ``FAUX``, joue ``cmake`` et le programme. Il lit ce
qu'il doit faire dans ``situation.json``, note chaque appel dans ``appels.jsonl``, et rend le code demandé. Le vrai
programme est lancé par ``headless:campagne``.

La mise en page du rapport est libre : ne sont cherchés que les mots, les codes, les noms et les tables que promet
l'en-tête du script. Aucune durée n'est jugée : quand un temps compte, l'horloge est fausse, et c'est le faux programme
qui l'avance.
"""

from __future__ import annotations

import contextlib
import csv
import dataclasses
import io
import json
import os
import platform
import re
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from collections.abc import Callable, Iterator
from pathlib import Path
from unittest import mock

import commun

ca = commun.importer("campagne")

#: Interpréteur des faux programmes, sans modules d'installation : démarrage plus rapide.
PYTHON = [sys.executable, "-ISB"]
SYSTEME = platform.system().lower()
AUTRE_SYSTEME = "linux" if SYSTEME == "windows" else "windows"
PROCESSEUR = platform.processor() or platform.machine()

#: Ce que FAUX écrit pendant une compilation : des octets qui ne sont pas de l'UTF-8, comme un compilateur en français
#: sous Windows, et des fins de ligne de Windows.
BRUIT = b"g\xe9n\xe9ration du code\r\nfini \xff\n"

FAUX = r'''
import json, os, re, signal, sys, time
outil, dossier, suite = sys.argv[1], sys.argv[2], sys.argv[3:]
if suite == ["--version"]:
    print("cmake version 3.31.6")
    sys.exit(0)

def lire(nom, defaut=""):
    try:
        with open(os.path.join(dossier, nom), encoding="utf-8") as fichier:
            return fichier.read()
    except FileNotFoundError:
        return defaut

def ecrire(chemin, texte, mode="w"):
    os.makedirs(os.path.dirname(chemin), exist_ok=True)
    with open(chemin, mode, encoding="utf-8", newline="\n") as fichier:
        fichier.write(texte)

def options(mots):
    return {mots[i]: mots[i + 1] for i in range(len(mots) - 1) if mots[i].startswith("-")}

def finir(regle):
    for flux, cle in ((sys.stdout, "sortie"), (sys.stderr, "erreurs")):
        flux.buffer.write(regle.get(cle, "").encode("utf-8"))
        flux.flush()
    if regle.get("bloque"):
        signal.signal(signal.SIGINT, signal.SIG_DFL)
        ecrire(os.path.join(dossier, "bloque"), "")
        time.sleep(30)
    sys.exit(regle.get("code", 0))

situation = json.loads(lire("situation.json"))
appels = [json.loads(ligne) for ligne in lire("appels.jsonl").splitlines()]
appel = {"outil": outil, "arguments": suite, "options": options(suite)}
regle = {}

if outil == "cmake":
    appel["nom"] = "compiler" if "--build" in suite else "configurer"
    ecrire(os.path.join(dossier, "appels.jsonl"), json.dumps(appel) + "\n", "a")
    for une in situation["regles"]:
        if une["nom"] == appel["nom"]:
            regle.update(une)
    sys.stdout.buffer.write(bytes(situation["bruit"]))
    sys.stdout.flush()
    if appel["nom"] == "configurer":
        ecrire(os.path.join(appel["options"]["-B"], "CMakeFiles", "3.31.6", "CMakeCXXCompiler.cmake"),
               'set(CMAKE_CXX_COMPILER_ID "Faux")\nset(CMAKE_CXX_COMPILER_VERSION "1.2.3")\n')
    elif situation["installer"]:
        programme = os.path.join(appel["options"]["--build"], "apps", "headless", "biome-headless")
        ecrire(programme, situation["installer"])
        os.chmod(programme, 0o755)
    finir(regle)

scenario = next(mot for mot in suite if mot.endswith(".toml"))
with open(scenario, encoding="utf-8") as fichier:
    nom = re.search(r'^nom = "(\w+)"', fichier.read(), re.MULTILINE).group(1)
threads = appel["options"].get("--threads-par-graine", "")
appel.update(nom=nom, scenario=os.path.abspath(scenario), sortie=os.path.abspath(appel["options"]["--sortie"]))
rang = 1 + sum((a["nom"], a["options"].get("--threads-par-graine", "")) == (nom, threads) for a in appels)
ecrire(os.path.join(dossier, "appels.jsonl"), json.dumps(appel) + "\n", "a")
for une in situation["regles"]:
    if une["nom"] == nom and une.get("threads", threads) == threads and une.get("rang", rang) == rang:
        regle.update(une)
ecrire(os.path.join(dossier, "horloge"), str(int(lire("horloge", "0")) + regle.get("duree", 8)))
resultat = os.path.join(appel["sortie"], nom)
if os.path.exists(resultat):
    finir({"code": 2, "erreurs": "biome-headless : ce dossier existe déjà\n"})
if regle.get("code", 0) in (0, 1):
    reussi = "true" if regle.get("code", 0) == 0 else "false"
    verdict = f'scenario = "{nom}"\nreussi = {reussi}\nduree_us = 2000000\n\n[[criteres]]\nmetrique = "particules"\n'
    verdict += 'condition = "au_moins"\nvaleur = 1.0\nproportion_graines_min = 1.0\ngraines_reussies = 1\n'
    verdict += f"reussi = {reussi}\n"
    for graine, etat in regle.get("etats", situation["etats"][nom]):
        verdict += f'\n[[graines]]\ngraine = {graine}\nhash = "{etat}"\nrefus = 0\nreussis = [{reussi}]\n'
        verdict += f'valeurs = [{regle.get("valeur", "3.0")}]\n'
    ecrire(os.path.join(resultat, "verdict.toml"), verdict)
    regle.setdefault("sortie", "rempli      particules, à tout instant\nVERDICT reussi\n")
finir(regle)
'''


def etats(nom: str, *graines: int) -> dict[int, str]:
    """Des états finaux inventés, tous différents."""
    return {graine: f"0x{(graine * 0x9E3779B97F4A7C15 + sum(nom.encode())) % 2**64:016x}" for graine in graines}


#: États finaux que FAUX rend, scénario par scénario ; les graines de ``p0_bille`` ne sont pas dans l'ordre croissant.
ETATS = {
    "p0_bille": etats("p0_bille", 7, 9223372036854775807, 2),
    "p0_chute": etats("p0_chute", *range(1, 91)),
    "p1_averse": etats("p1_averse", 1),
    "vitesse_foule": etats("vitesse_foule", 1),
    "temoin": etats("temoin", 1),
}
#: Scénarios de palier du dépôt d'essai, dans l'ordre où ils se lancent.
SCENARIOS = {"scenarios/p0/bille.toml": "p0_bille", "scenarios/p0/chute.toml": "p0_chute",
             "scenarios/p1/averse.toml": "p1_averse"}
FOULE = "scenarios/vitesse/foule.toml"


def table(nom: str, hashs: dict[int, str]) -> str:
    """La table attendue dans un fichier de référence ou dans un rapport, écrite sans l'aide du script."""
    return f"[{nom}]\n" + "".join(f'{graine} = "{etat}"\n' for graine, etat in hashs.items())


def reference(tables: dict[str, dict[int, str]]) -> str:
    return "# Un commentaire.\n\n" + "\n".join(table(nom, hashs) for nom, hashs in tables.items())


def scenario(nom: str) -> str:
    """Assez d'un scénario pour en trouver le nom ; un commentaire en cite un autre."""
    return f'# nom = "piege"\n\n[scenario]\nnom = "{nom}"   # le nom du dossier de résultats\nduree_s = 2\n'


class _Module:
    """Dépôt, faux programme et environnement, communs à tout le module."""

    base: Path
    depot: commun.DepotGit
    commit: str
    vcpkg: Path


def setUpModule() -> None:
    commun.TRAVAIL.mkdir(parents=True, exist_ok=True)
    _Module.base = Path(tempfile.mkdtemp(prefix="campagne-", dir=commun.TRAVAIL)).resolve()
    unittest.addModuleCleanup(commun.supprimer, _Module.base)
    _Module.vcpkg = _Module.base / "mon vcpkg"
    commun.ecrire(_Module.base, {"mon vcpkg/scripts/buildsystems/vcpkg.cmake": "", "faux.py": FAUX})
    environnement = mock.patch.dict(os.environ, commun.environnement({"VCPKG_ROOT": str(_Module.vcpkg)}))
    environnement.start()
    unittest.addModuleCleanup(environnement.stop)

    dossier = _Module.base / "dépôt à essais"
    dossier.mkdir()
    _Module.depot = commun.DepotGit(dossier)
    conformes = {nom: ETATS[nom] for nom in SCENARIOS.values()}
    faux = {nom: {graine: "0x00000000000000ff" for graine in hashs} for nom, hashs in conformes.items()}
    _Module.depot.ecrire({
        ".gitignore": "/build/\n/runs/\n",
        "conception/07 Tranches/T0.1 - Idée.md": "une idée\n",
        "libs/note.txt": "une note\n",
        "tools/campagne.py": (commun.DOSSIER_OUTILS / "campagne.py").read_bytes(),
        "scenarios/README.md": "mode d'emploi\n",
        "scenarios/p0/notes.md": "pas un scénario\n",
        "scenarios/graines/jeu.toml": "graines = [1]\n",
        "scenarios/temoins/temoin.toml": scenario("temoin"),
        FOULE: scenario("vitesse_foule"),
        **{chemin: scenario(nom) for chemin, nom in reversed(SCENARIOS.items())},
        # Celui de l'autre système est faux : le lire à la place du bon se voit.
        f"scenarios/reference/hashes-{SYSTEME}.toml": reference(conformes),
        f"scenarios/reference/hashes-{AUTRE_SYSTEME}.toml": reference(faux),
    })
    _Module.commit = _Module.depot.commit("dépôt d'essai")


@dataclasses.dataclass
class Issue:
    """Ce que laisse une campagne."""

    code: int
    ecran: list[str]  #: lignes de la sortie standard
    dossier: Path  #: de la campagne
    rapport: str
    appels: list[dict]  #: ceux de FAUX, dans l'ordre

    @property
    def premiere_ligne(self) -> str:
        return self.rapport.splitlines()[0].casefold()

    @property
    def tete(self) -> str:
        """Le rapport avant son premier tableau : la conclusion et ce qui est à regarder."""
        return "\n".join(self.rapport.splitlines()[:next(
            (rang for rang, ligne in enumerate(self.rapport.splitlines()) if ligne.startswith("|")), None)])

    @property
    def tableaux(self) -> list[str]:
        return [ligne for ligne in self.rapport.splitlines() if ligne.startswith("|")]

    def lances(self) -> list[str]:
        """Noms des compilations et des scénarios lancés, dans l'ordre."""
        return [appel["nom"] for appel in self.appels]


def horloge(dossier: Path) -> Callable[[], float]:
    """Une horloge que seul FAUX avance, par huitièmes de seconde : tous les temps sont exacts en binaire."""
    def lire() -> float:
        fichier = dossier / "horloge"
        return int(fichier.read_text(encoding="utf-8")) / 8 if fichier.exists() else 0.0
    return lire


class Essais(unittest.TestCase):
    """De quoi mener une campagne, et ce que toute campagne doit laisser."""

    maxDiff = None

    @staticmethod
    def preparer(*regles: dict) -> Path:
        """Un dossier neuf pour FAUX. Une règle vaut pour un ``nom``, au besoin pour un nombre de ``threads`` et un
        ``rang`` parmi les lancements de ce nom avec ce nombre ; elle dit ``code``, ``sortie``, ``erreurs``,
        ``etats``, ``valeur``, ``duree`` ou ``bloque``."""
        dossier = Path(tempfile.mkdtemp(prefix="essai-", dir=_Module.base))
        Essais.preparer_dans(dossier, *regles)
        return dossier

    @staticmethod
    def preparer_dans(dossier: Path, *regles: dict, installer: str = "") -> None:
        """``installer`` : contenu du programme que la compilation doit produire ; rien par défaut."""
        situation = {"regles": regles, "bruit": list(BRUIT), "installer": installer,
                     "etats": {nom: list(hashs.items()) for nom, hashs in ETATS.items()}}
        commun.ecrire(dossier, {"situation.json": json.dumps(situation)})

    @staticmethod
    def commande(outil: str, dossier: Path) -> list[str]:
        return [*PYTHON, str(_Module.base / "faux.py"), outil, str(dossier)]

    @staticmethod
    def appels(dossier: Path) -> list[dict]:
        fichier = dossier / "appels.jsonl"
        return [json.loads(ligne) for ligne in fichier.read_text(encoding="utf-8").splitlines()] \
            if fichier.exists() else []

    def mener(self, *regles: dict, points: int | None = 0, code: int | None = None, historique: bytes | None = None,
              processeurs: int = 1, tours: int = 1, fausse_horloge: bool = False, programme: bool = True,
              ecran: type[io.TextIOWrapper] = io.TextIOWrapper) -> Issue:
        """Mène une campagne dans le dépôt d'essai et vérifie son issue. ``points`` : nombre annoncé de points à
        regarder, ``None`` si le contrat ne le fixe pas ; ``code`` : par défaut, 0 sans point, 1 sinon ;
        ``programme`` : faux pour laisser le script chercher celui de la compilation."""
        dossier = self.preparer(*regles)
        sortie = dossier / "mes résultats" / "campagnes"
        if historique is not None:
            sortie.mkdir(parents=True)
            (sortie / "historique.csv").write_bytes(historique)
        flux = ecran(io.BytesIO(), encoding="utf-8", write_through=True)
        flux.dossier = dossier  # type: ignore[attr-defined]
        with contextlib.ExitStack() as pile:
            pile.enter_context(mock.patch.object(sys, "stdout", flux))
            if fausse_horloge:
                pile.enter_context(mock.patch.object(time, "perf_counter", horloge(dossier)))
                if hasattr(ca, "perf_counter"):  # « from time import perf_counter »
                    pile.enter_context(mock.patch.object(ca, "perf_counter", horloge(dossier)))
            rendu = ca.mener(_Module.depot.dossier, sortie, cmake=self.commande("cmake", dossier),
                             programme=self.commande("programme", dossier) if programme else None,
                             processeurs=processeurs, tours=tours)
        issue = self.verifier(rendu, flux.buffer.getvalue().decode("utf-8"), dossier, sortie, points)
        self.assertEqual(rendu, code if code is not None else 0 if points == 0 else 1, issue.rapport)
        self.assertIn("à regarder" if rendu else "conforme", issue.premiere_ligne)
        return issue

    def verifier(self, code: int, ecran: str, dossier: Path, sortie: Path, points: int | None) -> Issue:
        """Ce qui est vrai de toute campagne : ses fichiers, son affichage, aucun dossier temporaire oublié."""
        campagnes = [chemin for chemin in sortie.iterdir() if chemin.is_dir()]
        self.assertEqual(len(campagnes), 1, campagnes)
        campagne = campagnes[0]
        self.assertRegex(campagne.name, r"\A\d{4}-\d\d-\d\d_\d{6}\Z")
        rapport = (campagne / "rapport.md").read_bytes()
        self.assertNotIn(b"\r", rapport)
        issue = Issue(code, ecran.splitlines(), campagne, rapport.decode("utf-8"), self.appels(dossier))
        *etapes, chemin, conclusion = issue.ecran
        self.assertEqual([ligne for ligne in etapes if not ligne.startswith("ETAPE ")], [])
        self.assertTrue(chemin.startswith("RAPPORT "), chemin)
        self.assertEqual(Path(chemin.removeprefix("RAPPORT ")), campagne / "rapport.md")
        if points is None:
            self.assertRegex(conclusion, r"\AECHEC : [1-9]\d* point\(s\) à regarder\Z")
        elif points:
            self.assertEqual(conclusion, f"ECHEC : {points} point(s) à regarder")
        else:
            self.assertRegex(conclusion, r"\AOK\b")
        for appel in issue.appels:
            if appel["nom"] == "vitesse_foule":
                self.assertFalse(Path(appel["sortie"]).exists(), "les résultats chronométrés ne s'effacent pas")
        return issue

    @staticmethod
    @contextlib.contextmanager
    def fichier(relatif: str, contenu: bytes | None) -> Iterator[None]:
        """Remplace un fichier du dépôt d'essai, ou l'enlève, pour un moment."""
        chemin = _Module.depot.dossier / relatif
        avant = chemin.read_bytes()
        try:
            if contenu is None:
                chemin.unlink()
            else:
                chemin.write_bytes(contenu)
            yield
        finally:
            chemin.write_bytes(avant)


def mesure(**champs) -> ca.Mesure:
    """Une mesure de la série que donne ``Essais.mener`` avec un seul processeur."""
    return dataclasses.replace(
        ca.Mesure(date="2025-03-04_050607", commit="0123456789ab", modifie=False, processeur=PROCESSEUR, processeurs=1,
                  compilateur="Faux 1.2.3", scenario="vitesse_foule", threads=1, meilleur_ms=10**9, median_ms=10**9),
        **champs)


def historique(*mesures: ca.Mesure) -> bytes:
    return ca.ecrire_historique(mesures).encode("utf-8")


# --- C9 et C10 : fonctions pures --------------------------------------------------------------------------------------


class FonctionsPures(unittest.TestCase):
    """C9 : commandes, compilateur, niveaux, états finaux."""

    maxDiff = None

    def test_C9_commandes_de_compilation(self):
        """C9 : les options du contrat, toutes et elles seules, sous Windows et sous Linux ; ordre libre."""
        depot, vcpkg = Path("un dossier").resolve() / "biome", Path("un dossier").resolve() / "vcpkg"
        construction = depot / "build" / "campagne"
        for windows, propres in {True: ["-A x64"], False: ["-DCMAKE_BUILD_TYPE=Release"]}.items():
            with self.subTest(windows=windows):
                configurer, compiler = ca.commandes_de_compilation(depot, vcpkg, windows, ["outil", "cmake"])
                self.assertEqual(configurer[:2], ["outil", "cmake"])
                options, suite = [], iter(configurer[2:])
                for mot in suite:
                    options.append(f"{mot} {next(suite)}" if mot in ("-S", "-B", "-A") else mot)
                self.assertCountEqual(options, [
                    "--fresh", f"-S {depot}", f"-B {construction}",
                    f"-DCMAKE_TOOLCHAIN_FILE={vcpkg.as_posix()}/scripts/buildsystems/vcpkg.cmake",
                    "-DBIOME_BUILD_TESTS=OFF", "-DBIOME_WERROR=OFF", *propres])
                self.assertEqual(compiler, ["outil", "cmake", "--build", str(construction), "--config", "Release",
                                            "--parallel"])
        self.assertEqual([commande[0] for commande in ca.commandes_de_compilation(depot, vcpkg, False)],
                         ["cmake", "cmake"])

    def test_C9_compilateur(self):
        """C9 : nom et version, au milieu de lignes qui leur ressemblent ; « inconnu » s'il en manque une."""
        lignes = ['set(CMAKE_CXX_COMPILER "/usr/bin/c++")', "set(CMAKE_CXX_COMPILER_ID_RUN 1)",
                  'set(CMAKE_CXX_COMPILER_ID "{}")', 'set(CMAKE_CXX_COMPILER_VERSION "{}")',
                  'set(CMAKE_CXX_COMPILER_VERSION_INTERNAL "")', 'set(CMAKE_CXX_PLATFORM_ID "Linux")',
                  'set(CMAKE_CXX_COMPILER_FRONTEND_VARIANT "GNU")']
        def contenu(nom: str, version: str, sans: int | None = None) -> str:
            gardees = [ligne for rang, ligne in enumerate(lignes) if rang != sans]
            return "\n".join(gardees).replace('_ID "{}"', f'_ID "{nom}"').replace("{}", version) + "\n"
        with tempfile.TemporaryDirectory(dir=_Module.base) as base:
            for rang, (texte, attendu) in enumerate([
                    (contenu("MSVC", "19.44.35230.0"), "MSVC 19.44.35230.0"),
                    (contenu("Clang", "18.1.3"), "Clang 18.1.3"),
                    (contenu("Clang", "18.1.3", sans=2), "inconnu"), (contenu("Clang", "18.1.3", sans=3), "inconnu"),
                    (None, "inconnu")]):
                with self.subTest(attendu=attendu, rang=rang):
                    construction = Path(base) / str(rang)
                    if texte is not None:
                        commun.ecrire(construction, {"CMakeFiles/4.3.1/CMakeCXXCompiler.cmake": texte})
                    self.assertEqual(ca.compilateur(construction), attendu)

    def test_C9_niveaux(self):
        """C9 : 1, 2, la moitié arrondie vers le bas, tous ; sans doublon, et chacun ramené à 256 au plus."""
        for processeurs, attendus in {1: [1], 2: [1, 2], 3: [1, 2, 3], 4: [1, 2, 4], 5: [1, 2, 5], 6: [1, 2, 3, 6],
                                      7: [1, 2, 3, 7], 12: [1, 2, 6, 12], 256: [1, 2, 128, 256],
                                      300: [1, 2, 150, 256], 1024: [1, 2, 256]}.items():
            with self.subTest(processeurs=processeurs):
                self.assertEqual(ca.niveaux(processeurs), attendus)

    def test_C9_lire_hash(self):
        """C9 : table V de T0.12 ; les graines dans l'ordre du fichier, croissant ou non."""
        debut = ('scenario = "exemple"\nreussi = false\nduree_us = 2000000\n\n[[criteres]]\nmetrique = "particules"\n'
                 'condition = "au_plus"\nvaleur = 1e+23\nproportion_graines_min = 1.0\ngraines_reussies = 2\n'
                 "reussi = true\n")
        blocs = {7: ('\n[[graines]]\ngraine = 7\nhash = "0x000000000000002a"\nrefus = 0\nreussis = [true]\n'
                     "valeurs = [1e+06]\n"),
                 9223372036854775807: ('\n[[graines]]\ngraine = 9223372036854775807\nhash = "0xfedcba9876543210"\n'
                                       "refus = 1\nreussis = [true]\nvaleurs = [-0.5]\n")}
        hashs = {7: "0x000000000000002a", 9223372036854775807: "0xfedcba9876543210"}
        for ordre in ([7, 9223372036854775807], [9223372036854775807, 7]):
            with self.subTest(ordre=ordre):
                lus = ca.lire_hash(debut + "".join(blocs[graine] for graine in ordre))
                self.assertEqual(list(lus.items()), [(graine, hashs[graine]) for graine in ordre])

    def test_C9_table_et_references(self):
        """C9 : une table s'écrit comme promis ; un fichier de plusieurs se relit à l'identique, ordre compris."""
        self.assertEqual(ca.table_des_hash("p0_bille", ETATS["p0_bille"]).splitlines(),
                         table("p0_bille", ETATS["p0_bille"]).splitlines())
        hasard = commun.generateur()
        for _ in range(commun.NB_CAS):
            tables = {}
            for nom in hasard.sample(["p0_a", "p0_b", "p1_a", "p", "p0_a_2"], hasard.randint(1, 5)):
                graines = {hasard.randrange(2 ** hasard.choice([3, 32, 63])) for _ in range(hasard.randint(1, 20))}
                tables[nom] = {graine: f"0x{hasard.randrange(2 ** hasard.choice([4, 64])):016x}"
                               for graine in hasard.sample(sorted(graines), len(graines))}
            texte = "# des commentaires\n#\n"
            for nom, hashs in tables.items():
                texte += "\n" * hasard.randint(0, 2) + ca.table_des_hash(nom, hashs).rstrip("\n") + "\n"
            for nom, hashs in tables.items():
                self.assertEqual(list((ca.lire_references(texte, nom) or {}).items()), list(hashs.items()), texte)
            self.assertIsNone(ca.lire_references(texte, "p0"))
        self.assertIsNone(ca.lire_references("", "p0_a"))

    def test_C9_lignes_refusees(self):
        """C9 : toute autre ligne est refusée avec son numéro, même dans la table d'un autre scénario."""
        bon = "aaaaaaaaaaaaaaaa"
        # La ligne fautive est la 17e ; le message peut la citer, mais 17 n'y est pas.
        dans_une_table = f'# rien\n[p0_a]\n4 = "0x{bon}"\n' + "#\n" * 13
        avant_toute_table = "#\n" * 16
        fautives = [(dans_une_table, ligne) for ligne in (
            '3 = "0xaaaaaaaaaaaaaaa"', f'3 = "0x{bon}a"', f'3 = "0x{bon.upper()}"', f'3 = "{bon}"', f"3 = 0x{bon}",
            f'3 = "0x{bon}"  # un commentaire', f'graine = "0x{bon}"', "[[p0_a]]", "[p0_a", "du texte",
            f'4 = "0x{bon}"', "[p0_a]")]  # les deux dernières : graine répétée, table répétée
        fautives.append((avant_toute_table, f'4 = "0x{bon}"'))
        for debut, fautive in fautives:
            for demande in ("p0_a", "p0_b", "absent"):
                with self.subTest(ligne=fautive, demande=demande, dans_une_table=debut is dans_une_table):
                    with self.assertRaises(ca.ErreurCampagne) as refus:
                        ca.lire_references(debut + fautive + f'\n[p0_b]\n4 = "0x{bon}"\n', demande)
                    self.assertRegex(str(refus.exception), r"\b17\b")


class Historique(unittest.TestCase):
    """C10 : comparer, écrire et relire."""

    maxDiff = None

    def test_C10_table_H(self):
        """C10 : table H. La référence est la meilleure des trois premières campagnes de la série, et ne bouge plus."""
        passe = [mesure(meilleur_ms=1000, median_ms=1000, modifie=True),
                 *(mesure(meilleur_ms=temps, median_ms=mediane, commit=commit) for temps, mediane, commit in
                   [(1200, 1201, "a" * 12), (1100, 1900, "b" * 12), (1300, 1301, "c" * 12), (900, 901, "d" * 12)])]
        def comparer(serie: list[ca.Mesure], temps: int, **champs) -> tuple:
            obtenue = ca.comparer(serie, mesure(meilleur_ms=temps, median_ms=5000, commit="e" * 12, **champs))
            ecart = None if obtenue.ecart is None else round(obtenue.ecart, 6)
            return obtenue.reference_ms, ecart, obtenue.ralentie
        self.assertEqual(comparer(passe, 1210), (1100, 10.0, False))
        self.assertEqual(comparer(passe, 1211), (1100, 10.090909, True))
        self.assertEqual(comparer(passe, 990), (1100, -10.0, False))
        self.assertEqual(comparer([passe[1]], 1200), (1200, 0.0, False))
        aucune = (None, None, False)
        self.assertEqual(comparer([], 1200), aucune)
        self.assertEqual(comparer([passe[0]], 1200), aucune)
        for champs in ({"processeur": "un autre"}, {"processeurs": 2}, {"compilateur": "Faux 1.2.4"},
                       {"scenario": "vitesse_autre"}, {"threads": 2}):
            with self.subTest(**champs):
                self.assertEqual(comparer(passe, 5000, **champs), aucune)
                # Les campagnes d'une autre série ne comptent pas non plus parmi les trois premières.
                autres = [dataclasses.replace(mesure(meilleur_ms=1), **champs)] * 3
                self.assertEqual(comparer([*autres, *passe], 1210), (1100, 10.0, False))
        # Une campagne sur un dépôt modifié se compare comme une autre.
        self.assertEqual(comparer(passe, 1211, modifie=True), (1100, 10.090909, True))

    def test_C10_historique_relu_a_l_identique(self):
        """C10 : écrire puis lire ne change rien, même avec une virgule ou un guillemet dans un nom de processeur."""
        intel = "Intel64 Family 6, GenuineIntel"
        texte = ca.ecrire_historique([mesure(processeur=intel, modifie=True, meilleur_ms=5130)])
        self.assertEqual(list(csv.reader(io.StringIO(texte))), [
            ["date", "commit", "modifie", "processeur", "processeurs", "compilateur", "scenario", "threads",
             "meilleur_ms", "median_ms"],
            ["2025-03-04_050607", "0123456789ab", "oui", intel, "1", "Faux 1.2.3",
             "vitesse_foule", "1", "5130", "1000000000"]])
        self.assertNotIn("\r", texte)
        self.assertTrue(texte.endswith("\n"))
        hasard = commun.generateur()
        for cas in range(commun.NB_CAS):
            mesures = [mesure(
                date=f"2026-12-{hasard.randint(10, 28)}_{hasard.randrange(240000):06d}", modifie=hasard.random() < 0.5,
                processeur="".join(hasard.choices('Aé 6,;"\'()@', k=hasard.randint(1, 12))),
                processeurs=hasard.randint(1, 256), compilateur=hasard.choice(["MSVC 19.44.35230.0", "inconnu"]),
                threads=hasard.randint(1, 256), meilleur_ms=hasard.randrange(10**7), median_ms=hasard.randrange(10**7))
                for _ in range(cas % 8)]
            self.assertEqual(ca.lire_historique(ca.ecrire_historique(mesures)), mesures)
        self.assertEqual(ca.lire_historique(""), [])

    def test_C10_historique_refuse(self):
        """C10 : une autre première ligne, une colonne en moins ou en trop, un texte à la place d'un nombre."""
        noms, ligne, _ = ca.ecrire_historique([mesure(processeur="P")]).split("\n")
        colonnes = ligne.split(",")
        def avec(rang: int, valeur: str) -> str:
            return "\n".join([noms, ligne, ",".join([*colonnes[:rang], valeur, *colonnes[rang + 1:]]), ""])
        cas = {"sans la ligne de noms": f"{ligne}\n", "autre nom": f"{noms.replace('threads', 'fils')}\n{ligne}\n",
               "points-virgules": f"{noms}\n{ligne}\n".replace(",", ";"),
               "colonne manquante": f"{noms}\n{','.join(colonnes[:-1])}\n", "colonne en trop": f"{noms}\n{ligne},1\n",
               "ni oui ni non": avec(2, "peut-être"),
               **{f"colonne {rang} : {valeur}": avec(rang, valeur)
                  for rang in (4, 7, 8, 9) for valeur in ("vite", "1.5")}}
        for nom, texte in cas.items():
            with self.subTest(cas=nom), self.assertRaises(ca.ErreurCampagne):
                ca.lire_historique(texte)


# --- C11 : campagnes conformes ----------------------------------------------------------------------------------------


class CampagneConforme(Essais):
    """C11 : une seule campagne, sur quatre processeurs et en trois tours, regardée sous tous ses angles."""

    #: Durée de chaque lancement, en huitièmes de seconde, par nombre de threads puis par tour.
    DUREES = {1: (40, 16, 24), 2: (10, 12, 20), 4: (5, 9, 6)}

    issue: Issue

    def setUp(self):
        if not hasattr(CampagneConforme, "issue"):
            CampagneConforme.issue = self.mener(
                *({"nom": "vitesse_foule", "threads": str(threads), "rang": rang, "duree": duree}
                  for threads, durees in self.DUREES.items() for rang, duree in enumerate(durees, start=1)),
                processeurs=4, tours=3, fausse_horloge=True)
        self.campagne = CampagneConforme.issue.dossier

    def test_C11_commandes(self):
        """C11 : compiler, puis chaque scénario de palier par ordre de chemin, puis la vitesse en tours alternés."""
        appels = self.issue.appels
        depot = _Module.depot.dossier
        attendues = ca.commandes_de_compilation(depot, _Module.vcpkg, os.name == "nt", ["cmake"])
        self.assertEqual([appel["arguments"] for appel in appels[:2]], [commande[1:] for commande in attendues])
        scenarios, vitesse = appels[2:2 + len(SCENARIOS)], appels[2 + len(SCENARIOS):]
        self.assertEqual([Path(appel["scenario"]) for appel in scenarios], [depot / chemin for chemin in SCENARIOS])
        for appel in scenarios:
            self.assertEqual(appel["arguments"][0], "run")
            self.assertEqual((len(appel["arguments"]), list(appel["options"])), (4, ["--sortie"]))
            self.assertEqual(Path(appel["sortie"]), self.campagne / "scenarios")
        self.assertEqual({Path(appel["scenario"]) for appel in vitesse}, {depot / FOULE})
        self.assertEqual({appel["options"]["--threads"] for appel in vitesse}, {"1"})
        niveaux = [int(appel["options"]["--threads-par-graine"]) for appel in vitesse]
        self.assertEqual([sorted(niveaux[debut:debut + 3]) for debut in range(0, len(niveaux), 3)], [[1, 2, 4]] * 3)

    def test_C11_fichiers(self):
        """C11 : le dossier de la campagne et les résultats ; le journal, octet pour octet."""
        self.assertEqual({chemin.name for chemin in self.campagne.iterdir()},
                         {"journal.txt", "rapport.md", "scenarios"})
        self.assertEqual({chemin.name for chemin in (self.campagne / "scenarios").iterdir()}, set(SCENARIOS.values()))
        journal = (self.campagne / "journal.txt").read_bytes()
        self.assertEqual(journal.count(BRUIT), 2)
        self.assertIn("rempli      particules, à tout instant\nVERDICT reussi\n".encode(), journal)
        commandes = [ligne for ligne in journal.decode("utf-8", errors="replace").splitlines()
                     if ligne.startswith("$ ") and "faux.py" in ligne]
        self.assertEqual(len(commandes), len(self.issue.appels))
        def lisible(texte: str) -> str:  # la façon d'écrire les « \\ » de Windows est libre
            return re.sub(r"\\+", "/", texte)
        for commande, appel in zip(commandes, self.issue.appels):
            for mot in appel["arguments"]:
                self.assertIn(lisible(mot), lisible(commande))

    def test_C11_historique(self):
        """C11 : une ligne par niveau ; le meilleur temps et le temps médian, en millisecondes."""
        texte = (self.campagne.parent / "historique.csv").read_bytes().decode("utf-8")
        commune = mesure(date=self.campagne.name, commit=_Module.commit[:12], processeurs=4)
        self.assertEqual(ca.lire_historique(texte), [
            dataclasses.replace(commune, threads=1, meilleur_ms=2000, median_ms=3000),
            dataclasses.replace(commune, threads=2, meilleur_ms=1250, median_ms=1500),
            dataclasses.replace(commune, threads=4, meilleur_ms=625, median_ms=750)])

    def test_C11_rapport_et_ecran(self):
        """C11 : le rapport dit d'où viennent les mesures, une ligne par scénario, le gain ; l'écran, chaque étape."""
        rapport = self.issue.rapport
        for morceau in (_Module.commit[:7], platform.system(), PROCESSEUR, "Faux 1.2.3"):
            self.assertIn(morceau, rapport)
        self.assertNotIn("modifié", rapport)
        self.assertNotIn("sans référence", rapport)
        for chemin in SCENARIOS:
            self.assertEqual(sum(Path(chemin).name in ligne for ligne in self.issue.tableaux), 1, chemin)
        # Temps avec un thread, divisé par le temps avec n : 2 / 1,25 et 2 / 0,625.
        for gain in (r"\b1[,.]60?\b", r"\b3[,.]20?\b"):
            self.assertTrue(any(re.search(gain, ligne) for ligne in self.issue.tableaux), gain)
        etapes = [ligne for ligne in self.issue.ecran if ligne.startswith("ETAPE ")]
        self.assertGreaterEqual(len(etapes), 1 + len(SCENARIOS) + 3)  # compilation, scénarios, tours


class CampagnesConformes(Essais):
    """C11 : ce qui ne change pas le code de sortie."""

    def test_C11_historique_prolonge(self):
        """C11 : la campagne s'ajoute à la suite ; le rapport montre les dix dernières de la série, et elles seules."""
        lignes = {}
        for avant in (8, 9, 12):
            passe = historique(
                *[mesure(date="2018-01-01_000000", processeur="un autre")] * 3,
                *(mesure(date=f"{2025 if rang < 9 else 2019}-01-01_{12 - rang:06d}")
                  for rang in reversed(range(avant))))
            issue = self.mener(historique=passe)
            apres = (issue.dossier.parent / "historique.csv").read_bytes()
            self.assertTrue(apres.startswith(passe))
            self.assertEqual([une.date for une in ca.lire_historique(apres.decode("utf-8"))[avant + 3:]],
                             [issue.dossier.name])
            for annee in ("2018", "2019"):  # une autre série, puis des campagnes trop anciennes
                self.assertNotRegex(issue.rapport, rf"(?<!\d){annee}(?!\d)")
            lignes[avant] = len(issue.tableaux)
        self.assertLess(lignes[8], lignes[9])
        self.assertEqual(lignes[9], lignes[12])

    def test_C11_ralentissement(self):
        """C11 : un ralentissement se dit dès la première ligne, sans rien changer au code, au nombre de points, ni à
        l'historique ; s'il y a un point à regarder, il se dit encore avant le premier tableau."""
        lente, normale = historique(mesure(meilleur_ms=1)), historique(mesure(meilleur_ms=10**9))
        issue = self.mener(historique=lente)
        self.assertRegex(issue.premiere_ligne, r"\bralenti")
        self.assertEqual(len(ca.lire_historique((issue.dossier.parent / "historique.csv").read_text("utf-8"))), 2)
        self.assertNotRegex(self.mener(historique=normale).premiere_ligne, r"\bralenti")
        issue = self.mener({"nom": "p0_bille", "code": 77}, points=1, historique=lente)
        self.assertRegex(issue.tete.casefold(), r"\bralenti")

    def test_C11_depot_modifie(self):
        """C11 : le mot y est dès que quelque chose change hors de ``conception/``, et seulement alors."""
        depot = _Module.depot
        def essayer(cas: str, modifie: bool) -> None:
            with self.subTest(cas=cas):
                issue = self.mener()
                lue = ca.lire_historique((issue.dossier.parent / "historique.csv").read_text("utf-8"))
                self.assertEqual(([une.modifie for une in lue], "modifié" in issue.rapport), ([modifie], modifie))
        note = "conception/07 Tranches/T0.1 - Idée.md"
        with self.fichier(note, "une autre idée\n".encode()):
            nouvelle = "conception/08 Références/É.md"
            depot.ecrire({nouvelle: "nouvelle"})
            essayer("conception seule", False)
            depot.supprimer_fichier(nouvelle)
        with self.fichier("libs/note.txt", b"une autre note\n"):
            essayer("un fichier suivi", True)
        depot.ecrire({"conception.md": "un voisin, pas le dossier"})
        essayer("un fichier nouveau", True)
        depot.supprimer_fichier("conception.md")
        try:
            depot.git("mv", note, "libs/idee.md")
            essayer("une note sortie de conception", True)
        finally:
            depot.git("reset", "-q", "--hard")

    def test_C11_sans_reference(self):
        """C11 : un scénario sans table, puis un système sans fichier : « sans référence », et la table obtenue."""
        fichier = f"scenarios/reference/hashes-{SYSTEME}.toml"
        sans_bille = {nom: ETATS[nom] for nom in ("p0_chute", "p1_averse")}
        for cas, contenu, absents in (("scénario", reference(sans_bille).encode(), ["p0_bille"]),
                                      ("système", None, list(SCENARIOS.values()))):
            with self.subTest(cas=cas), self.fichier(fichier, contenu):
                issue = self.mener()
                for chemin, nom in SCENARIOS.items():
                    ligne = next(une for une in issue.tableaux if Path(chemin).name in une)
                    self.assertEqual("sans référence" in ligne, nom in absents, ligne)
                    self.assertEqual(table(nom, ETATS[nom]) in issue.rapport, nom in absents, nom)


# --- C12 : campagnes à regarder ou impossibles ------------------------------------------------------------------------


class CampagnesARegarder(Essais):
    """C12 : un cas à la fois ; le rapport est écrit chaque fois, et dit ce qui s'est passé."""

    def verifier_historique(self, issue: Issue, avant: bytes, ajoutees: int) -> None:
        """Rien n'a changé dans ce qu'il y avait avant ; ``ajoutees`` : lignes de cette campagne."""
        apres = (issue.dossier.parent / "historique.csv").read_bytes()
        self.assertEqual(apres[:len(avant)], avant)
        self.assertEqual(apres[len(avant):].count(b"\n"), ajoutees)

    def test_C12_compilation_impossible(self):
        """C12 : configurer ou compiler échoue : code 2, aucun programme lancé, le code et le journal sont cités."""
        avant = historique(mesure())
        for nom, lances in {"configurer": ["configurer"], "compiler": ["configurer", "compiler"]}.items():
            with self.subTest(etape=nom):
                issue = self.mener({"nom": nom, "code": 77}, points=1, code=2, historique=avant)
                self.assertEqual(issue.lances(), lances)
                self.assertRegex(issue.tete, r"\b77\b")
                self.assertIn("journal.txt", issue.tete)
                self.verifier_historique(issue, avant, 0)

    def test_C12_scenarios_en_echec(self):
        """C12 : un scénario en panne, un autre échoué : chacun son point, les suivants et la vitesse ont lieu."""
        avant = historique(mesure())
        issue = self.mener({"nom": "p0_bille", "code": 77, "erreurs": "première ligne\npanne à l'écriture\n"},
                           {"nom": "p0_chute", "code": 1, "sortie": "NON REMPLI  particules\nVERDICT echoue\n"},
                           points=2, historique=avant)
        self.assertEqual(issue.lances()[2:], [*SCENARIOS.values(), "vitesse_foule"])
        self.assertRegex(issue.tete, r"\b77\b")
        for morceau in ("bille", "panne à l'écriture", "chute", "VERDICT echoue"):
            self.assertIn(morceau, issue.tete)
        self.verifier_historique(issue, avant, 1)

    def test_C12_etats_differents(self):
        """C12 : des états changés, une graine en moins, une en trop ; aussi quand le scénario a échoué (code 1)."""
        chute = {graine: etat if graine > 67 else etat[:-1] + ("0" if etat[-1] != "0" else "1")
                 for graine, etat in ETATS["p0_chute"].items()}
        issue = self.mener({"nom": "p0_chute", "etats": list(chute.items())}, points=1)
        self.assertRegex(issue.tete, r"\b67\b")
        self.assertIn(table("p0_chute", chute), issue.rapport)
        self.assertNotIn(table("p0_bille", ETATS["p0_bille"]), issue.rapport)
        self.mener({"nom": "p0_chute", "etats": list(chute.items()), "code": 1}, points=2)
        self.mener({"nom": "p0_bille", "etats": list(ETATS["p0_bille"].items())[:2]},
                   {"nom": "p1_averse", "etats": [*ETATS["p1_averse"].items(), (5, "0x0000000000000005")]}, points=2)

    def test_C12_vitesse_qui_change_l_etat(self):
        """C12 : l'état final dépend du nombre de threads, ou change d'un tour à l'autre : rien dans l'historique."""
        avant = historique(mesure())
        issue = self.mener({"nom": "vitesse_foule", "threads": "2", "etats": [(1, "0x0000000000000001")]},
                           points=1, processeurs=2, historique=avant)
        self.assertIn("thread", issue.tete.casefold())
        self.verifier_historique(issue, avant, 0)
        # Un seul chiffre du verdict, qui n'est pas dans le hash.
        issue = self.mener({"nom": "vitesse_foule", "rang": 2, "valeur": "3.5"}, points=1, tours=2, historique=avant)
        self.verifier_historique(issue, avant, 0)

    def test_C12_vitesse_pas_mesuree(self):
        """C12 : un lancement chronométré échoue : l'étape s'arrête, aucune mesure n'est gardée."""
        avant = historique(mesure())
        issue = self.mener({"nom": "vitesse_foule", "threads": "2", "code": 1}, points=1, processeurs=2, tours=2,
                           historique=avant)
        vitesse = [appel["options"]["--threads-par-graine"] for appel in issue.appels
                   if appel["nom"] == "vitesse_foule"]
        self.assertIn(vitesse, (["2"], ["1", "2"]))
        self.assertIn("vitesse", issue.tete.casefold())
        self.verifier_historique(issue, avant, 0)

    def test_C12_fichiers_illisibles(self):
        """C12 : un historique ou un fichier de référence mal écrit, ou pas en UTF-8, comme après un tableur."""
        juste = historique(mesure())
        for avant in (b"date;commit\n1;2\n", juste.decode("utf-8").encode("utf-16")):
            with self.subTest(historique=avant[:12]):
                issue = self.mener(points=1, historique=avant)
                self.assertIn("historique", issue.tete.casefold())
                self.verifier_historique(issue, avant, 0)
        fichier = f"scenarios/reference/hashes-{SYSTEME}.toml"
        for contenu in (b'[p0_bille]\n7 = "0x12"\n', "# états finaux\n".encode("cp1252")):
            with self.subTest(reference=contenu), self.fichier(fichier, contenu):
                issue = self.mener(points=None, historique=juste)
                self.assertIn(f"hashes-{SYSTEME}", issue.tete)
                self.verifier_historique(issue, juste, 1)

    def test_C12_programme_bloque(self):
        """C12 : un scénario qui ne finit jamais est arrêté au bout de ``DELAI``, et la campagne continue."""
        class Ecran(io.TextIOWrapper):
            """Le délai ne devient court que pour le programme bloqué : il est changé quand le script annonce une étape,
            une fois la compilation finie et tant que ce programme n'est pas parti."""

            dossier: Path

            def write(self, texte: str) -> int:
                partis = [appel["nom"] for appel in Essais.appels(self.dossier)]
                ca.DELAI = 1.5 if "compiler" in partis and "p0_bille" not in partis else 3600
                return super().write(texte)

        with mock.patch.object(ca, "DELAI", ca.DELAI):
            issue = self.mener({"nom": "p0_bille", "bloque": True}, points=1, ecran=Ecran)
        self.assertIn("bille", issue.tete)
        self.assertEqual(issue.lances()[2:], [*SCENARIOS.values(), "vitesse_foule"])

    def test_C12_programme_absent(self):
        """C12 : la compilation dit avoir réussi, mais le programme n'est pas où on l'attend : chaque scénario et la
        vitesse sont à regarder."""
        commun.supprimer(_Module.depot.dossier / "build")
        avant = historique(mesure())
        issue = self.mener(points=len(SCENARIOS) + 1, programme=False, historique=avant)
        self.assertEqual(issue.lances(), ["configurer", "compiler"])
        for morceau in ("bille", "chute", "averse", "vitesse"):
            self.assertIn(morceau, issue.tete.casefold())
        self.verifier_historique(issue, avant, 0)

    def refuser(self, attendu: str, depot: Path, sortie: Path, dossier: Path, cmake: list[str] | None = None) -> None:
        """La campagne est impossible, le message contient ``attendu``, et rien n'a été lancé."""
        with mock.patch.object(sys, "stdout", io.StringIO()), self.assertRaisesRegex(ca.ErreurCampagne, attendu):
            ca.mener(depot, sortie, cmake=cmake or self.commande("cmake", dossier),
                     programme=self.commande("programme", dossier), processeurs=1, tours=1)
        self.assertEqual(self.appels(dossier), [])

    def test_C12_controles(self):
        """C12 : il manque ``VCPKG_ROOT``, ``cmake`` ou ``git`` : le message le nomme, rien n'est écrit."""
        dossier = self.preparer()
        vide = dossier / "vide"
        vide.mkdir()
        for cas, variables, cmake, attendu in (
                ("VCPKG_ROOT absente", {"VCPKG_ROOT": None}, None, "VCPKG_ROOT"),
                ("VCPKG_ROOT vide", {"VCPKG_ROOT": ""}, None, "VCPKG_ROOT"),
                ("un dossier sans vcpkg", {"VCPKG_ROOT": str(vide)}, None, "VCPKG_ROOT"),
                ("cmake absent", {}, [str(vide / "cmake")], "cmake"),
                ("git absent", {"PATH": str(vide)}, None, "git")):
            with self.subTest(cas=cas), mock.patch.dict(os.environ):
                for nom, valeur in variables.items():
                    os.environ.pop(nom, None)
                    if valeur is not None:
                        os.environ[nom] = valeur
                self.refuser(attendu, _Module.depot.dossier, dossier / "mes résultats" / "campagnes", dossier, cmake)
                self.assertFalse((dossier / "mes résultats").exists())

    def test_C12_dossiers_impossibles(self):
        """C12 : un dépôt que git ne lit pas : rien n'est écrit ; un dossier de campagne déjà pris, ou qui ne peut pas
        être créé."""
        dossier = self.preparer()
        commun.ecrire(dossier, {"pas un dépôt/.git": "gitdir: nulle-part\n", "un fichier": "à garder"})
        self.refuser("", dossier / "pas un dépôt", dossier / "ailleurs", dossier)
        self.assertFalse((dossier / "ailleurs").exists())
        self.refuser("", _Module.depot.dossier, dossier / "un fichier" / "campagnes", dossier)
        # Le nom est l'heure qu'il est : toutes les secondes des deux prochaines minutes sont prises.
        sortie, maintenant = dossier / "campagnes", time.time()
        pris = {time.strftime("%Y-%m-%d_%H%M%S", time.localtime(maintenant + seconde)) for seconde in range(-1, 120)}
        for nom in pris:
            (sortie / nom).mkdir(parents=True)
        self.refuser("", _Module.depot.dossier, sortie, dossier)
        self.assertEqual({chemin.relative_to(sortie).as_posix() for chemin in sortie.rglob("*")}, pris)

    @unittest.skipUnless(os.name == "posix", "un Ctrl-C ne s'envoie pas proprement à un programme sous Windows")
    def test_C12_interruption(self):
        """C12 : Ctrl-C pendant la compilation, puis pendant la vitesse : code 1, et ce qui est fait est dit."""
        enfant = ("import json, signal, sys; from pathlib import Path\n"
                  "signal.signal(signal.SIGINT, signal.default_int_handler)\n"  # lancé en arrière-plan, il l'ignorerait
                  "outils, depot, sortie, cmake, programme = json.loads(sys.argv[1])\n"
                  "sys.path.insert(0, outils); import campagne\n"
                  "sys.exit(campagne.mener(Path(depot), Path(sortie), cmake=cmake, programme=programme, processeurs=1,"
                  " tours=3))\n")
        avant = historique(mesure())
        for regle, lances in (({"nom": "compiler"}, 0), ({"nom": "vitesse_foule", "rang": 2}, len(SCENARIOS) + 2)):
            with self.subTest(pendant=regle["nom"]):
                dossier = self.preparer({**regle, "bloque": True})
                sortie = dossier / "campagnes"
                commun.ecrire(sortie, {"historique.csv": avant})
                parametres = json.dumps([str(commun.DOSSIER_OUTILS), str(_Module.depot.dossier), str(sortie),
                                         self.commande("cmake", dossier), self.commande("programme", dossier)])
                with subprocess.Popen([sys.executable, "-B", "-c", enfant, parametres], start_new_session=True,
                                      stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                      stderr=subprocess.PIPE) as processus:
                    try:
                        fin = time.monotonic() + 60
                        while not (dossier / "bloque").exists() and processus.poll() is None and time.monotonic() < fin:
                            time.sleep(0.01)
                        if processus.poll() is None:  # comme un terminal : au script et à ce qu'il a lancé
                            os.killpg(processus.pid, signal.SIGINT)
                        affiche, erreurs = processus.communicate(timeout=60)
                    finally:
                        processus.kill()
                self.assertEqual(processus.returncode, 1, erreurs.decode("utf-8", errors="replace"))
                issue = self.verifier(1, affiche.decode("utf-8"), dossier, sortie, 1)
                self.assertRegex(issue.tete.casefold(), r"interr(omp|upt)")
                self.assertEqual(len(issue.lances()[2:]), lances)
                for chemin in SCENARIOS:
                    self.assertEqual(any(Path(chemin).name in ligne for ligne in issue.tableaux), lances > 0, chemin)
                self.verifier_historique(issue, avant, 0)

    def test_C12_arguments(self):
        """C12 : arguments refusés, ou contrôle qui échoue : code 2, un message, rien d'écrit."""
        sortie = self.preparer() / "campagnes"
        for arguments, pas_lances in ((["--inconnue"], True), (["--sortie"], True), ([str(sortie)], True),
                                      (["--sortie", str(sortie)], False)):
            with self.subTest(arguments=arguments), mock.patch.dict(os.environ):
                del os.environ["VCPKG_ROOT"]  # arrête une campagne qui partirait quand même, sur le vrai dépôt
                erreurs = io.TextIOWrapper(io.BytesIO(), encoding="utf-8", write_through=True)
                with mock.patch.object(sys, "stdout", io.TextIOWrapper(io.BytesIO(), encoding="utf-8")), \
                        mock.patch.object(sys, "stderr", erreurs):
                    try:
                        code = ca.main(arguments)
                    except SystemExit as fin:
                        code = fin.code
                texte = erreurs.buffer.getvalue().decode("utf-8")
                self.assertEqual(code, 2)
                self.assertNotEqual(texte, "")
                self.assertEqual("VCPKG_ROOT" in texte, not pas_lances, texte)
                if not pas_lances:
                    self.assertRegex(texte, r"(?m)^ERREUR ")
                self.assertFalse(sortie.exists())

    @unittest.skipUnless(os.name == "posix", "un faux cmake ne se lance pas seul sous Windows")
    def test_C12_ligne_de_commande(self):
        """C12 : le script entier, lancé d'ailleurs, avec le programme qu'il vient de compiler ; ``--sortie`` part du
        dossier courant."""
        def lanceur(outil: str) -> str:
            commande = " ".join(f"'{mot}'" for mot in self.commande(outil, dossier))
            return f'#!/bin/sh\nexec {commande} "$@"\n'
        depot = _Module.depot.dossier
        for ecrit in ("runs", "build"):
            self.addCleanup(commun.supprimer, depot / ecrit)
        for arguments, regles, sortie, code in (([], [], None, 0),
                                                (["--sortie", "mes campagnes"], [{"nom": "compiler", "code": 77}],
                                                 "mes campagnes", 2)):
            with self.subTest(arguments=arguments):
                commun.supprimer(depot / "build")
                dossier = Path(tempfile.mkdtemp(prefix="essai-", dir=_Module.base))
                self.preparer_dans(dossier, *regles, installer=lanceur("programme"))
                commun.ecrire(dossier, {"bin/cmake": lanceur("cmake")})
                (dossier / "bin" / "cmake").chmod(0o755)
                chemins = os.pathsep.join([str(dossier / "bin"), os.environ["PATH"]])
                issue = commun.lancer_python(depot / "tools" / "campagne.py", *arguments, cwd=dossier,
                                             env={**os.environ, "PATH": chemins})
                self.assertEqual(issue.code, code, issue.resume())
                menee = self.verifier(code, issue.sortie, dossier,
                                      dossier / sortie if sortie else depot / "runs" / "campagnes", 1 if code else 0)
                vitesse = [nom for nom in menee.lances() if nom == "vitesse_foule"]
                self.assertEqual(len(vitesse), 0 if code else 5 * len(ca.niveaux(os.cpu_count() or 1)))
                self.assertNotIn("modifié", menee.rapport)


if __name__ == "__main__":
    unittest.main()
