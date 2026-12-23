# SPDX-License-Identifier: MIT
"""Durée des tests : presets, délai de chaque test et CI (T0.17, interfaces P, D et G, critères C1, C2 et C4).

Trois fonctions rendent la liste des manquements d'un texte : ``defauts_presets``
(``CMakePresets.json``), ``defauts_delais`` (liste JSON de ctest de la
construction en cours) et ``defauts_etapes`` (``ci.yml``, découpé par les
modules ``test_ci`` et ``test_ci_windows``, inchangés). Chacune est appliquée au
dépôt de travail, et contrôlée sur un texte conforme et quelques variantes
fautives. Ni le nom des étapes ni l'ordre des arguments de ctest ne comptent.
"""

from __future__ import annotations

import json
import os
import re
import shlex
import unittest

import commun
import test_ci
import test_ci_windows

# ---------------------------------------------------------------------------
# C1 : presets de test
# ---------------------------------------------------------------------------

PRESETS = ("debug", "release", "asan", "tsan", "win-debug", "win-release")


def defauts_presets(texte: str) -> list[str]:
    """Manquements de CMakePresets.json à l'interface P ; liste vide si conforme."""
    presets = {p["name"]: p for p in json.loads(texte).get("testPresets", [])}
    base = presets.pop("test-base", {})
    defauts = [f"preset de test {nom} absent" for nom in PRESETS if nom not in presets]
    execution = base.get("execution", {})
    for cle, attendu in (("jobs", 4), ("noTestsAction", "error")):
        if execution.get(cle) != attendu:
            defauts.append(f"test-base : execution.{cle} vaut {execution.get(cle)!r} au lieu de {attendu!r}")
    if "filter" in base:
        defauts.append("test-base : filter interdit (il cacherait des tests)")
    for nom, preset in presets.items():
        if preset.get("inherits") not in ("test-base", ["test-base"]):
            defauts.append(f"{nom} : n'hérite pas de test-base")
        defauts += [f"{nom} : {cle} interdit" for cle in ("execution", "filter") if cle in preset]
    return defauts


# ---------------------------------------------------------------------------
# C2 : délai de chaque test
# ---------------------------------------------------------------------------

def defauts_delais(texte: str) -> list[str]:
    """Tests de la liste ``ctest --show-only=json-v1`` dont le délai manque ou sort des bornes ; vide si conforme."""
    defauts: list[str] = []
    nb_core = nb_outils = 0
    for test in json.loads(texte)["tests"]:
        nom = test["name"]
        proprietes = {p["name"]: p["value"] for p in test.get("properties", [])}
        delai, etiquettes = proprietes.get("TIMEOUT", 0), proprietes.get("LABELS", [])
        cas_core = nom.startswith("core:") and not etiquettes
        nb_core += cas_core
        nb_outils += "outils" in etiquettes
        borne = 1200 if "outils" in etiquettes else 600
        if delai <= 0:
            defauts.append(f"test sans délai : {nom}")
        elif cas_core and delai != 60:
            defauts.append(f"délai de {delai} s au lieu de 60 : {nom}")
        elif delai > borne:
            defauts.append(f"délai de {delai} s, plus de {borne} : {nom}")
    if not nb_core or not nb_outils:
        defauts.append(f"liste incomplète : {nb_core} cas de core, {nb_outils} garde-fous")
    return defauts


# ---------------------------------------------------------------------------
# C4 : étapes ctest de la CI
# ---------------------------------------------------------------------------

EXCLUSION = "^outils$"
#: Interface G : pour chaque job, les presets testés et si les garde-fous y tournent.
ETAPES = {"linux": {"release": True, "asan": False, "tsan": False},
          "windows": {"win-release": False, "win-debug": True}}
CONDITION_MATRICE = re.compile(r"(?:\$\{\{\s*)?matrix\.preset\s*([!=]=)\s*'([\w-]+)'(?:\s*\}\})?")


