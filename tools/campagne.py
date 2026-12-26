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
   ``rapport.md``, **écrit quoi qu'il arrive ensuite**, interruption comprise.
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
   octet. Un lancement qui échoue arrête cette étape : aucune mesure n'est gardée.
6. **Historique** : ``<sortie>/historique.csv`` reçoit une ligne par niveau (``Mesure``), seulement si l'étape 5 est
   allée au bout sans rien donner à regarder ; une mesure ralentie est notée comme une autre. Lu avant d'y écrire ;
   illisible, il n'est pas touché.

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
  interrompue.

**Un ralentissement** (``comparer``) n'est pas un point à regarder : il ne change ni le code, ni le nombre de points. Il
est dit avant le premier tableau et, si rien n'est à regarder, dès la première ligne, à côté de « conforme », par un mot
qui commence par « ralenti ».

Un scénario sans table dans le fichier de référence, ou un système sans fichier, n'est pas à regarder : « sans
référence », et la table obtenue est donnée.

**Dépôt modifié** : la campagne a lieu. Est modifié un dépôt où ``git status`` montre autre chose que ``conception/``,
fichiers nouveaux compris. Ses mesures sont notées ainsi, et ne servent jamais de point de comparaison.

**À l'écran** : une ligne ``ETAPE …`` au début de chaque étape, de chaque scénario et de chaque tour ; puis
``RAPPORT <chemin>`` ; puis ``OK …`` (code 0) ou ``ECHEC : <n> point(s) à regarder``. Erreurs : ``ERREUR …``, sur la
sortie d'erreur.

Codes de sortie : 0 rien à regarder ; 1 quelque chose à regarder, interruption comprise, même pendant la compilation ;
2 campagne impossible (arguments, contrôles, compilation, disque).

Bibliothèque standard seulement ; Python 3.10 ou plus. Tout texte est lu et écrit en UTF-8, avec des fins de ligne LF.
"""

from __future__ import annotations

import sys
from collections.abc import Sequence
from dataclasses import dataclass
from pathlib import Path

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
    raise NotImplementedError("campagne (T0.13)")


def compilateur(construction: Path) -> str:
    """Nom et version du compilateur, « MSVC 19.44.35230.0 » ou « Clang 18.1.3 ».

    Lus dans ``<construction>/CMakeFiles/<version de CMake>/CMakeCXXCompiler.cmake`` (``CMAKE_CXX_COMPILER_ID`` et
    ``CMAKE_CXX_COMPILER_VERSION``) ; « inconnu » si le fichier ou l'une des deux lignes manque.
    """
    raise NotImplementedError("campagne (T0.13)")


def niveaux(processeurs: int) -> list[int]:
    """Nombres de threads à mesurer, sans doublon, croissants : 1, 2, la moitié des processeurs logiques, tous.

    12 donne ``[1, 2, 6, 12]`` ; 4 donne ``[1, 2, 4]`` ; 2 donne ``[1, 2]`` ; 1 donne ``[1]``. La moitié s'arrondit vers
    le bas : 7 donne ``[1, 2, 3, 7]``. Chaque nombre est ensuite ramené à 256, la limite de ``biome-headless`` : 1024
    donne ``[1, 2, 256]``.
    """
    raise NotImplementedError("campagne (T0.13)")


def lire_hash(verdict: str) -> dict[int, str]:
    """Hash final de chaque graine, dans l'ordre d'un ``verdict.toml`` (format figé : ADR-0051)."""
    raise NotImplementedError("campagne (T0.13)")


def lire_references(texte: str, scenario: str) -> dict[int, str] | None:
    """Hash attendus pour ce scénario (son ``nom``), d'après un ``hashes-<système>.toml`` ; ``None`` s'il n'y est pas.

    Le fichier n'emploie que quatre sortes de lignes (``scenarios/README.md``, « États de référence ») : vide,
    commentaire, ``[<nom>]``, ``<graine> = "0x<16 chiffres hexadécimaux minuscules>"``. Python 3.10 ne sait pas lire
    TOML ; toute autre ligne, une graine répétée ou écrite avant toute table, une table répétée : ``ErreurCampagne``,
    avec le numéro de la ligne, même si elle ne concerne pas ce scénario.
    """
    raise NotImplementedError("campagne (T0.13)")


def table_des_hash(scenario: str, hashs: dict[int, str]) -> str:
    """Table à recopier dans un fichier de référence : ``[<nom>]``, puis une ligne par graine. ``lire_references`` en
    est l'inverse."""
    raise NotImplementedError("campagne (T0.13)")


def lire_historique(texte: str) -> list[Mesure]:
    """Mesures d'un ``historique.csv``, dans l'ordre du fichier ; liste vide pour un texte vide.

    Première ligne : les noms des champs de ``Mesure``. Lève ``ErreurCampagne`` si elle est autre, ou si une ligne ne
    se lit pas.
    """
    raise NotImplementedError("campagne (T0.13)")


def ecrire_historique(mesures: Sequence[Mesure]) -> str:
    """Inverse de ``lire_historique``, ligne de noms comprise (module ``csv``, virgules, LF)."""
    raise NotImplementedError("campagne (T0.13)")


def comparer(historique: Sequence[Mesure], mesure: Mesure) -> Comparaison:
    """Compare une mesure aux premières de sa série.

    **Série** : mêmes ``processeur``, ``processeurs``, ``compilateur``, ``scenario`` et ``threads``. **Référence** : le
    plus petit ``meilleur_ms`` des ``CAMPAGNES_DE_REFERENCE`` premières mesures de la série, dépôt modifié mis à part.
    Elle ne bouge plus ensuite : c'est ce qui rend visible une dérive lente. ``ralentie`` : ``meilleur_ms × 100 >
    référence × (100 + SEUIL)``, en entiers.
    """
    raise NotImplementedError("campagne (T0.13)")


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

    Lève ``ErreurCampagne`` pour les contrôles de l'étape 1 et pour le dossier de l'étape 2. Une interruption (Ctrl-C)
    n'en sort pas : elle est dite dans le rapport.
    """
    raise NotImplementedError("campagne (T0.13)")


def main(argv: Sequence[str] | None = None) -> int:
    """Ligne de commande décrite en tête du module ; le dépôt est celui de ce script. Renvoie le code de sortie."""
    raise NotImplementedError("campagne (T0.13)")


if __name__ == "__main__":
    sys.exit(main())
