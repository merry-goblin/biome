# SPDX-License-Identifier: MIT
"""Campagne de mesures sur un ordinateur : compiler, lancer, chronométrer, comparer, rapporter (T0.13, ADR-0052).

Ligne de commande, sous Windows comme sous Linux ::

    python tools/campaign.py [--output DOSSIER]

Se lance à la main, d'où l'on veut ; mode d'emploi pour l'utilisateur : ``tools/README.md``. ``--output`` part du
dossier courant ; sans elle, ``OUTPUT``, dans le dépôt. Étapes, dans cet ordre, une seule chose à la fois :

1. **Contrôles.** ``cmake`` ; ``VCPKG_ROOT``, dont le dossier contient ``scripts/buildsystems/vcpkg.cmake`` ; ``git``,
   et un dépôt qu'il sait lire : le commit et l'état du dépôt se lisent ici. Il manque quelque chose :
   ``CampaignError``, avec le remède ; rien n'est écrit.
2. **Dossier de la campagne** : ``<sortie>/<AAAA-MM-JJ_HHMMSS>/``, heure locale, créé avec ses parents ; s'il existe
   déjà ou ne peut pas être créé, ``CampaignError``. Il reçoit ``log.txt`` (chaque commande lancée, précédée de
   ``$ ``, et tout ce qu'elle affiche, octet pour octet), ``scenarios/`` (les résultats de ``biome-headless``) et
   ``report.md``, **écrit quoi qu'il arrive ensuite**, interruption comprise ; si le disque le refuse,
   ``CampaignError``.
3. **Compilation**, dans ``build/campaign`` : ``build_commands``. Un échec arrête la campagne : on ne mesure
   jamais un ancien programme.
4. **Scénarios des paliers** : chaque ``scenarios/p*/*.toml``, par ordre de chemin, avec pour seule option
   ``--output <campagne>/scenarios``. Un échec n'empêche pas les suivants. Si le code est 0 ou 1, l'état final de
   chaque graine, lu dans ``<nom>/verdict.toml``, est comparé à ``scenarios/reference/hashes-<système>.toml``, où
   ``<système>`` est ``platform.system()`` en minuscules : mêmes graines, mêmes hash.
5. **Vitesse** : ``TIMED_SCENARIO``, avec ``--threads 1 --threads-per-seed <n>``, pour chaque ``n`` de
   ``levels``. ``ROUNDS`` tours ; chaque tour passe une fois par tous les niveaux, pour qu'un ralentissement passager
   de l'ordinateur ne frappe pas toujours le même. Un lancement se chronomètre en entier (``time.perf_counter``) ; ses
   résultats vont dans un dossier temporaire, effacé. Tous les ``verdict.toml`` doivent être les mêmes, octet pour
   octet. Un lancement qui échoue arrête cette étape : aucune mesure n'est gardée. Dans tous les cas, le commit et
   l'état du dépôt sont ensuite relus : ils doivent être ceux de l'étape 1.
6. **Historique** : ``<sortie>/history.csv`` reçoit une ligne par niveau (``Measurement``), seulement si tous les
   lancements de l'étape 5 ont réussi, avec le même résultat ; une mesure ralentie est notée comme une autre. Lu avant
   d'y écrire ; illisible ou vide, il n'est pas touché. Absent, il est créé ; il reprend alors les lignes de l'ancien
   ``historique.csv``, s'il y en a un (reprise provisoire : ``find_previous_history``, ``convert_history`` ; T0.19,
   partie E).

Un programme **échoue** s'il rend un autre code que 0, si ``TIMEOUT`` l'arrête, ou s'il ne peut pas être lancé ; dans
ces deux derniers cas, la raison tient lieu de code.

**Le rapport** est en Markdown, en français, pour Obsidian. Sa **première ligne** contient « à regarder » s'il y a un
point à regarder (codes 1 et 2), sinon « conforme » (code 0), avec ou sans majuscules. Le reste de la mise en page est
libre, mais on y trouve : la date ; le commit, et le mot « modifié » si le dépôt l'est ; le système, le processeur, le
nombre de processeurs, le compilateur ; une ligne de tableau par scénario (fichier, verdict, états finaux, durée) ; une
par niveau (threads, meilleur temps, temps médian, gain) ; les dix dernières campagnes de la même série, celle-ci
comprise ; et, avant le premier tableau, la liste de ce qui est **à regarder**, un point par ligne :

- une compilation impossible, avec son code et le nom de ``log.txt`` ;
- un scénario qui échoue, avec son code et la dernière ligne qu'il a écrite ;
- des états finaux différents de la référence : combien, et la table obtenue, prête à recopier (``reference_table``) ;
- un état final qui change avec le nombre de threads ;
- une vitesse qui n'a pas pu être mesurée, un historique ou un fichier de référence illisible, une campagne
  interrompue ;
- aucun scénario de palier trouvé, ou un scénario qui ne laisse aucun état final ;
- un dépôt qui a changé pendant la campagne : on ne sait plus ce qui a été mesuré ;
- un historique qui ne peut pas être écrit, ou une erreur imprévue (code 2 pour celle-ci).

**Un ralentissement** (``compare``) n'est pas un point à regarder : il ne change ni le code, ni le nombre de points. Il
est dit avant le premier tableau et, si rien n'est à regarder, dès la première ligne, à côté de « conforme », par un mot
qui commence par « ralenti ».

Un scénario sans table dans le fichier de référence, ou un système sans fichier, n'est pas à regarder : « sans
référence », et la table obtenue est donnée.

**Dépôt modifié** : la campagne a lieu. Est modifié un dépôt où ``git status`` montre autre chose que ``conception/``,
fichiers nouveaux compris, ou qui a changé pendant la campagne. Tout nouveau commit pendant la campagne compte, même
s'il ne touche que ``conception/``. Ses mesures sont notées ainsi, et ne servent jamais de point de comparaison.

**À l'écran** : une ligne ``ETAPE …`` au début de chaque étape, de chaque scénario et de chaque tour ; puis
``RAPPORT <chemin>`` ; puis ``OK …`` (code 0) ou ``ECHEC : <n> point(s) à regarder``. Erreurs : ``ERREUR …``, sur la
sortie d'erreur.

Codes de sortie : 0 rien à regarder ; 1 quelque chose à regarder, interruption comprise, même pendant la compilation ;
2 campagne impossible (arguments, contrôles, compilation, disque).

Bibliothèque standard seulement ; Python 3.10 ou plus. Tout texte est lu et écrit en UTF-8, avec des fins de ligne LF.
"""

from __future__ import annotations

import argparse
import contextlib
import csv
import dataclasses
import errno
import hashlib
import io
import os
import platform
import re
import shlex
import shutil
import signal
import statistics
import subprocess
import sys
import tempfile
import time
import traceback
from collections.abc import Collection, Sequence
from dataclasses import dataclass, field
from pathlib import Path
from typing import BinaryIO

#: Dossier de construction de la campagne, dans le dépôt : ne touche pas à ceux du travail quotidien.
BUILD = Path("build") / "campaign"

#: Où vont les campagnes, dans le dépôt, si ``--output`` est absent. Git ignore ``runs/``.
OUTPUT = Path("runs") / "campaigns"

#: Le scénario chronométré. Un autre scénario ouvrirait une autre série.
TIMED_SCENARIO = Path("scenarios") / "speed" / "crowd.toml"

#: Lancements de chaque niveau. Le meilleur temps est gardé : une perturbation ne fait qu'en ajouter.
ROUNDS = 5

#: Hausse signalée, en pour cent : la même que pour les benchmarks (ADR-0047).
THRESHOLD = 10

#: Nombre de campagnes, les premières de la série, dont le meilleur temps sert de référence.
REFERENCE_CAMPAIGNS = 3

#: Durée accordée à chaque commande, en secondes, lue à chaque lancement. Elle arrête un programme bloqué ; elle ne
#: juge pas la vitesse.
TIMEOUT = 3600

