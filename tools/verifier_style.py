# SPDX-License-Identifier: MIT
"""Vérifications de style lancées par la CI : formatage, inclusions, analyse statique (T0.3).

Ligne de commande ::

    python tools/verifier_style.py format     [--depot DOSSIER] [--outil EXECUTABLE]
    python tools/verifier_style.py inclusions [--depot DOSSIER]
    python tools/verifier_style.py tidy       --build DOSSIER [--depot DOSSIER] [--base REVISION] [--outil EXECUTABLE]

- ``format`` : passe ``<outil> --dry-run --Werror`` (défaut ``clang-format``)
  sur tous les fichiers C++ suivis par git, hors ``sandbox/`` ; une ligne
  ``FORMAT <chemin>`` par fichier non conforme.
- ``inclusions`` : signale toute directive ``#include`` qui contourne
  l'isolement des briques (chemin relatif avec ``..``, segment ``src``,
  chemin absolu) dans les fichiers C++ suivis sous ``libs/`` et ``apps/`` ;
  une ligne ``INCLUSION <chemin>:<ligne> <fichier inclus>`` par cas.
- ``tidy`` : passe ``<outil> -p <build> --quiet`` (défaut ``clang-tidy``) sur
  les sources de production touchées depuis la base de fusion avec
  ``--base`` (défaut ``origin/main``), arbre de travail compris ; aucune
  source : ``OK``, code 0.

Codes de sortie : 0 conforme ; 1 au moins un fichier non conforme ; 2 erreur
d'usage ou d'environnement (outil introuvable, dossier qui n'est pas un dépôt
git, ``compile_commands.json`` absent du dossier de build, révision inconnue).
Sorties en UTF-8.

Contrat complet : ``conception/07 Tranches/T0.3 - Garde-fous.md``, section 1,
interface F. Bibliothèque standard seulement ; Python 3.10 ou plus.
"""

from __future__ import annotations

import sys
from collections.abc import Iterable, Sequence
from pathlib import Path

#: Extensions des fichiers C++ du projet (comparaison sensible à la casse).
EXTENSIONS_CPP: tuple[str, ...] = (".cpp", ".hpp", ".h", ".ipp")

#: Fichiers exclus de toutes les vérifications de style (voie d'exploration).
MOTIFS_HORS_STYLE: tuple[str, ...] = ("sandbox/**",)

#: Dossiers dont les fichiers C++ sont soumis au contrôle des inclusions.
MOTIFS_INCLUSIONS: tuple[str, ...] = ("libs/**", "apps/**")

CODE_CONFORME = 0
CODE_NON_CONFORME = 1
CODE_ERREUR = 2


def selectionner_pour_format(suivis: Iterable[str]) -> list[str]:
    """Fichiers à passer à clang-format, triés et sans doublon.

    Parmi les chemins suivis (relatifs à la racine, séparateur ``/``), ceux
    qui ont une extension de ``EXTENSIONS_CPP`` et ne correspondent à aucun
    motif de ``MOTIFS_HORS_STYLE``.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def selectionner_pour_inclusions(suivis: Iterable[str]) -> list[str]:
    """Fichiers dont les inclusions sont contrôlées, triés et sans doublon.

    Ceux de ``selectionner_pour_format`` qui correspondent à un motif de
    ``MOTIFS_INCLUSIONS``.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def selectionner_pour_tidy(modifies: Iterable[str], suivis: Iterable[str]) -> list[str]:
    """Unités de compilation à passer à clang-tidy, triées et sans doublon.

    Pour chaque chemin modifié :
    - un ``.cpp`` sous ``libs/<b>/src/`` ou sous ``apps/<a>/`` (hors
      ``apps/<a>/tests/``) est retenu ;
    - un en-tête (``.hpp``, ``.h``, ``.ipp``) sous ``libs/<b>/include/`` ou
      ``libs/<b>/src/`` fait retenir tous les ``.cpp`` suivis sous
      ``libs/<b>/src/`` ; un en-tête sous ``apps/<a>/`` (hors tests) fait
      retenir tous les ``.cpp`` suivis sous ``apps/<a>/`` (hors tests) ;
    - tout autre chemin (tests, benchmarks, ``tools/``, ``sandbox/``,
      fichiers non C++) n'apporte rien.
    Seuls les chemins présents dans ``suivis`` sont renvoyés.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def inclusions_interdites(texte: str) -> list[tuple[int, str]]:
    """Directives ``#include`` interdites d'un fichier C++, en couples ``(ligne, chemin inclus)``.

    Une ligne est une directive si elle commence, après d'éventuels blancs,
    par ``#``, d'éventuels blancs, puis ``include``, suivi de ``"…"`` ou
    ``<…>``. Le chemin inclus est interdit s'il contient un segment ``..``,
    un segment exactement égal à ``src``, ou s'il est absolu (commence par
    ``/``, ``\\`` ou ``X:``). Les lignes sont numérotées à partir de 1, dans
    l'ordre du texte. Les directives placées dans un commentaire de bloc ne
    sont pas reconnues comme telles par cette règle simple.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def fichiers_suivis(depot: Path) -> list[str]:
    """Fichiers suivis par git dans le dépôt (``git ls-files``), séparateur ``/``."""
    raise NotImplementedError("T0.3 : à implémenter")


def fichiers_modifies(depot: Path, base: str) -> list[str]:
    """Fichiers ajoutés, modifiés ou renommés depuis la base de fusion avec ``base``.

    Équivaut à ``git diff --name-only --diff-filter=ACMR
    $(git merge-base <base> HEAD)``, arbre de travail compris ; les fichiers
    supprimés sont exclus.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def main(argv: Sequence[str] | None = None) -> int:
    """Point d'entrée ; renvoie le code de sortie (0, 1 ou 2)."""
    raise NotImplementedError("T0.3 : à implémenter")


if __name__ == "__main__":
    sys.exit(main())
