# SPDX-License-Identifier: MIT
"""Vérifications de style lancées par la CI : formatage, inclusions, analyse statique (T0.3).

Ligne de commande ::

    python tools/verifier_style.py format     [--depot DOSSIER] [--outil EXECUTABLE]
    python tools/verifier_style.py inclusions [--depot DOSSIER]
    python tools/verifier_style.py tidy       --build DOSSIER [--depot DOSSIER] [--base REVISION] [--outil EXECUTABLE]

- ``format`` : vérifie d'abord qu'aucun fichier de réglages de formatage ou
  d'analyse (``.clang-format``, ``_clang-format``, ``.clang-tidy``,
  ``_clang-tidy``, casse ignorée) n'est suivi hors de la racine et de
  ``sandbox/`` (T0.14, interface F2) : sinon une ligne ``REGLAGES <chemin>``
  par fichier, puis ``ECHEC``, code 1, sans lancer l'outil. Passe ensuite
  ``<outil> --dry-run --Werror`` (défaut ``clang-format``) sur tous les
  fichiers C++ suivis par git, hors ``sandbox/`` ; une ligne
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
interface F, complété par ``conception/07 Tranches/T0.14 - Ajustements des
agents.md``, interface F2. Bibliothèque standard seulement ; Python 3.10 ou plus.
"""

from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from collections.abc import Iterable, Sequence
from pathlib import Path

# Syntaxe des motifs de chemins : une seule définition, dans tools/check_porte2.py.
sys.dont_write_bytecode = True
_DOSSIER_OUTILS = Path(__file__).resolve().parent
if str(_DOSSIER_OUTILS) not in sys.path:
    sys.path.insert(0, str(_DOSSIER_OUTILS))
import check_porte2  # noqa: E402

#: Extensions des fichiers C++ du projet (comparaison sensible à la casse).
EXTENSIONS_CPP: tuple[str, ...] = (".cpp", ".hpp", ".h", ".ipp")

#: Fichiers exclus de toutes les vérifications de style (voie d'exploration).
MOTIFS_HORS_STYLE: tuple[str, ...] = ("sandbox/**",)

#: Dossiers dont les fichiers C++ sont soumis au contrôle des inclusions.
MOTIFS_INCLUSIONS: tuple[str, ...] = ("libs/**", "apps/**")

CODE_CONFORME = 0
CODE_NON_CONFORME = 1
CODE_ERREUR = 2

#: En-têtes C++ (pour la sélection de clang-tidy).
_EXTENSIONS_EN_TETE: tuple[str, ...] = (".hpp", ".h", ".ipp")

#: Directive d'inclusion : ``#`` et ``include`` éventuellement précédés ou séparés de blancs.
_DIRECTIVE_INCLUDE = re.compile(r'^\s*#\s*include\s*(?:"([^"]*)"|<([^>]*)>)')

#: Nombre de fichiers passés à clang-format en une fois (longueur des lignes de commande sous Windows).
_PAQUET_FORMAT = 50


class ErreurStyle(Exception):
    """Erreur d'usage ou d'environnement : le script sort avec le code 2."""


def _correspond_un(chemin: str, motifs: Iterable[str]) -> bool:
    return any(check_porte2.correspond(chemin, motif) for motif in motifs)


def selectionner_pour_format(suivis: Iterable[str]) -> list[str]:
    """Fichiers à passer à clang-format, triés et sans doublon.

    Parmi les chemins suivis (relatifs à la racine, séparateur ``/``), ceux
    qui ont une extension de ``EXTENSIONS_CPP`` et ne correspondent à aucun
    motif de ``MOTIFS_HORS_STYLE``.
    """
    return sorted({
        chemin for chemin in suivis
        if chemin.endswith(EXTENSIONS_CPP) and not _correspond_un(chemin, MOTIFS_HORS_STYLE)
    })