CODE_PASSED = 0
CODE_TO_REVIEW = 1
CODE_IMPOSSIBLE = 2

#: Limite de ``--threads-per-seed`` dans ``biome-headless``.
_MAX_THREADS = 256

#: Ce qui fait la série d'une mesure : le reste (date, commit, temps) change d'une campagne à l'autre.
_SERIES_FIELDS = ("processor", "processor_count", "compiler", "scenario", "threads")

#: Codes de sortie de ``biome-headless`` (``apps/headless/README.md``), dits en clair dans le rapport.
_CODE_MEANINGS = {
    1: "un critère n'est pas rempli, ou le monde a refusé un événement",
    2: "demande refusée : scénario mal écrit ou dossier déjà pris",
    4: "erreur en cours de route",
}

#: Mise en place de l'historique : sous Windows, un antivirus peut tenir un instant un fichier tout juste écrit. Trois
#: secondes en tout, comme ``biome-headless``. Un nombre d'essais, car ``time.perf_counter`` ne sert qu'à chronométrer.
_ATTEMPTS = 31
_PAUSE = 0.1

#: Où lire comment installer ce qui manque.
_INSTALLATION = "« Préparer un ordinateur Windows »" if os.name == "nt" else "« Prérequis »"


class CampaignError(Exception):
    """La campagne est impossible : le script sort avec le code 2. Le message dit quoi faire."""


@dataclass(frozen=True)
class Measurement:
    """Une ligne de l'historique : un niveau d'une campagne. Les champs sont les colonnes du CSV, dans cet ordre.

    Les temps sont en millisecondes entières : un tableur en français les lit comme des nombres, ce qu'il ne fait pas
    d'un point décimal.
    """

    date: str  #: ``AAAA-MM-JJ_HHMMSS``, le nom du dossier de la campagne
    commit: str  #: douze premiers chiffres
    modified: bool  #: écrit ``yes`` ou ``no``
    processor: str  #: ``platform.processor()``, à défaut ``platform.machine()`` ; jamais le nom de l'ordinateur
    processor_count: int  #: ``os.cpu_count()``, donc processeurs logiques
    compiler: str  #: ``compiler_name``
    scenario: str  #: ``scenario.name`` du scénario chronométré
    threads: int
    best_ms: int
    median_ms: int


@dataclass(frozen=True)
class Comparison:
    """Ce que vaut une mesure par rapport à sa série."""

    reference_ms: int | None  #: ``None`` : première campagne de la série
    difference: float | None  #: en pour cent ; positif, c'est plus lent
    is_slower: bool


def build_commands(
    repository: Path, vcpkg: Path, windows: bool, cmake: Sequence[str] = ("cmake",)
) -> list[list[str]]:
    """Les deux commandes qui configurent puis compilent ``biome-headless`` en Release dans ``BUILD``.

    Sans preset : CMake choisit lui-même le Visual Studio le plus récent, comme vcpkg, si bien que la même commande
    convient à Visual Studio 2022 et 2026 (fiche « Compiler sous Windows avec Visual Studio 2026 », RC1 et RC2).

    - Configurer : ``--fresh`` (rien ne reste d'un autre compilateur), ``-S <repository>``,
      ``-B <repository>/build/campaign``,
      ``-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake`` avec des « / »,
      ``-DBIOME_BUILD_TESTS=OFF``, ``-DBIOME_WERROR=OFF`` (un avertissement nouveau d'un compilateur plus récent que
      celui de la CI ne doit pas empêcher de mesurer) ; sous Windows ``-A x64``, ailleurs
      ``-DCMAKE_BUILD_TYPE=Release``.
    - Compiler : ``--build <repository>/build/campaign --config Release --parallel``.

    Chaque option est un élément de la liste, ou deux pour ``-S``, ``-B``, ``-A`` et ``--config``.
    """
    build = repository / BUILD
    return [
        [*cmake, "--fresh", "-S", str(repository), "-B", str(build),
         f"-DCMAKE_TOOLCHAIN_FILE={vcpkg.as_posix()}/scripts/buildsystems/vcpkg.cmake",
         "-DBIOME_BUILD_TESTS=OFF", "-DBIOME_WERROR=OFF",
         *(["-A", "x64"] if windows else ["-DCMAKE_BUILD_TYPE=Release"])],
        [*cmake, "--build", str(build), "--config", "Release", "--parallel"],
    ]


def compiler_name(build: Path) -> str:
    """Nom et version du compilateur, « MSVC 19.44.35230.0 » ou « Clang 18.1.3 ».

    Lus dans ``<build>/CMakeFiles/<version de CMake>/CMakeCXXCompiler.cmake`` (``CMAKE_CXX_COMPILER_ID`` et
    ``CMAKE_CXX_COMPILER_VERSION``) ; « inconnu » si le fichier ou l'une des deux lignes manque.
    """
    for file in build.glob("CMakeFiles/*/CMakeCXXCompiler.cmake"):  # un seul : « --fresh » efface les autres
        text = file.read_text(encoding="utf-8", errors="replace")
        found_lines = [re.search(rf'^set\(CMAKE_CXX_COMPILER_{key} "([^"]+)"\)', text, re.M)
                       for key in ("ID", "VERSION")]
        if all(found_lines):
            return " ".join(found.group(1) for found in found_lines)
    return "inconnu"


