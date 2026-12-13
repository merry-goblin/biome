# SPDX-License-Identifier: MIT
"""Contrôle d'intégrité de la porte d'une tranche (tranche T0.3, ADR-0041).

Après le commit de la porte, inscrit dans la fiche de tranche (champ
``porte2_commit``), aucun fichier du périmètre gelé ne doit changer, sauf
exception déclarée dans la fiche telle qu'elle était au commit de la porte
(champ ``porte2_exceptions``), et aucun test découvert par ctest ne doit
disparaître.

Ligne de commande ::

    python tools/check_porte2.py fichiers [--depot DOSSIER] [--fiche CHEMIN | --branche NOM] [--cible REVISION]
    python tools/check_porte2.py commit   [--depot DOSSIER] [--fiche CHEMIN | --branche NOM] [--cible REVISION]
    python tools/check_porte2.py tests    --porte FICHIER_JSON --courant FICHIER_JSON

Codes de sortie : 0 conforme ou sans objet ; 1 manquement ; 2 erreur d'usage
ou d'environnement. Sorties en UTF-8 ; chaque ligne utile commence par un
préfixe ASCII (``OK``, ``SANS OBJET``, ``ECHEC``, ``VIOLATION``, ``DISPARU``,
``NOUVEAU`` sur la sortie standard ; ``ERREUR`` sur la sortie d'erreur).

Contrat complet : ``conception/07 Tranches/T0.3 - Garde-fous.md``, section 1,
interface D. Bibliothèque standard seulement ; Python 3.10 ou plus.
"""

from __future__ import annotations

import sys
from collections.abc import Iterable, Sequence
from dataclasses import dataclass
from pathlib import Path

#: Périmètre gelé après le commit de la porte (ADR-0041). Motifs relatifs à la
#: racine du dépôt, séparateur ``/`` : ``**`` couvre zéro, un ou plusieurs
#: segments entiers ; ``*`` couvre une suite de caractères sans ``/`` ; ``?``
#: couvre un caractère autre que ``/`` ; tout autre caractère est littéral.
#: Cette liste est la seule définition du périmètre : les blocages d'agents
#: (``tools/hooks/garde_chemins.py``) l'importent.
MOTIFS_PROTEGES: tuple[str, ...] = (
    "libs/*/tests/**",
    "libs/*/bench/**",
    "apps/*/tests/**",
    "scenarios/**",
    "tools/**",
    "cmake/**",
    "**/CMakeLists.txt",
    "**/*.cmake",
    "CMakePresets.json",
    "vcpkg.json",
    "vcpkg-configuration.json",
    ".clang-format",
    ".clang-tidy",
    ".github/**",
    ".claude/**",
)

#: Chemins qui restent libres bien qu'un motif protégé les couvre.
MOTIFS_NON_PROTEGES: tuple[str, ...] = ("scenarios/rapports/**",)

#: Chemins protégés qu'aucune exception de la fiche ne peut couvrir : les
#: tests (dont les benchmarks) ne sont jamais des exceptions (ADR-0041).
MOTIFS_SANS_EXCEPTION: tuple[str, ...] = (
    "libs/*/tests/**",
    "libs/*/bench/**",
    "apps/*/tests/**",
    "tools/tests/**",
)

#: Dossier des fiches de tranche, relatif à la racine du dépôt.
DOSSIER_FICHES = "conception/07 Tranches"

#: Champs de l'en-tête (frontmatter) des fiches lus par le contrôle.
CHAMP_COMMIT = "porte2_commit"
CHAMP_EXCEPTIONS = "porte2_exceptions"

CODE_CONFORME = 0
CODE_MANQUEMENT = 1
CODE_ERREUR = 2


class ErreurConfiguration(Exception):
    """Erreur d'usage ou d'environnement : le script sort avec le code 2.

    Exemples : arguments invalides, ``git`` introuvable, dossier qui n'est pas
    un dépôt git, révision inconnue, fiche introuvable ou ambiguë, fichier
    JSON illisible.
    """


@dataclass(frozen=True)
class Violation:
    """Fichier du périmètre gelé changé depuis la porte, sans exception.

    ``statut`` : lettre de ``git diff --name-status --no-renames`` (``A``
    ajouté, ``M`` modifié, ``D`` supprimé, ``T`` type changé).
    ``chemin`` : relatif à la racine du dépôt, séparateur ``/``.
    """

    statut: str
    chemin: str


