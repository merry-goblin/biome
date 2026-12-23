# SPDX-License-Identifier: MIT
"""Coût des benchmarks en instructions : ``tools/mesurer_instructions.py`` et étape de CI (T0.8, interfaces M et G,
critères C18 et C19).

Aucune compilation, aucun appel au vrai Valgrind : un faux Valgrind et un faux
benchmark, écrits en Python, jouent chaque situation d'après le nom du cas. Le
texte des messages n'est pas figé, sauf les préfixes et les lignes écrits dans le
contrat (en-tête du script). La fonction ``defauts_cout`` vérifie l'étape de CI ;
elle est appliquée au fichier du dépôt de travail, et contrôlée sur le workflow
conforme de ``outils:ci_conditions`` et sur des variantes fautives.
"""

from __future__ import annotations

import io
import json
import os
import re
import shlex
import sys
import unittest
from pathlib import Path
from unittest import mock

import commun
import test_ci
import test_ci_conditions
import test_ci_windows

mi = commun.importer("mesurer_instructions")

#: Interpréteur des faux programmes, sans modules d'installation : démarrage plus rapide.
PYTHON = [sys.executable, "-ISB"]
COMPTE = 2_000_000

#: Faux Valgrind : refuse (code 97) toute autre commande que celle du contrat, puis joue le cas nommé.
FAUX_VALGRIND = f"""#!{sys.executable} -ISB
import os, sys, time
suite = sys.argv[1:]
options = []
while suite and suite[0].startswith("--"):
    options.append(suite.pop(0))
fichiers = [o.split("=", 1)[1] for o in options if o.startswith("--cachegrind-out-file=")]
autres = sorted(o for o in options if not o.startswith("--cachegrind-out-file="))
if (len(fichiers) != 1 or autres != ["--cache-sim=no", "--instr-at-start=no", "--tool=cachegrind"]
        or len(suite) < 2 or not os.path.isfile(suite[-2])):
    sys.exit(97)
nom = suite[-1]
if nom == "cas lent":
    time.sleep(3)
if nom != "sans fichier":
    compte = {mi.PLANCHER} - 1 if nom == "zone vide" else {COMPTE}
    with open(fichiers[0], "w", encoding="utf-8") as sortie:
        sortie.write(f"cmd: ./banc {{nom}}\\nevents: Ir\\nfl=x\\nsummary: {{compte}}\\n")
sys.exit(3 if nom == "plante" else 0)
"""

#: Faux benchmark : refuse (code 96) tout autre appel que la liste des cas ; un premier argument facultatif choisit la
#: situation.
FAUX_BANC = f"""#!{sys.executable} -ISB
import sys
suite = sys.argv[1:]
situation = "" if suite[:1] == ["--list-tests"] else suite.pop(0)
if suite != ["--list-tests", "--verbosity", "quiet"]:
    sys.exit(96)
if situation != "vide":
    print("un cas")
    print("plante")
    print("autre-cas_2")
sys.exit(1 if situation == "echec" else 0)
"""

#: Fichier de sortie de Cachegrind, réduit à l'essentiel.
SORTIE = "cmd: ./banc summary: 5\nevents: Ir\nfl=x\nfn=y\n12 34\nsummary: {}\n"


def appeler(*arguments: str) -> tuple[int, str, str]:
    """Code de sortie, sortie standard et sortie d'erreur de ``main`` (les deux lues en UTF-8)."""
    flux = [io.TextIOWrapper(io.BytesIO(), encoding="utf-8", write_through=True) for _ in range(2)]
    with mock.patch.object(sys, "stdout", flux[0]), mock.patch.object(sys, "stderr", flux[1]):
        try:
            code = mi.main(list(arguments))
        except SystemExit as sortie:
            code = sortie.code
    for f in flux:
        f.flush()
    return code, *(f.buffer.getvalue().decode("utf-8") for f in flux)


def chiffres(ligne: str) -> str:
    """Ligne sans séparateur de milliers éventuel."""
    return re.sub(r"(?<=\d)[ _,.'\u00a0\u202f](?=\d{3}(?!\d))", "", ligne)


