# SPDX-License-Identifier: MIT
"""Coût des benchmarks en nombre d'instructions, comparé entre deux constructions (T0.8, ADR-0047).

Ligne de commande ::

    python tools/measure_instructions.py measure --build DOSSIER --output FICHIER_JSON [--valgrind EXECUTABLE]
    python tools/measure_instructions.py compare --base FICHIER_JSON --head FICHIER_JSON [--threshold POURCENT]

- ``measure`` : lance un par un, sous Cachegrind, tous les cas des benchmarks
  construits dans DOSSIER (``libs/<brique>/alife_<brique>_bench``), et écrit
  leurs comptes. Un cas qui n'a pas pu être mesuré est noté avec sa raison ;
  il n'arrête pas les autres. Une ligne ``COMPTE <nom> : <instructions>`` ou
  ``NON MESURE <nom> : <raison>`` par cas. Si le programme a échoué, la raison
  donne son code de sortie et la dernière ligne qu'il a écrite, sans compter le
  bilan de Catch2. Code 0, même si des cas n'ont pas été mesurés : c'est
  ``compare`` qui juge.
- ``compare`` : juge les mesures de la tête par rapport à celles de la base.
  Une ligne par cas, dans l'ordre des noms, puis ``OK …`` (code 0) ou
  ``ECHEC …`` (code 1). Règles : fonction ``compare``.

Nom d'une mesure : ``<brique>:<nom du cas Catch2>``. Seules comptent les
instructions exécutées entre les deux demandes client de Cachegrind
(``CACHEGRIND_START_INSTRUMENTATION``, ``CACHEGRIND_STOP_INSTRUMENTATION``).

Codes de sortie : 0 conforme ; 1 manquement (``compare`` seulement) ; 2 erreur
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
FLOOR = 1_000_000

#: Hausse tolérée, en pour cent, si ``--threshold`` est absent.
THRESHOLD = 10

#: Durée accordée à chaque cas, en secondes.
TIMEOUT = 600

CODE_PASSED = 0
CODE_FAILED = 1
CODE_ERROR = 2


class ConfigurationError(Exception):
    """Erreur d'usage ou d'environnement : le script sort avec le code 2."""


class MeasurementError(Exception):
    """Un cas n'a pas pu être mesuré ; le message en donne la raison, sur une ligne."""


@dataclass(frozen=True)
class Measurements:
    """Mesures d'une construction. ``counts`` : instructions de chaque cas mesuré ; ``failures`` : raison pour chaque
    cas qui n'a pas pu l'être. Un nom n'est jamais dans les deux."""

    counts: dict[str, int] = field(default_factory=dict)
    failures: dict[str, str] = field(default_factory=dict)


@dataclass(frozen=True)
class Verdict:
    """Résultat de ``compare`` : lignes à afficher, la dernière étant ``OK …`` ou ``ECHEC …``."""

    lines: tuple[str, ...]
    passed: bool


def read_count(text: str) -> int:
    """Nombre d'instructions lu dans un fichier de sortie de Cachegrind.

    La ligne ``events:`` donne les noms des événements, la ligne ``summary:``
    leurs totaux dans le même ordre ; le résultat est le total de ``Ir``, quelle
    que soit sa place. Lève ``MeasurementError`` si une des deux lignes manque, si
    leurs longueurs diffèrent, si ``Ir`` est absent, si son total n'est pas un
    entier, ou s'il est inférieur à ``FLOOR``.
    """
    lines = {}
    for key in ("events", "summary"):
        found = re.search(rf"^{key}:(.*)$", text, re.M)
        if found is None:
            raise MeasurementError(f"ligne « {key}: » absente du fichier de Cachegrind")
        lines[key] = found.group(1).split()
    events, totals = lines["events"], lines["summary"]
    if len(events) != len(totals) or "Ir" not in events:
        raise MeasurementError(f"fichier de Cachegrind incohérent : événements {events}, totaux {totals}")
    total = totals[events.index("Ir")]
    if not re.fullmatch(r"[0-9]+", total):
        raise MeasurementError(f"total illisible : « {total} »")
    if int(total) < FLOOR:
        raise MeasurementError(f"{total} instructions, moins que le plancher de {FLOOR} : zone vide ou calcul supprimé")
    return int(total)


