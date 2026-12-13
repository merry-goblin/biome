# SPDX-License-Identifier: MIT
"""Outils partagés par les tests des garde-fous (tranche T0.3, section I).

Ce module n'est pas un test (son nom ne commence pas par ``test_``). Il lit
dans l'environnement ce que ``tools/tests/CMakeLists.txt`` transmet (racine des
sources, ``cmake``, générateur, compilateur, configuration, chemins des
paquets, dossier de travail, clang-format, graine) et fournit :

- l'import des scripts testés (``check_porte2``, ``garde_chemins``,
  ``verifier_style``) depuis le dossier des sources ;
- le lancement de processus (octets en entrée et en sortie) ;
- des dépôts git de test, à l'identité neutre et aux dates fixes ;
- la configuration, la compilation et le lancement de projets CMake de test ;
- un générateur pseudo-aléatoire à graine fixe (jamais l'horloge).
"""

from __future__ import annotations

import io
import json
import os
import random
import shutil
import stat
import subprocess
import sys
from collections.abc import Mapping, Sequence
from dataclasses import dataclass
from pathlib import Path

sys.dont_write_bytecode = True

# Les messages d'échec peuvent contenir des caractères hors de la page de code
# de la console (Windows) : on les échappe au lieu de planter.
for _flux in (sys.stdout, sys.stderr):
    try:
        _flux.reconfigure(errors="backslashreplace")  # type: ignore[union-attr]
    except (AttributeError, ValueError):
        pass


def _env(nom: str, defaut: str = "") -> str:
    valeur = os.environ.get(nom, "")
    return valeur if valeur else defaut


#: Racine des sources du dépôt.
RACINE = Path(_env("BIOME_TEST_RACINE", str(Path(__file__).resolve().parents[2]))).resolve()
#: Dossier des scripts testés.
DOSSIER_OUTILS = RACINE / "tools"
#: Dossier des tests (projets CMake de test et données).
DOSSIER_TESTS = RACINE / "tools" / "tests"
#: Dossier de travail, sous le dossier de build.
TRAVAIL = Path(_env("BIOME_TEST_TRAVAIL", str(RACINE / "build" / "tests-outils"))).resolve()

CMAKE = _env("BIOME_TEST_CMAKE", "cmake")
CTEST = _env("BIOME_TEST_CTEST", "ctest")
GIT = _env("BIOME_TEST_GIT", "git")
GENERATEUR = _env("BIOME_TEST_GENERATEUR")
PLATEFORME = _env("BIOME_TEST_PLATEFORME")
TOOLSET = _env("BIOME_TEST_TOOLSET")
INSTANCE = _env("BIOME_TEST_INSTANCE")
MAKE = _env("BIOME_TEST_MAKE")
CXX = _env("BIOME_TEST_CXX")
CXX_ID = _env("BIOME_TEST_CXX_ID")
CXX_FRONTEND = _env("BIOME_TEST_CXX_FRONTEND")
CONFIGURATION = _env("BIOME_TEST_CONFIGURATION", "Debug")
VCPKG_INSTALLE = _env("BIOME_TEST_VCPKG_INSTALLE")
PREFIXES: list[str] = [p for p in _env("BIOME_TEST_PREFIXES").split(";") if p]
if VCPKG_INSTALLE and VCPKG_INSTALLE not in PREFIXES:
    PREFIXES.insert(0, VCPKG_INSTALLE)
CLANG_FORMAT = _env("BIOME_TEST_CLANG_FORMAT")

#: Graine fixe du projet (ADR-0010) : toutes les entrées générées en dépendent.
GRAINE = int(_env("BIOME_TEST_GRAINE", "20261209"))
#: Nombre de cas par propriété.
NB_CAS = 100

#: Identité des dépôts git de test (aucune adresse personnelle).
IDENTITE_GIT: tuple[str, ...] = (
    "-c", "user.name=garde-fous",
    "-c", "user.email=garde-fous@example.invalid",
)
#: Date fixe des commits de test : les dépôts ne dépendent pas de l'horloge.
DATE_FIXE = "2026-12-09T12:00:00+00:00"


