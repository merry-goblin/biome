# SPDX-License-Identifier: MIT
"""Debug = Release (T0.15, interface D, critères C11 à C13 ; ADR-0043 ; essai E1 de « Précision de sin et cos »).

Projet ``projects/debug_release`` : un programme compilé avec les options
communes du projet (``include(AlifeOptions)``), avec le compilateur de la
compilation principale, **en Debug et en Release** (deux constructions avec un
générateur à une configuration, une seule avec un générateur à plusieurs
configurations), puis lancé dans les deux configurations. Il écrit une ligne
par résultat : ``<bloc> <nom> <indice> <bits>`` (bits en hexadécimal ; nom
terminé par ``_d``, ``_f`` ou ``_i``).

- Bloc 1 (``B1``, calcul du projet) : identique entre Debug et Release sur
  toutes les plateformes ; les lignes ``R1`` (``std::fma`` des valeurs
  choisies) servent à vérifier que ces valeurs sont discriminantes.
- Bloc 2 (``B2``, fonctions mathématiques) : identique hors de MSVC ; sous
  MSVC, non comparé (le nombre d'écarts est seulement écrit).
- Bloc 3 (``B3``, sin et cos de ±0 par des appels scalaires isolés) : égal aux
  bits exacts, dans chaque configuration, sur toutes les plateformes. Les
  lignes ``I3`` (mêmes valeurs dans une boucle) sont écrites à titre
  d'information, jamais comparées.
"""

from __future__ import annotations

import re
import sys
import unittest
from pathlib import Path

import common

CONFIGURATIONS = ("Debug", "Release")
LINE = re.compile(r"^(B1|R1|B2|B3|I3) (\w+) (\d+) ([0-9A-F]+)$")
#: Bits exacts de sin et cos en +0 et -0 (essai E1 de « Précision de sin et cos »).
VALUES_AT_ZERO = {
    "sin_plus0_d": "0000000000000000",
    "sin_moins0_d": "8000000000000000",
    "cos_plus0_d": "3FF0000000000000",
    "cos_moins0_d": "3FF0000000000000",
    "sin_plus0_f": "00000000",
    "sin_moins0_f": "80000000",
    "cos_plus0_f": "3F800000",
    "cos_moins0_f": "3F800000",
}
FUNCTIONS = ("sin", "cos", "tan", "exp", "log", "pow", "atan2")
MINIMUM = 1000

_outputs: dict[str, list[tuple[str, str, int, str]]] = {}
_failure: list[str] = []


def _build_and_run() -> None:
    """Configure, compile et lance le programme dans les deux configurations (une seule fois pour le module)."""
    source = common.project_source("debug_release")
    multi_config = common.is_multi_config_generator()
    builds: dict[str, Path] = {}
    if multi_config:
        build = common.fresh_directory("debug_release", "multi")
        res = common.CMakeProject(source, build).configure()
        if res.code != 0:
            raise AssertionError("configuration en échec\n" + res.summary())
        builds = {configuration: build for configuration in CONFIGURATIONS}
    else:
        for configuration in CONFIGURATIONS:
            build = common.fresh_directory("debug_release", configuration.lower())
            res = common.CMakeProject(source, build).configure({"CMAKE_BUILD_TYPE": configuration})
            if res.code != 0:
                raise AssertionError(f"configuration {configuration} en échec\n" + res.summary())
            builds[configuration] = build
    for configuration in CONFIGURATIONS:
        build = builds[configuration]
        res = common.execute([common.CMAKE, "--build", str(build), "--config", configuration])
        if res.code != 0:
            raise AssertionError(f"compilation {configuration} en échec\n" + res.summary())
        directory = build / "output" / configuration
        programs = [p for p in (directory / "debug_release", directory / "debug_release.exe") if p.is_file()]
        if not programs:
            raise AssertionError(f"programme introuvable dans {directory}")
        res = common.execute([programs[0]], timeout=300)
        if res.code != 0:
            raise AssertionError(f"programme {configuration} en échec\n" + res.summary())
        lines = []
        for text in res.output.splitlines():
            found = LINE.match(text.strip())
            if found is None:
                raise AssertionError(f"ligne illisible ({configuration}) : {text!r}")
            lines.append((found.group(1), found.group(2), int(found.group(3)), found.group(4)))
        _outputs[configuration] = lines


def outputs() -> dict[str, list[tuple[str, str, int, str]]]:
    if _failure:
        raise AssertionError(_failure[0])
    if not _outputs:
        try:
            _build_and_run()
        except AssertionError as error:
            _failure.append(str(error))
            raise
    return _outputs


def block(configuration: str, name: str) -> list[tuple[str, int, str]]:
    return [(n, i, bits) for b, n, i, bits in outputs()[configuration] if b == name]


