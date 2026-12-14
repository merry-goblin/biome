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

import argparse
import functools
import json
import re
import subprocess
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


#: Branche de tranche : ``tranche/T<palier>.<n>-<nom>``, éventuellement préfixée de ``refs/heads/``.
_MOTIF_BRANCHE = re.compile(r"(?:refs/heads/)?tranche/(T\d+\.\d+)-.+", re.S)


def _segments(chemin_normalise: str) -> tuple[str, ...]:
    return tuple(chemin_normalise.split("/")) if chemin_normalise else ()


@functools.lru_cache(maxsize=1024)
def _regex_segment(morceau: str) -> re.Pattern[str]:
    """Expression d'un morceau de motif limité à un segment : ``*`` et ``?`` sans ``/``."""
    traduction = "".join(
        "[^/]*" if c == "*" else "[^/]" if c == "?" else re.escape(c) for c in morceau
    )
    return re.compile(traduction, re.S)


@functools.lru_cache(maxsize=4096)
def _correspond_segments(segments: tuple[str, ...], morceaux: tuple[str, ...]) -> bool:
    """Correspondance entière, segment par segment ; ``**`` couvre zéro segment ou plus."""
    if not morceaux:
        return not segments
    tete, reste = morceaux[0], morceaux[1:]
    if tete == "**":
        return any(_correspond_segments(segments[i:], reste) for i in range(len(segments) + 1))
    return (
        bool(segments)
        and _regex_segment(tete).fullmatch(segments[0]) is not None
        and _correspond_segments(segments[1:], reste)
    )


def _en_tete(texte_fiche: str) -> list[str] | None:
    """Lignes de l'en-tête (entre la première ligne ``---`` et la suivante), ou ``None``."""
    lignes = texte_fiche.lstrip("﻿").splitlines()
    if not lignes or lignes[0].strip() != "---":
        return None
    for indice in range(1, len(lignes)):
        if lignes[indice].strip() == "---":
            return lignes[1:indice]
    return None


def _valeur_yaml(brute: str) -> str:
    """Valeur scalaire YAML simple : blancs, commentaire final et guillemets retirés."""
    valeur = brute.strip()
    if len(valeur) >= 2 and valeur[0] == valeur[-1] and valeur[0] in "\"'":
        return valeur[1:-1]
    if valeur.startswith("#"):
        return ""
    return re.split(r"\s#", valeur, maxsplit=1)[0].strip()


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
    segments: list[str] = []
    for segment in chemin.replace("\\", "/").split("/"):
        if segment in ("", "."):
            continue
        if segment == ".." and segments and segments[-1] != "..":
            segments.pop()
        else:
            segments.append(segment)
    return "/".join(segments)


def correspond(chemin: str, motif: str, *, ignorer_casse: bool = False) -> bool:
    """Indique si le chemin, une fois normalisé, correspond entièrement au motif.

    Syntaxe du motif : voir ``MOTIFS_PROTEGES``. La correspondance porte sur
    le chemin entier, ancré à la racine (``libs/*/tests/**`` ne correspond pas
    à ``build/debug/libs/core/tests/x``). ``**`` peut ne couvrir aucun segment
    (``scenarios/**`` correspond à ``scenarios``). Avec ``ignorer_casse``, la
    comparaison ignore la casse.
    """
    segments = _segments(normaliser_chemin(chemin))
    morceaux = tuple(m for m in motif.replace("\\", "/").split("/") if m not in ("", "."))
    if ignorer_casse:
        segments = tuple(s.lower() for s in segments)
        morceaux = tuple(m.lower() for m in morceaux)
    return _correspond_segments(segments, morceaux)


def est_protege(chemin: str, *, ignorer_casse: bool = False) -> bool:
    """Indique si un chemin relatif à la racine appartient au périmètre gelé.

    Vrai si le chemin normalisé correspond à au moins un motif de
    ``MOTIFS_PROTEGES`` et à aucun motif de ``MOTIFS_NON_PROTEGES``.
    ``ignorer_casse`` sert aux blocages d'agents (Windows) ; le contrôle de la
    CI compare des chemins git, sensibles à la casse.
    """
    return any(correspond(chemin, m, ignorer_casse=ignorer_casse) for m in MOTIFS_PROTEGES) and not any(
        correspond(chemin, m, ignorer_casse=ignorer_casse) for m in MOTIFS_NON_PROTEGES
    )


