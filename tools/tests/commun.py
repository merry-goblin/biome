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
for _stream in (sys.stdout, sys.stderr):
    try:
        _stream.reconfigure(errors="backslashreplace")  # type: ignore[union-attr]
    except (AttributeError, ValueError):
        pass


def _env(name: str, default: str = "") -> str:
    value = os.environ.get(name, "")
    return value if value else default


#: Racine des sources du dépôt.
ROOT = Path(_env("BIOME_TEST_RACINE", str(Path(__file__).resolve().parents[2]))).resolve()
#: Dossier des scripts testés.
TOOLS_DIRECTORY = ROOT / "tools"
#: Dossier des tests (projets CMake de test et données).
TESTS_DIRECTORY = ROOT / "tools" / "tests"
#: Dossier de travail, sous le dossier de build.
WORK_DIRECTORY = Path(_env("BIOME_TEST_TRAVAIL", str(ROOT / "build" / "tests-outils"))).resolve()

CMAKE = _env("BIOME_TEST_CMAKE", "cmake")
CTEST = _env("BIOME_TEST_CTEST", "ctest")
GIT = _env("BIOME_TEST_GIT", "git")
GENERATOR = _env("BIOME_TEST_GENERATEUR")
PLATFORM = _env("BIOME_TEST_PLATEFORME")
TOOLSET = _env("BIOME_TEST_TOOLSET")
INSTANCE = _env("BIOME_TEST_INSTANCE")
MAKE = _env("BIOME_TEST_MAKE")
CXX = _env("BIOME_TEST_CXX")
CXX_ID = _env("BIOME_TEST_CXX_ID")
CXX_FRONTEND = _env("BIOME_TEST_CXX_FRONTEND")
CONFIGURATION = _env("BIOME_TEST_CONFIGURATION", "Debug")
VCPKG_INSTALLED = _env("BIOME_TEST_VCPKG_INSTALLE")
PREFIXES: list[str] = [p for p in _env("BIOME_TEST_PREFIXES").split(";") if p]
if VCPKG_INSTALLED and VCPKG_INSTALLED not in PREFIXES:
    PREFIXES.insert(0, VCPKG_INSTALLED)
CLANG_FORMAT = _env("BIOME_TEST_CLANG_FORMAT")

#: Graine fixe du projet (ADR-0010) : toutes les entrées générées en dépendent.
SEED = int(_env("BIOME_TEST_GRAINE", "20261209"))
#: Nombre de cas par propriété.
CASE_COUNT = 100

#: Identité des dépôts git de test (aucune adresse personnelle).
GIT_IDENTITY: tuple[str, ...] = (
    "-c", "user.name=garde-fous",
    "-c", "user.email=garde-fous@example.invalid",
)
#: Date fixe des commits de test : les dépôts ne dépendent pas de l'horloge.
FIXED_DATE = "2026-12-09T12:00:00+00:00"


def random_generator() -> random.Random:
    """Générateur pseudo-aléatoire à graine fixe, neuf à chaque appel."""
    return random.Random(SEED)


def is_msvc() -> bool:
    """Le compilateur principal est-il MSVC (ou de syntaxe MSVC) ?"""
    return CXX_ID == "MSVC" or CXX_FRONTEND == "MSVC"


def is_multi_config_generator() -> bool:
    return GENERATOR.startswith("Visual Studio") or GENERATOR in ("Xcode", "Ninja Multi-Config")


# ---------------------------------------------------------------------------
# Import des scripts testés
# ---------------------------------------------------------------------------

def _prepare_import() -> None:
    for directory in (TOOLS_DIRECTORY, TOOLS_DIRECTORY / "hooks"):
        if str(directory) not in sys.path:
            sys.path.insert(0, str(directory))


def import_tool(name: str):
    """Importe ``check_porte2``, ``garde_chemins`` ou ``verifier_style`` depuis les sources."""
    _prepare_import()
    return __import__(name)


def script(name: str) -> Path:
    """Chemin d'un script testé : ``check_porte2``, ``verifier_style`` ou ``hooks/garde_chemins``."""
    return TOOLS_DIRECTORY / f"{name}.py"


# ---------------------------------------------------------------------------
# Processus
# ---------------------------------------------------------------------------

@dataclass
class Result:
    """Résultat d'un processus : code et sorties en octets."""

    code: int
    output_bytes: bytes
    error_bytes: bytes
    command: Sequence[str]

    @property
    def output(self) -> str:
        return self.output_bytes.decode("utf-8", errors="replace")

    @property
    def error_output(self) -> str:
        return self.error_bytes.decode("utf-8", errors="replace")

    @property
    def all_output(self) -> str:
        return self.output + "\n" + self.error_output

    def summary(self, limit: int = 6000) -> str:
        text = f"commande : {list(self.command)}\ncode : {self.code}\n--- sortie ---\n{self.output}\n--- erreur ---\n{self.error_output}"
        return text if len(text) <= limit else text[:limit // 2] + "\n[…]\n" + text[-limit // 2:]


def _empty_git_config() -> Path:
    """Fichier de configuration git global vide : la configuration personnelle n'influe pas sur les tests."""
    path = WORK_DIRECTORY / "gitconfig-vide"
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"")
    return path