def programs(build: Path) -> list[tuple[str, list[str]]]:
    """Benchmarks construits dans ``build``, triés par nom de brique : couples ``(brick, command)``.

    Un benchmark est un fichier ``libs/<brique>/alife_<brique>_bench`` (ou
    ``….exe``) ; la commande ne contient que son chemin. Lève
    ``ConfigurationError`` s'il n'y en a aucun.
    """
    found = []
    for directory in sorted((build / "libs").glob("*")):
        name = f"alife_{directory.name}_bench"
        path = next((c for c in (directory / name, directory / f"{name}.exe") if c.is_file()), None)
        if path is not None:
            found.append((directory.name, [str(path)]))
    if not found:
        raise ConfigurationError(f"aucun benchmark construit dans {build} (option -DBIOME_BUILD_BENCHMARKS=ON)")
    return found


def _run(command: Sequence[str]) -> subprocess.CompletedProcess[bytes]:
    """Lance une commande, sorties capturées. Laisse passer ``OSError`` ; ``MeasurementError`` après ``TIMEOUT``
    secondes."""
    try:
        return subprocess.run(command, stdin=subprocess.DEVNULL, capture_output=True, timeout=TIMEOUT, check=False)
    except subprocess.TimeoutExpired as exc:
        raise MeasurementError(f"arrêté au bout de {TIMEOUT} s") from exc


def _failure_reason(res: subprocess.CompletedProcess[bytes]) -> str:
    """Raison, sur une ligne : code de sortie, puis dernière ligne écrite par le programme, s'il y en a une.

    Lue sur la sortie standard, où écrit Catch2, à défaut sur la sortie d'erreur. Ne comptent ni le bilan de Catch2
    (après une ligne de « = »), qui est le même pour tous les échecs, ni les lignes de Valgrind (``==<pid>==``).
    """
    reason = f"code de sortie {res.returncode}"
    for output in (res.stdout, res.stderr):
        text = re.split(r"^={20,}\s*$", output.decode("utf-8", errors="replace"), maxsplit=1, flags=re.M)[0]
        lines = [" ".join(line.split()) for line in text.splitlines() if not re.match(r"==\d+==", line)]
        if any(lines):
            return f"{reason}, dernière ligne : « {[line for line in lines if line][-1][:200]} »"
    return reason


def case_names(program: Sequence[str]) -> list[str]:
    """Noms des cas d'un benchmark, dans l'ordre donné par ``<programme> --list-tests --verbosity quiet`` (un par ligne).

    Lève ``MeasurementError`` si le programme ne se lance pas, si son code de sortie
    n'est pas nul ou s'il ne donne aucun nom.
    """
    try:
        res = _run([*program, "--list-tests", "--verbosity", "quiet"])
    except OSError as exc:
        raise MeasurementError(f"le benchmark ne se lance pas : {exc.strerror or exc}") from exc
    if res.returncode != 0:
        raise MeasurementError(f"liste des cas : {_failure_reason(res)}")
    names = [line.strip() for line in res.stdout.decode("utf-8", errors="replace").splitlines() if line.strip()]
    if not names:
        raise MeasurementError("liste des cas vide")
    return names


def measure_case(valgrind: Sequence[str], program: Sequence[str], name: str) -> int:
    """Instructions de la zone mesurée d'un seul cas.

    Lance ``<valgrind> --tool=cachegrind --cache-sim=no --instr-at-start=no
    --cachegrind-out-file=<fichier temporaire> <programme> <nom>``, puis lit le
    fichier avec ``read_count``. Lève ``MeasurementError`` si le nom contient autre
    chose que des lettres et chiffres ASCII, des espaces, ``_`` et ``-`` (Catch2
    lirait les autres signes comme un filtre), si le code de sortie n'est pas nul
    (même si un fichier a été écrit), si le fichier manque, si le compte est
    refusé, ou après ``TIMEOUT`` secondes. Lève ``ConfigurationError`` si Valgrind
    ne se lance pas.
    """
    if not re.fullmatch(r"[A-Za-z0-9 _-]+", name):
        raise MeasurementError("nom refusé : lettres et chiffres ASCII, espaces, « _ » et « - » seulement")
    with tempfile.TemporaryDirectory(prefix="biome-instructions-") as directory:
        file = Path(directory) / "cachegrind.out"
        try:
            res = _run([*valgrind, "--tool=cachegrind", "--cache-sim=no", "--instr-at-start=no",
                        f"--cachegrind-out-file={file}", *program, name])
        except OSError as exc:
            raise ConfigurationError(f"Valgrind ne se lance pas ({valgrind[0]}) : {exc.strerror or exc}") from exc
        # À vérifier d'abord : un programme qui plante laisse quand même un fichier, avec un petit total.
        if res.returncode != 0:
            raise MeasurementError(_failure_reason(res))
        try:
            text = file.read_text(encoding="utf-8", errors="replace")
        except OSError as exc:
            raise MeasurementError(f"fichier de Cachegrind illisible : {exc.strerror or exc}") from exc
    return read_count(text)