def levels(processor_count: int) -> list[int]:
    """Nombres de threads à mesurer, sans doublon, croissants : 1, 2, la moitié des processeurs logiques, tous.

    12 donne ``[1, 2, 6, 12]`` ; 4 donne ``[1, 2, 4]`` ; 2 donne ``[1, 2]`` ; 1 donne ``[1]``. La moitié s'arrondit vers
    le bas : 7 donne ``[1, 2, 3, 7]``. Chaque nombre est ensuite ramené à 256, la limite de ``biome-headless`` : 1024
    donne ``[1, 2, 256]``.
    """
    return sorted({min(count, _MAX_THREADS) for count in (1, 2, processor_count // 2, processor_count)
                   if 1 <= count <= processor_count})


def read_hashes(verdict: str) -> dict[int, str]:
    """Hash final de chaque graine, dans l'ordre d'un ``verdict.toml`` (format figé : ADR-0051)."""
    pairs = re.findall(r'^seed = ([0-9]+)\nhash = "(0x[0-9a-f]{16})"$', verdict, re.M)
    return {int(seed): state for seed, state in pairs}


def read_references(text: str, scenario: str) -> dict[int, str] | None:
    """Hash attendus pour ce scénario (son ``name``), d'après un ``hashes-<système>.toml`` ; ``None`` s'il n'y est pas.

    Le fichier n'emploie que quatre sortes de lignes (``scenarios/README.md``, « États de référence ») : vide,
    commentaire, ``[<nom>]``, ``<graine> = "0x<16 chiffres hexadécimaux minuscules>"``. Python 3.10 ne sait pas lire
    TOML ; toute autre ligne, une graine répétée ou écrite avant toute table, une table répétée : ``CampaignError``,
    avec le numéro de la ligne, même si elle ne concerne pas ce scénario.
    """
    tables: dict[str, dict[int, str]] = {}
    current: dict[int, str] | None = None
    for number, line in enumerate(text.split("\n"), start=1):
        if not line.strip() or line.startswith("#"):
            continue
        if title := re.fullmatch(r"\[([a-z][a-z0-9_]*)\]", line):
            if title.group(1) in tables:
                raise CampaignError(f"ligne {number} : la table « {line} » y est déjà plus haut")
            current = tables[title.group(1)] = {}
        elif pair := re.fullmatch(r'(0|[1-9][0-9]*) = "(0x[0-9a-f]{16})"', line):
            if current is None:
                raise CampaignError(f"ligne {number} : « {line} » vient avant toute table « [nom du scénario] »")
            if int(pair.group(1)) in current:
                raise CampaignError(f"ligne {number} : la graine de « {line} » est déjà dans cette table")
            current[int(pair.group(1))] = pair.group(2)
        else:
            raise CampaignError(f"ligne {number} : « {line} » n'est ni « [nom du scénario] », ni une graine et son "
                                "état final, « 1 = \"0x…\" », avec seize chiffres hexadécimaux minuscules")
    return tables.get(scenario)


def reference_table(scenario: str, hashes: dict[int, str]) -> str:
    """Table à recopier dans un fichier de référence : ``[<nom>]``, puis une ligne par graine. ``read_references`` en
    est l'inverse."""
    return f"[{scenario}]\n" + "".join(f'{seed} = "{state}"\n' for seed, state in hashes.items())


def _read_column(column: dataclasses.Field, value: str, number: int) -> str | int | bool:
    """Une case de l'historique, dans le type de son champ. Strict : ``int`` accepterait « 1_000 » et les blancs."""
    if column.type in ("str", str):
        return value
    if column.type in ("bool", bool):
        if value in ("yes", "no"):
            return value == "yes"
        expected = "« yes » ou « no »"
    else:
        if re.fullmatch(r"[0-9]+", value):
            return int(value)
        expected = "un nombre entier"
    raise CampaignError(f"ligne {number}, colonne « {column.name} » : « {value} » ; il faut {expected}")


def read_history(text: str) -> list[Measurement]:
    """Mesures d'un ``history.csv``, dans l'ordre du fichier ; liste vide pour un texte vide.

    Première ligne : les noms des champs de ``Measurement``. Lève ``CampaignError`` si elle est autre, ou si une ligne
    ne se lit pas.
    """
    if not text:
        return []
    reader = csv.reader(io.StringIO(text, newline=""), strict=True)
    columns = dataclasses.fields(Measurement)
    measurements = []
    try:
        names = next(reader)
        if names != [column.name for column in columns]:
            raise CampaignError(f"ligne 1 : « {','.join(names)} », au lieu de "
                                f"« {','.join(column.name for column in columns)} »")
        for line in reader:
            if len(line) != len(columns):
                raise CampaignError(f"ligne {reader.line_num} : {len(line)} colonnes au lieu de {len(columns)}")
            measurements.append(Measurement(*(_read_column(column, value, reader.line_num)
                                              for column, value in zip(columns, line))))
    except csv.Error as exc:
        raise CampaignError(f"ligne {reader.line_num} : guillemets mal placés ({exc})") from exc
    return measurements


def history_text(measurements: Sequence[Measurement]) -> str:
    """Inverse de ``read_history``, ligne de noms comprise (module ``csv``, virgules, LF)."""
    text = io.StringIO(newline="")
    writer = csv.writer(text, lineterminator="\n")
    writer.writerow(column.name for column in dataclasses.fields(Measurement))
    for measurement in measurements:
        writer.writerow({True: "yes", False: "no"}[value] if isinstance(value, bool) else value
                        for value in dataclasses.astuple(measurement))
    return text.getvalue()


#: Reprise de l'historique d'avant T0.19, provisoire : sa ligne de noms, et ce qui se traduit, par rang de colonne.
_PREVIOUS_COLUMNS = "date,commit,modifie,processeur,processeurs,compilateur,scenario,threads,meilleur_ms,median_ms"
_PREVIOUS_VALUES = {(2, "oui"): "yes", (2, "non"): "no", (6, "vitesse_foule"): "speed_crowd"}


def convert_history(text: str) -> str:
    """Un ``historique.csv`` d'avant T0.19, écrit comme un ``history.csv`` d'aujourd'hui. Fonction pure.

    - Première ligne : exactement
      ``date,commit,modifie,processeur,processeurs,compilateur,scenario,threads,meilleur_ms,median_ms``. Elle devient
      la ligne de noms d'aujourd'hui (champs de ``Measurement``, même ordre). (H3)
    - Colonne ``modifie`` : ``oui`` devient ``yes``, ``non`` devient ``no``. Colonne ``scenario`` : ``vitesse_foule``
      devient ``speed_crowd``. Toute autre valeur est rendue telle quelle, même avec une virgule, un guillemet, ou un
      ``oui`` dans une autre colonne. (H3)
    - Autant de lignes qu'avant, dans le même ordre ; ``read_history`` lit le résultat. (H4)

    Lève ``CampaignError`` pour un texte vide, une autre première ligne (celle d'aujourd'hui comprise), ou une ligne qui
    ne se lit pas ; le message donne le numéro de la ligne, comme ceux de ``read_history``. (H6)

    Provisoire : à retirer au palier 1, avec ``find_previous_history``.
    """
    if not text:
        raise CampaignError("il est vide")
    names = text.partition("\n")[0]
    if names != _PREVIOUS_COLUMNS:
        raise CampaignError(f"ligne 1 : « {names} », au lieu de « {_PREVIOUS_COLUMNS} »")
    converted = io.StringIO(newline="")
    writer = csv.writer(converted, lineterminator="\n")
    writer.writerow(column.name for column in dataclasses.fields(Measurement))
    reader = csv.reader(io.StringIO(text, newline=""), strict=True)
    next(reader)
    try:
        for line in reader:
            if len(line) > 2 and line[2] not in ("oui", "non"):
                raise CampaignError(f"ligne {reader.line_num}, colonne « modifie » : « {line[2]} » ; il faut « oui » "
                                    "ou « non »")
            writer.writerow(_PREVIOUS_VALUES.get((index, value), value) for index, value in enumerate(line))
    except csv.Error as exc:
        raise CampaignError(f"ligne {reader.line_num} : guillemets mal placés ({exc})") from exc
    read_history(converted.getvalue())  # refuse les autres lignes qui ne se lisent pas, avec le même numéro
    return converted.getvalue()


def find_previous_history(output: Path, repository: Path) -> Path | None:
    """L'ancien historique à reprendre pour une campagne qui écrit dans ``output``, ou ``None``.

    - ``<output>/history.csv`` existe : ``None``, sans rien chercher d'autre. (H1)
    - Sinon, le premier de ces deux fichiers qui existe : ``<output>/historique.csv`` ; puis, seulement si ``output``
      est le dossier par défaut (``<repository>/runs/campaigns``), ``<repository>/runs/campagnes/historique.csv``. (H2)
    - Aucun des deux : ``None``.

    Regarde seulement quels fichiers existent, jamais ce qu'ils contiennent. Ce qu'en fait l'étape « historique » :

    - les lignes reprises, puis celles de la campagne, vont dans ``history.csv``, écrit d'un seul coup par
      ``_replace`` ; l'ancien fichier n'est jamais modifié, déplacé ni effacé (H4, H5) ;
    - un ancien fichier vide ou illisible est un point à regarder, qui donne son chemin, passé par
      ``without_directories`` comme tout chemin du rapport : code 1, et ``history.csv`` n'est pas créé (H6) ;
    - les lignes reprises comptent comme les autres : référence, ralentissement, dernières campagnes (H7) ;
    - ``history.csv`` vide ou illisible : le point à regarder dit que le renommer ouvre une série neuve. Si un ancien
      fichier existe aux endroits de H2, lisible ou non, il serait alors repris : le message donne le chemin de tous
      ceux qui existent, un ou deux, et dit de les renommer aussi (H8). Cette fonction n'y suffit pas : elle rend
      ``None`` dès que ``history.csv`` existe ;
    - vitesse pas mesurée : l'étape « historique » n'a pas lieu. Rien n'est repris, ``history.csv`` n'est pas créé,
      l'ancien fichier reste tel quel, et la première campagne mesurée le reprendra (H9).
    """
    if (output / "history.csv").exists():
        return None
    return next(iter(_previous_histories(output, repository)), None)


def _previous_histories(output: Path, repository: Path) -> list[Path]:
    """Les anciens historiques qui existent aux deux endroits de H2, dans l'ordre. Provisoire, comme la reprise."""
    files = [output / "historique.csv"]
    if output == repository / OUTPUT:
        files.append(repository / "runs" / "campagnes" / "historique.csv")
    return [file for file in files if file.exists()]


def _same_series(one: Measurement, other: Measurement) -> bool:
    return all(getattr(one, column) == getattr(other, column) for column in _SERIES_FIELDS)


def compare(history: Sequence[Measurement], measurement: Measurement) -> Comparison:
    """Compare une mesure aux premières de sa série.

    **Série** : mêmes ``processor``, ``processor_count``, ``compiler``, ``scenario`` et ``threads``. **Référence** : le
    plus petit ``best_ms`` des ``REFERENCE_CAMPAIGNS`` premières mesures de la série, dépôt modifié mis à part.
    Elle ne bouge plus ensuite : c'est ce qui rend visible une dérive lente. ``is_slower`` : ``best_ms × 100 >
    référence × (100 + THRESHOLD)``, en entiers.
    """
    series = [one for one in history if _same_series(one, measurement) and not one.modified]
    if not series:
        return Comparison(None, None, False)
    reference = min(one.best_ms for one in series[:REFERENCE_CAMPAIGNS])
    return Comparison(
        reference_ms=reference,
        difference=(measurement.best_ms - reference) * 100 / reference if reference else None,
        is_slower=measurement.best_ms * 100 > reference * (100 + THRESHOLD))


# --- Lancer et citer --------------------------------------------------------------------------------------------------


@dataclass(frozen=True)
class _Outcome:
    """Ce qu'a donné une commande."""

    code: int | None  #: ``None`` : arrêtée par ``TIMEOUT``, ou impossible à lancer
    timed_out: bool  #: arrêtée par ``TIMEOUT``
    reason: str  #: « code 1 », ou ce qui en tient lieu
    displayed: bytes  #: sortie standard et erreurs mêlées, sauf si la réponse est lue à part
    response: bytes  #: sortie standard seule, si elle est lue à part
    duration: float  #: en secondes


def _run(command: Sequence[str], log: BinaryIO, directory: Path, capture_response: bool = False) -> _Outcome:
    """Lance une commande depuis ``directory`` et attend sa fin. Toutes passent par ici.

    Elle écrit elle-même dans le journal : on peut la suivre pendant qu'elle tourne, et une interruption ne perd rien.
    ``capture_response`` met sa sortie standard à part, pour qu'un avertissement de git ne soit pas pris pour une
    réponse.
    """
    if log.seek(0, os.SEEK_END):
        log.seek(-1, os.SEEK_END)
        if log.read(1) != b"\n":
            log.write(b"\n")
    log.write(f"$ {shlex.join(command)}\n".encode("utf-8", errors="replace"))
    start_position = log.tell()
    response = b""
    timed_out = False
    start = time.perf_counter()
    try:
        # Sous Linux, avant Python 3.15, attendre avec un délai est une boucle qui regarde toutes les 50 ms : un temps
        # peut être trop long d'autant. Sous Windows, la fin du programme se voit aussitôt.
        completed = subprocess.run(command, cwd=directory, stdin=subprocess.DEVNULL,
                                   stdout=subprocess.PIPE if capture_response else log,
                                   stderr=log if capture_response else subprocess.STDOUT, timeout=TIMEOUT, check=False)
        code, reason, response = completed.returncode, f"code {completed.returncode}", completed.stdout or b""
    except subprocess.TimeoutExpired:
        code, timed_out = None, True
        reason = f"arrêté de force : il tournait encore au bout de {_duration_text(TIMEOUT)}"
    except OSError as exc:
        code, reason = None, f"programme impossible à lancer ({_reason(exc)}) : {Path(command[0]).as_posix()}"
    duration = time.perf_counter() - start
    log.write(response)
    log.seek(start_position)
    return _Outcome(code, timed_out, reason, log.read(), response, duration)


def _reason(exc: OSError) -> str:
    """Une erreur du système en français : Python la donne souvent en anglais."""
    return {errno.ENOENT: "introuvable", errno.EACCES: "accès refusé", errno.EPERM: "accès refusé",
            errno.EEXIST: "ce nom est déjà pris", errno.ENOTDIR: "un fichier est à la place d'un dossier",
            errno.EISDIR: "un dossier est à la place du fichier", errno.EROFS: "disque en lecture seule",
            errno.ENOSPC: "disque plein"}.get(exc.errno or 0, exc.strerror or str(exc))


def _last_line(displayed: bytes) -> str:
    """La dernière ligne qui n'est pas vide ; aucune : texte vide."""
    lines = [line.strip() for line in displayed.decode("utf-8", errors="replace").splitlines() if line.strip()]
    return lines[-1] if lines else ""


def _read_text(path: Path) -> str | None:
    """Contenu d'un fichier, ``None`` s'il n'existe pas. ``CampaignError`` s'il ne se lit pas."""
    try:
        text = path.read_text(encoding="utf-8")
    except FileNotFoundError:
        return None
    except UnicodeDecodeError as exc:
        raise CampaignError("il n'est pas enregistré en UTF-8") from exc
    except OSError as exc:
        raise CampaignError(_reason(exc)) from exc
    if text.startswith("\ufeff"):  # invisible : sans ce message, la première ligne semblerait juste
        raise CampaignError("il commence par une marque d'ordre des octets (BOM), un signe invisible qu'ajoutent "
                            "certains tableurs et éditeurs ; l'enregistrer en « UTF-8 », et non en « UTF-8 avec BOM »")
    return text


def _count_text(count: int, singular: str, plural: str) -> str:
    return f"{count} {plural if count > 1 else singular}"


def _threads_text(*counts: int) -> str:
    """« 1 thread », « 1, 2, 6 et 12 threads »."""
    *firsts, last = counts
    beginning = f"{', '.join(map(str, firsts))} et " if firsts else ""
    return beginning + _count_text(last, "thread", "threads")


def _duration_text(seconds: float) -> str:
    if seconds < 1:
        return f"{round(seconds * 1000)} ms"
    if seconds < 60:
        return f"{seconds:.2f} s".replace(".", ",")
    minutes, rest = divmod(round(seconds), 60)
    return f"{minutes} min {rest:02d} s"


def _percent_text(difference: float) -> str:
    return f"{round(difference, 1) + 0:+.1f} %".replace(".", ",").replace("-", "−")  # « + 0 » : jamais « −0,0 »


# --- Étapes -----------------------------------------------------------------------------------------------------------


@dataclass(frozen=True)
class _RepositoryState:
    """Ce que git dit du dépôt à un moment, ``conception/`` mise à part."""

    commit: str
    changes: dict[str, str]  #: fichiers changés ou nouveaux : chemin, empreinte du contenu


@dataclass
class _Campaign:
    """Une campagne en cours. Chaque étape y dépose ce qu'elle a constaté ; où qu'on s'arrête, le rapport en sort."""

    repository: Path
    directory: Path
    log: BinaryIO
    program: list[str]
    processor_count: int
    rounds: int
    instant: time.struct_time
    state: _RepositoryState  #: du dépôt, au début
    disturbed: bool = False  #: le dépôt n'est plus dans cet état à la fin de la vitesse
    stage: str = ""
    impossible: bool = False  #: compilation, disque ou défaut du script : code 2
    points: list[str] = field(default_factory=list)  #: ce qui est à regarder, un par ligne
    slowdowns: list[str] = field(default_factory=list)
    compiler: str = "inconnu"
    build_duration: float | None = None
    scenarios: list[tuple[str, ...]] = field(default_factory=list)  #: lignes du tableau
    tables: list[tuple[str, str]] = field(default_factory=list)  #: fichier du scénario, table obtenue
    measurements: list[tuple[Measurement, Comparison | None]] = field(default_factory=list)
    known_measurements: list[Measurement] = field(default_factory=list)  #: l'historique, puis cette campagne
    duration: float = 0

    @property
    def modified(self) -> bool:
        return bool(self.state.changes) or self.disturbed

    @property
    def outputs(self) -> Path:
        return self.directory / "scenarios"

    @property
    def reference_file(self) -> str:
        return f"scenarios/reference/hashes-{platform.system().lower()}.toml"

    def announce(self, stage: str, detail: str = "") -> None:
        self.stage = stage
        _announce(stage + detail)

    def run(self, command: Sequence[str]) -> _Outcome:
        return _run(command, self.log, self.repository)

    def without_directories(self, text: str) -> str:
        """Retire les dossiers de l'ordinateur d'un texte destiné au rapport : ils disent souvent qui s'en sert."""
        directories = [self.directory, self.repository, Path(tempfile.gettempdir()), Path(os.path.expanduser("~"))]
        for directory in directories:
            if len(directory.parts) > 1:  # jamais « / » ni « C:\ »
                for written in (str(directory), directory.as_posix()):
                    text = re.sub(re.escape(written), "…", text, flags=re.I if os.name == "nt" else 0)
        return text

    def quote(self, text: str) -> str:
        """Un texte venu d'un programme ; entre accents graves, Obsidian n'y voit aucune mise en forme."""
        text = self.without_directories(text).replace("`", "'")
        return f"`{text if len(text) <= 400 else text[:400] + '…'}`"

    def failure_text(self, outcome: _Outcome) -> str:
        """Pourquoi un programme a échoué : son code, ou ce qui en tient lieu, et sa dernière ligne."""
        meaning = _CODE_MEANINGS.get(outcome.code or 0)
        reason = self.without_directories(outcome.reason) + (f" ({meaning})" if meaning else "")
        if line := _last_line(outcome.displayed):
            return f"{reason}. Dernière ligne écrite : {self.quote(line)}."
        return f"{reason}." if outcome.code is None else f"{reason}. Il n'a rien écrit."


def _announce(stage: str) -> None:
    print(f"ETAPE {stage}", flush=True)


def _check_tools(cmake: Sequence[str]) -> Path:
    """Étape 1, les programmes : rend le dossier de vcpkg."""
    remedy = f"L'installer, puis ouvrir un nouveau terminal (README.md, {_INSTALLATION})"
    if shutil.which(cmake[0]) is None:
        raise CampaignError(f"« {cmake[0]} » introuvable. {remedy}")
    root = os.environ.get("VCPKG_ROOT")
    vcpkg_remedy = ("Elle doit donner le dossier où vcpkg est installé. La régler, puis ouvrir un nouveau terminal "
                    f"(README.md, {_INSTALLATION})")
    if not root:
        raise CampaignError(f"la variable d'environnement VCPKG_ROOT est {'absente' if root is None else 'vide'}. "
                            f"{vcpkg_remedy}")
    vcpkg = Path(os.path.abspath(root))
    if not (vcpkg / "scripts" / "buildsystems" / "vcpkg.cmake").is_file():
        raise CampaignError(f"VCPKG_ROOT vaut « {root} », où il n'y a pas scripts/buildsystems/vcpkg.cmake. "
                            f"{vcpkg_remedy}")
    if shutil.which("git") is None:
        raise CampaignError(f"« git » introuvable. {remedy}")
    return vcpkg


def _read_repository(repository: Path, log: BinaryIO, directory: str = "") -> _RepositoryState:
    """Le commit et l'état du dépôt. ``directory`` : nom de celui de la campagne, qui ne compte pas même si
    ``--output`` le met dans le dépôt, là où git le voit."""
    def query(*arguments: str) -> str:
        outcome = _run(["git", *arguments], log, repository, capture_response=True)
        if outcome.code != 0:
            raise CampaignError(f"git ne lit pas le dépôt « {repository.as_posix()} » ({outcome.reason}) : "
                                f"{_last_line(outcome.displayed) or 'il ne dit pas pourquoi'}. Lancer « git status » "
                                "dans ce dossier pour en savoir plus")
        return outcome.response.decode("utf-8", errors="replace")

    commit = query("rev-parse", "--verify", "HEAD").strip()
    # Deux lettres, une espace, le chemin, entre guillemets s'il contient une espace. Sans « --no-renames », une note
    # sortie de conception/ serait une seule ligne, qui commence par son ancien nom.
    lines = query("-c", "core.quotepath=false", "status", "--porcelain", "--no-renames", "--untracked-files=all")
    paths = [line[3:].strip('"') for line in lines.split("\n") if line]
    return _RepositoryState(commit, {path: _fingerprint(repository / path) for path in paths
                                     if not path.startswith("conception/")
                                     and not (directory and f"/{directory}/" in f"/{path}")})


def _fingerprint(file: Path) -> str:
    try:
        return hashlib.sha256(file.read_bytes()).hexdigest()
    except OSError:  # supprimé, ou un dossier
        return ""


def _reread_repository(campaign: _Campaign) -> None:
    """Après la vitesse : le dépôt est-il resté comme au début ? Sinon, on ne sait plus quelle version a été mesurée.

    Un fichier changé puis remis comme avant, entre les deux lectures, ne se voit pas.
    """
    before = campaign.state
    try:
        after = _read_repository(campaign.repository, campaign.log, campaign.directory.name)
    except CampaignError as exc:
        finding = f"À la fin de la campagne, {campaign.without_directories(str(exc))}."
    else:
        if after == before:
            return
        differences = [f"le commit est maintenant `{after.commit[:12]}`"] if after.commit != before.commit else []
        files = sorted(path for path in before.changes.keys() | after.changes.keys()
                       if before.changes.get(path) != after.changes.get(path))
        if files:
            others_text = f" et {len(files) - 3} de plus" if len(files) > 3 else ""
            differences.append(f"{_count_text(len(files), 'fichier diffère', 'fichiers diffèrent')} "
                               f"({', '.join(map(campaign.quote, files[:3]))}{others_text})")
        finding = f"Le dépôt a changé pendant la campagne : {' ; '.join(differences)}."
    campaign.disturbed = True
    campaign.measurements = [(dataclasses.replace(measurement, modified=True), comparison)
                             for measurement, comparison in campaign.measurements]
    campaign.points.append(f"{finding} On ne sait plus quelle version a été mesurée. Relancer une campagne, sans "
                           "toucher au dépôt jusqu'à la fin.")


def _build(campaign: _Campaign, commands: Sequence[Sequence[str]]) -> bool:
    """Étape 3. Faux si le programme n'est pas à jour : la campagne s'arrête là."""
    campaign.announce("compilation", " (longue la première fois) : ne pas toucher au dépôt jusqu'à la fin de la "
                                     "campagne")
    campaign.build_duration = 0
    for name, command in zip(("configuration", "compilation"), commands):
        outcome = campaign.run(command)
        campaign.build_duration += outcome.duration
        if outcome.code is not None:
            campaign.compiler = compiler_name(campaign.repository / BUILD)
        if outcome.code != 0:
            campaign.impossible = True
            advice = " Relancer la campagne : ce qui est déjà compilé est gardé." if outcome.timed_out else ""
            campaign.points.append(
                f"Compilation impossible, à l'étape « {name} » : {campaign.without_directories(outcome.reason)}. "
                f"Aucun scénario n'a été lancé.{advice} Les messages d'erreur sont dans `log.txt`, à côté de ce "
                "rapport.")
            return False
    return True


def _find_result(outputs: Path, known: Collection[str] = ()) -> tuple[str, bytes] | None:
    """Nom et ``verdict.toml`` du scénario qui vient de finir : le seul dossier que ``known`` ne cite pas.

    Son nom est celui du scénario : inutile de lire le scénario lui-même, que Python 3.10 ne sait pas lire. Un nom avec
    un point est un dossier provisoire, laissé par un programme arrêté.
    """
    for file in outputs.glob("*/verdict.toml"):
        name = file.parent.name
        if name not in known and "." not in name:
            return name, file.read_bytes()
    return None


def _run_scenarios(campaign: _Campaign) -> None:
    """Étape 4."""
    files = sorted(path.relative_to(campaign.repository).as_posix()
                   for path in (campaign.repository / "scenarios").glob("p*/*.toml"))
    campaign.announce("scénarios des paliers", f" : {len(files)}")
    if not files:
        campaign.points.append("Aucun scénario de palier trouvé (`scenarios/p*/*.toml`) : rien n'a été vérifié. Un "
                               "dossier a été renommé, ou cette copie du dépôt est incomplète.")
    references: str | None = None
    readable = True
    try:
        references = _read_text(campaign.repository / campaign.reference_file)
        read_references(references or "", "")  # une faute dans une table vaut pour toutes : la dire une fois
    except CampaignError as exc:
        readable = False
        campaign.points.append(
            f"Le fichier de référence `{campaign.reference_file}` ne se lit pas : {exc}. Aucun état final n'a "
            f"été comparé. Pour le rétablir : `git restore {campaign.reference_file}`.")
    for number, file in enumerate(files, start=1):
        campaign.announce(f"scénario {number} sur {len(files)} : {file}")
        known = {path.name for path in campaign.outputs.glob("*")}
        outcome = campaign.run([*campaign.program, "run", file, "--output", str(campaign.outputs)])
        result = _find_result(campaign.outputs, known) if outcome.code in (0, 1) else None
        if outcome.code == 0:
            verdict = "réussi"
        elif outcome.code is None:
            verdict = "**sans verdict**"
        else:
            verdict = f"**{ {1: 'échoué', 2: 'refusé'}.get(outcome.code, 'en panne') }** ({outcome.reason})"
        if outcome.code != 0:
            detail = f" Détail : `scenarios/{result[0]}/report.md`, à côté de ce rapport." if result else ""
            campaign.points.append(f"`{file}` échoue : {campaign.failure_text(outcome)}{detail}")
        states = "pas obtenus"
        if outcome.code in (0, 1):
            states = _compare_states(campaign, file, result, references, readable)
        campaign.scenarios.append((f"`{file}`", verdict, states, _duration_text(outcome.duration)))


def _compare_states(campaign: _Campaign, file: str, result: tuple[str, bytes] | None, references: str | None,
                    readable: bool) -> str:
    """Compare les états finaux d'un scénario à la référence ; rend ce qu'en dit le tableau."""
    actual = read_hashes(result[1].decode("utf-8", errors="replace")) if result else {}
    if result is None or not actual:
        campaign.points.append(f"`{file}` n'a laissé aucun état final : rien n'a été comparé.")
        return "**aucun**"
    expected = read_references(references or "", result[0]) if readable else None
    if expected == actual:
        return f"conformes ({len(actual)})"
    campaign.tables.append((file, reference_table(result[0], actual)))
    if not readable:
        return "pas comparés"
    if expected is None:
        return "sans référence"
    seeds = expected.keys() | actual.keys()
    changed_count = sum(expected.get(seed) != actual.get(seed) for seed in seeds)
    details = [_count_text(len(difference), *words) for difference, words in (
        (expected.keys() - actual.keys(), ("graine attendue manque", "graines attendues manquent")),
        (actual.keys() - expected.keys(), ("graine est en trop", "graines sont en trop"))) if difference]
    campaign.points.append(
        f"`{file}` : {_count_text(changed_count, 'état final', 'états finaux')} sur {len(seeds)} "
        f"{'diffèrent' if changed_count > 1 else 'diffère'} de la référence"
        f"{' (' + ', '.join(details) + ')' if details else ''}. La simulation n'est plus la même : c'est une "
        "régression, sauf si la tranche en cours l'a annoncé (`scenarios/README.md`, « États de référence »). La table "
        "obtenue est plus bas.")
    return f"**{changed_count} sur {len(seeds)} {'diffèrent' if changed_count > 1 else 'diffère'}**"


def _measure_speed(campaign: _Campaign) -> bool:
    """Étape 5. Vrai si les mesures sont bonnes à noter dans l'historique."""
    file = TIMED_SCENARIO.as_posix()
    counts = levels(campaign.processor_count)
    durations: dict[int, list[float]] = {count: [] for count in counts}
    verdicts: dict[int, set[bytes]] = {count: set() for count in counts}
    name = ""
    campaign.announce("vitesse", f", avec {_threads_text(*counts)} : ne pas se servir de l'ordinateur")
    for round_number in range(1, campaign.rounds + 1):
        campaign.announce(f"vitesse, tour {round_number} sur {campaign.rounds}")
        for count in counts:
            with tempfile.TemporaryDirectory(prefix="biome-campaign-", ignore_cleanup_errors=True) as outputs:
                outcome = campaign.run([*campaign.program, "run", file, "--output", outputs, "--threads", "1",
                                        "--threads-per-seed", str(count)])
                result = _find_result(Path(outputs)) if outcome.code == 0 else None
            if result is None:
                reason = campaign.failure_text(outcome) if outcome.code != 0 else "il n'a pas laissé de `verdict.toml`."
                campaign.points.append(f"La vitesse n'a pas pu être mesurée : `{file}`, avec {_threads_text(count)}, "
                                       f"échoue : {reason} Aucun temps n'est gardé.")
                return False
            name = result[0]
            verdicts[count].add(result[1])
            durations[count].append(outcome.duration)
    for count in counts:
        # Au moins 1 ms : le gain divise par ce nombre.
        best, median = (max(1, round(value * 1000)) for value in
                        (min(durations[count]), statistics.median(durations[count])))
        campaign.measurements.append((Measurement(
            date=campaign.directory.name, commit=campaign.state.commit[:12], modified=campaign.modified,
            processor=_processor_name(), processor_count=campaign.processor_count, compiler=campaign.compiler,
            scenario=name, threads=count, best_ms=best, median_ms=median), None))
    if len(set().union(*verdicts.values())) == 1:
        return True
    unstable = [count for count in counts if len(verdicts[count]) > 1]
    campaign.points.append(
        (f"L'état final de `{file}` change d'un lancement à l'autre, sans rien changer "
         f"(avec {_threads_text(*unstable)})"
         if unstable else f"L'état final de `{file}` change avec le nombre de threads")
        + ". Un même calcul doit toujours donner le même résultat : c'est un défaut du programme. Les temps ne "
          "sont pas notés dans l'historique.")
    return False


def _processor_name() -> str:
    return platform.processor() or platform.machine()


def _renaming_advice(campaign: _Campaign, others: Sequence[Path], default: str) -> str:
    """Après « ou le renommer » : ce que fera la prochaine campagne. ``others`` : les anciens historiques qu'elle
    reprendrait alors ; ``default`` : la phrase à dire s'il n'y en a pas. Provisoire, comme la reprise."""
    if not others:
        return default
    return (f". Pour repartir de zéro, renommer aussi {' et '.join(campaign.quote(file.as_posix()) for file in others)}"
            " : sinon, la prochaine campagne y reprendrait les temps notés par une version plus ancienne de ce script.")


def _update_history(campaign: _Campaign) -> None:
    """Étape 6."""
    campaign.announce("historique")
    path = campaign.directory.parent / "history.csv"
    new_measurements = [measurement for measurement, _ in campaign.measurements]
    try:
        text = _read_text(path)
        if text == "":  # absent, c'est une première campagne ; vide, il a perdu ce qu'il contenait
            raise CampaignError("il est vide, alors qu'une campagne y écrit toujours quelque chose")
        past_measurements = read_history(text or "")
    except CampaignError as exc:
        campaign.points.append(
            f"L'historique des vitesses, `{path.name}`, ne se lit pas : {exc}. Il n'a pas été touché, et les temps "
            "de cette campagne n'y sont pas. Le corriger (un tableur l'a peut-être réenregistré), le remplacer par une "
            "copie, ou le renommer"
            + _renaming_advice(campaign, _previous_histories(path.parent, campaign.repository),
                               " : la prochaine campagne en commencera un autre."))
        return
    # Reprise de l'historique d'avant T0.19, provisoire : ce bloc part avec ``find_previous_history``.
    if previous := find_previous_history(path.parent, campaign.repository):
        try:
            past_measurements = read_history(convert_history(_read_text(previous) or ""))
        except CampaignError as exc:
            others = [file for file in _previous_histories(path.parent, campaign.repository) if file != previous]
            campaign.points.append(
                f"L'ancien historique des vitesses, {campaign.quote(previous.as_posix())}, ne se lit pas : {exc}. Il "
                f"n'a pas été touché. `{path.name}`, qui doit le prolonger, n'a pas été créé : les temps de cette "
                "campagne ne sont pas notés. Corriger l'ancien (un tableur l'a peut-être réenregistré), le remplacer "
                "par une copie, ou le renommer"
                + _renaming_advice(campaign, others, " : la prochaine campagne repartira de zéro."))
            return
    campaign.measurements = [(measurement, compare(past_measurements, measurement)) for measurement in new_measurements]
    campaign.known_measurements = [*past_measurements, *new_measurements]
    for measurement, comparison in campaign.measurements:
        if comparison is not None and comparison.is_slower and comparison.reference_ms is not None:
            difference = "" if comparison.difference is None else f" ({_percent_text(comparison.difference)})"
            campaign.slowdowns.append(f"avec {_threads_text(measurement.threads)}, "
                                      f"{_duration_text(measurement.best_ms / 1000)} au lieu de "
                                      f"{_duration_text(comparison.reference_ms / 1000)}{difference}")
    try:
        _replace(path, history_text(campaign.known_measurements).encode("utf-8"), campaign.directory.name)
    except OSError as exc:
        campaign.points.append(
            f"L'historique des vitesses, `{path.name}`, ne peut pas être écrit ({_reason(exc)}) : les temps de cette "
            "campagne n'y sont pas. S'il est ouvert dans un tableur, le fermer, puis relancer.")


def _replace(path: Path, content: bytes, date: str) -> None:
    """Écrit un fichier à côté, puis lui donne le nom de l'ancien.

    Le contenu est forcé sur le disque avant de prendre ce nom : une coupure de courant ne doit pas laisser ce nom à un
    fichier vide. Elle peut en revanche laisser l'ancien fichier, sans cette campagne ; et rien ne garantit, sous
    Windows, que le remplacement lui-même se fasse d'un seul coup.

    ``date`` : celle de la campagne, dans le nom provisoire. Deux campagnes à la fois n'écrivent ainsi jamais dans le
    même fichier provisoire. Cela n'empêche pas la seconde à écrire d'effacer les lignes de la première, si elle a lu
    l'historique avant qu'elles y soient. Le fichier provisoire est effacé même après un refus ou un Ctrl-C ; seul un
    arrêt brutal, ou un refus du système de l'effacer, peut en laisser un.
    """
    staging = path.with_name(f"{path.name}.{date}.tmp")
    try:
        with open(staging, "wb") as file:
            file.write(content)
            file.flush()
            os.fsync(file.fileno())
        for attempt in range(1, _ATTEMPTS + 1):
            try:
                staging.replace(path)
                return
            except PermissionError:  # seul refus qui peut passer ; un disque plein, lui, ne se vide pas en attendant
                if attempt == _ATTEMPTS:
                    raise
                time.sleep(_PAUSE)
    finally:
        with contextlib.suppress(OSError):
            staging.unlink()


# --- Rapport ----------------------------------------------------------------------------------------------------------


def _table(headers: Sequence[str], lines: Sequence[Sequence[str]]) -> list[str]:
    return [f"| {' | '.join(line)} |" for line in (headers, ["---"] * len(headers), *lines)] + [""]


def _report_text(campaign: _Campaign) -> str:
    """Le rapport, tel que le contrat le décrit en tête du module."""
    if campaign.points:
        conclusion = f"à regarder ({_count_text(len(campaign.points), 'point', 'points')})"
    else:
        conclusion = "conforme, mais ralentie" if campaign.slowdowns else "conforme"
    day, time_of_day = time.strftime("%d/%m/%Y", campaign.instant), time.strftime("%H:%M", campaign.instant)
    lines = [f"# Campagne du {day} à {time_of_day} : {conclusion}", ""]
    if campaign.points:
        lines += ["**À regarder**", "", *(f"- {point}" for point in campaign.points), ""]
    if campaign.slowdowns:
        lines += [f"**Un ralentissement** de plus de {THRESHOLD} % : {' ; '.join(campaign.slowdowns)}. Ce n'est pas un "
                  "échec : un autre programme a pu occuper l'ordinateur. Relancer une campagne avant de conclure "
                  "(`tools/README.md`, « Ralentissement »).", ""]
    if not campaign.points and not campaign.slowdowns:
        lines += ["Rien à regarder.", ""]
    lines += _conditions_section(campaign)
    lines += _scenarios_section(campaign)
    lines += _speed_section(campaign)
    lines += ["## Fichiers", "",
              *(["- `scenarios/` : les résultats complets de chaque scénario."] if campaign.scenarios else []),
              "- `log.txt` : tout ce que les programmes ont affiché. Ne pas le publier : il contient des noms de "
              "dossiers de cet ordinateur."]
    return "\n".join(lines) + "\n"


def _conditions_section(campaign: _Campaign) -> list[str]:
    changes_text = ""
    if campaign.modified:
        count_text = _count_text(len(campaign.state.changes), "fichier changé ou nouveau",
                                 "fichiers changés ou nouveaux")
        when = "pendant la campagne" if campaign.disturbed else f": {count_text} depuis ce commit"
        changes_text = f", **modifié** {when}. Ces temps ne serviront pas de point de comparaison"
    version = f"{platform.release()} ({platform.version()})" if os.name == "nt" else platform.release()
    build_text = "" if campaign.build_duration is None else \
        f", dont {_duration_text(campaign.build_duration)} de compilation"
    return ["## Conditions", "",
            f"- Date : {time.strftime('%d/%m/%Y, %H:%M:%S', campaign.instant)}",
            f"- Commit : `{campaign.state.commit[:12]}`{changes_text}",
            f"- Système : {platform.system()} {version}",
            f"- Processeur : {_processor_name()}",
            f"- Nombre de processeurs : {campaign.processor_count} (logiques : un cœur compte souvent pour deux)",
            f"- Compilateur : {campaign.compiler}",
            f"- Durée : {_duration_text(campaign.duration)}{build_text}", ""]


def _scenarios_section(campaign: _Campaign) -> list[str]:
    lines = ["## Scénarios des paliers", ""]
    if not campaign.scenarios:
        return [*lines, "Aucun scénario lancé.", ""]
    lines += ["L'état final est un nombre qui résume tout le monde à la fin, un par graine. S'il change d'un seul "
              "chiffre, la simulation n'est plus la même.", ""]
    lines += _table(["Scénario", "Verdict", "États finaux", "Durée"], campaign.scenarios)
    if campaign.tables:
        lines += ["### États finaux obtenus", "",
                  f"Tables prêtes à recopier dans `{campaign.reference_file}`. Quand le faire, et quand ne pas "
                  "le faire : `scenarios/README.md`, « États de référence ».", ""]
        for file, table in campaign.tables:
            lines += [f"`{file}` :", "", f"```toml\n{table}```", ""]
    return lines


def _speed_section(campaign: _Campaign) -> list[str]:
    lines = ["## Vitesse", ""]
    if not campaign.measurements:
        return [*lines, "Pas mesurée.", ""]
    measurements = [measurement for measurement, _ in campaign.measurements]
    lines += [f"Scénario `{TIMED_SCENARIO.as_posix()}`, {_count_text(campaign.rounds, 'lancement', 'lancements')} "
              "par ligne. Le gain dit combien de fois on va plus vite qu'avec un seul thread.", ""]
    lines += _table(
        ["Threads", "Meilleur temps", "Temps médian", "Gain", "Écart avec les premières campagnes"],
        [(str(measurement.threads), _duration_text(measurement.best_ms / 1000),
          _duration_text(measurement.median_ms / 1000),
          f"{measurements[0].best_ms / measurement.best_ms:.2f}".replace(".", ","),
          _difference_text(comparison))
         for measurement, comparison in campaign.measurements])
    if not campaign.known_measurements:
        return lines
    # Une ligne par campagne, une colonne par nombre de threads : chaque colonne est une série.
    campaigns: dict[str, dict[int, Measurement]] = {}
    for known_measurement in campaign.known_measurements:
        if any(_same_series(known_measurement, measurement) for measurement in measurements):
            campaigns.setdefault(known_measurement.date, {})[known_measurement.threads] = known_measurement
    lines += ["### Dernières campagnes", "",
              "Les dix dernières, même ordinateur et même compilateur. Meilleur temps, par nombre de threads.", ""]
    lines += _table(
        ["Campagne", "Commit", *(_threads_text(measurement.threads) for measurement in measurements)],
        [(date, _commit_text(next(iter(times.values()))),
          *(_duration_text(times[measurement.threads].best_ms / 1000) if measurement.threads in times else "—"
            for measurement in measurements))
         for date, times in list(campaigns.items())[-10:]])
    return lines


def _difference_text(comparison: Comparison | None) -> str:
    if comparison is None:
        return "pas comparé"
    if comparison.difference is None:
        return "pas encore de comparaison"
    return (f"**{_percent_text(comparison.difference)}**" if comparison.is_slower
            else _percent_text(comparison.difference))


def _commit_text(measurement: Measurement) -> str:
    return f"`{measurement.commit}`{' et des changements' if measurement.modified else ''}"


def run_campaign(
    repository: Path,
    output: Path,
    *,
    cmake: Sequence[str] = ("cmake",),
    program: Sequence[str] | None = None,
    processor_count: int | None = None,
    rounds: int = ROUNDS,
) -> int:
    """Mène une campagne et rend le code de sortie ; étapes et sorties en tête du module.

    Les quatre derniers arguments servent aux tests. ``cmake`` et ``program`` : débuts de commande ; ``program``
    vaut par défaut le ``biome-headless`` que la compilation vient de produire (``apps/headless/``, puis ``Release/``
    sous Windows). ``processor_count`` : ``os.cpu_count()`` par défaut.

    Lève ``CampaignError`` pour les contrôles de l'étape 1, pour le dossier de l'étape 2, et si ``report.md`` ne peut
    pas être écrit. Une interruption (Ctrl-C) sort de l'étape 1, où il n'y a pas encore de rapport ; ensuite, elle n'en
    sort pas : elle est dite dans le rapport.
    """
    start = time.perf_counter()
    repository, output = Path(os.path.abspath(repository)), Path(os.path.abspath(output))
    build = repository / BUILD
    _announce("contrôles")
    with tempfile.TemporaryFile(buffering=0) as draft:  # le journal n'existe pas encore : rien n'est écrit
        vcpkg = _check_tools(cmake)
        state = _read_repository(repository, draft)
        draft.seek(0)
        log_start = draft.read()

    instant = time.localtime()
    directory = output / time.strftime("%Y-%m-%d_%H%M%S", instant)
    _announce(f"dossier de la campagne : {directory.as_posix()}")
    try:
        directory.mkdir(parents=True)
        log = open(directory / "log.txt", "w+b", buffering=0)
    except OSError as exc:
        if isinstance(exc, FileExistsError) and directory.is_dir():
            raise CampaignError(f"« {directory.as_posix()} » existe déjà. Attendre une seconde, puis relancer") from exc
        raise CampaignError(f"« {directory.as_posix()} » ne peut pas être créé ({_reason(exc)}). Choisir un autre "
                            "dossier : python tools/campaign.py --output DOSSIER") from exc

    if program is None:
        program = [str(build / "apps" / "headless"
                       / ("Release/biome-headless.exe" if os.name == "nt" else "biome-headless"))]
    campaign = _Campaign(repository, directory, log, list(program), processor_count or os.cpu_count() or 1, rounds,
                         instant, state)
    with log:
        try:
            log.write(log_start)
            if _build(campaign, build_commands(repository, vcpkg, os.name == "nt", cmake)):
                _run_scenarios(campaign)
                to_record = _measure_speed(campaign)
                _reread_repository(campaign)
                if to_record:
                    _update_history(campaign)
        except KeyboardInterrupt:
            campaign.points.append(f"Campagne interrompue (Ctrl-C) pendant l'étape « {campaign.stage} ». Cette étape "
                                   "est perdue, et les suivantes n'ont pas eu lieu. Pour tout refaire : "
                                   "`python tools/campaign.py`.")
        except Exception as exc:  # le rapport s'écrit quoi qu'il arrive, disque plein ou défaut de ce script
            campaign.impossible = True
            reason = _reason(exc) if isinstance(exc, OSError) else f"{type(exc).__name__} : {exc}"
            campaign.points.append(f"Campagne arrêtée pendant l'étape « {campaign.stage} » par une erreur imprévue : "
                                   f"{campaign.quote(reason)}. Le détail est à la fin de `log.txt`.")
            with contextlib.suppress(OSError):
                log.write(b"\n" + traceback.format_exc().encode("utf-8", errors="replace"))
    campaign.duration = time.perf_counter() - start

    report = directory / "report.md"
    ctrl_c = signal.signal(signal.SIGINT, signal.SIG_IGN)  # un second Ctrl-C, par impatience, coûterait le rapport
    try:
        report.write_bytes(_report_text(campaign).encode("utf-8", errors="replace"))
    except OSError as exc:
        raise CampaignError(f"« {report.as_posix()} » ne peut pas être écrit ({_reason(exc)})") from exc
    finally:
        signal.signal(signal.SIGINT, ctrl_c)
    print(f"RAPPORT {report.as_posix()}", flush=True)
    if campaign.points:
        print(f"ECHEC : {len(campaign.points)} point(s) à regarder", flush=True)
        return CODE_IMPOSSIBLE if campaign.impossible else CODE_TO_REVIEW
    print("OK : rien à regarder" + (", mais un ralentissement" if campaign.slowdowns else ""), flush=True)
    return CODE_PASSED


class _Parser(argparse.ArgumentParser):
    def error(self, message: str):  # type: ignore[override]
        raise CampaignError(message)


def _parse_arguments(argv: Sequence[str]) -> Path | None:
    """Le dossier de ``--output``, s'il est donné."""
    parser = _Parser(prog="campaign.py", allow_abbrev=False,
                     description="Campagne sur cet ordinateur : compiler, lancer les scénarios de palier, "
                                 "mesurer la vitesse, écrire un rapport (tools/README.md).")
    parser.add_argument("--output", type=Path, metavar="DOSSIER",
                        help=f"où écrire les campagnes (défaut : {OUTPUT.as_posix()}, dans le dépôt)")
    try:
        return parser.parse_args(argv).output
    except CampaignError as exc:
        raise CampaignError(f"arguments refusés : « {' '.join(argv)} ». "
                            "Emploi : python tools/campaign.py [--output DOSSIER]") from exc


def main(argv: Sequence[str] | None = None) -> int:
    """Ligne de commande décrite en tête du module ; le dépôt est celui de ce script. Renvoie le code de sortie."""
    for stream in (sys.stdout, sys.stderr):
        with contextlib.suppress(AttributeError, ValueError, OSError):
            stream.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
    try:
        repository = Path(__file__).resolve().parents[1]
        output = _parse_arguments(sys.argv[1:] if argv is None else list(argv))
        return run_campaign(repository, repository / OUTPUT if output is None else output)
    except CampaignError as exc:
        print(f"ERREUR {exc}", file=sys.stderr, flush=True)
        return CODE_IMPOSSIBLE
    except OSError as exc:
        print(f"ERREUR accès impossible : {exc}", file=sys.stderr, flush=True)
        return CODE_IMPOSSIBLE
    except KeyboardInterrupt:
        print("ERREUR campagne interrompue avant d'avoir commencé : rien n'est écrit", file=sys.stderr, flush=True)
        return CODE_TO_REVIEW


if __name__ == "__main__":
    sys.exit(main())