class LectureEtMesure(unittest.TestCase):
    """C18 : lire un compte, trouver les benchmarks, lister et mesurer leurs cas."""

    @classmethod
    def setUpClass(cls):
        cls.dossier = commun.dossier_neuf("mesure_instructions")
        commun.ecrire(cls.dossier, {"valgrind.py": FAUX_VALGRIND, "banc.py": FAUX_BANC})
        cls.valgrind = [*PYTHON, str(cls.dossier / "valgrind.py")]
        cls.banc = [*PYTHON, str(cls.dossier / "banc.py")]
        cls.absent = str(cls.dossier / "programme-absent")

    def test_C18_lire_compte(self):
        """C18 : total de Ir, à n'importe quelle place ; juste au plancher admis, juste en dessous refusé ; lignes
        manquantes, incomplètes ou illisibles refusées."""
        self.assertEqual(mi.lire_compte(SORTIE.format(14067903)), 14067903)
        self.assertEqual(mi.lire_compte(SORTIE.format(mi.PLANCHER)), mi.PLANCHER)
        plusieurs = SORTIE.replace("events: Ir", "events: Dr Ir Dw").format("7 1234567 8")
        self.assertEqual(mi.lire_compte(plusieurs), 1234567)
        conforme = SORTIE.format(COMPTE)
        for nom, texte in {
            "sous le plancher": SORTIE.format(mi.PLANCHER - 1),
            "sans events": conforme.replace("events: Ir\n", ""),
            "sans summary": conforme.replace(f"\nsummary: {COMPTE}", ""),
            "summary trop courte": plusieurs.replace(" 8\n", "\n"),
            "summary trop longue": SORTIE.format(f"{COMPTE} 5"),
            "sans Ir": conforme.replace("events: Ir", "events: Dr"),
            "total illisible": SORTIE.format("beaucoup"),
            "fichier vide": "",
        }.items():
            with self.subTest(cas=nom), self.assertRaises(mi.ErreurMesure):
                mi.lire_compte(texte)

    def test_C18_programmes(self):
        """C18 : benchmarks construits, triés par brique, avec ou sans .exe ; erreur s'il n'y en a aucun."""
        build = self.dossier / "build"
        commun.ecrire(build, {"libs/spatial/alife_spatial_bench": "", "libs/core/alife_core_bench.exe": "",
                              "libs/core/alife_core_tests": "", "libs/geo/alife_core_bench": "",
                              "apps/x/alife_x_bench": "", "libs/spatial/alife_spatial_bench.pdb": ""})
        trouves = mi.programmes(build)
        self.assertEqual([brique for brique, _ in trouves], ["core", "spatial"])
        self.assertEqual([[Path(mot).resolve() for mot in commande] for _, commande in trouves],
                         [[(build / "libs/core/alife_core_bench.exe").resolve()],
                          [(build / "libs/spatial/alife_spatial_bench").resolve()]])
        for vide in (self.dossier / "build" / "apps", self.dossier / "build-absent"):
            with self.subTest(dossier=vide.name), self.assertRaises(mi.ErreurConfiguration):
                mi.programmes(vide)

    def test_C18_noms_des_cas(self):
        """C18 : noms dans l'ordre donné par le programme ; erreur si la liste échoue, est vide ou ne se lance pas."""
        self.assertEqual(mi.noms_des_cas(self.banc), ["un cas", "plante", "autre-cas_2"])
        for programme in ([*self.banc, "echec"], [*self.banc, "vide"], [self.absent]):
            with self.subTest(programme=programme[-1]), self.assertRaises(mi.ErreurMesure):
                mi.noms_des_cas(programme)

    def test_C18_mesurer_cas(self):
        """C18 : commande du contrat ; refus d'un code non nul malgré un fichier complet, d'un fichier absent, d'une
        zone vide, d'un cas trop long, d'un nom que Catch2 lirait comme un filtre ; Valgrind absent."""
        self.assertEqual(mi.mesurer_cas(self.valgrind, self.banc, "10 cas_de-test"), COMPTE)
        for nom in ("plante", "sans fichier", "zone vide", "cas*", "cas [x]", "un, deux", "~cas", "été", "a:b"):
            with self.subTest(nom=nom), self.assertRaises(mi.ErreurMesure):
                mi.mesurer_cas(self.valgrind, self.banc, nom)
        with mock.patch.object(mi, "DELAI", 0.1), self.assertRaises(mi.ErreurMesure):
            mi.mesurer_cas(self.valgrind, self.banc, "cas lent")
        with self.assertRaises(mi.ErreurConfiguration):
            mi.mesurer_cas([self.absent], self.banc, "un cas")

    def test_C18_mesurer(self):
        """C18 : un cas en échec est noté avec sa raison sans arrêter les autres ; une liste en échec aussi, sous le
        nom <brique>:*."""
        mesures = mi.mesurer(self.valgrind, [("core", self.banc), ("spatial", [*self.banc, "echec"])])
        self.assertEqual(mesures.comptes, {"core:un cas": COMPTE, "core:autre-cas_2": COMPTE})
        self.assertEqual(set(mesures.echecs), {"core:plante", "spatial:*"})
        for raison in mesures.echecs.values():
            self.assertRegex(raison, r"\A.+\Z")
        with self.assertRaises(mi.ErreurConfiguration):
            mi.mesurer([self.absent], [("core", self.banc)])

    def test_C18_main_mesurer(self):
        """C18 : code 0 et raison notée même si un benchmark ne se lance pas ; code 2 sans aucun benchmark."""
        build, sortie = self.dossier / "build-main", self.dossier / "mesures.json"
        commun.ecrire(build, {"libs/core/alife_core_bench": "pas un programme"})
        code, texte, _ = appeler("mesurer", "--build", str(build), "--sortie", str(sortie),
                                 "--valgrind", sys.executable)
        self.assertEqual(code, 0)
        self.assertRegex(texte, r"(?m)^NON MESURE core:\* : .+$")
        self.assertEqual(set(json.loads(sortie.read_text(encoding="utf-8"))["echecs"]), {"core:*"})
        code, _, erreur = appeler("mesurer", "--build", str(self.dossier / "build-absent"), "--sortie", str(sortie))
        self.assertEqual(code, 2)
        self.assertRegex(erreur, r"(?m)^ERREUR ")

    @unittest.skipUnless(os.name == "posix", "un script Python ne se lance pas seul sous Windows")
    def test_C18_main_mesurer_complet(self):
        """C18 : la commande entière, avec un benchmark et un Valgrind qui se lancent ; Valgrind introuvable : code 2."""
        build, sortie = self.dossier / "build-complet", self.dossier / "complet.json"
        commun.ecrire(build, {"libs/core/alife_core_bench": FAUX_BANC, "valgrind": FAUX_VALGRIND})
        for programme in (build / "libs/core/alife_core_bench", build / "valgrind"):
            programme.chmod(0o755)
        arguments = ("mesurer", "--build", str(build), "--sortie", str(sortie), "--valgrind")
        code, texte, _ = appeler(*arguments, str(build / "valgrind"))
        self.assertEqual(code, 0)
        self.assertRegex(texte, rf"(?m)^COMPTE core:un cas : {COMPTE}$")
        self.assertRegex(texte, r"(?m)^NON MESURE core:plante : .+$")
        mesures = mi.lire_mesures(sortie.read_text(encoding="utf-8"))
        self.assertEqual(mesures.comptes, {"core:un cas": COMPTE, "core:autre-cas_2": COMPTE})
        code, _, erreur = appeler(*arguments, self.absent)
        self.assertEqual(code, 2)
        self.assertRegex(erreur, r"(?m)^ERREUR ")