def identifiant_tranche(branche: str) -> str | None:
    """Extrait l'identifiant de tranche d'un nom de branche.

    ``"tranche/T0.3-garde-fous"`` et ``"refs/heads/tranche/T0.3-garde-fous"``
    donnent ``"T0.3"``. Toute autre branche (``main``,
    ``exploration/E1-x``, ``tranche/sans-identifiant``) donne ``None``.
    Forme reconnue : ``tranche/T<entier>.<entier>-<au moins un caractère>``.
    """
    trouve = _MOTIF_BRANCHE.fullmatch(branche)
    return trouve.group(1) if trouve else None


def lire_champ(texte_fiche: str, champ: str) -> str | None:
    """Lit un champ simple de l'en-tête (frontmatter) d'une fiche.

    L'en-tête est délimité par une première ligne ``---`` et la ligne ``---``
    suivante. Renvoie la valeur sans espaces ni guillemets autour ; ``""`` si
    le champ est présent mais vide ; ``None`` si le champ ou l'en-tête est
    absent.
    """
    lignes = _en_tete(texte_fiche)
    if lignes is None:
        return None
    for ligne in lignes:
        trouve = re.match(rf"^{re.escape(champ)}\s*:(.*)$", ligne)
        if trouve:
            return _valeur_yaml(trouve.group(1))
    return None


def lire_liste(texte_fiche: str, champ: str) -> list[str]:
    """Lit un champ liste de l'en-tête d'une fiche, dans l'ordre.

    Deux écritures YAML sont acceptées : en ligne (``champ: [a, "b"]``) ou en
    bloc (lignes ``  - a`` sous ``champ:``). Les éléments sont débarrassés des
    espaces et des guillemets qui les entourent ; ils ne contiennent pas de
    virgule. Champ absent ou vide : liste vide.
    """
    lignes = _en_tete(texte_fiche)
    if lignes is None:
        return []
    for indice, ligne in enumerate(lignes):
        trouve = re.match(rf"^{re.escape(champ)}\s*:(.*)$", ligne)
        if not trouve:
            continue
        reste = trouve.group(1).strip()
        if reste.startswith("["):
            fin = reste.rfind("]")
            contenu = reste[1:fin] if fin > 0 else reste[1:]
            en_ligne = (_valeur_yaml(e) for e in contenu.split(","))
            return [e for e in en_ligne if e]
        valeur = _valeur_yaml(reste)
        if valeur:
            # Valeur scalaire : une liste d'un élément.
            return [valeur]
        elements: list[str] = []
        for suite in lignes[indice + 1:]:
            if not suite.strip() or suite.lstrip().startswith("#"):
                continue
            element = re.match(r"^\s*-(?:\s+(.*))?$", suite)
            if not element:
                break
            valeur = _valeur_yaml(element.group(1) or "")
            if valeur:
                elements.append(valeur)
        return elements
    return []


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
    motifs_exception = list(exceptions)
    violations = []
    for statut, chemin in changements:
        if not est_protege(chemin):
            continue
        sans_exception = any(correspond(chemin, m) for m in MOTIFS_SANS_EXCEPTION)
        if not sans_exception and any(correspond(chemin, m) for m in motifs_exception):
            continue
        violations.append(Violation(statut, chemin))
    return sorted(set(violations), key=lambda v: (v.chemin, v.statut))


def lire_tests_ctest(texte_json: str) -> set[str]:
    """Extrait les noms des tests de la sortie de ``ctest --show-only=json-v1``.

    Le texte est un objet JSON dont la clé ``tests`` est une liste d'objets
    portant chacun une clé ``name`` (chaîne). Lève ``ErreurConfiguration`` si
    le texte n'est pas du JSON, si ``tests`` manque ou n'est pas une liste, ou
    si un élément n'a pas de ``name`` textuel.
    """
    try:
        donnees = json.loads(texte_json)
    except (ValueError, RecursionError) as exc:
        raise ErreurConfiguration(f"liste de tests illisible (JSON invalide) : {exc}") from exc
    if not isinstance(donnees, dict) or not isinstance(donnees.get("tests"), list):
        raise ErreurConfiguration("liste de tests illisible : clé « tests » absente ou qui n'est pas une liste")
    noms = set()
    for test in donnees["tests"]:
        if not isinstance(test, dict) or not isinstance(test.get("name"), str):
            raise ErreurConfiguration("liste de tests illisible : un test n'a pas de « name » textuel")
        noms.add(test["name"])
    return noms