def environment(extra: Mapping[str, str] | None = None, removed: Sequence[str] = ()) -> dict[str, str]:
    """Environnement des processus lancés : celui des tests, stabilisé pour git."""
    env = dict(os.environ)
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    env["GIT_CONFIG_NOSYSTEM"] = "1"
    env["GIT_CONFIG_GLOBAL"] = str(_empty_git_config())
    env["GIT_AUTHOR_DATE"] = FIXED_DATE
    env["GIT_COMMITTER_DATE"] = FIXED_DATE
    env["GIT_TERMINAL_PROMPT"] = "0"
    env.pop("RC_PARAMS", None)
    for name in removed:
        env.pop(name, None)
    if extra:
        env.update(extra)
    return env


def execute(command: Sequence[str | os.PathLike[str]], *, cwd: Path | None = None,
            stdin: bytes | None = None, env: Mapping[str, str] | None = None,
            timeout: float = 900) -> Result:
    """Lance un processus et renvoie son code et ses sorties (octets)."""
    args = [str(a) for a in command]
    process = subprocess.run(
        args, cwd=str(cwd) if cwd else None, input=stdin if stdin is not None else b"",
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        env=dict(env) if env is not None else environment(), timeout=timeout, check=False)
    return Result(process.returncode, process.stdout, process.stderr, args)


def run_python(script_path: Path, *args: str, cwd: Path | None = None, stdin: bytes | None = None,
               env: Mapping[str, str] | None = None) -> Result:
    """Lance un script Python avec l'interpréteur des tests, sans écrire de ``__pycache__``."""
    return execute([sys.executable, "-B", str(script_path), *args], cwd=cwd, stdin=stdin, env=env,
                   timeout=300)


# ---------------------------------------------------------------------------
# Dossiers de travail
# ---------------------------------------------------------------------------

def _make_writable(function, path, _info) -> None:  # pragma: no cover - Windows
    os.chmod(path, stat.S_IWRITE)
    function(path)


def remove(directory: Path) -> None:
    """Supprime un dossier, y compris les fichiers en lecture seule (objets git sous Windows)."""
    if not directory.exists():
        return
    if sys.version_info >= (3, 12):
        shutil.rmtree(directory, onexc=_make_writable)
    else:  # pragma: no cover - Python 3.10 et 3.11
        shutil.rmtree(directory, onerror=_make_writable)


def fresh_directory(*parts: str) -> Path:
    """Dossier vide sous le dossier de travail (supprimé s'il existait)."""
    directory = WORK_DIRECTORY.joinpath(*parts)
    remove(directory)
    directory.mkdir(parents=True)
    return directory


def write_files(directory: Path, files: Mapping[str, str | bytes]) -> None:
    """Écrit des fichiers (chemins relatifs, ``/``) ; texte en UTF-8 avec fins de ligne ``\\n``."""
    for relative_path, content in files.items():
        path = directory.joinpath(*relative_path.split("/"))
        path.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, bytes):
            path.write_bytes(content)
        else:
            path.write_bytes(content.encode("utf-8"))


# ---------------------------------------------------------------------------
# Dépôts git de test
# ---------------------------------------------------------------------------

class GitRepository:
    """Dépôt git de test, sous le dossier de travail."""

    def __init__(self, directory: Path, initial_branch: str = "main") -> None:
        self.directory = directory
        self.git("init", "-q", "-b", initial_branch)
        self.git("config", "core.autocrlf", "false")
        self.git("config", "core.quotepath", "true")
        self.git("config", "commit.gpgsign", "false")

    def git(self, *args: str) -> str:
        res = execute([GIT, *GIT_IDENTITY, *args], cwd=self.directory, timeout=120)
        if res.code != 0:
            raise AssertionError("commande git de préparation en échec\n" + res.summary())
        return res.output

    def write_files(self, files: Mapping[str, str | bytes]) -> None:
        write_files(self.directory, files)

    def remove_file(self, relative_path: str) -> None:
        self.directory.joinpath(*relative_path.split("/")).unlink()

    def commit(self, message: str) -> str:
        """Indexe tout l'arbre de travail, committe et renvoie le hash complet."""
        self.git("add", "-A")
        self.git("commit", "-q", "--allow-empty", "-m", message)
        return self.hash("HEAD")

    def hash(self, revision: str) -> str:
        return self.git("rev-parse", "--verify", revision + "^{commit}").strip()

    def switch(self, branch: str, create: bool = False) -> None:
        if create:
            self.git("checkout", "-q", "-b", branch)
        else:
            self.git("checkout", "-q", branch)


