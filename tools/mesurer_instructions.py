# SPDX-License-Identifier: MIT
"""Coût des benchmarks en nombre d'instructions, comparé entre deux constructions (T0.8, ADR-0047).

Ligne de commande ::

    python tools/mesurer_instructions.py mesurer  --build DOSSIER --sortie FICHIER_JSON [--valgrind EXECUTABLE]
    python tools/mesurer_instructions.py comparer --base FICHIER_JSON --tete FICHIER_JSON [--seuil POURCENT]

- ``mesurer`` : lance un par un, sous Cachegrind, tous les cas des benchmarks
  construits dans DOSSIER (``libs/<brique>/alife_<brique>_bench``), et écrit
  leurs comptes. Un cas qui n'a pas pu être mesuré est noté avec sa raison ;
  il n'arrête pas les autres. Une ligne ``COMPTE <nom> : <instructions>`` ou
  ``NON MESURE <nom> : <raison>`` par cas. Code 0, même si des cas n'ont pas
  été mesurés : c'est ``comparer`` qui juge.
- ``comparer`` : juge les mesures de la tête par rapport à celles de la base.
  Une ligne par cas, dans l'ordre des noms, puis ``OK …`` (code 0) ou
  ``ECHEC …`` (code 1). Règles : fonction ``comparer``.

Nom d'une mesure : ``<brique>:<nom du cas Catch2>``. Seules comptent les
instructions exécutées entre les deux demandes client de Cachegrind
(``CACHEGRIND_START_INSTRUMENTATION``, ``CACHEGRIND_STOP_INSTRUMENTATION``).

Codes de sortie : 0 conforme ; 1 manquement (``comparer`` seulement) ; 2 erreur
d'usage ou d'environnement, avec une ligne ``ERREUR …`` sur la sortie d'erreur
(Valgrind introuvable, aucun benchmark construit, fichier illisible ou mal
formé). Sorties en UTF-8.

Contrat complet : ``conception/07 Tranches/T0.8 - Index spatial et
topologie.md``, section 1, interface M. Bibliothèque standard seulement ;
Python 3.10 ou plus. Squelette (T0.8) : corps à écrire par l'implémenteur.
"""

from __future__ import annotations

import sys
from collections.abc import Iterable, Sequence
from dataclasses import dataclass, field
from pathlib import Path

#: Un compte plus petit est refusé : zone vide, ou calcul supprimé par le compilateur.
PLANCHER = 1_000_000

#: Hausse tolérée, en pour cent, si ``--seuil`` est absent.
SEUIL = 10

#: Durée accordée à chaque cas, en secondes.
DELAI = 600

CODE_CONFORME = 0
CODE_MANQUEMENT = 1
CODE_ERREUR = 2


class ErreurConfiguration(Exception):
    """Erreur d'usage ou d'environnement : le script sort avec le code 2."""


class ErreurMesure(Exception):
    """Un cas n'a pas pu être mesuré ; le message en donne la raison, sur une ligne."""


@dataclass(frozen=True)
class Mesures:
    """Mesures d'une construction. ``comptes`` : instructions de chaque cas mesuré ; ``echecs`` : raison pour chaque
    cas qui n'a pas pu l'être. Un nom n'est jamais dans les deux."""

    comptes: dict[str, int] = field(default_factory=dict)
    echecs: dict[str, str] = field(default_factory=dict)


@dataclass(frozen=True)
class Verdict:
    """Résultat de ``comparer`` : lignes à afficher, la dernière étant ``OK …`` ou ``ECHEC …``."""

    lignes: tuple[str, ...]
    conforme: bool


def lire_compte(texte: str) -> int:
    """Nombre d'instructions lu dans un fichier de sortie de Cachegrind.

    La ligne ``events:`` donne les noms des événements, la ligne ``summary:``
    leurs totaux dans le même ordre ; le résultat est le total de ``Ir``, quelle
    que soit sa place. Lève ``ErreurMesure`` si une des deux lignes manque, si
    leurs longueurs diffèrent, si ``Ir`` est absent, si son total n'est pas un
    entier, ou s'il est inférieur à ``PLANCHER``.
    """
    raise NotImplementedError("mesurer_instructions (T0.8)")