def selectionner_pour_inclusions(suivis: Iterable[str]) -> list[str]:
    """Fichiers dont les inclusions sont contrôlées, triés et sans doublon.

    Ceux de ``selectionner_pour_format`` qui correspondent à un motif de
    ``MOTIFS_INCLUSIONS``.
    """
    return [chemin for chemin in selectionner_pour_format(suivis) if _correspond_un(chemin, MOTIFS_INCLUSIONS)]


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
    suivis_cpp = sorted({chemin for chemin in suivis if chemin.endswith(".cpp")})
    retenus: set[str] = set()
    for chemin in modifies:
        segments = chemin.split("/")
        en_tete = chemin.endswith(_EXTENSIONS_EN_TETE)
        if len(segments) >= 4 and segments[0] == "libs" and segments[2] in ("src", "include"):
            if chemin.endswith(".cpp") and segments[2] == "src":
                retenus.add(chemin)
            elif en_tete:
                prefixe = f"libs/{segments[1]}/src/"
                retenus.update(c for c in suivis_cpp if c.startswith(prefixe))
        elif len(segments) >= 3 and segments[0] == "apps" and segments[2] != "tests":
            if chemin.endswith(".cpp"):
                retenus.add(chemin)
            elif en_tete:
                prefixe = f"apps/{segments[1]}/"
                retenus.update(c for c in suivis_cpp
                               if c.startswith(prefixe) and not c.startswith(prefixe + "tests/"))
    return sorted(retenus.intersection(suivis_cpp))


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
    interdites: list[tuple[int, str]] = []
    for numero, ligne in enumerate(texte.splitlines(), start=1):
        directive = _DIRECTIVE_INCLUDE.match(ligne)
        if directive is None:
            continue
        inclus = directive.group(1) if directive.group(1) is not None else directive.group(2)
        segments = inclus.replace("\\", "/").split("/")
        absolu = inclus.startswith(("/", "\\")) or re.match(r"[A-Za-z]:", inclus) is not None
        if absolu or ".." in segments or "src" in segments:
            interdites.append((numero, inclus))
    return interdites


#: Noms des fichiers de réglages de formatage et d'analyse (T0.14). Seuls
#: ``.clang-format`` et ``.clang-tidy`` sont admis, et seulement à la racine.
NOMS_REGLAGES: tuple[str, ...] = (".clang-format", "_clang-format", ".clang-tidy", "_clang-tidy")


def reglages_hors_racine(suivis: Iterable[str]) -> list[str]:
    """Fichiers de réglages interdits parmi les chemins suivis, triés et sans doublon (T0.14).

    Un chemin suivi (relatif à la racine, séparateur ``/``) est retenu si son
    dernier segment est l'un des ``NOMS_REGLAGES`` (casse ignorée : Windows
    lirait ``.Clang-Format``) et s'il ne correspond à aucun motif de
    ``MOTIFS_HORS_STYLE`` (casse ignorée), sauf ``.clang-format`` et
    ``.clang-tidy`` à la racine (même casse), qui sont admis. Les chemins
    renvoyés sont écrits tels qu'en entrée.
    Contrat : « conception/07 Tranches/T0.14 - Ajustements des agents.md »,
    section 1, interface F2. Fonction pure.
    """
    noms = {nom.lower() for nom in NOMS_REGLAGES}
    retenus: set[str] = set()
    for chemin in suivis:
        if chemin.split("/")[-1].lower() not in noms:
            continue
        if chemin in (".clang-format", ".clang-tidy"):
            continue
        if any(check_porte2.correspond(chemin, motif, ignorer_casse=True) for motif in MOTIFS_HORS_STYLE):
            continue
        retenus.add(chemin)
    return sorted(retenus)


def fichiers_suivis(depot: Path) -> list[str]:
    """Fichiers suivis par git dans le dépôt (``git ls-files``), séparateur ``/``."""
    res = _git(depot, "ls-files", "-z")
    if res.returncode != 0:
        raise ErreurStyle(f"fichiers suivis illisibles : {res.stderr.strip()}")
    return [chemin for chemin in res.stdout.split("\0") if chemin]