@dataclass(frozen=True)
class ComparaisonTests:
    """Résultat de la comparaison de deux listes de tests découverts.

    ``disparus`` : noms présents à la porte et absents de la liste courante,
    triés. ``nouveaux`` : noms absents à la porte et présents dans la liste
    courante, triés. ``nb_porte`` et ``nb_courant`` : nombres de noms
    distincts de chaque liste. La comparaison est conforme si et seulement si
    ``disparus`` est vide.
    """

    disparus: tuple[str, ...]
    nouveaux: tuple[str, ...]
    nb_porte: int
    nb_courant: int


# ---------------------------------------------------------------------------
# Fonctions pures (aucun accès au disque ni à git)
# ---------------------------------------------------------------------------


def normaliser_chemin(chemin: str) -> str:
    """Met un chemin relatif sous forme normale, de façon purement textuelle.

    Remplace ``\\`` par ``/``, fusionne les ``/`` successifs, supprime les
    segments ``.``, résout lexicalement les segments ``..`` et retire le ``/``
    final. Un chemin vide, ``.`` ou ``./`` donne ``""`` (la racine). Un ``..``
    qui sort de la racine est conservé en tête (``../x``). Ne lit pas le
    disque. La casse est conservée.

    Exemples : ``"./libs//core/src/../tests/"`` → ``"libs/core/tests"`` ;
    ``"libs\\core\\tests\\t.cpp"`` → ``"libs/core/tests/t.cpp"``.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def correspond(chemin: str, motif: str, *, ignorer_casse: bool = False) -> bool:
    """Indique si le chemin, une fois normalisé, correspond entièrement au motif.

    Syntaxe du motif : voir ``MOTIFS_PROTEGES``. La correspondance porte sur
    le chemin entier, ancré à la racine (``libs/*/tests/**`` ne correspond pas
    à ``build/debug/libs/core/tests/x``). ``**`` peut ne couvrir aucun segment
    (``scenarios/**`` correspond à ``scenarios``). Avec ``ignorer_casse``, la
    comparaison ignore la casse.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def est_protege(chemin: str, *, ignorer_casse: bool = False) -> bool:
    """Indique si un chemin relatif à la racine appartient au périmètre gelé.

    Vrai si le chemin normalisé correspond à au moins un motif de
    ``MOTIFS_PROTEGES`` et à aucun motif de ``MOTIFS_NON_PROTEGES``.
    ``ignorer_casse`` sert aux blocages d'agents (Windows) ; le contrôle de la
    CI compare des chemins git, sensibles à la casse.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def identifiant_tranche(branche: str) -> str | None:
    """Extrait l'identifiant de tranche d'un nom de branche.

    ``"tranche/T0.3-garde-fous"`` et ``"refs/heads/tranche/T0.3-garde-fous"``
    donnent ``"T0.3"``. Toute autre branche (``main``,
    ``exploration/E1-x``, ``tranche/sans-identifiant``) donne ``None``.
    Forme reconnue : ``tranche/T<entier>.<entier>-<au moins un caractère>``.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def lire_champ(texte_fiche: str, champ: str) -> str | None:
    """Lit un champ simple de l'en-tête (frontmatter) d'une fiche.

    L'en-tête est délimité par une première ligne ``---`` et la ligne ``---``
    suivante. Renvoie la valeur sans espaces ni guillemets autour ; ``""`` si
    le champ est présent mais vide ; ``None`` si le champ ou l'en-tête est
    absent.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def lire_liste(texte_fiche: str, champ: str) -> list[str]:
    """Lit un champ liste de l'en-tête d'une fiche, dans l'ordre.

    Deux écritures YAML sont acceptées : en ligne (``champ: [a, "b"]``) ou en
    bloc (lignes ``  - a`` sous ``champ:``). Les éléments sont débarrassés des
    espaces et des guillemets qui les entourent ; ils ne contiennent pas de
    virgule. Champ absent ou vide : liste vide.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def verifier_fichiers(
    changements: Iterable[tuple[str, str]], exceptions: Iterable[str]
) -> list[Violation]:
    """Retient les changements interdits depuis la porte.

    ``changements`` : couples ``(statut, chemin)`` comme ceux de
    ``changements()``. ``exceptions`` : motifs (même syntaxe que
    ``MOTIFS_PROTEGES``) lus dans la fiche au commit de la porte.
    Renvoie, triées par chemin puis par statut, les violations des chemins
    protégés (``est_protege``, sensible à la casse) qui ne correspondent à
    aucune exception. Une exception est sans effet sur un chemin couvert par
    ``MOTIFS_SANS_EXCEPTION`` : un test modifié reste toujours une violation.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def lire_tests_ctest(texte_json: str) -> set[str]:
    """Extrait les noms des tests de la sortie de ``ctest --show-only=json-v1``.

    Le texte est un objet JSON dont la clé ``tests`` est une liste d'objets
    portant chacun une clé ``name`` (chaîne). Lève ``ErreurConfiguration`` si
    le texte n'est pas du JSON, si ``tests`` manque ou n'est pas une liste, ou
    si un élément n'a pas de ``name`` textuel.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def comparer_tests(porte: Iterable[str], courant: Iterable[str]) -> ComparaisonTests:
    """Compare les noms de tests découverts au commit de la porte et maintenant.

    L'ordre et les doublons des entrées sont sans effet. Voir
    ``ComparaisonTests``.
    """
    raise NotImplementedError("T0.3 : à implémenter")


# ---------------------------------------------------------------------------
# Accès à git (lecture seule)
# ---------------------------------------------------------------------------


def revision_complete(depot: Path, revision: str) -> str:
    """Résout une révision (hash court ou long, branche, ``HEAD``) en hash complet.

    Lève ``ErreurConfiguration`` si la révision ne désigne pas un commit.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def est_ancetre(depot: Path, ancetre: str, descendant: str) -> bool:
    """Indique si ``ancetre`` est un ancêtre de ``descendant`` (ou le même commit)."""
    raise NotImplementedError("T0.3 : à implémenter")


def branche_courante(depot: Path) -> str:
    """Nom de la branche extraite dans le dépôt (``""`` si HEAD est détachée)."""
    raise NotImplementedError("T0.3 : à implémenter")


def trouver_fiche(depot: Path, revision: str, identifiant: str) -> str:
    """Chemin, à la révision donnée, de la fiche de la tranche ``identifiant``.

    Cherche dans ``DOSSIER_FICHES`` le fichier dont le nom commence par
    ``f"{identifiant} - "`` et finit par ``.md``. Lève
    ``ErreurConfiguration`` s'il n'y en a aucun ou plusieurs.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def lire_fichier(depot: Path, revision: str, chemin: str) -> str | None:
    """Contenu (UTF-8) d'un fichier à une révision, ou ``None`` s'il n'y existe pas."""
    raise NotImplementedError("T0.3 : à implémenter")


def changements(depot: Path, depuis: str, jusqua: str) -> list[tuple[str, str]]:
    """Fichiers qui diffèrent entre deux révisions, en couples ``(statut, chemin)``.

    Équivaut à ``git diff --name-status --no-renames <depuis> <jusqua>`` :
    un renommage compte comme une suppression et un ajout. Compare des états,
    pas un historique : un fichier modifié puis restauré à l'identique
    n'apparaît pas. Les chemins accentués ou avec espaces sont rendus tels
    quels (pas de guillemets ni d'échappement octal).
    """
    raise NotImplementedError("T0.3 : à implémenter")


# ---------------------------------------------------------------------------
# Ligne de commande
# ---------------------------------------------------------------------------


def main(argv: Sequence[str] | None = None) -> int:
    """Point d'entrée ; renvoie le code de sortie (0, 1 ou 2).

    Sous-commande ``fichiers`` :
      1. fiche : ``--fiche`` (chemin relatif au dépôt), sinon déduite de
         ``--branche``, sinon de la branche courante ; une branche qui n'est
         pas de tranche donne ``SANS OBJET`` et le code 0 ;
      2. lit ``porte2_commit`` dans la fiche à la révision ``--cible``
         (défaut ``HEAD``) ; vide ou absent : ``ECHEC``, code 1 ;
      3. révision inconnue : code 2 ; commit de la porte qui n'est pas un
         ancêtre de la cible : ``ECHEC``, code 1 ;
      4. lit ``porte2_exceptions`` dans la fiche **au commit de la porte**
         (fiche absente à ce commit : aucune exception) ;
      5. une ligne ``VIOLATION <statut> <chemin>`` par violation et code 1,
         sinon une ligne ``OK`` et code 0.

    Sous-commande ``commit`` : étapes 1 à 3, puis écrit le hash complet du
    commit de la porte seul sur la sortie standard (code 0) ; branche hors
    tranche : n'écrit rien, code 0.

    Sous-commande ``tests`` : lit les deux fichiers JSON, une ligne
    ``DISPARU <nom>`` par test disparu, une ligne ``NOUVEAU <nom>`` par test
    nouveau (information), une ligne donnant les deux nombres ; code 1 si un
    test a disparu, 0 sinon, 2 si un fichier est illisible.
    """
    raise NotImplementedError("T0.3 : à implémenter")


if __name__ == "__main__":
    sys.exit(main())
