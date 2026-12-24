# SPDX-License-Identifier: MIT
"""Coût des benchmarks en nombre d'instructions, comparé entre deux constructions (T0.8, ADR-0047).

Ligne de commande ::

    python tools/mesurer_instructions.py mesurer  --build DOSSIER --sortie FICHIER_JSON [--valgrind EXECUTABLE]
    python tools/mesurer_instructions.py comparer --base FICHIER_JSON --tete FICHIER_JSON [--seuil POURCENT]

- ``mesurer`` : lance un par un, sous Cachegrind, tous les cas des benchmarks
  construits dans DOSSIER (``libs/<brique>/alife_<brique>_bench``), et écrit
  leurs comptes. Un cas qui n'a pas pu être mesuré est noté avec sa raison ;
  il n'arrête pas les autres. Une ligne ``COMPTE <nom> : <instructions>`` ou
  ``NON MESURE <nom> : <raison>`` par cas. Si le programme a échoué, la raison
  donne son code de sortie et la dernière ligne qu'il a écrite, sans compter le
  bilan de Catch2. Code 0, même si des cas n'ont pas été mesurés : c'est
  ``comparer`` qui juge.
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
Python 3.10 ou plus.
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import tempfile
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
    lignes = {}
    for cle in ("events", "summary"):
        trouvee = re.search(rf"^{cle}:(.*)$", texte, re.M)
        if trouvee is None:
            raise ErreurMesure(f"ligne « {cle}: » absente du fichier de Cachegrind")
        lignes[cle] = trouvee.group(1).split()
    evenements, totaux = lignes["events"], lignes["summary"]
    if len(evenements) != len(totaux) or "Ir" not in evenements:
        raise ErreurMesure(f"fichier de Cachegrind incohérent : événements {evenements}, totaux {totaux}")
    total = totaux[evenements.index("Ir")]
    if not re.fullmatch(r"[0-9]+", total):
        raise ErreurMesure(f"total illisible : « {total} »")
    if int(total) < PLANCHER:
        raise ErreurMesure(f"{total} instructions, moins que le plancher de {PLANCHER} : zone vide ou calcul supprimé")
    return int(total)


def programmes(build: Path) -> list[tuple[str, list[str]]]:
    """Benchmarks construits dans ``build``, triés par nom de brique : couples ``(brique, commande)``.

    Un benchmark est un fichier ``libs/<brique>/alife_<brique>_bench`` (ou
    ``….exe``) ; la commande ne contient que son chemin. Lève
    ``ErreurConfiguration`` s'il n'y en a aucun.
    """
    trouves = []
    for dossier in sorted((build / "libs").glob("*")):
        nom = f"alife_{dossier.name}_bench"
        chemin = next((c for c in (dossier / nom, dossier / f"{nom}.exe") if c.is_file()), None)
        if chemin is not None:
            trouves.append((dossier.name, [str(chemin)]))
    if not trouves:
        raise ErreurConfiguration(f"aucun benchmark construit dans {build} (option -DBIOME_BUILD_BENCHMARKS=ON)")
    return trouves


def _lancer(commande: Sequence[str]) -> subprocess.CompletedProcess[bytes]:
    """Lance une commande, sorties capturées. Laisse passer ``OSError`` ; ``ErreurMesure`` après ``DELAI`` secondes."""
    try:
        return subprocess.run(commande, stdin=subprocess.DEVNULL, capture_output=True, timeout=DELAI, check=False)
    except subprocess.TimeoutExpired as exc:
        raise ErreurMesure(f"arrêté au bout de {DELAI} s") from exc


def _echec(res: subprocess.CompletedProcess[bytes]) -> str:
    """Raison, sur une ligne : code de sortie, puis dernière ligne écrite par le programme, s'il y en a une.

    Lue sur la sortie standard, où écrit Catch2, à défaut sur la sortie d'erreur. Ne comptent ni le bilan de Catch2
    (après une ligne de « = »), qui est le même pour tous les échecs, ni les lignes de Valgrind (``==<pid>==``).
    """
    raison = f"code de sortie {res.returncode}"
    for sortie in (res.stdout, res.stderr):
        texte = re.split(r"^={20,}\s*$", sortie.decode("utf-8", errors="replace"), maxsplit=1, flags=re.M)[0]
        lignes = [" ".join(ligne.split()) for ligne in texte.splitlines() if not re.match(r"==\d+==", ligne)]
        if any(lignes):
            return f"{raison}, dernière ligne : « {[ligne for ligne in lignes if ligne][-1][:200]} »"
    return raison


def noms_des_cas(programme: Sequence[str]) -> list[str]:
    """Noms des cas d'un benchmark, dans l'ordre donné par ``<programme> --list-tests --verbosity quiet`` (un par ligne).

    Lève ``ErreurMesure`` si le programme ne se lance pas, si son code de sortie
    n'est pas nul ou s'il ne donne aucun nom.
    """
    try:
        res = _lancer([*programme, "--list-tests", "--verbosity", "quiet"])
    except OSError as exc:
        raise ErreurMesure(f"le benchmark ne se lance pas : {exc.strerror or exc}") from exc
    if res.returncode != 0:
        raise ErreurMesure(f"liste des cas : {_echec(res)}")
    noms = [ligne.strip() for ligne in res.stdout.decode("utf-8", errors="replace").splitlines() if ligne.strip()]
    if not noms:
        raise ErreurMesure("liste des cas vide")
    return noms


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
    if not re.fullmatch(r"[A-Za-z0-9 _-]+", nom):
        raise ErreurMesure("nom refusé : lettres et chiffres ASCII, espaces, « _ » et « - » seulement")
    with tempfile.TemporaryDirectory(prefix="biome-instructions-") as dossier:
        fichier = Path(dossier) / "cachegrind.out"
        try:
            res = _lancer([*valgrind, "--tool=cachegrind", "--cache-sim=no", "--instr-at-start=no",
                           f"--cachegrind-out-file={fichier}", *programme, nom])
        except OSError as exc:
            raise ErreurConfiguration(f"Valgrind ne se lance pas ({valgrind[0]}) : {exc.strerror or exc}") from exc
        # À vérifier d'abord : un programme qui plante laisse quand même un fichier, avec un petit total.
        if res.returncode != 0:
            raise ErreurMesure(_echec(res))
        try:
            texte = fichier.read_text(encoding="utf-8", errors="replace")
        except OSError as exc:
            raise ErreurMesure(f"fichier de Cachegrind illisible : {exc.strerror or exc}") from exc
    return lire_compte(texte)


def mesurer(valgrind: Sequence[str], benchmarks: Iterable[tuple[str, Sequence[str]]]) -> Mesures:
    """Mesure chaque cas de chaque benchmark. Une ``ErreurMesure`` est notée dans ``echecs`` et n'arrête rien ; si la
    liste des cas elle-même échoue, elle l'est sous le nom ``<brique>:*``."""
    mesures = Mesures()
    for brique, programme in benchmarks:
        try:
            noms = noms_des_cas(programme)
        except ErreurMesure as exc:
            mesures.echecs[f"{brique}:*"] = str(exc)
            continue
        for nom in noms:
            try:
                mesures.comptes[f"{brique}:{nom}"] = mesurer_cas(valgrind, programme, nom)
            except ErreurMesure as exc:
                mesures.echecs[f"{brique}:{nom}"] = str(exc)
    return mesures


