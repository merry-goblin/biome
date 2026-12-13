# SPDX-License-Identifier: MIT
"""Comparaison des tests découverts : ``check_porte2.py tests`` (T0.3, interface D, critère C13,
invariant de ``comparer_tests``).

Les listes sont des fichiers au format de ``ctest --show-only=json-v1``,
écrits sous le dossier de travail ; un test lit aussi la vraie liste du build
qui lance ces tests.
"""

from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

import commun

cp = commun.importer("check_porte2")
SCRIPT = commun.script("check_porte2")


def json_ctest(noms: list[str]) -> str:
    """Texte JSON dans la forme de ``ctest --show-only=json-v1``."""
    return json.dumps({
        "kind": "ctestInfo",
        "version": {"major": 1, "minor": 0},
        "backtraceGraph": {"commands": [], "files": [], "nodes": []},
        "tests": [{"name": nom, "command": ["x"], "properties": [{"name": "WORKING_DIRECTORY", "value": "."}]}
                  for nom in noms],
    }, ensure_ascii=False, indent=2)


class ComparaisonDesTests(unittest.TestCase):
    """C13 : un test présent à la porte ne doit pas disparaître."""

    def setUp(self):
        self.dossier = commun.dossier_neuf("porte_tests", self._testMethodName)

    def ecrire_json(self, nom: str, contenu: str | bytes) -> Path:
        chemin = self.dossier / nom
        chemin.write_bytes(contenu if isinstance(contenu, bytes) else contenu.encode("utf-8"))
        return chemin

    def comparer(self, porte: list[str] | str | bytes, courant: list[str] | str | bytes) -> commun.Resultat:
        fichiers = []
        for nom, liste in (("porte.json", porte), ("courant.json", courant)):
            contenu = json_ctest(liste) if isinstance(liste, list) else liste
            fichiers.append(self.ecrire_json(nom, contenu))
        return commun.lancer_python(SCRIPT, "tests", "--porte", str(fichiers[0]), "--courant", str(fichiers[1]),
                                    cwd=self.dossier)

    @staticmethod
    def lignes(res: commun.Resultat, prefixe: str) -> list[str]:
        return [ligne.rstrip("\r")[len(prefixe) + 1:] for ligne in res.sortie.splitlines()
                if ligne.startswith(prefixe + " ")]

    def verifier_nombres(self, res: commun.Resultat, nb_porte: int, nb_courant: int) -> None:
        autres = [ligne for ligne in res.sortie.splitlines()
                  if ligne.strip() and not ligne.startswith(("DISPARU ", "NOUVEAU "))]
        motif = rf"(?<!\d){nb_porte}(?!\d).*(?<!\d){nb_courant}(?!\d)"
        self.assertTrue(any(re.search(motif, ligne) for ligne in autres),
                        f"aucune ligne ne donne les deux nombres {nb_porte} puis {nb_courant}\n" + res.resume())

    def test_C13_test_disparu(self):
        """C13 : un nom présent à la porte et absent de la liste courante : code 1, ligne DISPARU qui le cite."""
        porte = ["core:a", "core:La version suit le format MAJEUR.MINEUR.CORRECTIF", "outils:perimetre"]
        courant = ["core:a", "outils:perimetre"]
        res = self.comparer(porte, courant)
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(self.lignes(res, "DISPARU"), ["core:La version suit le format MAJEUR.MINEUR.CORRECTIF"])
        self.verifier_nombres(res, 3, 2)

    def test_C13_test_remplace_par_un_autre(self):
        """C13 : un test remplacé par un autre (même nombre) : code 1, l'ancien est DISPARU."""
        res = self.comparer(["core:a", "core:b", "core:c"], ["core:a", "core:b", "core:d"])
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(self.lignes(res, "DISPARU"), ["core:c"])
        self.assertEqual(self.lignes(res, "NOUVEAU"), ["core:d"])

    def test_C13_plusieurs_disparus_et_accents(self):
        """C13 : une ligne DISPARU par test disparu ; noms accentués écrits en UTF-8."""
        porte = ["spatial:élément z", "core:a", "spatial:élément b", "outils:graine"]
        res = self.comparer(porte, ["core:a"])
        self.assertEqual(res.code, 1, res.resume())
        self.assertEqual(sorted(self.lignes(res, "DISPARU")), ["outils:graine", "spatial:élément b", "spatial:élément z"])
        self.verifier_nombres(res, 4, 1)

    def test_C13_listes_identiques(self):
        """C13 : listes identiques : code 0, aucune ligne DISPARU ni NOUVEAU, les deux nombres affichés."""
        noms = ["core:a", "core:b", "outils:couches", "outils:perimetre", "spatial:x", "spatial:y", "spatial:z"]
        res = self.comparer(noms, list(reversed(noms)))
        self.assertEqual(res.code, 0, res.resume())
        self.assertEqual(self.lignes(res, "DISPARU"), [])
        self.assertEqual(self.lignes(res, "NOUVEAU"), [])
        self.verifier_nombres(res, 7, 7)

    def test_C13_liste_enrichie(self):
        """C13 : liste seulement enrichie : code 0, lignes NOUVEAU, les deux nombres affichés."""
        res = self.comparer(["core:a", "core:b", "core:c"], ["core:a", "core:b", "core:c", "core:d", "outils:x"])
        self.assertEqual(res.code, 0, res.resume())
        self.assertEqual(self.lignes(res, "DISPARU"), [])
        self.assertEqual(sorted(self.lignes(res, "NOUVEAU")), ["core:d", "outils:x"])
        self.verifier_nombres(res, 3, 5)

    def test_C13_json_illisible(self):
        """C13 : un JSON illisible donne 2 et ERREUR sur la sortie d'erreur."""
        illisibles = (
            ("pas du JSON", b"ceci n'est pas du JSON"),
            ("JSON tronqué", json_ctest(["core:a"])[:-5].encode("utf-8")),
            ("sans clé tests", json.dumps({"kind": "ctestInfo"}).encode("utf-8")),
            ("tests qui n'est pas une liste", json.dumps({"tests": {"name": "x"}}).encode("utf-8")),
            ("élément sans name", json.dumps({"tests": [{"command": ["x"]}]}).encode("utf-8")),
            ("name non textuel", json.dumps({"tests": [{"name": 3}]}).encode("utf-8")),
        )
        for nom, contenu in illisibles:
            for cote in ("porte", "courant"):
                with self.subTest(cas=nom, cote=cote):
                    bon = ["core:a"]
                    res = self.comparer(contenu, bon) if cote == "porte" else self.comparer(bon, contenu)
                    self.assertEqual(res.code, 2, res.resume())
                    self.assertIn("ERREUR", res.erreur, res.resume())

    def test_D_fichier_absent_ou_arguments_manquants(self):
        """Interface D : fichier JSON absent, ou --porte / --courant manquant : code 2, ERREUR."""
        bon = self.ecrire_json("bon.json", json_ctest(["core:a"]))
        cas = (
            ("fichier absent", ("--porte", str(self.dossier / "absent.json"), "--courant", str(bon))),
            ("--courant manquant", ("--porte", str(bon))),
            ("--porte manquant", ("--courant", str(bon))),
        )
        for nom, args in cas:
            with self.subTest(cas=nom):
                res = commun.lancer_python(SCRIPT, "tests", *args, cwd=self.dossier)
                self.assertEqual(res.code, 2, res.resume())
                self.assertIn("ERREUR", res.erreur, res.resume())

    def test_D_liste_reelle_de_ctest(self):
        """Interface D : la liste réelle de ctest --show-only=json-v1 (ce build) se lit et se compare à elle-même : 0."""
        # Le dossier de travail est <build>/tools/tests/travail.
        build = commun.TRAVAIL.parent.parent.parent
        if not (build / "CTestTestfile.cmake").exists():
            self.skipTest("lancé hors du build : pas de liste ctest réelle")
        res = commun.executer([commun.CTEST, "--test-dir", str(build), "-C", commun.CONFIGURATION,
                               "--show-only=json-v1"])
        self.assertEqual(res.code, 0, res.resume())
        noms = cp.lire_tests_ctest(res.sortie)
        self.assertTrue(any(n.startswith("outils:") for n in noms), noms)
        self.assertTrue(any(n.startswith("core:") for n in noms), noms)
        chemin = self.ecrire_json("reelle.json", res.sortie_octets)
        res = commun.lancer_python(SCRIPT, "tests", "--porte", str(chemin), "--courant", str(chemin), cwd=self.dossier)
        self.assertEqual(res.code, 0, res.resume())
        self.verifier_nombres(res, len(noms), len(noms))


