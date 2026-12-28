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

gate_tool = commun.import_tool("check_porte2")
SCRIPT = commun.script("check_porte2")


def ctest_json(names: list[str]) -> str:
    """Texte JSON dans la forme de ``ctest --show-only=json-v1``."""
    return json.dumps({
        "kind": "ctestInfo",
        "version": {"major": 1, "minor": 0},
        "backtraceGraph": {"commands": [], "files": [], "nodes": []},
        "tests": [{"name": name, "command": ["x"], "properties": [{"name": "WORKING_DIRECTORY", "value": "."}]}
                  for name in names],
    }, ensure_ascii=False, indent=2)


class ComparisonOfTests(unittest.TestCase):
    """C13 : un test présent à la porte ne doit pas disparaître."""

    def setUp(self):
        self.directory = commun.fresh_directory("porte_tests", self._testMethodName)

    def write_json(self, name: str, content: str | bytes) -> Path:
        path = self.directory / name
        path.write_bytes(content if isinstance(content, bytes) else content.encode("utf-8"))
        return path

    def compare(self, gate: list[str] | str | bytes, head: list[str] | str | bytes) -> commun.Result:
        files = []
        for name, tests in (("porte.json", gate), ("courant.json", head)):
            content = ctest_json(tests) if isinstance(tests, list) else tests
            files.append(self.write_json(name, content))
        return commun.run_python(SCRIPT, "tests", "--porte", str(files[0]), "--courant", str(files[1]),
                                 cwd=self.directory)

    @staticmethod
    def lines(res: commun.Result, prefix: str) -> list[str]:
        return [line.rstrip("\r")[len(prefix) + 1:] for line in res.output.splitlines()
                if line.startswith(prefix + " ")]

    def check_counts(self, res: commun.Result, gate_count: int, head_count: int) -> None:
        others = [line for line in res.output.splitlines()
                  if line.strip() and not line.startswith(("DISPARU ", "NOUVEAU "))]
        pattern = rf"(?<!\d){gate_count}(?!\d).*(?<!\d){head_count}(?!\d)"
        self.assertTrue(any(re.search(pattern, line) for line in others),
                        f"aucune ligne ne donne les deux nombres {gate_count} puis {head_count}\n" + res.summary())

    def test_C13_test_disparu(self):
        """C13 : un nom présent à la porte et absent de la liste courante : code 1, ligne DISPARU qui le cite."""
        gate = ["core:a", "core:La version suit le format MAJEUR.MINEUR.CORRECTIF", "outils:perimetre"]
        head = ["core:a", "outils:perimetre"]
        res = self.compare(gate, head)
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(self.lines(res, "DISPARU"), ["core:La version suit le format MAJEUR.MINEUR.CORRECTIF"])
        self.check_counts(res, 3, 2)

    def test_C13_test_remplace_par_un_autre(self):
        """C13 : un test remplacé par un autre (même nombre) : code 1, l'ancien est DISPARU."""
        res = self.compare(["core:a", "core:b", "core:c"], ["core:a", "core:b", "core:d"])
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(self.lines(res, "DISPARU"), ["core:c"])
        self.assertEqual(self.lines(res, "NOUVEAU"), ["core:d"])

    def test_C13_plusieurs_disparus_et_accents(self):
        """C13 : une ligne DISPARU par test disparu ; noms accentués écrits en UTF-8."""
        gate = ["spatial:élément z", "core:a", "spatial:élément b", "outils:graine"]
        res = self.compare(gate, ["core:a"])
        self.assertEqual(res.code, 1, res.summary())
        self.assertEqual(sorted(self.lines(res, "DISPARU")), ["outils:graine", "spatial:élément b", "spatial:élément z"])
        self.check_counts(res, 4, 1)

    def test_C13_listes_identiques(self):
        """C13 : listes identiques : code 0, aucune ligne DISPARU ni NOUVEAU, les deux nombres affichés."""
        names = ["core:a", "core:b", "outils:couches", "outils:perimetre", "spatial:x", "spatial:y", "spatial:z"]
        res = self.compare(names, list(reversed(names)))
        self.assertEqual(res.code, 0, res.summary())
        self.assertEqual(self.lines(res, "DISPARU"), [])
        self.assertEqual(self.lines(res, "NOUVEAU"), [])
        self.check_counts(res, 7, 7)

    def test_C13_liste_enrichie(self):
        """C13 : liste seulement enrichie : code 0, lignes NOUVEAU, les deux nombres affichés."""
        res = self.compare(["core:a", "core:b", "core:c"], ["core:a", "core:b", "core:c", "core:d", "outils:x"])
        self.assertEqual(res.code, 0, res.summary())
        self.assertEqual(self.lines(res, "DISPARU"), [])
        self.assertEqual(sorted(self.lines(res, "NOUVEAU")), ["core:d", "outils:x"])
        self.check_counts(res, 3, 5)

    def test_C13_json_illisible(self):
        """C13 : un JSON illisible donne 2 et ERREUR sur la sortie d'erreur."""
        unreadable = (
            ("pas du JSON", b"ceci n'est pas du JSON"),
            ("JSON tronqué", ctest_json(["core:a"])[:-5].encode("utf-8")),
            ("sans clé tests", json.dumps({"kind": "ctestInfo"}).encode("utf-8")),
            ("tests qui n'est pas une liste", json.dumps({"tests": {"name": "x"}}).encode("utf-8")),
            ("élément sans name", json.dumps({"tests": [{"command": ["x"]}]}).encode("utf-8")),
            ("name non textuel", json.dumps({"tests": [{"name": 3}]}).encode("utf-8")),
        )
        for name, content in unreadable:
            for side in ("porte", "courant"):
                with self.subTest(case=name, side=side):
                    valid = ["core:a"]
                    res = self.compare(content, valid) if side == "porte" else self.compare(valid, content)
                    self.assertEqual(res.code, 2, res.summary())
                    self.assertIn("ERREUR", res.error_output, res.summary())

    def test_D_fichier_absent_ou_arguments_manquants(self):
        """Interface D : fichier JSON absent, ou --porte / --courant manquant : code 2, ERREUR."""
        valid = self.write_json("bon.json", ctest_json(["core:a"]))
        cases = (
            ("fichier absent", ("--porte", str(self.directory / "absent.json"), "--courant", str(valid))),
            ("--courant manquant", ("--porte", str(valid))),
            ("--porte manquant", ("--courant", str(valid))),
        )
        for name, args in cases:
            with self.subTest(case=name):
                res = commun.run_python(SCRIPT, "tests", *args, cwd=self.directory)
                self.assertEqual(res.code, 2, res.summary())
                self.assertIn("ERREUR", res.error_output, res.summary())

    def test_D_liste_reelle_de_ctest(self):
        """Interface D : la liste réelle de ctest --show-only=json-v1 (ce build) se lit et se compare à elle-même : 0."""
        # Le dossier de travail est <build>/tools/tests/travail.
        build = commun.WORK_DIRECTORY.parent.parent.parent
        if not (build / "CTestTestfile.cmake").exists():
            self.skipTest("lancé hors du build : pas de liste ctest réelle")
        res = commun.execute([commun.CTEST, "--test-dir", str(build), "-C", commun.CONFIGURATION,
                              "--show-only=json-v1"])
        self.assertEqual(res.code, 0, res.summary())
        names = gate_tool.read_ctest_tests(res.output)
        self.assertTrue(any(n.startswith("outils:") for n in names), names)
        self.assertTrue(any(n.startswith("core:") for n in names), names)
        path = self.write_json("reelle.json", res.output_bytes)
        res = commun.run_python(SCRIPT, "tests", "--porte", str(path), "--courant", str(path), cwd=self.directory)
        self.assertEqual(res.code, 0, res.summary())
        self.check_counts(res, len(names), len(names))