def generateur() -> random.Random:
    """Générateur pseudo-aléatoire à graine fixe, neuf à chaque appel."""
    return random.Random(GRAINE)


def est_msvc() -> bool:
    """Le compilateur principal est-il MSVC (ou de syntaxe MSVC) ?"""
    return CXX_ID == "MSVC" or CXX_FRONTEND == "MSVC"


def generateur_multi_config() -> bool:
    return GENERATEUR.startswith("Visual Studio") or GENERATEUR in ("Xcode", "Ninja Multi-Config")


# ---------------------------------------------------------------------------
# Import des scripts testés
# ---------------------------------------------------------------------------

def _preparer_import() -> None:
    for dossier in (DOSSIER_OUTILS, DOSSIER_OUTILS / "hooks"):
        if str(dossier) not in sys.path:
            sys.path.insert(0, str(dossier))


def importer(nom: str):
    """Importe ``check_porte2``, ``garde_chemins`` ou ``verifier_style`` depuis les sources."""
    _preparer_import()
    return __import__(nom)


def script(nom: str) -> Path:
    """Chemin d'un script testé : ``check_porte2``, ``verifier_style`` ou ``hooks/garde_chemins``."""
    return DOSSIER_OUTILS / f"{nom}.py"


# ---------------------------------------------------------------------------
# Processus
# ---------------------------------------------------------------------------

