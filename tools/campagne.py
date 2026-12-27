# SPDX-License-Identifier: MIT
"""Campagne de mesures sur un ordinateur : compiler, lancer, chronométrer, comparer, rapporter (T0.13, ADR-0052).

Ligne de commande, sous Windows comme sous Linux ::

    python tools/campagne.py [--sortie DOSSIER]

Se lance à la main, d'où l'on veut ; mode d'emploi pour l'utilisateur : ``tools/README.md``. ``--sortie`` part du
dossier courant ; sans elle, ``SORTIE``, dans le dépôt. Étapes, dans cet ordre, une seule chose à la fois :

1. **Contrôles.** ``cmake`` ; ``VCPKG_ROOT``, dont le dossier contient ``scripts/buildsystems/vcpkg.cmake`` ; ``git``,
   et un dépôt qu'il sait lire : le commit et l'état du dépôt se lisent ici. Il manque quelque chose :
   ``ErreurCampagne``, avec le remède ; rien n'est écrit.
2. **Dossier de la campagne** : ``<sortie>/<AAAA-MM-JJ_HHMMSS>/``, heure locale, créé avec ses parents ; s'il existe
   déjà ou ne peut pas être créé, ``ErreurCampagne``. Il reçoit ``journal.txt`` (chaque commande lancée, précédée de
   ``$ ``, et tout ce qu'elle affiche, octet pour octet), ``scenarios/`` (les résultats de ``biome-headless``) et
   ``rapport.md``, **écrit quoi qu'il arrive ensuite**, interruption comprise ; si le disque le refuse,
   ``ErreurCampagne``.
3. **Compilation**, dans ``build/campagne`` : ``commandes_de_compilation``. Un échec arrête la campagne : on ne mesure
   jamais un ancien programme.
4. **Scénarios des paliers** : chaque ``scenarios/p*/*.toml``, par ordre de chemin, avec pour seule option
   ``--sortie <campagne>/scenarios``. Un échec n'empêche pas les suivants. Si le code est 0 ou 1, l'état final de
   chaque graine, lu dans ``<nom>/verdict.toml``, est comparé à ``scenarios/reference/hashes-<système>.toml``, où
   ``<système>`` est ``platform.system()`` en minuscules : mêmes graines, mêmes hash.
5. **Vitesse** : ``SCENARIO_CHRONOMETRE``, avec ``--threads 1 --threads-par-graine <n>``, pour chaque ``n`` de
   ``niveaux``. ``TOURS`` tours ; chaque tour passe une fois par tous les niveaux, pour qu'un ralentissement passager
   de l'ordinateur ne frappe pas toujours le même. Un lancement se chronomètre en entier (``time.perf_counter``) ; ses
   résultats vont dans un dossier temporaire, effacé. Tous les ``verdict.toml`` doivent être les mêmes, octet pour
   octet. Un lancement qui échoue arrête cette étape : aucune mesure n'est gardée. Dans tous les cas, le commit et
   l'état du dépôt sont ensuite relus : ils doivent être ceux de l'étape 1.
6. **Historique** : ``<sortie>/historique.csv`` reçoit une ligne par niveau (``Mesure``), seulement si tous les
   lancements de l'étape 5 ont réussi, avec le même résultat ; une mesure ralentie est notée comme une autre. Lu avant
   d'y écrire ; illisible ou vide, il n'est pas touché. Absent, il est créé.

Un programme **échoue** s'il rend un autre code que 0, si ``DELAI`` l'arrête, ou s'il ne peut pas être lancé ; dans ces
deux derniers cas, la raison tient lieu de code.

**Le rapport** est en Markdown, en français, pour Obsidian. Sa **première ligne** contient « à regarder » s'il y a un
point à regarder (codes 1 et 2), sinon « conforme » (code 0), avec ou sans majuscules. Le reste de la mise en page est
libre, mais on y trouve : la date ; le commit, et le mot « modifié » si le dépôt l'est ; le système, le processeur, le
nombre de processeurs, le compilateur ; une ligne de tableau par scénario (fichier, verdict, états finaux, durée) ; une
par niveau (threads, meilleur temps, temps médian, gain) ; les dix dernières campagnes de la même série, celle-ci
comprise ; et, avant le premier tableau, la liste de ce qui est **à regarder**, un point par ligne :

- une compilation impossible, avec son code et le nom de ``journal.txt`` ;
- un scénario qui échoue, avec son code et la dernière ligne qu'il a écrite ;
- des états finaux différents de la référence : combien, et la table obtenue, prête à recopier (``table_des_hash``) ;
- un état final qui change avec le nombre de threads ;
- une vitesse qui n'a pas pu être mesurée, un historique ou un fichier de référence illisible, une campagne
  interrompue ;
- aucun scénario de palier trouvé, ou un scénario qui ne laisse aucun état final ;
- un dépôt qui a changé pendant la campagne : on ne sait plus ce qui a été mesuré ;
- un historique qui ne peut pas être écrit, ou une erreur imprévue (code 2 pour celle-ci).

**Un ralentissement** (``comparer``) n'est pas un point à regarder : il ne change ni le code, ni le nombre de points. Il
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
CONSTRUCTION = Path("build") / "campagne"

#: Où vont les campagnes, dans le dépôt, si ``--sortie`` est absent. Git ignore ``runs/``.
SORTIE = Path("runs") / "campagnes"

#: Le scénario chronométré. Un autre scénario ouvrirait une autre série.
SCENARIO_CHRONOMETRE = Path("scenarios") / "vitesse" / "foule.toml"

#: Lancements de chaque niveau. Le meilleur temps est gardé : une perturbation ne fait qu'en ajouter.
TOURS = 5

#: Hausse signalée, en pour cent : la même que pour les benchmarks (ADR-0047).
SEUIL = 10

#: Nombre de campagnes, les premières de la série, dont le meilleur temps sert de référence.
CAMPAGNES_DE_REFERENCE = 3

#: Durée accordée à chaque commande, en secondes, lue à chaque lancement. Elle arrête un programme bloqué ; elle ne
#: juge pas la vitesse.
DELAI = 3600

CODE_CONFORME = 0
CODE_A_REGARDER = 1
CODE_IMPOSSIBLE = 2

#: Limite de ``--threads-par-graine`` dans ``biome-headless``.
_THREADS_MAX = 256

#: Ce qui fait la série d'une mesure : le reste (date, commit, temps) change d'une campagne à l'autre.
_CHAMPS_DE_SERIE = ("processeur", "processeurs", "compilateur", "scenario", "threads")

#: Codes de sortie de ``biome-headless`` (``apps/headless/README.md``), dits en clair dans le rapport.
_SENS_DES_CODES = {
    1: "un critère n'est pas rempli, ou le monde a refusé un événement",
    2: "demande refusée : scénario mal écrit ou dossier déjà pris",
    4: "erreur en cours de route",
}

#: Mise en place de l'historique : sous Windows, un antivirus peut tenir un instant un fichier tout juste écrit. Trois
#: secondes en tout, comme ``biome-headless``. Un nombre d'essais, car ``time.perf_counter`` ne sert qu'à chronométrer.
_ESSAIS = 31
_PAUSE = 0.1

#: Où lire comment installer ce qui manque.
_INSTALLATION = "« Préparer un ordinateur Windows »" if os.name == "nt" else "« Prérequis »"


class ErreurCampagne(Exception):
    """La campagne est impossible : le script sort avec le code 2. Le message dit quoi faire."""


@dataclass(frozen=True)
class Mesure:
    """Une ligne de l'historique : un niveau d'une campagne. Les champs sont les colonnes du CSV, dans cet ordre.

    Les temps sont en millisecondes entières : un tableur en français les lit comme des nombres, ce qu'il ne fait pas
    d'un point décimal.
    """

    date: str  #: ``AAAA-MM-JJ_HHMMSS``, le nom du dossier de la campagne
    commit: str  #: douze premiers chiffres
    modifie: bool  #: écrit ``oui`` ou ``non``
    processeur: str  #: ``platform.processor()``, à défaut ``platform.machine()`` ; jamais le nom de l'ordinateur
    processeurs: int  #: ``os.cpu_count()``, donc processeurs logiques
    compilateur: str  #: ``compilateur``
    scenario: str  #: ``scenario.nom`` du scénario chronométré
    threads: int
    meilleur_ms: int
    median_ms: int


@dataclass(frozen=True)
class Comparaison:
    """Ce que vaut une mesure par rapport à sa série."""

    reference_ms: int | None  #: ``None`` : première campagne de la série
    ecart: float | None  #: en pour cent ; positif, c'est plus lent
    ralentie: bool


def commandes_de_compilation(
    depot: Path, vcpkg: Path, windows: bool, cmake: Sequence[str] = ("cmake",)
) -> list[list[str]]:
    """Les deux commandes qui configurent puis compilent ``biome-headless`` en Release dans ``CONSTRUCTION``.

    Sans preset : CMake choisit lui-même le Visual Studio le plus récent, comme vcpkg, si bien que la même commande
    convient à Visual Studio 2022 et 2026 (fiche « Compiler sous Windows avec Visual Studio 2026 », RC1 et RC2).

    - Configurer : ``--fresh`` (rien ne reste d'un autre compilateur), ``-S <depot>``, ``-B <depot>/build/campagne``,
      ``-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake`` avec des « / »,
      ``-DBIOME_BUILD_TESTS=OFF``, ``-DBIOME_WERROR=OFF`` (un avertissement nouveau d'un compilateur plus récent que
      celui de la CI ne doit pas empêcher de mesurer) ; sous Windows ``-A x64``, ailleurs
      ``-DCMAKE_BUILD_TYPE=Release``.
    - Compiler : ``--build <depot>/build/campagne --config Release --parallel``.

    Chaque option est un élément de la liste, ou deux pour ``-S``, ``-B``, ``-A`` et ``--config``.
    """
    construction = depot / CONSTRUCTION
    return [
        [*cmake, "--fresh", "-S", str(depot), "-B", str(construction),
         f"-DCMAKE_TOOLCHAIN_FILE={vcpkg.as_posix()}/scripts/buildsystems/vcpkg.cmake",
         "-DBIOME_BUILD_TESTS=OFF", "-DBIOME_WERROR=OFF",
         *(["-A", "x64"] if windows else ["-DCMAKE_BUILD_TYPE=Release"])],
        [*cmake, "--build", str(construction), "--config", "Release", "--parallel"],
    ]


def compilateur(construction: Path) -> str:
    """Nom et version du compilateur, « MSVC 19.44.35230.0 » ou « Clang 18.1.3 ».

    Lus dans ``<construction>/CMakeFiles/<version de CMake>/CMakeCXXCompiler.cmake`` (``CMAKE_CXX_COMPILER_ID`` et
    ``CMAKE_CXX_COMPILER_VERSION``) ; « inconnu » si le fichier ou l'une des deux lignes manque.
    """
    for fichier in construction.glob("CMakeFiles/*/CMakeCXXCompiler.cmake"):  # un seul : « --fresh » efface les autres
        texte = fichier.read_text(encoding="utf-8", errors="replace")
        trouves = [re.search(rf'^set\(CMAKE_CXX_COMPILER_{cle} "([^"]+)"\)', texte, re.M) for cle in ("ID", "VERSION")]
        if all(trouves):
            return " ".join(trouve.group(1) for trouve in trouves)
    return "inconnu"


def niveaux(processeurs: int) -> list[int]:
    """Nombres de threads à mesurer, sans doublon, croissants : 1, 2, la moitié des processeurs logiques, tous.

    12 donne ``[1, 2, 6, 12]`` ; 4 donne ``[1, 2, 4]`` ; 2 donne ``[1, 2]`` ; 1 donne ``[1]``. La moitié s'arrondit vers
    le bas : 7 donne ``[1, 2, 3, 7]``. Chaque nombre est ensuite ramené à 256, la limite de ``biome-headless`` : 1024
    donne ``[1, 2, 256]``.
    """
    return sorted({min(nombre, _THREADS_MAX) for nombre in (1, 2, processeurs // 2, processeurs)
                   if 1 <= nombre <= processeurs})


def lire_hash(verdict: str) -> dict[int, str]:
    """Hash final de chaque graine, dans l'ordre d'un ``verdict.toml`` (format figé : ADR-0051)."""
    paires = re.findall(r'^graine = ([0-9]+)\nhash = "(0x[0-9a-f]{16})"$', verdict, re.M)
    return {int(graine): etat for graine, etat in paires}


def lire_references(texte: str, scenario: str) -> dict[int, str] | None:
    """Hash attendus pour ce scénario (son ``nom``), d'après un ``hashes-<système>.toml`` ; ``None`` s'il n'y est pas.

    Le fichier n'emploie que quatre sortes de lignes (``scenarios/README.md``, « États de référence ») : vide,
    commentaire, ``[<nom>]``, ``<graine> = "0x<16 chiffres hexadécimaux minuscules>"``. Python 3.10 ne sait pas lire
    TOML ; toute autre ligne, une graine répétée ou écrite avant toute table, une table répétée : ``ErreurCampagne``,
    avec le numéro de la ligne, même si elle ne concerne pas ce scénario.
    """
    tables: dict[str, dict[int, str]] = {}
    courante: dict[int, str] | None = None
    for numero, ligne in enumerate(texte.split("\n"), start=1):
        if not ligne.strip() or ligne.startswith("#"):
            continue
        if titre := re.fullmatch(r"\[([a-z][a-z0-9_]*)\]", ligne):
            if titre.group(1) in tables:
                raise ErreurCampagne(f"ligne {numero} : la table « {ligne} » y est déjà plus haut")
            courante = tables[titre.group(1)] = {}
        elif paire := re.fullmatch(r'(0|[1-9][0-9]*) = "(0x[0-9a-f]{16})"', ligne):
            if courante is None:
                raise ErreurCampagne(f"ligne {numero} : « {ligne} » vient avant toute table « [nom du scénario] »")
            if int(paire.group(1)) in courante:
                raise ErreurCampagne(f"ligne {numero} : la graine de « {ligne} » est déjà dans cette table")
            courante[int(paire.group(1))] = paire.group(2)
        else:
            raise ErreurCampagne(f"ligne {numero} : « {ligne} » n'est ni « [nom du scénario] », ni une graine et son "
                                 "état final, « 1 = \"0x…\" », avec seize chiffres hexadécimaux minuscules")
    return tables.get(scenario)


def table_des_hash(scenario: str, hashs: dict[int, str]) -> str:
    """Table à recopier dans un fichier de référence : ``[<nom>]``, puis une ligne par graine. ``lire_references`` en
    est l'inverse."""
    return f"[{scenario}]\n" + "".join(f'{graine} = "{etat}"\n' for graine, etat in hashs.items())


def _lire_colonne(champ: dataclasses.Field, valeur: str, numero: int) -> str | int | bool:
    """Une case de l'historique, dans le type de son champ. Strict : ``int`` accepterait « 1_000 » et les blancs."""
    if champ.type in ("str", str):
        return valeur
    if champ.type in ("bool", bool):
        if valeur in ("oui", "non"):
            return valeur == "oui"
        attendu = "« oui » ou « non »"
    else:
        if re.fullmatch(r"[0-9]+", valeur):
            return int(valeur)
        attendu = "un nombre entier"
    raise ErreurCampagne(f"ligne {numero}, colonne « {champ.name} » : « {valeur} » ; il faut {attendu}")


def lire_historique(texte: str) -> list[Mesure]:
    """Mesures d'un ``historique.csv``, dans l'ordre du fichier ; liste vide pour un texte vide.

    Première ligne : les noms des champs de ``Mesure``. Lève ``ErreurCampagne`` si elle est autre, ou si une ligne ne
    se lit pas.
    """
    if not texte:
        return []
    lecteur = csv.reader(io.StringIO(texte, newline=""), strict=True)
    champs = dataclasses.fields(Mesure)
    mesures = []
    try:
        noms = next(lecteur)
        if noms != [champ.name for champ in champs]:
            raise ErreurCampagne(f"ligne 1 : « {','.join(noms)} », au lieu de "
                                 f"« {','.join(champ.name for champ in champs)} »")
        for ligne in lecteur:
            if len(ligne) != len(champs):
                raise ErreurCampagne(f"ligne {lecteur.line_num} : {len(ligne)} colonnes au lieu de {len(champs)}")
            mesures.append(Mesure(*(_lire_colonne(champ, valeur, lecteur.line_num)
                                    for champ, valeur in zip(champs, ligne))))
    except csv.Error as exc:
        raise ErreurCampagne(f"ligne {lecteur.line_num} : guillemets mal placés ({exc})") from exc
    return mesures


def ecrire_historique(mesures: Sequence[Mesure]) -> str:
    """Inverse de ``lire_historique``, ligne de noms comprise (module ``csv``, virgules, LF)."""
    texte = io.StringIO(newline="")
    redacteur = csv.writer(texte, lineterminator="\n")
    redacteur.writerow(champ.name for champ in dataclasses.fields(Mesure))
    for mesure in mesures:
        redacteur.writerow({True: "oui", False: "non"}[valeur] if isinstance(valeur, bool) else valeur
                           for valeur in dataclasses.astuple(mesure))
    return texte.getvalue()


def _meme_serie(une: Mesure, autre: Mesure) -> bool:
    return all(getattr(une, champ) == getattr(autre, champ) for champ in _CHAMPS_DE_SERIE)


def comparer(historique: Sequence[Mesure], mesure: Mesure) -> Comparaison:
    """Compare une mesure aux premières de sa série.

    **Série** : mêmes ``processeur``, ``processeurs``, ``compilateur``, ``scenario`` et ``threads``. **Référence** : le
    plus petit ``meilleur_ms`` des ``CAMPAGNES_DE_REFERENCE`` premières mesures de la série, dépôt modifié mis à part.
    Elle ne bouge plus ensuite : c'est ce qui rend visible une dérive lente. ``ralentie`` : ``meilleur_ms × 100 >
    référence × (100 + SEUIL)``, en entiers.
    """
    serie = [une for une in historique if _meme_serie(une, mesure) and not une.modifie]
    if not serie:
        return Comparaison(None, None, False)
    reference = min(une.meilleur_ms for une in serie[:CAMPAGNES_DE_REFERENCE])
    return Comparaison(
        reference_ms=reference,
        ecart=(mesure.meilleur_ms - reference) * 100 / reference if reference else None,
        ralentie=mesure.meilleur_ms * 100 > reference * (100 + SEUIL))


# --- Lancer et citer --------------------------------------------------------------------------------------------------


@dataclass(frozen=True)
class _Issue:
    """Ce qu'a donné une commande."""

    code: int | None  #: ``None`` : arrêtée par ``DELAI``, ou impossible à lancer
    trop_longue: bool  #: arrêtée par ``DELAI``
    raison: str  #: « code 1 », ou ce qui en tient lieu
    affiche: bytes  #: sortie standard et erreurs mêlées, sauf si la réponse est lue à part
    reponse: bytes  #: sortie standard seule, si elle est lue à part
    duree: float  #: en secondes


def _lancer(commande: Sequence[str], journal: BinaryIO, dossier: Path, lire_reponse: bool = False) -> _Issue:
    """Lance une commande depuis ``dossier`` et attend sa fin. Toutes passent par ici.

    Elle écrit elle-même dans le journal : on peut la suivre pendant qu'elle tourne, et une interruption ne perd rien.
    ``lire_reponse`` met sa sortie standard à part, pour qu'un avertissement de git ne soit pas pris pour une réponse.
    """
    if journal.seek(0, os.SEEK_END):
        journal.seek(-1, os.SEEK_END)
        if journal.read(1) != b"\n":
            journal.write(b"\n")
    journal.write(f"$ {shlex.join(commande)}\n".encode("utf-8", errors="replace"))
    debut = journal.tell()
    reponse = b""
    trop_longue = False
    depart = time.perf_counter()
    try:
        # Sous Linux, avant Python 3.15, attendre avec un délai est une boucle qui regarde toutes les 50 ms : un temps
        # peut être trop long d'autant. Sous Windows, la fin du programme se voit aussitôt.
        fini = subprocess.run(commande, cwd=dossier, stdin=subprocess.DEVNULL,
                              stdout=subprocess.PIPE if lire_reponse else journal,
                              stderr=journal if lire_reponse else subprocess.STDOUT, timeout=DELAI, check=False)
        code, raison, reponse = fini.returncode, f"code {fini.returncode}", fini.stdout or b""
    except subprocess.TimeoutExpired:
        code, trop_longue = None, True
        raison = f"arrêté de force : il tournait encore au bout de {_duree(DELAI)}"
    except OSError as exc:
        code, raison = None, f"programme impossible à lancer ({_raison(exc)}) : {Path(commande[0]).as_posix()}"
    duree = time.perf_counter() - depart
    journal.write(reponse)
    journal.seek(debut)
    return _Issue(code, trop_longue, raison, journal.read(), reponse, duree)


def _raison(exc: OSError) -> str:
    """Une erreur du système en français : Python la donne souvent en anglais."""
    return {errno.ENOENT: "introuvable", errno.EACCES: "accès refusé", errno.EPERM: "accès refusé",
            errno.EEXIST: "ce nom est déjà pris", errno.ENOTDIR: "un fichier est à la place d'un dossier",
            errno.EISDIR: "un dossier est à la place du fichier", errno.EROFS: "disque en lecture seule",
            errno.ENOSPC: "disque plein"}.get(exc.errno or 0, exc.strerror or str(exc))


def _derniere_ligne(affiche: bytes) -> str:
    """La dernière ligne qui n'est pas vide ; aucune : texte vide."""
    lignes = [ligne.strip() for ligne in affiche.decode("utf-8", errors="replace").splitlines() if ligne.strip()]
    return lignes[-1] if lignes else ""


def _lire_texte(chemin: Path) -> str | None:
    """Contenu d'un fichier, ``None`` s'il n'existe pas. ``ErreurCampagne`` s'il ne se lit pas."""
    try:
        texte = chemin.read_text(encoding="utf-8")
    except FileNotFoundError:
        return None
    except UnicodeDecodeError as exc:
        raise ErreurCampagne("il n'est pas enregistré en UTF-8") from exc
    except OSError as exc:
        raise ErreurCampagne(_raison(exc)) from exc
    if texte.startswith("\ufeff"):  # invisible : sans ce message, la première ligne semblerait juste
        raise ErreurCampagne("il commence par une marque d'ordre des octets (BOM), un signe invisible qu'ajoutent "
                             "certains tableurs et éditeurs ; l'enregistrer en « UTF-8 », et non en « UTF-8 avec BOM »")
    return texte


def _compter(nombre: int, singulier: str, pluriel: str) -> str:
    return f"{nombre} {pluriel if nombre > 1 else singulier}"


def _threads(*nombres: int) -> str:
    """« 1 thread », « 1, 2, 6 et 12 threads »."""
    *premiers, dernier = nombres
    debut = f"{', '.join(map(str, premiers))} et " if premiers else ""
    return debut + _compter(dernier, "thread", "threads")


def _duree(secondes: float) -> str:
    if secondes < 1:
        return f"{round(secondes * 1000)} ms"
    if secondes < 60:
        return f"{secondes:.2f} s".replace(".", ",")
    minutes, reste = divmod(round(secondes), 60)
    return f"{minutes} min {reste:02d} s"


def _pour_cent(ecart: float) -> str:
    return f"{round(ecart, 1) + 0:+.1f} %".replace(".", ",").replace("-", "−")  # « + 0 » : jamais « −0,0 »


# --- Étapes -----------------------------------------------------------------------------------------------------------


@dataclass(frozen=True)
class _Etat:
    """Ce que git dit du dépôt à un moment, ``conception/`` mise à part."""

    commit: str
    changes: dict[str, str]  #: fichiers changés ou nouveaux : chemin, empreinte du contenu


@dataclass
class _Campagne:
    """Une campagne en cours. Chaque étape y dépose ce qu'elle a constaté ; où qu'on s'arrête, le rapport en sort."""

    depot: Path
    dossier: Path
    journal: BinaryIO
    programme: list[str]
    processeurs: int
    tours: int
    instant: time.struct_time
    etat: _Etat  #: du dépôt, au début
    derange: bool = False  #: le dépôt n'est plus dans cet état à la fin de la vitesse
    etape: str = ""
    impossible: bool = False  #: compilation, disque ou défaut du script : code 2
    points: list[str] = field(default_factory=list)  #: ce qui est à regarder, un par ligne
    ralentis: list[str] = field(default_factory=list)
    compilateur: str = "inconnu"
    duree_compilation: float | None = None
    scenarios: list[tuple[str, ...]] = field(default_factory=list)  #: lignes du tableau
    tables: list[tuple[str, str]] = field(default_factory=list)  #: fichier du scénario, table obtenue
    mesures: list[tuple[Mesure, Comparaison | None]] = field(default_factory=list)
    passees: list[Mesure] = field(default_factory=list)  #: l'historique, puis cette campagne
    duree: float = 0

    @property
    def modifie(self) -> bool:
        return bool(self.etat.changes) or self.derange

    @property
    def sorties(self) -> Path:
        return self.dossier / "scenarios"

    @property
    def fichier_de_reference(self) -> str:
        return f"scenarios/reference/hashes-{platform.system().lower()}.toml"

    def annoncer(self, etape: str, precision: str = "") -> None:
        self.etape = etape
        _annoncer(etape + precision)

    def lancer(self, commande: Sequence[str]) -> _Issue:
        return _lancer(commande, self.journal, self.depot)

    def sans_dossiers(self, texte: str) -> str:
        """Retire les dossiers de l'ordinateur d'un texte destiné au rapport : ils disent souvent qui s'en sert."""
        dossiers = [self.dossier, self.depot, Path(tempfile.gettempdir()), Path(os.path.expanduser("~"))]
        for dossier in dossiers:
            if len(dossier.parts) > 1:  # jamais « / » ni « C:\ »
                for ecrit in (str(dossier), dossier.as_posix()):
                    texte = re.sub(re.escape(ecrit), "…", texte, flags=re.I if os.name == "nt" else 0)
        return texte

    def citer(self, texte: str) -> str:
        """Un texte venu d'un programme ; entre accents graves, Obsidian n'y voit aucune mise en forme."""
        texte = self.sans_dossiers(texte).replace("`", "'")
        return f"`{texte if len(texte) <= 400 else texte[:400] + '…'}`"

    def dire_l_echec(self, issue: _Issue) -> str:
        """Pourquoi un programme a échoué : son code, ou ce qui en tient lieu, et sa dernière ligne."""
        sens = _SENS_DES_CODES.get(issue.code or 0)
        raison = self.sans_dossiers(issue.raison) + (f" ({sens})" if sens else "")
        if ligne := _derniere_ligne(issue.affiche):
            return f"{raison}. Dernière ligne écrite : {self.citer(ligne)}."
        return f"{raison}." if issue.code is None else f"{raison}. Il n'a rien écrit."


def _annoncer(etape: str) -> None:
    print(f"ETAPE {etape}", flush=True)


def _controler_outils(cmake: Sequence[str]) -> Path:
    """Étape 1, les programmes : rend le dossier de vcpkg."""
    remede = f"L'installer, puis ouvrir un nouveau terminal (README.md, {_INSTALLATION})"
    if shutil.which(cmake[0]) is None:
        raise ErreurCampagne(f"« {cmake[0]} » introuvable. {remede}")
    racine = os.environ.get("VCPKG_ROOT")
    remede_vcpkg = ("Elle doit donner le dossier où vcpkg est installé. La régler, puis ouvrir un nouveau terminal "
                    f"(README.md, {_INSTALLATION})")
    if not racine:
        raise ErreurCampagne(f"la variable d'environnement VCPKG_ROOT est {'absente' if racine is None else 'vide'}. "
                             f"{remede_vcpkg}")
    vcpkg = Path(os.path.abspath(racine))
    if not (vcpkg / "scripts" / "buildsystems" / "vcpkg.cmake").is_file():
        raise ErreurCampagne(f"VCPKG_ROOT vaut « {racine} », où il n'y a pas scripts/buildsystems/vcpkg.cmake. "
                             f"{remede_vcpkg}")
    if shutil.which("git") is None:
        raise ErreurCampagne(f"« git » introuvable. {remede}")
    return vcpkg


def _lire_depot(depot: Path, journal: BinaryIO, dossier: str = "") -> _Etat:
    """Le commit et l'état du dépôt. ``dossier`` : nom de celui de la campagne, qui ne compte pas même si
    ``--sortie`` le met dans le dépôt, là où git le voit."""
    def demander(*arguments: str) -> str:
        issue = _lancer(["git", *arguments], journal, depot, lire_reponse=True)
        if issue.code != 0:
            raise ErreurCampagne(f"git ne lit pas le dépôt « {depot.as_posix()} » ({issue.raison}) : "
                                 f"{_derniere_ligne(issue.affiche) or 'il ne dit pas pourquoi'}. Lancer « git status » "
                                 "dans ce dossier pour en savoir plus")
        return issue.reponse.decode("utf-8", errors="replace")

    commit = demander("rev-parse", "--verify", "HEAD").strip()
    # Deux lettres, une espace, le chemin, entre guillemets s'il contient une espace. Sans « --no-renames », une note
    # sortie de conception/ serait une seule ligne, qui commence par son ancien nom.
    lignes = demander("-c", "core.quotepath=false", "status", "--porcelain", "--no-renames", "--untracked-files=all")
    chemins = [ligne[3:].strip('"') for ligne in lignes.split("\n") if ligne]
    return _Etat(commit, {chemin: _empreinte(depot / chemin) for chemin in chemins
                          if not chemin.startswith("conception/") and not (dossier and f"/{dossier}/" in f"/{chemin}")})


def _empreinte(fichier: Path) -> str:
    try:
        return hashlib.sha256(fichier.read_bytes()).hexdigest()
    except OSError:  # supprimé, ou un dossier
        return ""


def _relire_le_depot(campagne: _Campagne) -> None:
    """Après la vitesse : le dépôt est-il resté comme au début ? Sinon, on ne sait plus quelle version a été mesurée.

    Un fichier changé puis remis comme avant, entre les deux lectures, ne se voit pas.
    """
    avant = campagne.etat
    try:
        apres = _lire_depot(campagne.depot, campagne.journal, campagne.dossier.name)
    except ErreurCampagne as exc:
        constat = f"À la fin de la campagne, {campagne.sans_dossiers(str(exc))}."
    else:
        if apres == avant:
            return
        differences = [f"le commit est maintenant `{apres.commit[:12]}`"] if apres.commit != avant.commit else []
        fichiers = sorted(chemin for chemin in avant.changes.keys() | apres.changes.keys()
                          if avant.changes.get(chemin) != apres.changes.get(chemin))
        if fichiers:
            suite = f" et {len(fichiers) - 3} de plus" if len(fichiers) > 3 else ""
            differences.append(f"{_compter(len(fichiers), 'fichier diffère', 'fichiers diffèrent')} "
                               f"({', '.join(map(campagne.citer, fichiers[:3]))}{suite})")
        constat = f"Le dépôt a changé pendant la campagne : {' ; '.join(differences)}."
    campagne.derange = True
    campagne.mesures = [(dataclasses.replace(mesure, modifie=True), comparaison)
                        for mesure, comparaison in campagne.mesures]
    campagne.points.append(f"{constat} On ne sait plus quelle version a été mesurée. Relancer une campagne, sans "
                           "toucher au dépôt jusqu'à la fin.")


def _compiler(campagne: _Campagne, commandes: Sequence[Sequence[str]]) -> bool:
    """Étape 3. Faux si le programme n'est pas à jour : la campagne s'arrête là."""
    campagne.annoncer("compilation", " (longue la première fois) : ne pas toucher au dépôt jusqu'à la fin de la "
                                     "campagne")
    campagne.duree_compilation = 0
    for nom, commande in zip(("configuration", "compilation"), commandes):
        issue = campagne.lancer(commande)
        campagne.duree_compilation += issue.duree
        if issue.code is not None:
            campagne.compilateur = compilateur(campagne.depot / CONSTRUCTION)
        if issue.code != 0:
            campagne.impossible = True
            suite = " Relancer la campagne : ce qui est déjà compilé est gardé." if issue.trop_longue else ""
            campagne.points.append(
                f"Compilation impossible, à l'étape « {nom} » : {campagne.sans_dossiers(issue.raison)}. Aucun scénario "
                f"n'a été lancé.{suite} Les messages d'erreur sont dans `journal.txt`, à côté de ce rapport.")
            return False
    return True


def _resultat(sorties: Path, connus: Collection[str] = ()) -> tuple[str, bytes] | None:
    """Nom et ``verdict.toml`` du scénario qui vient de finir : le seul dossier que ``connus`` ne cite pas.

    Son nom est celui du scénario : inutile de lire le scénario lui-même, que Python 3.10 ne sait pas lire. Un nom avec
    un point est un dossier provisoire, laissé par un programme arrêté.
    """
    for fichier in sorties.glob("*/verdict.toml"):
        nom = fichier.parent.name
        if nom not in connus and "." not in nom:
            return nom, fichier.read_bytes()
    return None


def _jouer_les_scenarios(campagne: _Campagne) -> None:
    """Étape 4."""
    fichiers = sorted(chemin.relative_to(campagne.depot).as_posix()
                      for chemin in (campagne.depot / "scenarios").glob("p*/*.toml"))
    campagne.annoncer("scénarios des paliers", f" : {len(fichiers)}")
    if not fichiers:
        campagne.points.append("Aucun scénario de palier trouvé (`scenarios/p*/*.toml`) : rien n'a été vérifié. Un "
                               "dossier a été renommé, ou cette copie du dépôt est incomplète.")
    references: str | None = None
    lisible = True
    try:
        references = _lire_texte(campagne.depot / campagne.fichier_de_reference)
        lire_references(references or "", "")  # une faute dans une table vaut pour toutes : la dire une fois
    except ErreurCampagne as exc:
        lisible = False
        campagne.points.append(
            f"Le fichier de référence `{campagne.fichier_de_reference}` ne se lit pas : {exc}. Aucun état final n'a "
            f"été comparé. Pour le rétablir : `git restore {campagne.fichier_de_reference}`.")
    for rang, fichier in enumerate(fichiers, start=1):
        campagne.annoncer(f"scénario {rang} sur {len(fichiers)} : {fichier}")
        connus = {chemin.name for chemin in campagne.sorties.glob("*")}
        issue = campagne.lancer([*campagne.programme, "run", fichier, "--sortie", str(campagne.sorties)])
        resultat = _resultat(campagne.sorties, connus) if issue.code in (0, 1) else None
        if issue.code == 0:
            verdict = "réussi"
        elif issue.code is None:
            verdict = "**sans verdict**"
        else:
            verdict = f"**{ {1: 'échoué', 2: 'refusé'}.get(issue.code, 'en panne') }** ({issue.raison})"
        if issue.code != 0:
            detail = f" Détail : `scenarios/{resultat[0]}/rapport.md`, à côté de ce rapport." if resultat else ""
            campagne.points.append(f"`{fichier}` échoue : {campagne.dire_l_echec(issue)}{detail}")
        etats = "pas obtenus"
        if issue.code in (0, 1):
            etats = _comparer_les_etats(campagne, fichier, resultat, references, lisible)
        campagne.scenarios.append((f"`{fichier}`", verdict, etats, _duree(issue.duree)))


def _comparer_les_etats(campagne: _Campagne, fichier: str, resultat: tuple[str, bytes] | None, references: str | None,
                        lisible: bool) -> str:
    """Compare les états finaux d'un scénario à la référence ; rend ce qu'en dit le tableau."""
    obtenus = lire_hash(resultat[1].decode("utf-8", errors="replace")) if resultat else {}
    if resultat is None or not obtenus:
        campagne.points.append(f"`{fichier}` n'a laissé aucun état final : rien n'a été comparé.")
        return "**aucun**"
    attendus = lire_references(references or "", resultat[0]) if lisible else None
    if attendus == obtenus:
        return f"conformes ({len(obtenus)})"
    campagne.tables.append((fichier, table_des_hash(resultat[0], obtenus)))
    if not lisible:
        return "pas comparés"
    if attendus is None:
        return "sans référence"
    graines = attendus.keys() | obtenus.keys()
    changes = sum(attendus.get(graine) != obtenus.get(graine) for graine in graines)
    precisions = [_compter(len(ecart), *mots) for ecart, mots in (
        (attendus.keys() - obtenus.keys(), ("graine attendue manque", "graines attendues manquent")),
        (obtenus.keys() - attendus.keys(), ("graine est en trop", "graines sont en trop"))) if ecart]
    campagne.points.append(
        f"`{fichier}` : {_compter(changes, 'état final', 'états finaux')} sur {len(graines)} "
        f"{'diffèrent' if changes > 1 else 'diffère'} de la référence"
        f"{' (' + ', '.join(precisions) + ')' if precisions else ''}. La simulation n'est plus la même : c'est une "
        "régression, sauf si la tranche en cours l'a annoncé (`scenarios/README.md`, « États de référence »). La table "
        "obtenue est plus bas.")
    return f"**{changes} sur {len(graines)} {'diffèrent' if changes > 1 else 'diffère'}**"


def _chronometrer(campagne: _Campagne) -> bool:
    """Étape 5. Vrai si les mesures sont bonnes à noter dans l'historique."""
    fichier = SCENARIO_CHRONOMETRE.as_posix()
    nombres = niveaux(campagne.processeurs)
    durees: dict[int, list[float]] = {nombre: [] for nombre in nombres}
    verdicts: dict[int, set[bytes]] = {nombre: set() for nombre in nombres}
    nom = ""
    campagne.annoncer("vitesse", f", avec {_threads(*nombres)} : ne pas se servir de l'ordinateur")
    for tour in range(1, campagne.tours + 1):
        campagne.annoncer(f"vitesse, tour {tour} sur {campagne.tours}")
        for nombre in nombres:
            with tempfile.TemporaryDirectory(prefix="biome-campagne-", ignore_cleanup_errors=True) as sorties:
                issue = campagne.lancer([*campagne.programme, "run", fichier, "--sortie", sorties, "--threads", "1",
                                         "--threads-par-graine", str(nombre)])
                resultat = _resultat(Path(sorties)) if issue.code == 0 else None
            if resultat is None:
                raison = campagne.dire_l_echec(issue) if issue.code != 0 else "il n'a pas laissé de `verdict.toml`."
                campagne.points.append(f"La vitesse n'a pas pu être mesurée : `{fichier}`, avec {_threads(nombre)}, "
                                       f"échoue : {raison} Aucun temps n'est gardé.")
                return False
            nom = resultat[0]
            verdicts[nombre].add(resultat[1])
            durees[nombre].append(issue.duree)
    for nombre in nombres:
        # Au moins 1 ms : le gain divise par ce nombre.
        meilleur, median = (max(1, round(valeur * 1000)) for valeur in
                            (min(durees[nombre]), statistics.median(durees[nombre])))
        campagne.mesures.append((Mesure(
            date=campagne.dossier.name, commit=campagne.etat.commit[:12], modifie=campagne.modifie,
            processeur=_processeur(), processeurs=campagne.processeurs, compilateur=campagne.compilateur, scenario=nom,
            threads=nombre, meilleur_ms=meilleur, median_ms=median), None))
    if len(set().union(*verdicts.values())) == 1:
        return True
    instables = [nombre for nombre in nombres if len(verdicts[nombre]) > 1]
    campagne.points.append(
        (f"L'état final de `{fichier}` change d'un lancement à l'autre, sans rien changer (avec {_threads(*instables)})"
         if instables else f"L'état final de `{fichier}` change avec le nombre de threads")
        + ". Un même calcul doit toujours donner le même résultat : c'est un défaut du programme. Les temps ne "
          "sont pas notés dans l'historique.")
    return False


def _processeur() -> str:
    return platform.processor() or platform.machine()


def _tenir_l_historique(campagne: _Campagne) -> None:
    """Étape 6."""
    campagne.annoncer("historique")
    chemin = campagne.dossier.parent / "historique.csv"
    nouvelles = [mesure for mesure, _ in campagne.mesures]
    try:
        texte = _lire_texte(chemin)
        if texte == "":  # absent, c'est une première campagne ; vide, il a perdu ce qu'il contenait
            raise ErreurCampagne("il est vide, alors qu'une campagne y écrit toujours quelque chose")
        passees = lire_historique(texte or "")
    except ErreurCampagne as exc:
        campagne.points.append(
            f"L'historique des vitesses, `{chemin.name}`, ne se lit pas : {exc}. Il n'a pas été touché, et les temps "
            "de cette campagne n'y sont pas. Le corriger (un tableur l'a peut-être réenregistré), le remplacer par une "
            "copie, ou le renommer : la prochaine campagne en commencera un autre.")
        return
    campagne.mesures = [(mesure, comparer(passees, mesure)) for mesure in nouvelles]
    campagne.passees = [*passees, *nouvelles]
    for mesure, comparaison in campagne.mesures:
        if comparaison is not None and comparaison.ralentie and comparaison.reference_ms is not None:
            ecart = "" if comparaison.ecart is None else f" ({_pour_cent(comparaison.ecart)})"
            campagne.ralentis.append(f"avec {_threads(mesure.threads)}, {_duree(mesure.meilleur_ms / 1000)} au lieu de "
                                     f"{_duree(comparaison.reference_ms / 1000)}{ecart}")
    try:
        _remplacer(chemin, ecrire_historique(campagne.passees).encode("utf-8"), campagne.dossier.name)
    except OSError as exc:
        campagne.points.append(
            f"L'historique des vitesses, `{chemin.name}`, ne peut pas être écrit ({_raison(exc)}) : les temps de cette "
            "campagne n'y sont pas. S'il est ouvert dans un tableur, le fermer, puis relancer.")


def _remplacer(chemin: Path, contenu: bytes, date: str) -> None:
    """Écrit un fichier à côté, puis lui donne le nom de l'ancien.

    Le contenu est forcé sur le disque avant de prendre ce nom : une coupure de courant ne doit pas laisser ce nom à un
    fichier vide. Elle peut en revanche laisser l'ancien fichier, sans cette campagne ; et rien ne garantit, sous
    Windows, que le remplacement lui-même se fasse d'un seul coup.

    ``date`` : celle de la campagne, dans le nom provisoire. Deux campagnes à la fois n'écrivent ainsi jamais dans le
    même fichier provisoire. Cela n'empêche pas la seconde à écrire d'effacer les lignes de la première, si elle a lu
    l'historique avant qu'elles y soient. Le fichier provisoire est effacé même après un refus ou un Ctrl-C ; seul un
    arrêt brutal, ou un refus du système de l'effacer, peut en laisser un.
    """
    provisoire = chemin.with_name(f"{chemin.name}.{date}.tmp")
    try:
        with open(provisoire, "wb") as fichier:
            fichier.write(contenu)
            fichier.flush()
            os.fsync(fichier.fileno())
        for essai in range(1, _ESSAIS + 1):
            try:
                provisoire.replace(chemin)
                return
            except PermissionError:  # seul refus qui peut passer ; un disque plein, lui, ne se vide pas en attendant
                if essai == _ESSAIS:
                    raise
                time.sleep(_PAUSE)
    finally:
        with contextlib.suppress(OSError):
            provisoire.unlink()


# --- Rapport ----------------------------------------------------------------------------------------------------------


def _tableau(titres: Sequence[str], lignes: Sequence[Sequence[str]]) -> list[str]:
    return [f"| {' | '.join(ligne)} |" for ligne in (titres, ["---"] * len(titres), *lignes)] + [""]


def _rediger(campagne: _Campagne) -> str:
    """Le rapport, tel que le contrat le décrit en tête du module."""
    if campagne.points:
        conclusion = f"à regarder ({_compter(len(campagne.points), 'point', 'points')})"
    else:
        conclusion = "conforme, mais ralentie" if campagne.ralentis else "conforme"
    jour, heure = time.strftime("%d/%m/%Y", campagne.instant), time.strftime("%H:%M", campagne.instant)
    lignes = [f"# Campagne du {jour} à {heure} : {conclusion}", ""]
    if campagne.points:
        lignes += ["**À regarder**", "", *(f"- {point}" for point in campagne.points), ""]
    if campagne.ralentis:
        lignes += [f"**Un ralentissement** de plus de {SEUIL} % : {' ; '.join(campagne.ralentis)}. Ce n'est pas un "
                   "échec : un autre programme a pu occuper l'ordinateur. Relancer une campagne avant de conclure "
                   "(`tools/README.md`, « Ralentissement »).", ""]
    if not campagne.points and not campagne.ralentis:
        lignes += ["Rien à regarder.", ""]
    lignes += _rediger_les_conditions(campagne)
    lignes += _rediger_les_scenarios(campagne)
    lignes += _rediger_la_vitesse(campagne)
    lignes += ["## Fichiers", "",
               *(["- `scenarios/` : les résultats complets de chaque scénario."] if campagne.scenarios else []),
               "- `journal.txt` : tout ce que les programmes ont affiché. Ne pas le publier : il contient des noms de "
               "dossiers de cet ordinateur."]
    return "\n".join(lignes) + "\n"


def _rediger_les_conditions(campagne: _Campagne) -> list[str]:
    changes = ""
    if campagne.modifie:
        nombre = _compter(len(campagne.etat.changes), "fichier changé ou nouveau", "fichiers changés ou nouveaux")
        quoi = "pendant la campagne" if campagne.derange else f": {nombre} depuis ce commit"
        changes = f", **modifié** {quoi}. Ces temps ne serviront pas de point de comparaison"
    version = f"{platform.release()} ({platform.version()})" if os.name == "nt" else platform.release()
    compilation = "" if campagne.duree_compilation is None else \
        f", dont {_duree(campagne.duree_compilation)} de compilation"
    return ["## Conditions", "",
            f"- Date : {time.strftime('%d/%m/%Y, %H:%M:%S', campagne.instant)}",
            f"- Commit : `{campagne.etat.commit[:12]}`{changes}",
            f"- Système : {platform.system()} {version}",
            f"- Processeur : {_processeur()}",
            f"- Nombre de processeurs : {campagne.processeurs} (logiques : un cœur compte souvent pour deux)",
            f"- Compilateur : {campagne.compilateur}",
            f"- Durée : {_duree(campagne.duree)}{compilation}", ""]


def _rediger_les_scenarios(campagne: _Campagne) -> list[str]:
    lignes = ["## Scénarios des paliers", ""]
    if not campagne.scenarios:
        return [*lignes, "Aucun scénario lancé.", ""]
    lignes += ["L'état final est un nombre qui résume tout le monde à la fin, un par graine. S'il change d'un seul "
               "chiffre, la simulation n'est plus la même.", ""]
    lignes += _tableau(["Scénario", "Verdict", "États finaux", "Durée"], campagne.scenarios)
    if campagne.tables:
        lignes += ["### États finaux obtenus", "",
                   f"Tables prêtes à recopier dans `{campagne.fichier_de_reference}`. Quand le faire, et quand ne pas "
                   "le faire : `scenarios/README.md`, « États de référence ».", ""]
        for fichier, table in campagne.tables:
            lignes += [f"`{fichier}` :", "", f"```toml\n{table}```", ""]
    return lignes


def _rediger_la_vitesse(campagne: _Campagne) -> list[str]:
    lignes = ["## Vitesse", ""]
    if not campagne.mesures:
        return [*lignes, "Pas mesurée.", ""]
    mesures = [mesure for mesure, _ in campagne.mesures]
    lignes += [f"Scénario `{SCENARIO_CHRONOMETRE.as_posix()}`, {_compter(campagne.tours, 'lancement', 'lancements')} "
               "par ligne. Le gain dit combien de fois on va plus vite qu'avec un seul thread.", ""]
    lignes += _tableau(
        ["Threads", "Meilleur temps", "Temps médian", "Gain", "Écart avec les premières campagnes"],
        [(str(mesure.threads), _duree(mesure.meilleur_ms / 1000), _duree(mesure.median_ms / 1000),
          f"{mesures[0].meilleur_ms / mesure.meilleur_ms:.2f}".replace(".", ","), _dire_l_ecart(comparaison))
         for mesure, comparaison in campagne.mesures])
    if not campagne.passees:
        return lignes
    # Une ligne par campagne, une colonne par nombre de threads : chaque colonne est une série.
    campagnes: dict[str, dict[int, Mesure]] = {}
    for passee in campagne.passees:
        if any(_meme_serie(passee, mesure) for mesure in mesures):
            campagnes.setdefault(passee.date, {})[passee.threads] = passee
    lignes += ["### Dernières campagnes", "",
               "Les dix dernières, même ordinateur et même compilateur. Meilleur temps, par nombre de threads.", ""]
    lignes += _tableau(
        ["Campagne", "Commit", *(_threads(mesure.threads) for mesure in mesures)],
        [(date, _dire_le_commit(next(iter(temps.values()))),
          *(_duree(temps[mesure.threads].meilleur_ms / 1000) if mesure.threads in temps else "—" for mesure in mesures))
         for date, temps in list(campagnes.items())[-10:]])
    return lignes


def _dire_l_ecart(comparaison: Comparaison | None) -> str:
    if comparaison is None:
        return "pas comparé"
    if comparaison.ecart is None:
        return "pas encore de comparaison"
    return f"**{_pour_cent(comparaison.ecart)}**" if comparaison.ralentie else _pour_cent(comparaison.ecart)


def _dire_le_commit(mesure: Mesure) -> str:
    return f"`{mesure.commit}`{' et des changements' if mesure.modifie else ''}"


def mener(
    depot: Path,
    sortie: Path,
    *,
    cmake: Sequence[str] = ("cmake",),
    programme: Sequence[str] | None = None,
    processeurs: int | None = None,
    tours: int = TOURS,
) -> int:
    """Mène une campagne et rend le code de sortie ; étapes et sorties en tête du module.

    Les quatre derniers arguments servent aux tests. ``cmake`` et ``programme`` : débuts de commande ; ``programme``
    vaut par défaut le ``biome-headless`` que la compilation vient de produire (``apps/headless/``, puis ``Release/``
    sous Windows). ``processeurs`` : ``os.cpu_count()`` par défaut.

    Lève ``ErreurCampagne`` pour les contrôles de l'étape 1, pour le dossier de l'étape 2, et si ``rapport.md`` ne peut
    pas être écrit. Une interruption (Ctrl-C) sort de l'étape 1, où il n'y a pas encore de rapport ; ensuite, elle n'en
    sort pas : elle est dite dans le rapport.
    """
    depart = time.perf_counter()
    depot, sortie = Path(os.path.abspath(depot)), Path(os.path.abspath(sortie))
    construction = depot / CONSTRUCTION
    _annoncer("contrôles")
    with tempfile.TemporaryFile(buffering=0) as brouillon:  # le journal n'existe pas encore : rien n'est écrit
        vcpkg = _controler_outils(cmake)
        etat = _lire_depot(depot, brouillon)
        brouillon.seek(0)
        debut_du_journal = brouillon.read()

    instant = time.localtime()
    dossier = sortie / time.strftime("%Y-%m-%d_%H%M%S", instant)
    _annoncer(f"dossier de la campagne : {dossier.as_posix()}")
    try:
        dossier.mkdir(parents=True)
        journal = open(dossier / "journal.txt", "w+b", buffering=0)
    except OSError as exc:
        if isinstance(exc, FileExistsError) and dossier.is_dir():
            raise ErreurCampagne(f"« {dossier.as_posix()} » existe déjà. Attendre une seconde, puis relancer") from exc
        raise ErreurCampagne(f"« {dossier.as_posix()} » ne peut pas être créé ({_raison(exc)}). Choisir un autre "
                             "dossier : python tools/campagne.py --sortie DOSSIER") from exc

    if programme is None:
        programme = [str(construction / "apps" / "headless"
                         / ("Release/biome-headless.exe" if os.name == "nt" else "biome-headless"))]
    campagne = _Campagne(depot, dossier, journal, list(programme), processeurs or os.cpu_count() or 1, tours, instant,
                         etat)
    with journal:
        try:
            journal.write(debut_du_journal)
            if _compiler(campagne, commandes_de_compilation(depot, vcpkg, os.name == "nt", cmake)):
                _jouer_les_scenarios(campagne)
                a_noter = _chronometrer(campagne)
                _relire_le_depot(campagne)
                if a_noter:
                    _tenir_l_historique(campagne)
        except KeyboardInterrupt:
            campagne.points.append(f"Campagne interrompue (Ctrl-C) pendant l'étape « {campagne.etape} ». Cette étape "
                                   "est perdue, et les suivantes n'ont pas eu lieu. Pour tout refaire : "
                                   "`python tools/campagne.py`.")
        except Exception as exc:  # le rapport s'écrit quoi qu'il arrive, disque plein ou défaut de ce script
            campagne.impossible = True
            raison = _raison(exc) if isinstance(exc, OSError) else f"{type(exc).__name__} : {exc}"
            campagne.points.append(f"Campagne arrêtée pendant l'étape « {campagne.etape} » par une erreur imprévue : "
                                   f"{campagne.citer(raison)}. Le détail est à la fin de `journal.txt`.")
            with contextlib.suppress(OSError):
                journal.write(b"\n" + traceback.format_exc().encode("utf-8", errors="replace"))
    campagne.duree = time.perf_counter() - depart

    rapport = dossier / "rapport.md"
    ctrl_c = signal.signal(signal.SIGINT, signal.SIG_IGN)  # un second Ctrl-C, par impatience, coûterait le rapport
    try:
        rapport.write_bytes(_rediger(campagne).encode("utf-8", errors="replace"))
    except OSError as exc:
        raise ErreurCampagne(f"« {rapport.as_posix()} » ne peut pas être écrit ({_raison(exc)})") from exc
    finally:
        signal.signal(signal.SIGINT, ctrl_c)
    print(f"RAPPORT {rapport.as_posix()}", flush=True)
    if campagne.points:
        print(f"ECHEC : {len(campagne.points)} point(s) à regarder", flush=True)
        return CODE_IMPOSSIBLE if campagne.impossible else CODE_A_REGARDER
    print("OK : rien à regarder" + (", mais un ralentissement" if campagne.ralentis else ""), flush=True)
    return CODE_CONFORME


class _Analyseur(argparse.ArgumentParser):
    def error(self, message: str):  # type: ignore[override]
        raise ErreurCampagne(message)


def _lire_arguments(argv: Sequence[str]) -> Path | None:
    """Le dossier de ``--sortie``, s'il est donné."""
    analyseur = _Analyseur(prog="campagne.py", allow_abbrev=False,
                           description="Campagne sur cet ordinateur : compiler, lancer les scénarios de palier, "
                                       "mesurer la vitesse, écrire un rapport (tools/README.md).")
    analyseur.add_argument("--sortie", type=Path, metavar="DOSSIER",
                           help=f"où écrire les campagnes (défaut : {SORTIE.as_posix()}, dans le dépôt)")
    try:
        return analyseur.parse_args(argv).sortie
    except ErreurCampagne as exc:
        raise ErreurCampagne(f"arguments refusés : « {' '.join(argv)} ». "
                             "Emploi : python tools/campagne.py [--sortie DOSSIER]") from exc


def main(argv: Sequence[str] | None = None) -> int:
    """Ligne de commande décrite en tête du module ; le dépôt est celui de ce script. Renvoie le code de sortie."""
    for flux in (sys.stdout, sys.stderr):
        with contextlib.suppress(AttributeError, ValueError, OSError):
            flux.reconfigure(encoding="utf-8", errors="backslashreplace")  # type: ignore[union-attr]
    try:
        depot = Path(__file__).resolve().parents[1]
        sortie = _lire_arguments(sys.argv[1:] if argv is None else list(argv))
        return mener(depot, depot / SORTIE if sortie is None else sortie)
    except ErreurCampagne as exc:
        print(f"ERREUR {exc}", file=sys.stderr, flush=True)
        return CODE_IMPOSSIBLE
    except OSError as exc:
        print(f"ERREUR accès impossible : {exc}", file=sys.stderr, flush=True)
        return CODE_IMPOSSIBLE
    except KeyboardInterrupt:
        print("ERREUR campagne interrompue avant d'avoir commencé : rien n'est écrit", file=sys.stderr, flush=True)
        return CODE_A_REGARDER


if __name__ == "__main__":
    sys.exit(main())