def programmes(build: Path) -> list[tuple[str, list[str]]]:
    """Benchmarks construits dans ``build``, triés par nom de brique : couples ``(brique, commande)``.

    Un benchmark est un fichier ``libs/<brique>/alife_<brique>_bench`` (ou
    ``….exe``) ; la commande ne contient que son chemin. Lève
    ``ErreurConfiguration`` s'il n'y en a aucun.
    """
    raise NotImplementedError("mesurer_instructions (T0.8)")


def noms_des_cas(programme: Sequence[str]) -> list[str]:
    """Noms des cas d'un benchmark, dans l'ordre donné par ``<programme> --list-tests --verbosity quiet`` (un par ligne).

    Lève ``ErreurMesure`` si le programme ne se lance pas, si son code de sortie
    n'est pas nul ou s'il ne donne aucun nom.
    """
    raise NotImplementedError("mesurer_instructions (T0.8)")


def mesurer_cas(valgrind: Sequence[str], programme: Sequence[str], nom: str) -> int:
    """Instructions de la zone mesurée d'un seul cas.

    Lance ``<valgrind> --tool=cachegrind --cache-sim=no --instr-at-start=no
    --cachegrind-out-file=<fichier temporaire> <programme> <nom>``, puis lit le
    fichier avec ``lire_compte``. Lève ``ErreurMesure`` si le nom contient autre
    chose que des lettres et chiffres ASCII, des espaces, ``_`` et ``-`` (Catch2
    lirait les autres signes comme un filtre), si le code de sortie n'est pas nul
    (même si un fichier a été écrit), si le fichier manque, si le compte est
    refusé, ou après ``DELAI`` secondes. Lève ``ErreurConfiguration`` si Valgrind
    ne se lance pas.
    """
    raise NotImplementedError("mesurer_instructions (T0.8)")


def mesurer(valgrind: Sequence[str], benchmarks: Iterable[tuple[str, Sequence[str]]]) -> Mesures:
    """Mesure chaque cas de chaque benchmark. Une ``ErreurMesure`` est notée dans ``echecs`` et n'arrête rien ; si la
    liste des cas elle-même échoue, elle l'est sous le nom ``<brique>:*``."""
    raise NotImplementedError("mesurer_instructions (T0.8)")


def comparer(base: Mesures, tete: Mesures, seuil: int = SEUIL) -> Verdict:
    """Juge ``tete`` par rapport à ``base``. Une ligne par nom, dans l'ordre des noms, qui commence par :

    - ``NON MESURE`` : le nom est dans ``tete.echecs`` ; manquement ;
    - ``DISPARU`` : dans ``base.comptes``, mais nulle part dans ``tete`` ; manquement ;
    - ``SANS BASE`` : dans ``tete.comptes``, mais pas dans ``base.comptes`` (benchmark nouveau, ou code encore à
      l'état de squelette dans la base) ; ce n'est pas un manquement ;
    - ``HAUSSE`` : ``tete × 100 > base × (100 + seuil)``, en entiers ; manquement ;
    - ``MESURE`` : tout autre cas, baisse comprise.

    ``HAUSSE`` et ``MESURE`` donnent les deux comptes et l'écart en pour cent ; ``SANS BASE`` donne le compte. Si aucun
    nom n'est à la fois dans ``base.comptes`` et ``tete.comptes``, c'est aussi un manquement : rien n'a été comparé.
    """
    raise NotImplementedError("mesurer_instructions (T0.8)")


def ecrire_mesures(mesures: Mesures) -> str:
    """Texte JSON : un objet à deux clés, ``comptes`` (nom → entier) et ``echecs`` (nom → raison)."""
    raise NotImplementedError("mesurer_instructions (T0.8)")


def lire_mesures(texte: str) -> Mesures:
    """Inverse de ``ecrire_mesures``. Lève ``ErreurConfiguration`` si le texte n'a pas cette forme."""
    raise NotImplementedError("mesurer_instructions (T0.8)")


def main(argv: Sequence[str] | None = None) -> int:
    """Ligne de commande décrite en tête du module ; renvoie le code de sortie."""
    raise NotImplementedError("mesurer_instructions (T0.8)")


if __name__ == "__main__":
    sys.exit(main())