class FonctionsPures(unittest.TestCase):
    """``lire_tests_ctest`` et ``comparer_tests`` (interface D)."""

    def test_D_lire_tests_ctest(self):
        """Interface D : noms extraits ; texte non JSON, tests absent ou mal formé : ErreurConfiguration."""
        self.assertEqual(cp.lire_tests_ctest(json_ctest(["core:a", "outils:b", "core:a"])), {"core:a", "outils:b"})
        self.assertEqual(cp.lire_tests_ctest(json_ctest([])), set())
        for texte in ("x", "[]", "{}", '{"tests": 3}', '{"tests": [{"nom": "a"}]}', '{"tests": [{"name": null}]}'):
            with self.subTest(texte=texte):
                with self.assertRaises(cp.ErreurConfiguration):
                    cp.lire_tests_ctest(texte)

    def test_D_comparer_tests_exemple(self):
        """Interface D : disparus et nouveaux triés, nombres de noms distincts."""
        resultat = cp.comparer_tests(["b", "a", "c", "a"], ["d", "a", "b", "d"])
        self.assertEqual(resultat, cp.ComparaisonTests(disparus=("c",), nouveaux=("d",), nb_porte=3, nb_courant=3))

    def test_P_comparer_tests_differences_exactes(self):
        """Invariant : disparus = porte moins courant, nouveaux = l'inverse, quels que soient ordre et doublons."""
        alea = commun.generateur()
        reservoir = [f"{b}:{c}" for b in ("core", "spatial", "outils") for c in ("a", "b", "é c", "d d", "e", "f")]
        for _ in range(commun.NB_CAS):
            porte = [alea.choice(reservoir) for _ in range(alea.randint(0, 12))]
            courant = [alea.choice(reservoir) for _ in range(alea.randint(0, 12))]
            resultat = cp.comparer_tests(porte, courant)
            melange_porte = list(porte) + alea.sample(porte, min(len(porte), 3))
            alea.shuffle(melange_porte)
            melange_courant = list(courant)
            alea.shuffle(melange_courant)
            with self.subTest(porte=porte, courant=courant):
                self.assertEqual(resultat.disparus, tuple(sorted(set(porte) - set(courant))))
                self.assertEqual(resultat.nouveaux, tuple(sorted(set(courant) - set(porte))))
                self.assertEqual(resultat.nb_porte, len(set(porte)))
                self.assertEqual(resultat.nb_courant, len(set(courant)))
                self.assertEqual(cp.comparer_tests(melange_porte, melange_courant), resultat)


if __name__ == "__main__":
    unittest.main(verbosity=2)
