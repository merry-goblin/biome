# SPDX-License-Identifier: MIT
"""Blocage des chemins interdits aux agents : hook « PreToolUse » de Claude Code (T0.3).

Ligne de commande ::

    python tools/hooks/garde_chemins.py --role {implementeur,redacteur-tests} [--racine DOSSIER]

Entrée standard : un objet JSON, encodé en UTF-8, qui décrit l'appel d'outil,
au moins ``{"tool_name": <chaîne>, "tool_input": <objet>}``, et ``"cwd":
<chaîne>`` (dossier courant de l'agent, traité comme facultatif). Format
confirmé par ``conception/08 Références/Hooks de Claude Code.md`` ; les autres
champs fournis par Claude Code (``session_id``, ``hook_event_name``,
``agent_type``…) sont sans effet.

Codes de sortie : 0 l'appel est autorisé, rien n'est écrit ; 2 l'appel est
refusé. Le script sort avec 2 dans **tous** ses cas d'erreur (entrée, rôle ou
arguments invalides, échec de l'import de ``check_porte2``, exception
imprévue) : pour Claude Code, tout autre code non nul laisse passer l'appel.
En cas de refus, une ligne commençant par ``BLOQUE`` est écrite en UTF-8 sur
la sortie d'erreur ; elle cite le rôle, l'outil et le chemin (ou le jeton de
commande) en cause. Rien n'est jamais écrit sur la sortie standard.

L'entrée est lue en octets et décodée en UTF-8 strict, la sortie d'erreur
écrite en octets UTF-8, quels que soient la plateforme et les réglages
d'encodage de Python.

Le cas où ce script ne démarre pas (Python introuvable) est couvert par
``onFailure: block`` dans l'en-tête de l'agent (Claude Code 2.1.295 ou plus).

Le traitement est purement textuel (aucun accès au disque, aucun appel à git)
et identique sur toutes les plateformes : un chemin Windows est compris sous
Linux et inversement, sans tenir compte de la casse.

Contrat complet : ``conception/07 Tranches/T0.3 - Garde-fous.md``, section 1,
interface E et section J. Bibliothèque standard seulement ; Python 3.10 ou plus.
"""

from __future__ import annotations

import sys
from collections.abc import Mapping, Sequence
from dataclasses import dataclass
from pathlib import Path
from types import ModuleType
from typing import Any

# Le périmètre gelé n'est défini qu'à un endroit : tools/check_porte2.py.
# L'import est protégé : s'il échoue, le module se charge quand même et
# ``main`` refuse tout appel (code 2), au lieu d'un code 1 qui laisserait
# passer l'appel.
_DOSSIER_OUTILS = Path(__file__).resolve().parent.parent
if str(_DOSSIER_OUTILS) not in sys.path:
    sys.path.insert(0, str(_DOSSIER_OUTILS))

check_porte2: ModuleType | None
_ERREUR_IMPORT: Exception | None
try:
    import check_porte2  # noqa: E402
    _ERREUR_IMPORT = None
except Exception as _exc:  # noqa: BLE001 - refus par défaut
    check_porte2 = None
    _ERREUR_IMPORT = _exc

#: Rôles reconnus (nom des définitions d'agents dans ``.claude/agents/``).
ROLES: tuple[str, ...] = ("implementeur", "redacteur-tests")

#: Sources privées des briques et des applications, illisibles pour le
#: rédacteur de tests (même syntaxe que ``check_porte2.MOTIFS_PROTEGES``).
MOTIFS_SOURCES: tuple[str, ...] = ("libs/*/src/**", "apps/*/src/**")

#: Outils d'écriture et nom du champ de ``tool_input`` qui porte le chemin.
#: MultiEdit n'existe plus dans Claude Code ; il reste traité comme Edit par
#: prudence, sans critère d'acceptation qui le vise.
OUTILS_ECRITURE: Mapping[str, str] = {
    "Write": "file_path",
    "Edit": "file_path",
    "MultiEdit": "file_path",
    "NotebookEdit": "notebook_path",
}

#: Outils qui exécutent une commande portée par le champ ``command`` :
#: même traitement pour tous.
OUTILS_COMMANDE: tuple[str, ...] = ("Bash", "PowerShell")

#: Outils toujours refusés aux deux rôles, quelle que soit leur entrée
#: (Monitor : champ de commande non documenté).
OUTILS_REFUSES: tuple[str, ...] = ("Monitor",)

#: Noms de fichiers protégés qui font examiner un jeton de commande même
#: sans séparateur de dossier (comparaison insensible à la casse, sur la fin
#: du jeton).
NOMS_EXAMINES: tuple[str, ...] = (
    "CMakeLists.txt",
    "CMakePresets.json",
    "vcpkg.json",
    "vcpkg-configuration.json",
    ".clang-format",
    ".clang-tidy",
    ".cmake",
)

#: Interpréteurs dont l'argument suivant (le script lancé) n'est pas examiné.
INTERPRETEURS: tuple[str, ...] = ("python", "python3", "py")

CODE_AUTORISE = 0
CODE_REFUSE = 2


@dataclass(frozen=True)
class Decision:
    """Décision du blocage pour un appel d'outil.

    ``message`` est vide si l'appel est autorisé ; sinon c'est une seule
    ligne qui commence par ``BLOQUE``.
    """

    autorise: bool
    message: str = ""


def racine_par_defaut() -> str:
    """Racine du dépôt déduite de l'emplacement du script (deux dossiers au-dessus)."""
    raise NotImplementedError("T0.3 : à implémenter")