# ---------------------------------------------------------------------------
# Projets CMake de test
# ---------------------------------------------------------------------------

def project_source(name: str) -> Path:
    """Dossier d'un projet CMake de test versionné (``tools/tests/projets/<nom>``)."""
    return TESTS_DIRECTORY / "projets" / name


class CMakeProject:
    """Projet CMake de test, configuré et compilé avec les outils de la compilation principale."""

    def __init__(self, source: Path, build: Path) -> None:
        self.source = source
        self.build = build

    def configure(self, definitions: Mapping[str, str] | None = None) -> Result:
        command: list[str] = [CMAKE, "-S", str(self.source), "-B", str(self.build)]
        if GENERATOR:
            command += ["-G", GENERATOR]
        if PLATFORM:
            command += ["-A", PLATFORM]
        if TOOLSET:
            command += ["-T", TOOLSET]
        if INSTANCE:
            command.append(f"-DCMAKE_GENERATOR_INSTANCE={INSTANCE}")
        if MAKE and not GENERATOR.startswith("Visual Studio"):
            command.append(f"-DCMAKE_MAKE_PROGRAM={MAKE}")
        if CXX and not GENERATOR.startswith("Visual Studio"):
            command.append(f"-DCMAKE_CXX_COMPILER={CXX}")
        if not is_multi_config_generator():
            command.append(f"-DCMAKE_BUILD_TYPE={CONFIGURATION}")
        command.append(f"-DBIOME_RACINE={ROOT.as_posix()}")
        if PREFIXES:
            command.append("-DCMAKE_PREFIX_PATH=" + ";".join(Path(p).as_posix() for p in PREFIXES))
        for name, value in (definitions or {}).items():
            command.append(f"-D{name}={value}")
        return execute(command, env=environment(removed=("CMAKE_GENERATOR", "CMAKE_BUILD_TYPE")))

    def compile(self, target: str | None = None) -> Result:
        command = [CMAKE, "--build", str(self.build), "--config", CONFIGURATION]
        if target:
            command += ["--target", target]
        return execute(command)

    def ctest(self, *args: str) -> Result:
        return execute([CTEST, "--test-dir", str(self.build), "-C", CONFIGURATION, *args])

    def cache(self) -> dict[str, tuple[str, str]]:
        """Entrées du cache : nom → (type, valeur)."""
        entries: dict[str, tuple[str, str]] = {}
        text = (self.build / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace")
        for line in text.splitlines():
            if not line or line.startswith(("#", "//")) or "=" not in line or ":" not in line.split("=", 1)[0]:
                continue
            left, value = line.split("=", 1)
            name, type_ = left.split(":", 1)
            entries[name] = (type_, value)
        return entries


# ---------------------------------------------------------------------------
# Blocages d'agents (tools/hooks/garde_chemins.py)
# ---------------------------------------------------------------------------

#: Racine fictive des tables de référence de l'interface E.
FAKE_ROOT = "/depot/biome"
#: La même racine, écrite comme sous Windows.
FAKE_WINDOWS_ROOT = "C:\\depot\\biome"


def hook_stdin(tool, tool_input=None, cwd: str | None = None, **others) -> bytes:
    """Entrée JSON d'un hook PreToolUse, en octets UTF-8 (caractères non ASCII bruts)."""
    data: dict = {"session_id": "essai", "hook_event_name": "PreToolUse", "tool_name": tool}
    if tool_input is not None:
        data["tool_input"] = tool_input
    if cwd is not None:
        data["cwd"] = cwd
    data.update(others)
    return json.dumps(data, ensure_ascii=False).encode("utf-8")


@dataclass
class Call:
    """Résultat d'un appel de ``garde_chemins.main`` dans le processus des tests."""

    code: int
    output: bytes
    error_output: bytes

    @property
    def message(self) -> str:
        return self.error_output.decode("utf-8", errors="replace")


def call_main(module, argv: Sequence[str], hook_stdin: bytes) -> Call:
    """Appelle ``module.main(argv, hook_stdin)`` en capturant les sorties standard et d'erreur (octets)."""
    output, error_output = io.BytesIO(), io.BytesIO()
    old_stdout, old_stderr = sys.stdout, sys.stderr
    new_stdout = io.TextIOWrapper(output, encoding="utf-8", write_through=True)
    new_stderr = io.TextIOWrapper(error_output, encoding="utf-8", write_through=True)
    sys.stdout, sys.stderr = new_stdout, new_stderr
    try:
        code = module.main(list(argv), hook_stdin)
    finally:
        try:
            new_stdout.flush()
            new_stderr.flush()
        finally:
            sys.stdout, sys.stderr = old_stdout, old_stderr
    result = Call(code, output.getvalue(), error_output.getvalue())
    new_stdout.detach()
    new_stderr.detach()
    return result