class PureFunctions(unittest.TestCase):
    """``lire_tests_ctest`` et ``comparer_tests`` (interface D)."""

    def test_D_lire_tests_ctest(self):
        """Interface D : noms extraits ; texte non JSON, tests absent ou mal formé : ErreurConfiguration."""
        self.assertEqual(gate_tool.read_ctest_tests(ctest_json(["core:a", "outils:b", "core:a"])), {"core:a", "outils:b"})
        self.assertEqual(gate_tool.read_ctest_tests(ctest_json([])), set())
        for text in ("x", "[]", "{}", '{"tests": 3}', '{"tests": [{"nom": "a"}]}', '{"tests": [{"name": null}]}'):
            with self.subTest(text=text):
                with self.assertRaises(gate_tool.ConfigurationError):
                    gate_tool.read_ctest_tests(text)

    def test_D_comparer_tests_exemple(self):
        """Interface D : disparus et nouveaux triés, nombres de noms distincts."""
        result = gate_tool.compare_tests(["b", "a", "c", "a"], ["d", "a", "b", "d"])
        self.assertEqual(result, gate_tool.TestComparison(missing=("c",), added=("d",), gate_count=3, head_count=3))

    def test_P_comparer_tests_differences_exactes(self):
        """Invariant : disparus = porte moins courant, nouveaux = l'inverse, quels que soient ordre et doublons."""
        dice = commun.random_generator()
        pool = [f"{b}:{c}" for b in ("core", "spatial", "outils") for c in ("a", "b", "é c", "d d", "e", "f")]
        for _ in range(commun.CASE_COUNT):
            gate = [dice.choice(pool) for _ in range(dice.randint(0, 12))]
            head = [dice.choice(pool) for _ in range(dice.randint(0, 12))]
            result = gate_tool.compare_tests(gate, head)
            shuffled_gate = list(gate) + dice.sample(gate, min(len(gate), 3))
            dice.shuffle(shuffled_gate)
            shuffled_head = list(head)
            dice.shuffle(shuffled_head)
            with self.subTest(gate=gate, head=head):
                self.assertEqual(result.missing, tuple(sorted(set(gate) - set(head))))
                self.assertEqual(result.added, tuple(sorted(set(head) - set(gate))))
                self.assertEqual(result.gate_count, len(set(gate)))
                self.assertEqual(result.head_count, len(set(head)))
                self.assertEqual(gate_tool.compare_tests(shuffled_gate, shuffled_head), result)


if __name__ == "__main__":
    unittest.main(verbosity=2)