def comparer(base: Mesures, tete: Mesures, seuil: int = SEUIL) -> Verdict:
    """Juge ``tete`` par rapport à ``base``. Une ligne par nom, dans l'ordre des noms, qui commence par :

    - ``NON MESURE`` : le nom est dans ``tete.echecs`` ; manquement ;
    - ``DISPARU`` : dans ``base.comptes`` ou ``base.echecs``, mais nulle part dans ``tete`` ; manquement : un benchmark
      de la porte, même sans mesure, ne disparaît pas sans bruit ;
    - ``SANS BASE`` : dans ``tete.comptes``, mais pas dans ``base.comptes`` (benchmark nouveau, ou code encore à
      l'état de squelette dans la base) ; ce n'est pas un manquement ; s'il est dans ``base.echecs``, la ligne donne
      la raison, pour ne pas confondre une panne à la porte avec un benchmark nouveau ;
    - ``HAUSSE`` : ``tete × 100 > base × (100 + seuil)``, en entiers ; manquement ;
    - ``MESURE`` : tout autre cas, baisse comprise.

    ``HAUSSE`` et ``MESURE`` donnent les deux comptes et l'écart en pour cent ; ``SANS BASE`` donne le compte. Si aucun
    nom n'est à la fois dans ``base.comptes`` et ``tete.comptes``, c'est aussi un manquement : rien n'a été comparé.
    """
    lignes = []
    manquements = 0
    for nom in sorted({*base.comptes, *base.echecs, *tete.comptes, *tete.echecs}):
        avant, apres = base.comptes.get(nom), tete.comptes.get(nom)
        manquement = True
        if nom in tete.echecs:
            lignes.append(f"NON MESURE {nom} : {tete.echecs[nom]}")
        elif apres is None:
            lignes.append(f"DISPARU {nom}")
        elif avant is None:
            panne = f" (base non mesurée : {base.echecs[nom]})" if nom in base.echecs else ""
            lignes.append(f"SANS BASE {nom} : {apres}{panne}")
            manquement = False
        else:
            manquement = apres * 100 > avant * (100 + seuil)
            ecart = f"{(apres - avant) * 100 / avant:+.2f}".replace(".", ",")
            lignes.append(f"{'HAUSSE' if manquement else 'MESURE'} {nom} : {avant} -> {apres} ({ecart} %)")
        manquements += manquement
    compares = len(base.comptes.keys() & tete.comptes.keys())
    if manquements:
        lignes.append(f"ECHEC : {manquements} manquement(s), {compares} benchmark(s) comparé(s), "
                      f"hausse tolérée {seuil} %")
    elif compares == 0:
        lignes.append("ECHEC : aucun benchmark à comparer")
    else:
        lignes.append(f"OK : {compares} benchmark(s) comparé(s), hausse tolérée {seuil} %")
    return Verdict(tuple(lignes), conforme=manquements == 0 and compares > 0)