def comparer_tests(porte: Iterable[str], courant: Iterable[str]) -> ComparaisonTests:
    """Compare les noms de tests découverts au commit de la porte et maintenant.

    L'ordre et les doublons des entrées sont sans effet. Voir
    ``ComparaisonTests``.
    """
    noms_porte, noms_courant = set(porte), set(courant)
    return ComparaisonTests(
        disparus=tuple(sorted(noms_porte - noms_courant)),
        nouveaux=tuple(sorted(noms_courant - noms_porte)),
        nb_porte=len(noms_porte),
        nb_courant=len(noms_courant),
    )


# ---------------------------------------------------------------------------
# Accès à git (lecture seule)
# ---------------------------------------------------------------------------


def revision_complete(depot: Path, revision: str) -> str:
    """Résout une révision (hash court ou long, branche, ``HEAD``) en hash complet.

    Lève ``ErreurConfiguration`` si la révision ne désigne pas un commit.
    """
    if not revision or revision.startswith("-"):
        raise ErreurConfiguration(f"révision invalide : « {revision} »")
    res = _git(depot, "rev-parse", "--verify", "--quiet", f"{revision}^{{commit}}")
    if res.returncode != 0:
        raise ErreurConfiguration(f"révision inconnue : « {revision} » (dans {depot})")
    return res.stdout.strip()


def est_ancetre(depot: Path, ancetre: str, descendant: str) -> bool:
    """Indique si ``ancetre`` est un ancêtre de ``descendant`` (ou le même commit)."""
    res = _git(depot, "merge-base", "--is-ancestor", ancetre, descendant)
    if res.returncode in (0, 1):
        return res.returncode == 0
    raise ErreurConfiguration(f"git merge-base a échoué : {res.stderr.strip()}")


def branche_courante(depot: Path) -> str:
    """Nom de la branche extraite dans le dépôt (``""`` si HEAD est détachée)."""
    res = _git(depot, "symbolic-ref", "--quiet", "--short", "HEAD")
    if res.returncode == 0:
        return res.stdout.strip()
    if res.returncode == 1:
        return ""
    raise ErreurConfiguration(f"branche courante illisible : {res.stderr.strip()}")


def trouver_fiche(depot: Path, revision: str, identifiant: str) -> str:
    """Chemin, à la révision donnée, de la fiche de la tranche ``identifiant``.

    Cherche dans ``DOSSIER_FICHES`` le fichier dont le nom commence par
    ``f"{identifiant} - "`` et finit par ``.md``. Lève
    ``ErreurConfiguration`` s'il n'y en a aucun ou plusieurs.
    """
    res = _git(depot, "ls-tree", "-z", "--name-only", revision, "--", DOSSIER_FICHES + "/")
    if res.returncode != 0:
        raise ErreurConfiguration(f"liste des fiches illisible à la révision {revision} : {res.stderr.strip()}")
    trouvees = sorted(
        chemin
        for chemin in res.stdout.split("\0")
        if chemin
        and chemin.rsplit("/", 1)[-1].startswith(f"{identifiant} - ")
        and chemin.endswith(".md")
    )
    if not trouvees:
        raise ErreurConfiguration(f"fiche de la tranche {identifiant} introuvable dans « {DOSSIER_FICHES} »")
    if len(trouvees) > 1:
        raise ErreurConfiguration(f"fiche de la tranche {identifiant} ambiguë : {', '.join(trouvees)}")
    return trouvees[0]


def lire_fichier(depot: Path, revision: str, chemin: str) -> str | None:
    """Contenu (UTF-8) d'un fichier à une révision, ou ``None`` s'il n'y existe pas."""
    res = _git(depot, "cat-file", "blob", f"{revision}:{chemin}")
    if res.returncode == 0:
        return res.stdout
    revision_complete(depot, revision)  # révision inconnue : ErreurConfiguration
    return None