def appels_ctest(etape: str, preset: str) -> list[list[str]]:
    """Arguments de chaque appel à ctest de la clé ``run`` d'une étape, pour une valeur de la matrice."""
    lignes = re.sub(r"\$\{\{\s*matrix\.preset\s*\}\}", preset, etape).splitlines()
    for k, ligne in enumerate(lignes):
        cle = re.match(r"^(\s*(?:-\s+)?)run\s*:\s*(.*)$", ligne)
        if cle:
            break
    else:
        return []
    suite: list[str] = []
    for ligne in lignes[k + 1:]:
        if ligne.strip() and len(ligne) - len(ligne.lstrip()) <= len(cle.group(1)):
            break
        suite.append(ligne.strip())
    # « | » garde les fins de ligne ; « > » ou une valeur sur la ligne de la clé les remplace par des espaces.
    bloc = cle.group(2).startswith("|")
    commandes = suite if bloc else [" ".join([re.sub(r"^>[+-]?\s*$", "", cle.group(2)), *suite])]
    trouves = [re.search(r"(?:^|\s)ctest(\s.*)", commande) for commande in commandes]
    return [shlex.split(t.group(1)) for t in trouves if t]


def lire_arguments(arguments: list[str]) -> tuple[str, list[str], list[str]]:
    """Preset, motifs de -LE et arguments non prévus par l'interface G (``-j <n>`` est admis, pour le repli Windows)."""
    preset, exclus, autres = "", [], []
    suite = iter(arguments)
    for argument in suite:
        if argument == "--preset":
            preset = next(suite, "")
        elif argument == "-LE":
            exclus.append(next(suite, ""))
        elif argument == "-j" or re.fullmatch(r"-j\d+", argument):
            nombre = argument[2:] or next(suite, "")
            if not re.fullmatch(r"[1-9]\d*", nombre):
                autres.append(f"-j {nombre}")
        else:
            autres.append(argument)
    return preset, exclus, autres


def etape_active(condition: str, preset: str) -> bool:
    """L'étape tourne-t-elle pour ce preset ? La condition de l'étape Debug est vérifiée par ``outils:ci_windows``."""
    matrice = CONDITION_MATRICE.fullmatch(condition)
    if matrice:
        return (matrice.group(2) == preset) == (matrice.group(1) == "==")
    return not condition or preset == "win-debug"


def defauts_etapes(texte: str) -> list[str]:
    """Manquements des étapes ctest du workflow à l'interface G ; liste vide si conforme."""
    defauts: list[str] = []
    trouves = test_ci.jobs(test_ci_windows.sans_commentaires(texte))
    for job, attendus in ETAPES.items():
        lignes = trouves.get(job, [])
        etapes = [e for e in test_ci_windows.etapes(lignes) if appels_ctest(e, "")]
        if len(etapes) != 2:
            defauts.append(f"job {job} : {len(etapes)} étape(s) ctest au lieu de deux")
        if job == "linux":
            matrice = re.search(r"^\s*preset\s*:\s*\[([^\]]*)\]", "\n".join(lignes), flags=re.M)
            presets = {p.strip(" '\"") for p in matrice.group(1).split(",")} if matrice else set()
            if presets != set(attendus):
                defauts.append(f"job linux : presets de la matrice {sorted(presets)} au lieu de {sorted(attendus)}")
        for preset, garde_fous in attendus.items():
            appels = [lire_arguments(a) for e in etapes if etape_active(test_ci_windows.condition(e), preset)
                      for a in appels_ctest(e, preset)]
            appels = [a for a in appels if a[0] == preset]
            if len(appels) != 1:
                defauts.append(f"job {job} : ctest --preset {preset} lancé {len(appels)} fois au lieu d'une")
            for _, exclus, autres in appels:
                if exclus != ([] if garde_fous else [EXCLUSION]):
                    attendu = "sans -LE (garde-fous exécutés)" if garde_fous else f"un seul -LE '{EXCLUSION}'"
                    defauts.append(f"job {job}, ctest --preset {preset} : -LE {exclus}, attendu {attendu}")
                if autres:
                    defauts.append(f"job {job}, ctest --preset {preset} : arguments non prévus {autres}")
    # La liste comparée par le job integrite reste complète.
    for etape in test_ci_windows.etapes(trouves.get("integrite", [])):
        for arguments in appels_ctest(etape, ""):
            if {"-L", "-LE", "-R", "-E"} & set(arguments):
                defauts.append(f"job integrite : liste de tests filtrée {arguments}")
    return defauts


