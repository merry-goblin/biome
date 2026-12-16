# SPDX-License-Identifier: MIT
"""Debug = Release (T0.15, interface D, critères C11 à C13 ; ADR-0043 ; essai E1 de « Précision de sin et cos »).

Projet ``projets/debug_release`` : un programme compilé avec les options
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

import commun

CONFIGURATIONS = ("Debug", "Release")
LIGNE = re.compile(r"^(B1|R1|B2|B3|I3) (\w+) (\d+) ([0-9A-F]+)$")
#: Bits exacts de sin et cos en +0 et -0 (essai E1 de « Précision de sin et cos »).
VALEURS_EN_ZERO = {
    "sin_plus0_d": "0000000000000000",
    "sin_moins0_d": "8000000000000000",
    "cos_plus0_d": "3FF0000000000000",
    "cos_moins0_d": "3FF0000000000000",
    "sin_plus0_f": "00000000",
    "sin_moins0_f": "80000000",
    "cos_plus0_f": "3F800000",
    "cos_moins0_f": "3F800000",
}
FONCTIONS = ("sin", "cos", "tan", "exp", "log", "pow", "atan2")
MINIMUM = 1000

_sorties: dict[str, list[tuple[str, str, int, str]]] = {}
_echec: list[str] = []


def _construire_et_lancer() -> None:
    """Configure, compile et lance le programme dans les deux configurations (une seule fois pour le module)."""
    source = commun.projet_source("debug_release")
    multi = commun.generateur_multi_config()
    builds: dict[str, Path] = {}
    if multi:
        build = commun.dossier_neuf("debug_release", "multi")
        res = commun.ProjetCMake(source, build).configurer()
        if res.code != 0:
            raise AssertionError("configuration en échec\n" + res.resume())
        builds = {configuration: build for configuration in CONFIGURATIONS}
    else:
        for configuration in CONFIGURATIONS:
            build = commun.dossier_neuf("debug_release", configuration.lower())
            res = commun.ProjetCMake(source, build).configurer({"CMAKE_BUILD_TYPE": configuration})
            if res.code != 0:
                raise AssertionError(f"configuration {configuration} en échec\n" + res.resume())
            builds[configuration] = build
    for configuration in CONFIGURATIONS:
        build = builds[configuration]
        res = commun.executer([commun.CMAKE, "--build", str(build), "--config", configuration])
        if res.code != 0:
            raise AssertionError(f"compilation {configuration} en échec\n" + res.resume())
        dossier = build / "sortie" / configuration
        programmes = [p for p in (dossier / "debug_release", dossier / "debug_release.exe") if p.is_file()]
        if not programmes:
            raise AssertionError(f"programme introuvable dans {dossier}")
        res = commun.executer([programmes[0]], delai=300)
        if res.code != 0:
            raise AssertionError(f"programme {configuration} en échec\n" + res.resume())
        lignes = []
        for texte in res.sortie.splitlines():
            trouve = LIGNE.match(texte.strip())
            if trouve is None:
                raise AssertionError(f"ligne illisible ({configuration}) : {texte!r}")
            lignes.append((trouve.group(1), trouve.group(2), int(trouve.group(3)), trouve.group(4)))
        _sorties[configuration] = lignes


def sorties() -> dict[str, list[tuple[str, str, int, str]]]:
    if _echec:
        raise AssertionError(_echec[0])
    if not _sorties:
        try:
            _construire_et_lancer()
        except AssertionError as erreur:
            _echec.append(str(erreur))
            raise
    return _sorties


def bloc(configuration: str, nom: str) -> list[tuple[str, int, str]]:
    return [(n, i, bits) for b, n, i, bits in sorties()[configuration] if b == nom]


class CalculDuProjet(unittest.TestCase):
    """C11 : bloc 1, identique entre Debug et Release, valeurs discriminantes."""

    def test_C11_bloc_1_identique(self):
        """C11 : les résultats du bloc 1 (+, -, *, /, sqrt, conversions, a*b+c, a*b-c*d) sont identiques au bit près entre
        Debug et Release, sur toutes les plateformes."""
        debug, release = bloc("Debug", "B1"), bloc("Release", "B1")
        self.assertEqual([(n, i) for n, i, _ in debug], [(n, i) for n, i, _ in release], "mêmes résultats écrits")
        ecarts = [(n, i, d, r) for (n, i, d), (_, _, r) in zip(debug, release) if d != r]
        self.assertEqual(ecarts, [], f"{len(ecarts)} écart(s) entre Debug et Release : {ecarts[:10]}")

    def test_C11_au_moins_mille_resultats(self):
        """Interface D : au moins 1000 résultats du bloc 1 en double et 1000 en float, dont les opérations demandées."""
        for configuration in CONFIGURATIONS:
            noms = [n for n, _, _ in bloc(configuration, "B1")]
            for suffixe in ("_d", "_f"):
                with self.subTest(configuration=configuration, type=suffixe):
                    self.assertGreaterEqual(sum(1 for n in noms if n.endswith(suffixe)), MINIMUM)
            with self.subTest(configuration=configuration, operations=True):
                for operation in ("add", "sub", "mul", "div", "sqrt", "muladd", "mulsub", "i_vers_d", "i_vers_f",
                                  "d_vers_f", "f_vers_d", "d_vers_i", "f_vers_i"):
                    self.assertTrue(any(n.startswith(operation) for n in noms), operation)

    def test_C11_valeurs_discriminantes(self):
        """C11 : pour les valeurs choisies, a*b+c diffère de std::fma(a, b, c) dans au moins un cas, en double et en float,
        dans chaque configuration (de même a*b-c*d et std::fma(a, b, -(c*d)))."""
        for configuration in CONFIGURATIONS:
            calcul = {(n, i): bits for n, i, bits in bloc(configuration, "B1")}
            reference = {(n, i): bits for n, i, bits in bloc(configuration, "R1")}
            for expression, fma in (("muladd_choisi", "fma_muladd"), ("mulsub_choisi", "fma_mulsub")):
                for suffixe in ("_d", "_f"):
                    with self.subTest(configuration=configuration, expression=expression, type=suffixe):
                        paires = [(bits, calcul.get((expression + suffixe, i)))
                                  for (n, i), bits in reference.items() if n == fma + suffixe]
                        self.assertTrue(paires, "aucune valeur choisie écrite")
                        self.assertTrue(all(c is not None for _, c in paires), "résultat sans référence")
                        self.assertTrue(any(r != c for r, c in paires), "aucune valeur discriminante")


class FonctionsMathematiques(unittest.TestCase):
    """C12 : bloc 2, identique hors de MSVC ; non comparé sous MSVC."""

    def test_C12_bloc_2(self):
        """C12 : sin, cos, tan, exp, log, pow, atan2 (double et float, au moins 1000 arguments chacune, dont sin et cos d'un
        même argument dans une même fonction) : identiques entre Debug et Release hors de MSVC ; sous MSVC, seul le
        nombre d'écarts est écrit (ADR-0043)."""
        debug, release = bloc("Debug", "B2"), bloc("Release", "B2")
        if commun.est_msvc():
            communs = {(n, i): bits for n, i, bits in release}
            ecarts = sum(1 for n, i, bits in debug if communs.get((n, i)) != bits)
            print(f"bloc 2 sous MSVC (non comparé, ADR-0043) : {ecarts} écart(s) entre Debug et Release "
                  f"sur {len(debug)} résultats", file=sys.stderr)
            return
        for nom in (*FONCTIONS, "sincos_sin", "sincos_cos"):
            for suffixe in ("_d", "_f"):
                with self.subTest(fonction=nom + suffixe):
                    self.assertGreaterEqual(sum(1 for n, _, _ in debug if n == nom + suffixe), MINIMUM)
        self.assertEqual([(n, i) for n, i, _ in debug], [(n, i) for n, i, _ in release], "mêmes résultats écrits")
        ecarts = [(n, i, d, r) for (n, i, d), (_, _, r) in zip(debug, release) if d != r]
        self.assertEqual(ecarts, [], f"{len(ecarts)} écart(s) entre Debug et Release : {ecarts[:10]}")


class ValeursEnZero(unittest.TestCase):
    """C13 : bloc 3, valeurs exactes de sin et cos en ±0, dans chaque configuration."""

    def test_C13_valeurs_exactes_en_zero(self):
        """C13 : sin(+0), sin(-0), cos(+0), cos(-0) en double et en float, par des appels scalaires isolés, donnent les bits
        0, 0x8000000000000000, 0x3FF0000000000000, 0x3FF0000000000000 (double) et 0, 0x80000000, 0x3F800000,
        0x3F800000 (float), en Debug et en Release, sur toutes les plateformes."""
        for configuration in CONFIGURATIONS:
            obtenus = {n: bits for n, _, bits in bloc(configuration, "B3")}
            informations = [f"{n}[{i}]={bits}" for n, i, bits in bloc(configuration, "I3")]
            print(f"bloc 3 dans une boucle ({configuration}, information) : {' '.join(informations)}", file=sys.stderr)
            for nom, attendu in VALEURS_EN_ZERO.items():
                with self.subTest(configuration=configuration, valeur=nom):
                    self.assertEqual(obtenus.get(nom), attendu)


if __name__ == "__main__":
    unittest.main(verbosity=2)