def chemin_dans_depot(chemin: str, racine: str, cwd: str | None = None) -> str | None:
    """Ramène un chemin à un chemin relatif à la racine du dépôt, normalisé.

    - Chemin absolu (``/…``, ``X:\\…``, ``X:/…`` ou ``\\\\serveur\\…``) : s'il
      commence par la racine (comparaison insensible à la casse, ``\\`` et
      ``/`` équivalents), renvoie la suite ; sinon ``None``.
    - Chemin relatif : résolu par rapport à ``cwd`` s'il est donné (``cwd``
      absolu, lui-même ramené à la racine ; hors du dépôt, le chemin l'est
      aussi), sinon par rapport à la racine.
    - Le résultat est normalisé par ``check_porte2.normaliser_chemin`` ; s'il
      sort de la racine (commence par ``..``), renvoie ``None``. La racine
      elle-même donne ``""``.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def jetons_de_chemin(commande: str) -> list[str]:
    """Jetons d'une commande shell qui sont examinés comme des chemins, dans l'ordre.

    1. La commande est découpée aux blancs et aux caractères
       ``; | & < > ( ) ` ' " =`` (le ``\\`` n'est pas un séparateur).
    2. Le jeton qui suit immédiatement un interpréteur de ``INTERPRETEURS``
       (nom de base sans ``.exe``, casse ignorée) n'est pas examiné.
    3. Un jeton est examiné s'il contient ``/`` ou ``\\``, ou s'il se termine
       par l'un des ``NOMS_EXAMINES`` (casse ignorée).

    Même découpage pour Bash et PowerShell.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def est_source(chemin: str) -> bool:
    """Indique si un chemin relatif à la racine est dans des sources privées.

    Vrai si le chemin correspond à un motif de ``MOTIFS_SOURCES`` (casse
    ignorée), y compris le dossier ``src`` lui-même.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def est_ancetre_de_sources(chemin: str) -> bool:
    """Indique si un dossier relatif à la racine contient, par motif, des sources privées.

    Vrai pour ``""`` (la racine), ``libs``, ``apps``, ``libs/<x>`` et
    ``apps/<x>`` (casse ignorée) ; faux sinon.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def decider(role: str, entree: Any, racine: str) -> Decision:
    """Décide si l'appel d'outil décrit par ``entree`` est autorisé pour ``role``.

    Règles (``p`` désigne le chemin ramené par ``chemin_dans_depot`` ; un
    chemin hors du dépôt est toujours autorisé) :

    implementeur
      - outils de ``OUTILS_ECRITURE`` (Write, Edit, NotebookEdit ; MultiEdit
        par prudence) : refus si ``check_porte2.est_protege(p, ignorer_casse=True)`` ;
      - outils de ``OUTILS_COMMANDE`` (Bash, PowerShell) : refus si un jeton
        de ``jetons_de_chemin`` désigne un chemin protégé ;
      - outils de ``OUTILS_REFUSES`` (Monitor) : refus ;
      - tout autre outil : autorisé.

    redacteur-tests
      - Read et outils de ``OUTILS_ECRITURE`` : refus si ``est_source(p)`` ;
      - Grep : chemin ``path`` de ``tool_input``, à défaut ``cwd`` de
        l'entrée, à défaut la racine ; refus si ``est_source(p)`` ou
        ``est_ancetre_de_sources(p)`` ;
      - outils de ``OUTILS_COMMANDE`` : refus si un jeton désigne un chemin
        ``q`` avec ``est_source(q)`` ou ``est_ancetre_de_sources(q)`` ;
      - outils de ``OUTILS_REFUSES`` : refus ;
      - tout autre outil (Glob…) : autorisé.

    Entrée illisible (pas un objet, ``tool_name`` absent ou non textuel,
    ``tool_input`` absent ou qui n'est pas un objet, champ de chemin ou
    ``command`` absent ou non textuel pour un outil concerné, le ``path`` de
    Grep étant facultatif) ou rôle hors de ``ROLES`` : refus. Les clés
    inconnues et l'ordre des clés sont sans effet. Ne lit pas le disque et
    ne lève jamais : toute valeur JSON donne une ``Decision``.
    """
    raise NotImplementedError("T0.3 : à implémenter")


def main(argv: Sequence[str] | None = None, entree: bytes | None = None) -> int:
    """Point d'entrée : lit l'entrée, décide, renvoie 0 ou 2. Ne lève jamais.

    Options : ``--role`` (obligatoire), ``--racine`` (défaut :
    ``racine_par_defaut()``) ; aucune option d'aide (``-h`` et ``--help``
    sont des options inconnues). ``entree`` : octets qui remplacent l'entrée
    standard (tests) ; sinon ``sys.stdin.buffer`` est lu en entier.

    Refus (message ``BLOQUE`` sur la sortie d'erreur, code 2) : arguments
    invalides ou inconnus, rôle inconnu, entrée qui n'est pas de l'UTF-8
    valide ou pas du JSON, échec de l'import de ``check_porte2``
    (``_ERREUR_IMPORT``), décision de refus, et toute exception imprévue,
    rattrapée ici. Le message est écrit en octets UTF-8 sur
    ``sys.stderr.buffer`` si ce tampon existe, sinon en texte sur
    ``sys.stderr``. Rien n'est écrit sur la sortie standard.
    """
    raise NotImplementedError("T0.3 : à implémenter")


if __name__ == "__main__":
    # Dernier filet : même ici, aucune sortie avec un code autre que 0 ou 2.
    try:
        _code = main()
    except BaseException:  # noqa: BLE001 - refus par défaut
        _code = CODE_REFUSE
        try:
            sys.stderr.buffer.write("BLOQUE [?] ? - : erreur interne du blocage\n".encode("utf-8"))
            sys.stderr.buffer.flush()
        except BaseException:  # noqa: BLE001
            pass
    sys.exit(_code if _code in (CODE_AUTORISE, CODE_REFUSE) else CODE_REFUSE)