def changements(depot: Path, depuis: str, jusqua: str) -> list[tuple[str, str]]:
    """Fichiers qui diffèrent entre deux révisions, en couples ``(statut, chemin)``.

    Équivaut à ``git diff --name-status --no-renames <depuis> <jusqua>`` :
    un renommage compte comme une suppression et un ajout. Compare des états,
    pas un historique : un fichier modifié puis restauré à l'identique
    n'apparaît pas. Les chemins accentués ou avec espaces sont rendus tels
    quels (pas de guillemets ni d'échappement octal).
    """
    res = _git(depot, "diff", "--name-status", "--no-renames", "--no-relative", "--no-ext-diff", "-z",
               depuis, jusqua, "--")
    if res.returncode != 0:
        raise ErreurConfiguration(f"git diff a échoué : {res.stderr.strip()}")
    champs = res.stdout.split("\0")
    if champs and champs[-1] == "":
        champs.pop()
    if len(champs) % 2:
        raise ErreurConfiguration("sortie de git diff inattendue")
    return [(champs[i], champs[i + 1]) for i in range(0, len(champs), 2)]


def _git(depot: Path, *arguments: str) -> subprocess.CompletedProcess[str]:
    """Lance git dans le dépôt (lecture seule) ; sorties décodées en UTF-8."""
    commande = ["git", "-c", "core.quotepath=false", "-C", str(depot), *arguments]
    try:
        return subprocess.run(
            commande, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            encoding="utf-8", errors="replace", check=False)
    except FileNotFoundError as exc:
        raise ErreurConfiguration("git introuvable (absent du PATH)") from exc
    except OSError as exc:
        raise ErreurConfiguration(f"git ne peut pas être lancé : {exc}") from exc


def _verifier_depot(depot: Path) -> None:
    if not depot.is_dir():
        raise ErreurConfiguration(f"dossier introuvable : {depot}")
    if _git(depot, "rev-parse", "--git-dir").returncode != 0:
        raise ErreurConfiguration(f"{depot} n'est pas un dépôt git")


# ---------------------------------------------------------------------------
# Ligne de commande
# ---------------------------------------------------------------------------


class _Analyseur(argparse.ArgumentParser):
    """Analyseur dont les erreurs donnent ``ERREUR …`` et le code 2, comme les autres erreurs d'usage."""

    def error(self, message: str):  # type: ignore[override]
        raise ErreurConfiguration(f"arguments invalides : {message}")


def _analyser_arguments(argv: Sequence[str] | None) -> argparse.Namespace:
    analyseur = _Analyseur(prog="check_porte2.py", description="Contrôle d'intégrité de la porte (T0.3).")
    sous = analyseur.add_subparsers(dest="sous_commande", required=True, metavar="{fichiers,commit,tests}")
    for nom, aide in (("fichiers", "fichiers gelés changés depuis la porte"),
                      ("commit", "hash complet du commit de la porte")):
        commande = sous.add_parser(nom, help=aide)
        commande.add_argument("--depot", default=".", help="racine du dépôt (défaut : dossier courant)")
        choix = commande.add_mutually_exclusive_group()
        choix.add_argument("--fiche", help="chemin de la fiche, relatif au dépôt")
        choix.add_argument("--branche", help="branche dont on déduit la tranche")
        commande.add_argument("--cible", default="HEAD", help="révision contrôlée (défaut : HEAD)")
    tests = sous.add_parser("tests", help="tests découverts à la porte absents de la liste courante")
    tests.add_argument("--porte", required=True, help="sortie de ctest --show-only=json-v1 au commit de la porte")
    tests.add_argument("--courant", required=True, help="sortie de ctest --show-only=json-v1 de la tête")
    return analyseur.parse_args(None if argv is None else list(argv))


def _flux_en_utf8() -> None:
    """Sorties en UTF-8 quelle que soit la page de code de la console (Windows)."""
    for flux in (sys.stdout, sys.stderr):
        try:
            flux.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
        except (AttributeError, ValueError, OSError):
            pass


def _ecrire(ligne: str) -> None:
    print(ligne, flush=True)


def _erreur(message: str) -> None:
    print(f"ERREUR {message}", file=sys.stderr, flush=True)