def fichiers_modifies(depot: Path, base: str) -> list[str]:
    """Fichiers ajoutés, modifiés ou renommés depuis la base de fusion avec ``base``.

    Équivaut à ``git diff --name-only --diff-filter=ACMR
    $(git merge-base <base> HEAD)``, arbre de travail compris ; les fichiers
    supprimés sont exclus.
    """
    if not base or base.startswith("-"):
        raise ErreurStyle(f"révision invalide : « {base} »")
    verification = _git(depot, "rev-parse", "--verify", "--quiet", f"{base}^{{commit}}")
    if verification.returncode != 0:
        raise ErreurStyle(f"révision inconnue : « {base} »")
    fusion = _git(depot, "merge-base", base, "HEAD")
    if fusion.returncode != 0:
        raise ErreurStyle(f"aucune base de fusion entre « {base} » et HEAD : {fusion.stderr.strip()}")
    res = _git(depot, "diff", "--name-only", "--diff-filter=ACMR", "--no-relative", "--no-ext-diff", "-z",
               fusion.stdout.strip(), "--")
    if res.returncode != 0:
        raise ErreurStyle(f"git diff a échoué : {res.stderr.strip()}")
    return [chemin for chemin in res.stdout.split("\0") if chemin]


# ---------------------------------------------------------------------------
# Ligne de commande
# ---------------------------------------------------------------------------


def _git(depot: Path, *arguments: str) -> subprocess.CompletedProcess[str]:
    commande = ["git", "-c", "core.quotepath=false", "-C", str(depot), *arguments]
    try:
        return subprocess.run(
            commande, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            encoding="utf-8", errors="replace", check=False)
    except OSError as exc:
        raise ErreurStyle(f"git introuvable ou impossible à lancer : {exc}") from exc


class _Analyseur(argparse.ArgumentParser):
    def error(self, message: str):  # type: ignore[override]
        raise ErreurStyle(f"arguments invalides : {message}")


def _analyser_arguments(argv: Sequence[str] | None) -> argparse.Namespace:
    analyseur = _Analyseur(prog="verifier_style.py", description="Vérifications de style (T0.3).")
    sous = analyseur.add_subparsers(dest="sous_commande", required=True, metavar="{format,inclusions,tidy}")
    for nom in ("format", "inclusions", "tidy"):
        commande = sous.add_parser(nom)
        commande.add_argument("--depot", default=".", help="racine du dépôt (défaut : dossier courant)")
        if nom == "tidy":
            commande.add_argument("--build", required=True, help="dossier de build (compile_commands.json)")
            commande.add_argument("--base", default="origin/main", help="révision de base (défaut : origin/main)")
        if nom in ("format", "tidy"):
            commande.add_argument("--outil", help="exécutable à lancer (nom ou chemin)")
    return analyseur.parse_args(None if argv is None else list(argv))


def _flux_en_utf8() -> None:
    for flux in (sys.stdout, sys.stderr):
        try:
            flux.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
        except (AttributeError, ValueError, OSError):
            pass


def _outil(nom: str) -> str:
    chemin = shutil.which(nom)
    if chemin is None:
        raise ErreurStyle(f"outil introuvable : {nom}")
    return chemin


def _presents(depot: Path, chemins: Iterable[str]) -> list[str]:
    """Chemins suivis encore présents dans l'arbre de travail."""
    return [c for c in chemins if (depot / c).is_file()]


def _lancer(commande: Sequence[str], depot: Path, capturer: bool) -> subprocess.CompletedProcess[bytes]:
    try:
        return subprocess.run(list(commande), cwd=str(depot), stdin=subprocess.DEVNULL,
                              stdout=subprocess.PIPE if capturer else None,
                              stderr=subprocess.PIPE if capturer else None, check=False)
    except OSError as exc:
        raise ErreurStyle(f"impossible de lancer {commande[0]} : {exc}") from exc