#: Workflow conforme à l'interface G : celui de ``outils:ci_windows``, avec les étapes ctest de T0.17.
CI_CONFORME = test_ci_windows.EXEMPLE_CONFORME.replace(
    "    timeout-minutes: 60\n    steps:\n",
    "    timeout-minutes: 60\n    strategy:\n      matrix:\n        preset: [asan, tsan, release]\n    steps:\n"
    "      - name: Avec\n"
    "        if: matrix.preset == 'release'\n"
    "        run: ctest --preset ${{ matrix.preset }}\n"
    "      - name: Sans\n"
    "        if: matrix.preset != 'release'\n"
    "        run: ctest --preset ${{ matrix.preset }} -LE '^outils$'\n", 1).replace(
    "ctest --preset win-release\n", "ctest --preset win-release -LE '^outils$'\n").replace(
    "      - run: |\n", "      - run: |\n          ctest --preset release --show-only=json-v1 > a.json\n")


class DureeDesTests(unittest.TestCase):
    """C1, C2 et C4 sur le dépôt de travail, et contrôle des trois vérifications."""

    def verifier_aucun(self, defauts: list[str]) -> None:
        """Échec qui cite les 20 premiers manquements et le nombre des autres."""
        if defauts:
            reste = [f"… et {len(defauts) - 20} autres"] if len(defauts) > 20 else []
            self.fail("\n".join([f"{len(defauts)} manquement(s)", *defauts[:20], *reste]))

    def verifier_variantes(self, fonction, conforme: str, fautes: dict[str, str]) -> None:
        """Le texte conforme passe ; chaque variante fautive en diffère et est détectée."""
        self.assertEqual(fonction(conforme), [])
        for nom, texte in fautes.items():
            with self.subTest(faute=nom):
                self.assertNotEqual(texte, conforme, "variante identique au texte conforme")
                self.assertNotEqual(fonction(texte), [])

    def test_C1_presets_du_depot(self):
        """C1 : test-base a jobs 4 et noTestsAction error ; les autres presets de test en héritent, sans execution ni
        filter."""
        self.verifier_aucun(defauts_presets((commun.RACINE / "CMakePresets.json").read_text(encoding="utf-8")))

    def test_C1_controle_du_controle(self):
        """Contrôle de C1 : jobs absent ou à 0, noTestsAction absent, filtre, execution propre, héritage perdu."""
        conforme = json.dumps({"testPresets": [
            {"name": "test-base", "hidden": True, "execution": {"noTestsAction": "error", "jobs": 4}},
            *({"name": nom, "inherits": "test-base", "configurePreset": nom} for nom in PRESETS)]})
        tsan = '"configurePreset": "tsan"'
        self.verifier_variantes(defauts_presets, conforme, {
            "jobs absent": conforme.replace(', "jobs": 4', ""),
            "jobs à 0": conforme.replace('"jobs": 4', '"jobs": 0'),
            "noTestsAction absent": conforme.replace('"noTestsAction": "error", ', ""),
            "filtre dans test-base": conforme.replace('"hidden": true', '"filter": {}'),
            "filtre dans un preset": conforme.replace(tsan, tsan + ', "filter": {"exclude": {"label": "outils"}}'),
            "execution dans un preset": conforme.replace(tsan, tsan + ', "execution": {"jobs": 1}'),
            "héritage perdu": conforme.replace('"inherits": "test-base", ' + tsan, tsan),
        })

    def test_C2_construction_en_cours(self):
        """C2 : chaque test de la construction en cours a un délai ; 60 s pour un cas de core, au plus 1200 s pour un
        garde-fou et 600 s pour les autres."""
        # Le dossier de travail est <build>/tools/tests/travail.
        build = commun.TRAVAIL.parent.parent.parent
        if "BIOME_TEST_TRAVAIL" not in os.environ:
            self.skipTest("lancé hors de ctest : pas de construction en cours")
        res = commun.executer([commun.CTEST, "--test-dir", str(build), "-C", commun.CONFIGURATION,
                               "--show-only=json-v1"])
        self.assertEqual(res.code, 0, res.resume())
        self.verifier_aucun(defauts_delais(res.sortie))

    def test_C2_controle_du_controle(self):
        """Contrôle de C2 : délai absent, nul, trop grand ou différent de 60 ; le test en cause est nommé."""
        def liste(core=60.0, non_compilation=300.0, outils=1200.0) -> str:
            tests = (("core:cas", core, []), ("core:nc", non_compilation, ["non_compilation"]),
                     ("outils:x", outils, ["outils"]))
            return json.dumps({"tests": [{"name": nom, "properties": [
                *([{"name": "LABELS", "value": etiquettes}] if etiquettes else []),
                *([{"name": "TIMEOUT", "value": delai}] if delai is not None else [])]}
                for nom, delai, etiquettes in tests]})
        self.verifier_variantes(defauts_delais, liste(), {
            "délai nul": liste(outils=0.0), "core différent de 60": liste(core=61.0),
            "plus de 600 sans l'étiquette outils": liste(non_compilation=601.0), "plus de 1200": liste(outils=1201.0),
            "liste vide": '{"tests": []}'})
        self.assertRegex(" ".join(defauts_delais(liste(core=None))), "sans délai : core:cas$")

    def test_C4_workflow_du_depot(self):
        """C4 : garde-fous exécutés pour release et win-debug, exclus par -LE '^outils$' pour asan, tsan et
        win-release ; deux étapes ctest par job, aucun autre filtre, -j admis."""
        self.verifier_aucun(defauts_etapes(test_ci.CHEMIN_CI.read_text(encoding="utf-8")))

    def test_C4_controle_du_controle(self):
        """Contrôle de C4 : le workflow conforme passe aussi outils:ci et outils:ci_windows ; écritures équivalentes et
        repli -j 1 admis ; exclusion absente, en trop, non ancrée ou doublée, autre filtre, condition fausse détectés."""
        self.assertEqual(test_ci.defauts_ci(CI_CONFORME, test_ci.BASELINE_EXEMPLE), [])
        self.assertEqual(test_ci_windows.defauts_windows(CI_CONFORME), [])
        exclusion = " -LE '^outils$'"
        linux, windows = "}}" + exclusion, "win-release" + exclusion
        for nom, texte in (
            ("repli Windows", CI_CONFORME.replace("ctest --preset win-debug", "ctest --preset win-debug -j 1")),
            ("autre ordre", CI_CONFORME.replace("ctest --preset ${{ matrix.preset }}" + exclusion,
                                                "ctest" + exclusion + " -j2 --preset ${{matrix.preset}}")),
        ):
            with self.subTest(admis=nom):
                self.assertNotEqual(texte, CI_CONFORME)
                self.assertEqual(defauts_etapes(texte), [])
        self.verifier_variantes(defauts_etapes, CI_CONFORME, {
            "exclusion absente sous Linux": CI_CONFORME.replace(linux, "}}"),
            "exclusion absente sous Windows": CI_CONFORME.replace(windows, "win-release"),
            "exclusion en trop": CI_CONFORME.replace("ctest --preset win-debug", "ctest --preset win-debug" + exclusion),
            "motif non ancré": CI_CONFORME.replace(windows, "win-release -LE outils"),
            "deux -LE": CI_CONFORME.replace(linux, linux + " -LE non_compilation"),
            "autre filtre": CI_CONFORME.replace(windows, windows + " -R core"),
            "-j 0": CI_CONFORME.replace(windows, windows + " -j 0"),
            "condition fausse": CI_CONFORME.replace("preset == 'release'", "preset == 'asan'"),
            "liste du job integrite filtrée": CI_CONFORME.replace("--show-only", "-LE outils --show-only"),
        })


if __name__ == "__main__":
    unittest.main(verbosity=2)