def _commande_porte(arguments: argparse.Namespace) -> int:
    """Sous-commandes ``fichiers`` et ``commit``."""
    depot = Path(arguments.depot)
    _verifier_depot(depot)
    ecrire_commit = arguments.sous_commande == "commit"

    identifiant: str | None = None
    if arguments.fiche is not None:
        fiche = normaliser_chemin(arguments.fiche)
    else:
        branche = arguments.branche
        if branche is None:
            branche = branche_courante(depot)
            if not branche:
                raise ErreurConfiguration("HEAD détachée : préciser la branche (--branche) ou la fiche (--fiche)")
        identifiant = identifiant_tranche(branche)
        if identifiant is None:
            if not ecrire_commit:
                _ecrire(f"SANS OBJET : « {branche} » n'est pas une branche de tranche (tranche/T<p>.<n>-<nom>)")
            return CODE_CONFORME
        fiche = ""

    cible = revision_complete(depot, arguments.cible)
    if identifiant is not None:
        fiche = trouver_fiche(depot, cible, identifiant)
    texte = lire_fichier(depot, cible, fiche)
    if texte is None:
        raise ErreurConfiguration(f"fiche introuvable à la révision {cible[:12]} : {fiche}")

    valeur = lire_champ(texte, CHAMP_COMMIT)
    if not valeur:
        _ecrire(f"ECHEC : champ {CHAMP_COMMIT} vide ou absent dans « {fiche} » (porte non inscrite)")
        return CODE_MANQUEMENT
    if not re.fullmatch(r"[0-9a-fA-F]{4,64}", valeur):
        _ecrire(f"ECHEC : {CHAMP_COMMIT} (« {valeur} ») n'est pas un hash de commit")
        return CODE_MANQUEMENT
    porte = revision_complete(depot, valeur)
    if not est_ancetre(depot, porte, cible):
        _ecrire(f"ECHEC : le commit de la porte {porte} n'est pas un ancêtre de la cible {cible}")
        return CODE_MANQUEMENT
    if ecrire_commit:
        _ecrire(porte)
        return CODE_CONFORME

    texte_porte = lire_fichier(depot, porte, fiche)
    exceptions = lire_liste(texte_porte, CHAMP_EXCEPTIONS) if texte_porte is not None else []
    violations = verifier_fichiers(changements(depot, porte, cible), exceptions)
    for violation in violations:
        _ecrire(f"VIOLATION {violation.statut} {violation.chemin}")
    if violations:
        _ecrire(f"ECHEC : {len(violations)} fichier(s) gelé(s) changé(s) depuis la porte {porte[:12]} "
                f"sans exception valable (fiche « {fiche} »)")
        return CODE_MANQUEMENT
    _ecrire(f"OK : aucun fichier gelé changé depuis la porte {porte[:12]} (cible {cible[:12]} ; "
            f"{len(exceptions)} exception(s) déclarée(s) à la porte)")
    return CODE_CONFORME


def _lire_liste_json(chemin: str) -> set[str]:
    try:
        octets = Path(chemin).read_bytes()
    except OSError as exc:
        raise ErreurConfiguration(f"fichier illisible : {chemin} ({exc.strerror or exc})") from exc
    try:
        texte = octets.decode("utf-8-sig")
    except UnicodeDecodeError as exc:
        raise ErreurConfiguration(f"fichier qui n'est pas en UTF-8 : {chemin}") from exc
    try:
        return lire_tests_ctest(texte)
    except ErreurConfiguration as exc:
        raise ErreurConfiguration(f"{chemin} : {exc}") from exc


def _commande_tests(arguments: argparse.Namespace) -> int:
    """Sous-commande ``tests``. Avant-dernière ligne : ``NOMBRES porte=<n> courant=<m>``."""
    comparaison = comparer_tests(_lire_liste_json(arguments.porte), _lire_liste_json(arguments.courant))
    for nom in comparaison.disparus:
        _ecrire(f"DISPARU {nom}")
    for nom in comparaison.nouveaux:
        _ecrire(f"NOUVEAU {nom}")
    _ecrire(f"NOMBRES porte={comparaison.nb_porte} courant={comparaison.nb_courant}")
    if comparaison.disparus:
        _ecrire(f"ECHEC : {len(comparaison.disparus)} test(s) découvert(s) à la porte absent(s) de la liste courante")
        return CODE_MANQUEMENT
    _ecrire(f"OK : aucun test disparu ({len(comparaison.nouveaux)} nouveau(x))")
    return CODE_CONFORME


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
    _flux_en_utf8()
    try:
        arguments = _analyser_arguments(argv)
        if arguments.sous_commande == "tests":
            return _commande_tests(arguments)
        return _commande_porte(arguments)
    except ErreurConfiguration as exc:
        _erreur(str(exc))
        return CODE_ERREUR
    except OSError as exc:
        _erreur(f"accès impossible : {exc}")
        return CODE_ERREUR


if __name__ == "__main__":
    sys.exit(main())