class Comparaison(unittest.TestCase):
    """C18 : juger la tête par rapport à la base, écrire et relire les mesures."""

    def juger(self, base: dict[str, int], tete: dict[str, int], echecs: dict[str, str] | None = None, **reglage):
        return mi.comparer(mi.Mesures(comptes=base), mi.Mesures(comptes=tete, echecs=echecs or {}), **reglage)

    def test_C18_comparer_lignes(self):
        """C18 : une ligne par cas, dans l'ordre des noms, avec son préfixe, ses comptes et son écart ; puis ECHEC."""
        base = mi.Mesures({"a:baisse": 4_000_000, "a:disparu": 5_000_000, "a:hausse": 2_000_000, "a:rate": 6_000_000},
                          {"b:nouveau": "squelette"})
        tete = mi.Mesures({"b:nouveau": 1_234_567, "a:hausse": 3_000_000, "a:baisse": 3_000_000},
                          {"a:rate": "plantage", "b:rate aussi": "plantage"})
        verdict = mi.comparer(base, tete)
        self.assertFalse(verdict.conforme)
        attendus = (("MESURE", "a:baisse", "4000000", "3000000"), ("DISPARU", "a:disparu"),
                    ("HAUSSE", "a:hausse", "2000000", "3000000"), ("NON MESURE", "a:rate"),
                    ("SANS BASE", "b:nouveau", "1234567"), ("NON MESURE", "b:rate aussi"), ("ECHEC",))
        self.assertEqual(len(verdict.lignes), len(attendus), verdict.lignes)
        for ligne, (prefixe, *contenu) in zip(verdict.lignes, attendus):
            with self.subTest(attendu=prefixe, ligne=ligne):
                self.assertTrue(ligne.startswith(prefixe + " "))
                for morceau in contenu:
                    self.assertIn(morceau, chiffres(ligne))
        self.assertRegex(verdict.lignes[0], r"25([.,]0+)?\s*%")
        self.assertRegex(verdict.lignes[2], r"50([.,]0+)?\s*%")

    def test_C18_comparer_verdicts(self):
        """C18 : hausse de 10 % exactement admise, une instruction de plus refusée, en entiers exacts ; baisse et cas
        nouveau admis ; chaque manquement seul suffit ; rien de comparable est un manquement."""
        un, grand = {"a:x": 1_000_000}, 10**17
        nouveau = {"a:x": 1_000_000, "b:y": 5_000_000}
        cas = {
            "égalité": (self.juger(un, un), True),
            "10 % exactement": (self.juger(un, {"a:x": 1_100_000}), True),
            "une instruction de plus": (self.juger(un, {"a:x": 1_100_001}), False),
            "une de plus, grand nombre": (self.juger({"a:x": grand}, {"a:x": grand // 10 * 11 + 1}), False),
            "baisse de moitié": (self.juger({"a:x": 4_000_000}, {"a:x": 2_000_000}), True),
            "seuil de 20 %": (self.juger(un, {"a:x": 1_150_000}, seuil=20), True),
            "seuil nul": (self.juger(un, {"a:x": 1_000_001}, seuil=0), False),
            "nouveau": (self.juger(un, nouveau), True),
            "disparu": (self.juger(nouveau, un), False),
            "non mesuré": (self.juger(nouveau, un, {"b:y": "plantage"}), False),
            "non mesuré et nouveau": (self.juger(un, un, {"b:y": "plantage"}), False),
            "rien de comparable": (self.juger({}, un), False),
            "aucune mesure": (self.juger({}, {}), False),
        }
        for nom, (verdict, conforme) in cas.items():
            with self.subTest(cas=nom, lignes=verdict.lignes):
                self.assertIs(verdict.conforme, conforme)
                self.assertTrue(verdict.lignes[-1].startswith("OK" if conforme else "ECHEC"))

    def test_C18_json(self):
        """C18 : mesures relues à l'identique ; objet à deux clés ; toute autre forme refusée."""
        mesures = mi.Mesures({"core:un cas": 123456789012}, {"spatial:*": "code 3 : arrêt « brutal »"})
        texte = mi.ecrire_mesures(mesures)
        self.assertEqual(mi.lire_mesures(texte), mesures)
        self.assertEqual(json.loads(texte), {"comptes": mesures.comptes, "echecs": mesures.echecs})
        for faux in ("", "pas du JSON", "[]", '{"comptes": {}}', '{"echecs": {}}', '{"comptes": [], "echecs": {}}',
                     '{"comptes": {"a": "12"}, "echecs": {}}', '{"comptes": {"a": 1.5}, "echecs": {}}',
                     '{"comptes": {}, "echecs": {"a": 3}}'):
            with self.subTest(texte=faux), self.assertRaises(mi.ErreurConfiguration):
                mi.lire_mesures(faux)

    def test_C18_main_comparer(self):
        """C18 : codes de sortie 0, 1 et 2 ; seuil ; ligne ERREUR pour un fichier absent ou mal formé et pour des
        arguments invalides ; même verdict en lançant le script."""
        dossier = commun.dossier_neuf("mesure_instructions_comparer")
        contenus = {"base": {"a:x": 1_000_000}, "bonne": {"a:x": 1_100_000}, "haute": {"a:x": 1_150_000}}
        commun.ecrire(dossier, {f"{nom}.json": mi.ecrire_mesures(mi.Mesures(comptes=comptes))
                                for nom, comptes in contenus.items()})
        commun.ecrire(dossier, {"mauvais.json": "{"})

        def arguments(tete: str, *autres: str) -> list[str]:
            return ["comparer", "--base", str(dossier / "base.json"), "--tete", str(dossier / f"{tete}.json"), *autres]

        for attendu, prefixe, appel in ((0, "OK", arguments("bonne")), (1, "ECHEC", arguments("haute")),
                                        (0, "OK", arguments("haute", "--seuil", "20"))):
            with self.subTest(code=attendu, appel=appel[4:]):
                code, sortie, _ = appeler(*appel)
                self.assertEqual(code, attendu)
                self.assertTrue(sortie.splitlines()[-1].startswith(prefixe), sortie)
        for appel in (arguments("absent"), arguments("mauvais"), arguments("bonne")[:3], ["inconnue"]):
            with self.subTest(erreur=appel[-1]):
                code, _, erreur = appeler(*appel)
                self.assertEqual(code, 2)
                self.assertRegex(erreur, r"(?m)^ERREUR ")
        res = commun.lancer_python(commun.script("mesurer_instructions"), *arguments("haute"))
        self.assertEqual(res.code, 1, res.resume())
        self.assertTrue(res.sortie_octets.decode("utf-8").splitlines()[-1].startswith("ECHEC"), res.resume())


# ---------------------------------------------------------------------------
# C19 : étape de CI
# ---------------------------------------------------------------------------

SCRIPT = "tete/tools/mesurer_instructions.py"
#: Interface G : les trois commandes de l'étape, dans l'ordre.
COMMANDES = [
    ["python", SCRIPT, "mesurer", "--build", "porte/build/release", "--sortie", "instructions-porte.json"],
    ["python", SCRIPT, "mesurer", "--build", "tete/build/release", "--sortie", "instructions-tete.json"],
    ["python", SCRIPT, "comparer", "--base", "instructions-porte.json", "--tete", "instructions-tete.json"],
]


def defauts_cout(texte: str) -> list[str]:
    """Manquements du job integrite à l'interface G ; liste vide si conforme."""
    job = test_ci.jobs(test_ci_windows.sans_commentaires(texte)).get("integrite", [])
    etapes = test_ci_windows.etapes(job)
    commandes = [test_ci_conditions.commandes(etape) for etape in etapes]

    def rangs(motif: str) -> list[int]:
        return [k for k, lignes in enumerate(commandes) if any(re.search(motif, ligne) for ligne in lignes)]

    compilations = rangs(r"\bcmake --build --preset release\b")
    mesures = rangs(re.escape("mesurer_instructions.py"))
    if len(compilations) != 1 or len(mesures) != 1:
        return [f"{len(compilations)} étape(s) de compilation et {len(mesures)} étape(s) de mesure au lieu d'une"]
    compilation, mesure = compilations[0], mesures[0]
    defauts: list[str] = []
    installations = rangs(r"\bapt-get install\b.*\svalgrind(\s|$)")
    if not installations or installations[0] > compilation:
        defauts.append("valgrind n'est pas installé avant la compilation")
    configurations = [shlex.split(ligne) for lignes in commandes for ligne in lignes
                      if re.search(r"\bcmake --preset release\b", ligne)]
    if not configurations or not all("-DBIOME_BUILD_BENCHMARKS=ON" in mots for mots in configurations):
        defauts.append("benchmarks non construits (-DBIOME_BUILD_BENCHMARKS=ON absent)")
    if not re.search(r"\bfor \w+ in (porte tete|tete porte)\b", "\n".join(commandes[compilation])):
        defauts.append("les deux arbres, porte et tete, ne sont pas construits par la même étape")
    if mesure <= compilation:
        defauts.append("mesure avant la compilation")
    condition = test_ci_conditions.normaliser(test_ci_windows.condition(etapes[mesure]))
    if condition != test_ci_conditions.CONDITION_PORTE:
        defauts.append(f"condition de l'étape de mesure : « {condition} »")
    if [shlex.split(ligne) for ligne in commandes[mesure]] != COMMANDES:
        defauts.append(f"commandes de mesure : {commandes[mesure]}")
    return defauts


class EtapeDeCI(unittest.TestCase):
    """C19 : le job integrite mesure la porte, puis la tête, et les compare."""

    def test_C19_workflow_du_depot(self):
        """C19 : valgrind installé, benchmarks construits dans les deux arbres, puis les trois commandes de l'interface
        G, dans cet ordre et avec ces dossiers."""
        defauts = defauts_cout(test_ci.CHEMIN_CI.read_text(encoding="utf-8"))
        self.assertEqual(defauts, [], "\n".join(defauts))

    def test_C19_controle_du_controle(self):
        """Contrôle de la vérification : le workflow conforme passe ; chaque variante fautive est détectée."""
        conforme = test_ci_conditions.CI_CONFORME
        self.assertEqual(defauts_cout(conforme), [])
        debut, etape = conforme.rsplit("      - name: Coût", 1)
        etape = "      - name: Coût" + etape
        compilation = "      - name: Tests découverts"
        comparer = f"          {shlex.join(COMMANDES[2])}\n"
        lignes = etape.splitlines(keepends=True)
        fautes = {
            "étape absente": debut,
            "comparaison absente": conforme.replace(comparer, ""),
            "comparaison en commentaire": conforme.replace(comparer, comparer.replace("python", "# python")),
            "base et tête échangées": conforme.replace("--base instructions-porte.json --tete instructions-tete.json",
                                                       "--base instructions-tete.json --tete instructions-porte.json"),
            "tête mesurée deux fois": conforme.replace("--build porte/build", "--build tete/build"),
            "comparaison avant la mesure": debut + "".join(lignes[:3] + [lignes[5], *lignes[3:5]]),
            "seuil relevé": conforme.replace(comparer, comparer.replace("\n", " --seuil 50\n")),
            "étape avant la compilation": debut.replace(compilation, etape + compilation),
            "étape sans condition": debut + etape.replace("        if: steps.porte.outputs.commit != ''\n", ""),
            "valgrind non installé": conforme.replace(" valgrind\n", "\n"),
            "benchmarks non construits": conforme.replace(" -DBIOME_BUILD_BENCHMARKS=ON", ""),
            "benchmarks désactivés": conforme.replace("BENCHMARKS=ON", "BENCHMARKS=OFF"),
            "un seul arbre": conforme.replace("in porte tete;", "in tete;"),
        }
        for nom, texte in fautes.items():
            with self.subTest(faute=nom):
                self.assertNotEqual(texte, conforme, "variante identique au workflow conforme")
                self.assertNotEqual(defauts_cout(texte), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