def measure(valgrind: Sequence[str], benchmarks: Iterable[tuple[str, Sequence[str]]]) -> Measurements:
    """Mesure chaque cas de chaque benchmark. Une ``MeasurementError`` est notée dans ``failures`` et n'arrête rien ; si
    la liste des cas elle-même échoue, elle l'est sous le nom ``<brique>:*``."""
    measurements = Measurements()
    for brick, program in benchmarks:
        try:
            names = case_names(program)
        except MeasurementError as exc:
            measurements.failures[f"{brick}:*"] = str(exc)
            continue
        for name in names:
            try:
                measurements.counts[f"{brick}:{name}"] = measure_case(valgrind, program, name)
            except MeasurementError as exc:
                measurements.failures[f"{brick}:{name}"] = str(exc)
    return measurements


def compare(base: Measurements, head: Measurements, threshold: int = THRESHOLD) -> Verdict:
    """Juge ``head`` par rapport à ``base``. Une ligne par nom, dans l'ordre des noms, qui commence par :

    - ``NON MESURE`` : le nom est dans ``head.failures`` ; manquement ;
    - ``DISPARU`` : dans ``base.counts`` ou ``base.failures``, mais nulle part dans ``head`` ; manquement : un benchmark
      de la porte, même sans mesure, ne disparaît pas sans bruit ;
    - ``SANS BASE`` : dans ``head.counts``, mais pas dans ``base.counts`` (benchmark nouveau, ou code encore à
      l'état de squelette dans la base) ; ce n'est pas un manquement ; s'il est dans ``base.failures``, la ligne donne
      la raison, pour ne pas confondre une panne à la porte avec un benchmark nouveau ;
    - ``HAUSSE`` : ``head × 100 > base × (100 + threshold)``, en entiers ; manquement ;
    - ``MESURE`` : tout autre cas, baisse comprise.

    ``HAUSSE`` et ``MESURE`` donnent les deux comptes et l'écart en pour cent ; ``SANS BASE`` donne le compte. Si aucun
    nom n'est à la fois dans ``base.counts`` et ``head.counts``, c'est aussi un manquement : rien n'a été comparé.
    """
    lines = []
    failed_count = 0
    for name in sorted({*base.counts, *base.failures, *head.counts, *head.failures}):
        before, after = base.counts.get(name), head.counts.get(name)
        failed = True
        if name in head.failures:
            lines.append(f"NON MESURE {name} : {head.failures[name]}")
        elif after is None:
            lines.append(f"DISPARU {name}")
        elif before is None:
            base_failure = f" (base non mesurée : {base.failures[name]})" if name in base.failures else ""
            lines.append(f"SANS BASE {name} : {after}{base_failure}")
            failed = False
        else:
            failed = after * 100 > before * (100 + threshold)
            difference = f"{(after - before) * 100 / before:+.2f}".replace(".", ",")
            lines.append(f"{'HAUSSE' if failed else 'MESURE'} {name} : {before} -> {after} ({difference} %)")
        failed_count += failed
    compared_count = len(base.counts.keys() & head.counts.keys())
    if failed_count:
        lines.append(f"ECHEC : {failed_count} manquement(s), {compared_count} benchmark(s) comparé(s), "
                     f"hausse tolérée {threshold} %")
    elif compared_count == 0:
        lines.append("ECHEC : aucun benchmark à comparer")
    else:
        lines.append(f"OK : {compared_count} benchmark(s) comparé(s), hausse tolérée {threshold} %")
    return Verdict(tuple(lines), passed=failed_count == 0 and compared_count > 0)