def _commande_format(depot: Path, nom_outil: str) -> int:
    suivis = fichiers_suivis(depot)
    # T0.14, interface F2 : réglages de formatage ou d'analyse hors de la racine, contrôlés en premier,
    # avant de chercher l'outil. Lignes REGLAGES puis ECHEC sur la sortie standard, comme FORMAT.
    reglages = reglages_hors_racine(suivis)
    if reglages:
        for chemin in reglages:
            print(f"REGLAGES {chemin}", flush=True)
        print(f"ECHEC : {len(reglages)} fichier(s) de réglages de formatage ou d'analyse hors de la racine ; "
              "seuls .clang-format et .clang-tidy à la racine sont admis (hors sandbox/)", flush=True)
        return CODE_NON_CONFORME
    outil = _outil(nom_outil)
    fichiers = _presents(depot, selectionner_pour_format(suivis))
    mal_formates: list[str] = []
    for debut in range(0, len(fichiers), _PAQUET_FORMAT):
        paquet = fichiers[debut:debut + _PAQUET_FORMAT]
        if _lancer([outil, "--dry-run", "--Werror", *paquet], depot, capturer=True).returncode == 0:
            continue
        # Au moins un fichier non conforme dans le paquet : on les reprend un par un.
        for fichier in paquet:
            res = _lancer([outil, "--dry-run", "--Werror", fichier], depot, capturer=True)
            if res.returncode != 0:
                mal_formates.append(fichier)
                sys.stderr.write(res.stderr.decode("utf-8", errors="replace"))
    for fichier in mal_formates:
        print(f"FORMAT {fichier}", flush=True)
    if mal_formates:
        print(f"ECHEC : {len(mal_formates)} fichier(s) C++ mal formaté(s) sur {len(fichiers)} ; "
              f"corriger avec « {nom_outil} -i <fichiers> »", flush=True)
        return CODE_NON_CONFORME
    print(f"OK : {len(fichiers)} fichier(s) C++ bien formaté(s)", flush=True)
    return CODE_CONFORME


def _commande_inclusions(depot: Path) -> int:
    fichiers = _presents(depot, selectionner_pour_inclusions(fichiers_suivis(depot)))
    nombre = 0
    for fichier in fichiers:
        texte = (depot / fichier).read_bytes().decode("utf-8", errors="replace")
        for ligne, inclus in inclusions_interdites(texte):
            print(f"INCLUSION {fichier}:{ligne} {inclus}", flush=True)
            nombre += 1
    if nombre:
        print(f"ECHEC : {nombre} inclusion(s) interdite(s) (chemin avec « .. », segment « src » ou chemin "
              "absolu) ; inclure les en-têtes publics « alife/<brique>/… »", flush=True)
        return CODE_NON_CONFORME
    print(f"OK : inclusions conformes dans {len(fichiers)} fichier(s)", flush=True)
    return CODE_CONFORME


def _commande_tidy(depot: Path, build: Path, base: str, nom_outil: str) -> int:
    if not (build / "compile_commands.json").is_file():
        raise ErreurStyle(f"compile_commands.json absent de {build}")
    outil = _outil(nom_outil)
    unites = _presents(depot, selectionner_pour_tidy(fichiers_modifies(depot, base), fichiers_suivis(depot)))
    if not unites:
        print(f"OK : aucune unité de compilation de production modifiée depuis la base de fusion avec {base}",
              flush=True)
        return CODE_CONFORME
    print(f"Analyse de {len(unites)} unité(s) : {', '.join(unites)}", flush=True)
    res = _lancer([outil, "-p", str(build), "--quiet", *(str((depot / u).resolve()) for u in unites)],
                  depot, capturer=False)
    if res.returncode != 0:
        print(f"ECHEC : l'analyse statique signale des défauts (code {res.returncode})", flush=True)
        return CODE_NON_CONFORME
    print(f"OK : {len(unites)} unité(s) sans défaut", flush=True)
    return CODE_CONFORME


def main(argv: Sequence[str] | None = None) -> int:
    """Point d'entrée ; renvoie le code de sortie (0, 1 ou 2)."""
    _flux_en_utf8()
    try:
        arguments = _analyser_arguments(argv)
        depot = Path(arguments.depot)
        if not depot.is_dir() or _git(depot, "rev-parse", "--git-dir").returncode != 0:
            raise ErreurStyle(f"{depot} n'est pas un dépôt git")
        if arguments.sous_commande == "format":
            return _commande_format(depot, arguments.outil or "clang-format")
        if arguments.sous_commande == "inclusions":
            return _commande_inclusions(depot)
        return _commande_tidy(depot, Path(arguments.build), arguments.base, arguments.outil or "clang-tidy")
    except ErreurStyle as exc:
        print(f"ERREUR {exc}", file=sys.stderr, flush=True)
        return CODE_ERREUR
    except OSError as exc:
        print(f"ERREUR accès impossible : {exc}", file=sys.stderr, flush=True)
        return CODE_ERREUR


if __name__ == "__main__":
    sys.exit(main())