class ProjectComputation(unittest.TestCase):
    """C11 : bloc 1, identique entre Debug et Release, valeurs discriminantes."""

    def test_C11_bloc_1_identique(self):
        """C11 : les résultats du bloc 1 (+, -, *, /, sqrt, conversions, a*b+c, a*b-c*d) sont identiques au bit près entre
        Debug et Release, sur toutes les plateformes."""
        debug, release = block("Debug", "B1"), block("Release", "B1")
        self.assertEqual([(n, i) for n, i, _ in debug], [(n, i) for n, i, _ in release], "mêmes résultats écrits")
        differences = [(n, i, d, r) for (n, i, d), (_, _, r) in zip(debug, release) if d != r]
        self.assertEqual(differences, [], f"{len(differences)} écart(s) entre Debug et Release : {differences[:10]}")

    def test_C11_au_moins_mille_resultats(self):
        """Interface D : au moins 1000 résultats du bloc 1 en double et 1000 en float, dont les opérations demandées."""
        for configuration in CONFIGURATIONS:
            names = [n for n, _, _ in block(configuration, "B1")]
            for suffix in ("_d", "_f"):
                with self.subTest(configuration=configuration, type=suffix):
                    self.assertGreaterEqual(sum(1 for n in names if n.endswith(suffix)), MINIMUM)
            with self.subTest(configuration=configuration, operations=True):
                for operation in ("add", "sub", "mul", "div", "sqrt", "muladd", "mulsub", "i_vers_d", "i_vers_f",
                                  "d_vers_f", "f_vers_d", "d_vers_i", "f_vers_i"):
                    self.assertTrue(any(n.startswith(operation) for n in names), operation)

    def test_C11_valeurs_discriminantes(self):
        """C11 : pour les valeurs choisies, a*b+c diffère de std::fma(a, b, c) dans au moins un cas, en double et en float,
        dans chaque configuration (de même a*b-c*d et std::fma(a, b, -(c*d)))."""
        for configuration in CONFIGURATIONS:
            computed = {(n, i): bits for n, i, bits in block(configuration, "B1")}
            reference = {(n, i): bits for n, i, bits in block(configuration, "R1")}
            for expression, fma in (("muladd_choisi", "fma_muladd"), ("mulsub_choisi", "fma_mulsub")):
                for suffix in ("_d", "_f"):
                    with self.subTest(configuration=configuration, expression=expression, type=suffix):
                        pairs = [(bits, computed.get((expression + suffix, i)))
                                 for (n, i), bits in reference.items() if n == fma + suffix]
                        self.assertTrue(pairs, "aucune valeur choisie écrite")
                        self.assertTrue(all(c is not None for _, c in pairs), "résultat sans référence")
                        self.assertTrue(any(r != c for r, c in pairs), "aucune valeur discriminante")


class MathFunctions(unittest.TestCase):
    """C12 : bloc 2, identique hors de MSVC ; non comparé sous MSVC."""

    def test_C12_bloc_2(self):
        """C12 : sin, cos, tan, exp, log, pow, atan2 (double et float, au moins 1000 arguments chacune, dont sin et cos d'un
        même argument dans une même fonction) : identiques entre Debug et Release hors de MSVC ; sous MSVC, seul le
        nombre d'écarts est écrit (ADR-0043)."""
        debug, release = block("Debug", "B2"), block("Release", "B2")
        if common.is_msvc():
            common_values = {(n, i): bits for n, i, bits in release}
            difference_count = sum(1 for n, i, bits in debug if common_values.get((n, i)) != bits)
            print(f"bloc 2 sous MSVC (non comparé, ADR-0043) : {difference_count} écart(s) entre Debug et Release "
                  f"sur {len(debug)} résultats", file=sys.stderr)
            return
        for name in (*FUNCTIONS, "sincos_sin", "sincos_cos"):
            for suffix in ("_d", "_f"):
                with self.subTest(function=name + suffix):
                    self.assertGreaterEqual(sum(1 for n, _, _ in debug if n == name + suffix), MINIMUM)
        self.assertEqual([(n, i) for n, i, _ in debug], [(n, i) for n, i, _ in release], "mêmes résultats écrits")
        differences = [(n, i, d, r) for (n, i, d), (_, _, r) in zip(debug, release) if d != r]
        self.assertEqual(differences, [], f"{len(differences)} écart(s) entre Debug et Release : {differences[:10]}")


class ValuesAtZero(unittest.TestCase):
    """C13 : bloc 3, valeurs exactes de sin et cos en ±0, dans chaque configuration."""

    def test_C13_valeurs_exactes_en_zero(self):
        """C13 : sin(+0), sin(-0), cos(+0), cos(-0) en double et en float, par des appels scalaires isolés, donnent les bits
        0, 0x8000000000000000, 0x3FF0000000000000, 0x3FF0000000000000 (double) et 0, 0x80000000, 0x3F800000,
        0x3F800000 (float), en Debug et en Release, sur toutes les plateformes."""
        for configuration in CONFIGURATIONS:
            actual = {n: bits for n, _, bits in block(configuration, "B3")}
            informations = [f"{n}[{i}]={bits}" for n, i, bits in block(configuration, "I3")]
            print(f"bloc 3 dans une boucle ({configuration}, information) : {' '.join(informations)}", file=sys.stderr)
            for name, expected in VALUES_AT_ZERO.items():
                with self.subTest(configuration=configuration, value=name):
                    self.assertEqual(actual.get(name), expected)


if __name__ == "__main__":
    unittest.main(verbosity=2)