@dataclass
class Resultat:
    """Résultat d'un processus : code et sorties en octets."""

    code: int
    sortie_octets: bytes
    erreur_octets: bytes
    commande: Sequence[str]

    @property
    def sortie(self) -> str:
        return self.sortie_octets.decode("utf-8", errors="replace")

    @property
    def erreur(self) -> str:
        return self.erreur_octets.decode("utf-8", errors="replace")

    @property
    def tout(self) -> str:
        return self.sortie + "\n" + self.erreur

    def resume(self, limite: int = 6000) -> str:
        texte = f"commande : {list(self.commande)}\ncode : {self.code}\n--- sortie ---\n{self.sortie}\n--- erreur ---\n{self.erreur}"
        return texte if len(texte) <= limite else texte[:limite // 2] + "\n[…]\n" + texte[-limite // 2:]


def _config_git_vide() -> Path:
    """Fichier de configuration git global vide : la configuration personnelle n'influe pas sur les tests."""
    chemin = TRAVAIL / "gitconfig-vide"
    if not chemin.exists():
        chemin.parent.mkdir(parents=True, exist_ok=True)
        chemin.write_bytes(b"")
    return chemin


def environnement(supplement: Mapping[str, str] | None = None, retirer: Sequence[str] = ()) -> dict[str, str]:
    """Environnement des processus lancés : celui des tests, stabilisé pour git."""
    env = dict(os.environ)
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    env["GIT_CONFIG_NOSYSTEM"] = "1"
    env["GIT_CONFIG_GLOBAL"] = str(_config_git_vide())
    env["GIT_AUTHOR_DATE"] = DATE_FIXE
    env["GIT_COMMITTER_DATE"] = DATE_FIXE
    env["GIT_TERMINAL_PROMPT"] = "0"
    env.pop("RC_PARAMS", None)
    for nom in retirer:
        env.pop(nom, None)
    if supplement:
        env.update(supplement)
    return env


def executer(commande: Sequence[str | os.PathLike[str]], *, cwd: Path | None = None,
             entree: bytes | None = None, env: Mapping[str, str] | None = None,
             delai: float = 900) -> Resultat:
    """Lance un processus et renvoie son code et ses sorties (octets)."""
    args = [str(a) for a in commande]
    proc = subprocess.run(
        args, cwd=str(cwd) if cwd else None, input=entree if entree is not None else b"",
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        env=dict(env) if env is not None else environnement(), timeout=delai, check=False)
    return Resultat(proc.returncode, proc.stdout, proc.stderr, args)


def lancer_python(script_py: Path, *args: str, cwd: Path | None = None, entree: bytes | None = None,
                  env: Mapping[str, str] | None = None) -> Resultat:
    """Lance un script Python avec l'interpréteur des tests, sans écrire de ``__pycache__``."""
    return executer([sys.executable, "-B", str(script_py), *args], cwd=cwd, entree=entree, env=env,
                    delai=300)


# ---------------------------------------------------------------------------
# Dossiers de travail
# ---------------------------------------------------------------------------

def _rendre_inscriptible(fonction, chemin, _info) -> None:  # pragma: no cover - Windows
    os.chmod(chemin, stat.S_IWRITE)
    fonction(chemin)


def supprimer(dossier: Path) -> None:
    """Supprime un dossier, y compris les fichiers en lecture seule (objets git sous Windows)."""
    if not dossier.exists():
        return
    if sys.version_info >= (3, 12):
        shutil.rmtree(dossier, onexc=_rendre_inscriptible)
    else:  # pragma: no cover - Python 3.10 et 3.11
        shutil.rmtree(dossier, onerror=_rendre_inscriptible)


def dossier_neuf(*parties: str) -> Path:
    """Dossier vide sous le dossier de travail (supprimé s'il existait)."""
    dossier = TRAVAIL.joinpath(*parties)
    supprimer(dossier)
    dossier.mkdir(parents=True)
    return dossier


def ecrire(dossier: Path, fichiers: Mapping[str, str | bytes]) -> None:
    """Écrit des fichiers (chemins relatifs, ``/``) ; texte en UTF-8 avec fins de ligne ``\\n``."""
    for relatif, contenu in fichiers.items():
        chemin = dossier.joinpath(*relatif.split("/"))
        chemin.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(contenu, bytes):
            chemin.write_bytes(contenu)
        else:
            chemin.write_bytes(contenu.encode("utf-8"))


# ---------------------------------------------------------------------------
# Dépôts git de test
# ---------------------------------------------------------------------------

class DepotGit:
    """Dépôt git de test, sous le dossier de travail."""

    def __init__(self, dossier: Path, branche_initiale: str = "main") -> None:
        self.dossier = dossier
        self.git("init", "-q", "-b", branche_initiale)
        self.git("config", "core.autocrlf", "false")
        self.git("config", "core.quotepath", "true")
        self.git("config", "commit.gpgsign", "false")

    def git(self, *args: str) -> str:
        res = executer([GIT, *IDENTITE_GIT, *args], cwd=self.dossier, delai=120)
        if res.code != 0:
            raise AssertionError("commande git de préparation en échec\n" + res.resume())
        return res.sortie

    def ecrire(self, fichiers: Mapping[str, str | bytes]) -> None:
        ecrire(self.dossier, fichiers)

    def supprimer_fichier(self, relatif: str) -> None:
        self.dossier.joinpath(*relatif.split("/")).unlink()

    def commit(self, message: str) -> str:
        """Indexe tout l'arbre de travail, committe et renvoie le hash complet."""
        self.git("add", "-A")
        self.git("commit", "-q", "--allow-empty", "-m", message)
        return self.hash("HEAD")

    def hash(self, revision: str) -> str:
        return self.git("rev-parse", "--verify", revision + "^{commit}").strip()

    def basculer(self, branche: str, creer: bool = False) -> None:
        if creer:
            self.git("checkout", "-q", "-b", branche)
        else:
            self.git("checkout", "-q", branche)


# ---------------------------------------------------------------------------
# Projets CMake de test
# ---------------------------------------------------------------------------

def projet_source(nom: str) -> Path:
    """Dossier d'un projet CMake de test versionné (``tools/tests/projets/<nom>``)."""
    return DOSSIER_TESTS / "projets" / nom


class ProjetCMake:
    """Projet CMake de test, configuré et compilé avec les outils de la compilation principale."""

    def __init__(self, source: Path, build: Path) -> None:
        self.source = source
        self.build = build

    def configurer(self, definitions: Mapping[str, str] | None = None) -> Resultat:
        commande: list[str] = [CMAKE, "-S", str(self.source), "-B", str(self.build)]
        if GENERATEUR:
            commande += ["-G", GENERATEUR]
        if PLATEFORME:
            commande += ["-A", PLATEFORME]
        if TOOLSET:
            commande += ["-T", TOOLSET]
        if INSTANCE:
            commande.append(f"-DCMAKE_GENERATOR_INSTANCE={INSTANCE}")
        if MAKE and not GENERATEUR.startswith("Visual Studio"):
            commande.append(f"-DCMAKE_MAKE_PROGRAM={MAKE}")
        if CXX and not GENERATEUR.startswith("Visual Studio"):
            commande.append(f"-DCMAKE_CXX_COMPILER={CXX}")
        if not generateur_multi_config():
            commande.append(f"-DCMAKE_BUILD_TYPE={CONFIGURATION}")
        commande.append(f"-DBIOME_RACINE={RACINE.as_posix()}")
        if PREFIXES:
            commande.append("-DCMAKE_PREFIX_PATH=" + ";".join(Path(p).as_posix() for p in PREFIXES))
        for nom, valeur in (definitions or {}).items():
            commande.append(f"-D{nom}={valeur}")
        return executer(commande, env=environnement(retirer=("CMAKE_GENERATOR", "CMAKE_BUILD_TYPE")))

    def compiler(self, cible: str | None = None) -> Resultat:
        commande = [CMAKE, "--build", str(self.build), "--config", CONFIGURATION]
        if cible:
            commande += ["--target", cible]
        return executer(commande)

    def ctest(self, *args: str) -> Resultat:
        return executer([CTEST, "--test-dir", str(self.build), "-C", CONFIGURATION, *args])

    def cache(self) -> dict[str, tuple[str, str]]:
        """Entrées du cache : nom → (type, valeur)."""
        entrees: dict[str, tuple[str, str]] = {}
        texte = (self.build / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace")
        for ligne in texte.splitlines():
            if not ligne or ligne.startswith(("#", "//")) or "=" not in ligne or ":" not in ligne.split("=", 1)[0]:
                continue
            gauche, valeur = ligne.split("=", 1)
            nom, type_ = gauche.split(":", 1)
            entrees[nom] = (type_, valeur)
        return entrees


# ---------------------------------------------------------------------------
# Blocages d'agents (tools/hooks/garde_chemins.py)
# ---------------------------------------------------------------------------

#: Racine fictive des tables de référence de l'interface E.
RACINE_FICTIVE = "/depot/biome"
#: La même racine, écrite comme sous Windows.
RACINE_FICTIVE_WINDOWS = "C:\\depot\\biome"


def entree_hook(outil, entree_outil=None, cwd: str | None = None, **autres) -> bytes:
    """Entrée JSON d'un hook PreToolUse, en octets UTF-8 (caractères non ASCII bruts)."""
    objet: dict = {"session_id": "essai", "hook_event_name": "PreToolUse", "tool_name": outil}
    if entree_outil is not None:
        objet["tool_input"] = entree_outil
    if cwd is not None:
        objet["cwd"] = cwd
    objet.update(autres)
    return json.dumps(objet, ensure_ascii=False).encode("utf-8")


@dataclass
class Appel:
    """Résultat d'un appel de ``garde_chemins.main`` dans le processus des tests."""

    code: int
    sortie: bytes
    erreur: bytes

    @property
    def message(self) -> str:
        return self.erreur.decode("utf-8", errors="replace")


def appeler_main(module, argv: Sequence[str], entree: bytes) -> Appel:
    """Appelle ``module.main(argv, entree)`` en capturant les sorties standard et d'erreur (octets)."""
    sortie, erreur = io.BytesIO(), io.BytesIO()
    ancien_out, ancien_err = sys.stdout, sys.stderr
    nouveau_out = io.TextIOWrapper(sortie, encoding="utf-8", write_through=True)
    nouveau_err = io.TextIOWrapper(erreur, encoding="utf-8", write_through=True)
    sys.stdout, sys.stderr = nouveau_out, nouveau_err
    try:
        code = module.main(list(argv), entree)
    finally:
        try:
            nouveau_out.flush()
            nouveau_err.flush()
        finally:
            sys.stdout, sys.stderr = ancien_out, ancien_err
    resultat = Appel(code, sortie.getvalue(), erreur.getvalue())
    nouveau_out.detach()
    nouveau_err.detach()
    return resultat