def measurements_text(measurements: Measurements) -> str:
    """Texte JSON : un objet à deux clés, ``counts`` (nom → entier) et ``failures`` (nom → raison)."""
    return json.dumps({"counts": measurements.counts, "failures": measurements.failures},
                      ensure_ascii=False, indent=2) + "\n"


def read_measurements(text: str) -> Measurements:
    """Inverse de ``measurements_text``. Lève ``ConfigurationError`` si le texte n'a pas cette forme."""
    try:
        data = json.loads(text)
    except ValueError as exc:
        raise ConfigurationError(f"JSON mal formé : {exc}") from exc
    if not isinstance(data, dict) or data.keys() != {"counts", "failures"}:
        raise ConfigurationError("objet JSON à deux clés, « counts » et « failures », attendu")
    counts, failures = data["counts"], data["failures"]
    if not isinstance(counts, dict) or not all(type(count) is int and count > 0 for count in counts.values()):
        raise ConfigurationError("« counts » : nombres entiers strictement positifs attendus")
    if not isinstance(failures, dict) or not all(isinstance(reason, str) for reason in failures.values()):
        raise ConfigurationError("« failures » : textes attendus")
    return Measurements(counts, failures)


class _Parser(argparse.ArgumentParser):
    """Analyseur dont les erreurs donnent ``ERREUR …`` et le code 2, comme les autres erreurs d'usage."""

    def error(self, message: str):  # type: ignore[override]
        raise ConfigurationError(f"arguments invalides : {message}")


def _parse_arguments(argv: Sequence[str] | None) -> argparse.Namespace:
    parser = _Parser(prog="measure_instructions.py", description="Coût des benchmarks en instructions (T0.8).")
    subparsers = parser.add_subparsers(dest="subcommand", required=True, metavar="{measure,compare}")
    subparser = subparsers.add_parser("measure", help="compter les instructions de chaque benchmark d'une construction")
    subparser.add_argument("--build", required=True, type=Path, help="dossier de construction")
    subparser.add_argument("--output", required=True, type=Path, help="fichier JSON à écrire")
    subparser.add_argument("--valgrind", default="valgrind", help="exécutable de Valgrind (défaut : valgrind)")
    subparser = subparsers.add_parser("compare", help="juger les mesures de la tête par rapport à celles de la base")
    subparser.add_argument("--base", required=True, type=Path, help="mesures du commit de la porte")
    subparser.add_argument("--head", required=True, type=Path, help="mesures de la tête")
    subparser.add_argument("--threshold", type=int, default=THRESHOLD,
                           help=f"hausse tolérée, en pour cent (défaut : {THRESHOLD})")
    return parser.parse_args(argv)


def _measure_command(arguments: argparse.Namespace) -> int:
    measurements = measure([arguments.valgrind], programs(arguments.build))
    for name, count in sorted(measurements.counts.items()):
        print(f"COMPTE {name} : {count}")
    for name, reason in sorted(measurements.failures.items()):
        print(f"NON MESURE {name} : {reason}")
    try:
        arguments.output.write_text(measurements_text(measurements), encoding="utf-8")
    except OSError as exc:
        raise ConfigurationError(f"écriture impossible : {arguments.output} ({exc.strerror or exc})") from exc
    return CODE_PASSED


def _read_file(path: Path) -> Measurements:
    try:
        return read_measurements(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, ConfigurationError) as exc:
        raise ConfigurationError(f"fichier illisible ou mal formé : {path} ({exc})") from exc


def _compare_command(arguments: argparse.Namespace) -> int:
    verdict = compare(_read_file(arguments.base), _read_file(arguments.head), arguments.threshold)
    for line in verdict.lines:
        print(line)
    return CODE_PASSED if verdict.passed else CODE_FAILED


def main(argv: Sequence[str] | None = None) -> int:
    """Ligne de commande décrite en tête du module ; renvoie le code de sortie."""
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
    try:
        arguments = _parse_arguments(argv)
        if arguments.subcommand == "measure":
            return _measure_command(arguments)
        return _compare_command(arguments)
    except ConfigurationError as exc:
        print(f"ERREUR {exc}", file=sys.stderr)
        return CODE_ERROR


if __name__ == "__main__":
    sys.exit(main())