def ecrire_mesures(mesures: Mesures) -> str:
    """Texte JSON : un objet à deux clés, ``comptes`` (nom → entier) et ``echecs`` (nom → raison)."""
    return json.dumps({"comptes": mesures.comptes, "echecs": mesures.echecs}, ensure_ascii=False, indent=2) + "\n"


def lire_mesures(texte: str) -> Mesures:
    """Inverse de ``ecrire_mesures``. Lève ``ErreurConfiguration`` si le texte n'a pas cette forme."""
    try:
        objet = json.loads(texte)
    except ValueError as exc:
        raise ErreurConfiguration(f"JSON mal formé : {exc}") from exc
    if not isinstance(objet, dict) or objet.keys() != {"comptes", "echecs"}:
        raise ErreurConfiguration("objet JSON à deux clés, « comptes » et « echecs », attendu")
    comptes, echecs = objet["comptes"], objet["echecs"]
    if not isinstance(comptes, dict) or not all(type(compte) is int and compte > 0 for compte in comptes.values()):
        raise ErreurConfiguration("« comptes » : nombres entiers strictement positifs attendus")
    if not isinstance(echecs, dict) or not all(isinstance(raison, str) for raison in echecs.values()):
        raise ErreurConfiguration("« echecs » : textes attendus")
    return Mesures(comptes, echecs)


class _Analyseur(argparse.ArgumentParser):
    """Analyseur dont les erreurs donnent ``ERREUR …`` et le code 2, comme les autres erreurs d'usage."""

    def error(self, message: str):  # type: ignore[override]
        raise ErreurConfiguration(f"arguments invalides : {message}")


def _analyser_arguments(argv: Sequence[str] | None) -> argparse.Namespace:
    analyseur = _Analyseur(prog="mesurer_instructions.py", description="Coût des benchmarks en instructions (T0.8).")
    sous = analyseur.add_subparsers(dest="sous_commande", required=True, metavar="{mesurer,comparer}")
    commande = sous.add_parser("mesurer", help="compter les instructions de chaque benchmark d'une construction")
    commande.add_argument("--build", required=True, type=Path, help="dossier de construction")
    commande.add_argument("--sortie", required=True, type=Path, help="fichier JSON à écrire")
    commande.add_argument("--valgrind", default="valgrind", help="exécutable de Valgrind (défaut : valgrind)")
    commande = sous.add_parser("comparer", help="juger les mesures de la tête par rapport à celles de la base")
    commande.add_argument("--base", required=True, type=Path, help="mesures du commit de la porte")
    commande.add_argument("--tete", required=True, type=Path, help="mesures de la tête")
    commande.add_argument("--seuil", type=int, default=SEUIL, help=f"hausse tolérée, en pour cent (défaut : {SEUIL})")
    return analyseur.parse_args(argv)


def _commande_mesurer(arguments: argparse.Namespace) -> int:
    mesures = mesurer([arguments.valgrind], programmes(arguments.build))
    for nom, compte in sorted(mesures.comptes.items()):
        print(f"COMPTE {nom} : {compte}")
    for nom, raison in sorted(mesures.echecs.items()):
        print(f"NON MESURE {nom} : {raison}")
    try:
        arguments.sortie.write_text(ecrire_mesures(mesures), encoding="utf-8")
    except OSError as exc:
        raise ErreurConfiguration(f"écriture impossible : {arguments.sortie} ({exc.strerror or exc})") from exc
    return CODE_CONFORME


def _lire_fichier(chemin: Path) -> Mesures:
    try:
        return lire_mesures(chemin.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, ErreurConfiguration) as exc:
        raise ErreurConfiguration(f"fichier illisible ou mal formé : {chemin} ({exc})") from exc


def _commande_comparer(arguments: argparse.Namespace) -> int:
    verdict = comparer(_lire_fichier(arguments.base), _lire_fichier(arguments.tete), arguments.seuil)
    for ligne in verdict.lignes:
        print(ligne)
    return CODE_CONFORME if verdict.conforme else CODE_MANQUEMENT


def main(argv: Sequence[str] | None = None) -> int:
    """Ligne de commande décrite en tête du module ; renvoie le code de sortie."""
    for flux in (sys.stdout, sys.stderr):
        flux.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
    try:
        arguments = _analyser_arguments(argv)
        if arguments.sous_commande == "mesurer":
            return _commande_mesurer(arguments)
        return _commande_comparer(arguments)
    except ErreurConfiguration as exc:
        print(f"ERREUR {exc}", file=sys.stderr)
        return CODE_ERREUR


if __name__ == "__main__":
    sys.exit(main())
