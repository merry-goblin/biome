# SPDX-License-Identifier: MIT
"""Le visualiseur reste facultatif : dépendances, recette copiée, CI (T1.2, interface E, critère C13).

Trois fonctions rendent la liste des manquements de ``vcpkg.json``, de la recette
``cmake/vcpkg-ports/imgui/vcpkg.json`` et de ``.github/workflows/ci.yml``. Elles sont appliquées aux
fichiers du dépôt de travail, et contrôlées sur des exemples conformes et sur des variantes
fautives. Le workflow est lu en texte, avec le découpage des modules ``test_ci``,
``test_ci_windows`` et ``test_ci_conditions``, inchangés.
"""

from __future__ import annotations

import copy
import json
import re
import unittest

import common
import test_ci
import test_ci_conditions
import test_ci_windows

CI_PATH = common.ROOT / ".github" / "workflows" / "ci.yml"
PORTS_DIRECTORY = common.ROOT / "cmake" / "vcpkg-ports"

#: Paquets que seul le visualiseur emploie.
VIEWER_PACKAGES = {"sdl3", "imgui", "implot"}
FEATURE = "viewer"
#: Le visualiseur est-il demandé, pour chaque preset de la matrice du job linux ?
LINUX_PRESETS = {"asan": "OFF", "tsan": "OFF", "release": "ON"}
WINDOWS_PRESETS = ("win-release", "win-debug")
#: Carte graphique logicielle : sans elle, le test de la mire échoue (T1.3). Son ordre parmi les étapes n'est donc pas
#: contrôlé ici : installée après les tests, elle donnerait un échec, pas un « Skipped » muet.
MESA_PACKAGE = "mesa-vulkan-drivers"
#: Conditions d'étape avec lesquelles elle tourne dans linux (release) ; chaîne vide : pas de condition.
ACTIVE_FOR_RELEASE = {"", "success() || failure()", "matrix.preset == 'release'"}
#: Ce dont dépendent les paquets installés, donc la clé du cache.
KEY_FILES = ("vcpkg.json", "vcpkg-configuration.json", "cmake/vcpkg-ports/**")


# --- vcpkg ----------------------------------------------------------------------------------------

def package(dependency: str | dict) -> str:
    """Nom du paquet ; une dépendance s'écrit en texte, ou en objet avec ses réglages."""
    return dependency if isinstance(dependency, str) else dependency["name"]


def dependency_lists(manifest: dict) -> dict[str, list]:
    """Les dépendances de premier niveau (clé vide), puis celles de chaque feature."""
    lists = {"": manifest.get("dependencies", [])}
    for name, feature in manifest.get("features", {}).items():
        lists[name] = feature.get("dependencies", [])
    return lists


def sdl_defects(manifest: dict) -> list[str]:
    """Chaque demande de ``sdl3`` coupe ses options par défaut, et il y en a au moins une."""
    requests = [(place, dependency) for place, dependencies in dependency_lists(manifest).items()
                for dependency in dependencies if package(dependency) == "sdl3"]
    if not requests:
        return ["aucune demande de sdl3"]
    return [f"feature « {place} » : sdl3 avec ses options par défaut" for place, dependency in requests
            if isinstance(dependency, str) or dependency.get("default-features") is not False]


def manifest_defects(manifest: dict) -> list[str]:
    """Manquements de ``vcpkg.json`` ; liste vide si conforme."""
    defects = sdl_defects(manifest)
    lists = dependency_lists(manifest)
    for place, dependencies in lists.items():
        present = VIEWER_PACKAGES & {package(dependency) for dependency in dependencies}
        if place != FEATURE and present:
            defects.append(f"{sorted(present)} hors de la feature {FEATURE} (« {place} »)")
    missing = VIEWER_PACKAGES - {package(dependency) for dependency in lists.get(FEATURE, [])}
    if missing:
        defects.append(f"feature {FEATURE} sans {sorted(missing)}")
    # Une feature par défaut serait installée sans être demandée.
    if manifest.get("default-features"):
        defects.append(f"features par défaut : {manifest['default-features']}")
    return defects


# --- CI -------------------------------------------------------------------------------------------

def job_environment(lines: list[str]) -> dict[str, str]:
    """Variables de la clé ``env`` au premier niveau d'un job (pas celles des étapes)."""
    useful = [line for line in lines if line.strip()]
    level = min((len(line) - len(line.lstrip()) for line in useful), default=0)
    variables: dict[str, str] = {}
    inside = False
    for line in useful:
        if len(line) - len(line.lstrip()) == level:
            inside = re.match(r"^\s*env\s*:\s*$", line) is not None
        elif inside:
            name, value = line.split(":", 1)
            variables[name.strip()] = value.strip().strip("'\"")
    return variables


def expand(text: str, preset: str, environment: dict[str, str]) -> str:
    """Remplace ``${{ … }}`` par sa valeur pour ce preset : ``matrix.preset``, ``env.X``, et le choix
    ``matrix.preset == 'a' && 'b' || 'c'``. Toute autre expression reste telle quelle."""
    def value(found: re.Match[str]) -> str:
        expression = found.group(1).strip()
        if expression == "matrix.preset":
            return preset
        variable = re.fullmatch(r"env\.(\w+)", expression)
        if variable and variable.group(1) in environment:
            return expand(environment[variable.group(1)], preset, {})
        choice = re.fullmatch(r"matrix\.preset == '([\w-]+)' && '([^']*)' \|\| '([^']*)'", expression)
        if choice:
            return choice.group(2) if preset == choice.group(1) else choice.group(3)
        return found.group(0)

    return re.sub(r"\$\{\{(.*?)\}\}", value, text)


def configurations(lines: list[str], preset: str) -> list[str]:
    """Valeur de ``BIOME_BUILD_VIEWER`` pour chaque configuration de ce preset dans un job ; absente, elle vaut OFF."""
    environment = job_environment(lines)
    found = []
    for step in test_ci_windows.steps(lines):
        for command in test_ci_conditions.commands(step):
            command = expand(command, preset, environment)
            if re.search(rf"\bcmake\s+--preset\s+{re.escape(preset)}(?![\w-])", command):
                # Sur une ligne de commande, la dernière définition l'emporte.
                values = re.findall(r"-DBIOME_BUILD_VIEWER(?::BOOL)?=(\S+)", command)
                found.append(values[-1] if values else "OFF")
    return found


def cache_keys(lines: list[str], preset: str) -> list[str]:
    """Clés des étapes ``actions/cache`` d'un job, pour ce preset ; vide pour une étape sans clé."""
    environment = job_environment(lines)
    keys = []
    for step in test_ci_windows.steps(lines):
        if re.search(r"uses\s*:\s*actions/cache@", step):
            key = re.search(r"^\s*key\s*:\s*(.*)$", step, flags=re.M)
            keys.append(expand(key.group(1).strip(), preset, environment) if key else "")
    return keys


def installs_mesa(lines: list[str]) -> bool:
    """Une étape de ce job, active pour release, installe-t-elle la carte graphique logicielle ?"""
    install = re.compile(rf"\bapt-get\s+install\b.*\s{re.escape(MESA_PACKAGE)}(?!\S)")
    return any(install.search(command)
               for step in test_ci_windows.steps(lines)
               if test_ci_conditions.normalize(test_ci_windows.condition(step)) in ACTIVE_FOR_RELEASE
               for command in test_ci_conditions.commands(step))


def ci_defects(text: str) -> list[str]:
    """Manquements du workflow à C13 ; liste vide si conforme."""
    defects: list[str] = []
    jobs = test_ci.jobs(test_ci_windows.without_comments(text))
    # (job, preset) : ce qui est attendu. integrite compile le preset release sans visualiseur.
    expected = {("linux", preset): value for preset, value in LINUX_PRESETS.items()}
    expected |= {("windows", preset): "ON" for preset in WINDOWS_PRESETS}
    expected[("integrite", "release")] = "OFF"

    if not installs_mesa(jobs.get("linux", [])):
        defects.append(f"linux : aucune étape active pour release n'installe {MESA_PACKAGE}")
    linux_key = ""
    for (job, preset), value in expected.items():
        lines = jobs.get(job, [])
        found = configurations(lines, preset)
        if found != [value]:
            defects.append(f"{job}, {preset} : BIOME_BUILD_VIEWER {found} au lieu de {[value]}")
        keys = cache_keys(lines, preset)
        if len(keys) != 1:
            defects.append(f"{job} : {len(keys)} étape(s) de cache au lieu d'une")
            continue
        if f"viewer-{value}-" not in keys[0]:
            defects.append(f"{job}, {preset} : la clé du cache ne dit pas viewer-{value} : {keys[0]}")
        hashed = re.findall(r"'(?:head/)?([^']+)'", keys[0])
        if sorted(hashed) != sorted(KEY_FILES):
            defects.append(f"{job} : la clé du cache dépend de {hashed} au lieu de {list(KEY_FILES)}")
        if (job, preset) == ("linux", "asan"):
            linux_key = keys[0]
        if job == "integrite" and keys[0].replace("head/", "") != linux_key:
            defects.append("integrite : la clé du cache n'est pas celle de linux (asan)")
    return defects


# --- Exemples conformes ---------------------------------------------------------------------------

VALID_MANIFEST = {
    "dependencies": ["catch2"],
    "features": {"viewer": {"dependencies": [
        {"name": "sdl3", "default-features": False, "features": ["vulkan"]},
        {"name": "imgui", "features": ["sdlgpu3-binding"]},
        "implot"]}},
}

KEY_HASH = "${{ hashFiles('vcpkg.json', 'vcpkg-configuration.json', 'cmake/vcpkg-ports/**') }}"
VALID_CI = f"""name: CI
jobs:
  linux:
    runs-on: ubuntu-24.04
    env:
      VIEWER: ${{{{ matrix.preset == 'release' && 'ON' || 'OFF' }}}}
    strategy:
      matrix:
        preset: [asan, tsan, release]
    steps:
      - name: Pilote graphique logiciel
        if: matrix.preset == 'release'
        run: sudo apt-get install -y -q mesa-vulkan-drivers libvulkan1
      - uses: actions/cache@{test_ci.HASH}
        with:
          path: cache
          key: vcpkg-linux-viewer-${{{{ env.VIEWER }}}}-{KEY_HASH}
      - name: Configuration
        run: >-
          cmake --preset ${{{{ matrix.preset }}}}
          -DCMAKE_CXX_COMPILER=clang++-18
          -DBIOME_BUILD_VIEWER=${{{{ env.VIEWER }}}}
      - run: cmake --build --preset ${{{{ matrix.preset }}}}
  windows:
    runs-on: windows-2022
    steps:
      - uses: actions/cache@{test_ci.HASH}
        with:
          path: cache
          key: vcpkg-windows-viewer-ON-{KEY_HASH}
      - run: cmake --preset win-release -DBIOME_BUILD_VIEWER=ON
      - run: cmake --build --preset win-release
      - run: cmake --preset win-debug -DBIOME_BUILD_VIEWER=ON
  style:
    runs-on: ubuntu-24.04
    steps:
      - run: python tools/check_style.py includes
  integrite:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/cache@{test_ci.HASH}
        with:
          path: cache
          key: vcpkg-linux-viewer-OFF-{KEY_HASH.replace("'vcpkg", "'head/vcpkg").replace("'cmake", "'head/cmake")}
      - run: |
          for tree in gate head; do
            cmake --preset release -DBIOME_BUILD_BENCHMARKS=ON
          done
"""


def read_json(*parts: str) -> dict:
    return json.loads(common.ROOT.joinpath(*parts).read_text(encoding="utf-8"))


class OptionalViewer(unittest.TestCase):
    """C13 : les dépendances du visualiseur ne sont installées que là où il est demandé."""

    def check_defects(self, defects: list[str]) -> None:
        self.assertEqual(defects, [], "\n".join(defects))

    def test_C13_manifeste(self):
        """C13 : dans vcpkg.json, sdl3, imgui et implot sont dans la feature viewer, et nulle part ailleurs ; sdl3 y
        est sans options par défaut."""
        self.check_defects(manifest_defects(read_json("vcpkg.json")))

    def test_C13_recette_imgui(self):
        """C13 : dans la recette copiée, chaque sdl3 est sans options par défaut ; vcpkg-configuration.json désigne
        son dossier, sans quoi elle ne servirait à rien."""
        self.check_defects(sdl_defects(read_json("cmake", "vcpkg-ports", "imgui", "vcpkg.json")))
        overlays = read_json("vcpkg-configuration.json").get("overlay-ports", [])
        self.assertIn(PORTS_DIRECTORY.resolve(), [(common.ROOT / path).resolve() for path in overlays])

    def test_C13_workflow(self):
        """C13 : visualiseur demandé pour linux (release) et les deux configurations de Windows, pas pour asan, tsan
        ni integrite ; chaque clé de cache le dit, et dépend des trois sources de paquets ; Mesa est installé pour
        linux (release)."""
        self.check_defects(ci_defects(CI_PATH.read_text(encoding="utf-8")))

    def test_C13_controle_du_controle_vcpkg(self):
        """Contrôle de la vérification : le manifeste conforme passe, chaque manquement est détecté."""
        self.assertEqual(manifest_defects(VALID_MANIFEST), [])
        faulty = {name: copy.deepcopy(VALID_MANIFEST) for name in
                  ("sdl3 pour tous", "imgui pour tous", "autre feature", "sans implot", "sans feature",
                   "sdl3 en texte", "options par défaut", "feature par défaut")}
        faulty["sdl3 pour tous"]["dependencies"].append({"name": "sdl3", "default-features": False})
        faulty["imgui pour tous"]["dependencies"].append("imgui")
        faulty["autre feature"]["features"]["plots"] = {"dependencies": ["implot"]}
        faulty["sans implot"]["features"]["viewer"]["dependencies"].pop()
        del faulty["sans feature"]["features"]
        faulty["sdl3 en texte"]["features"]["viewer"]["dependencies"][0] = "sdl3"
        del faulty["options par défaut"]["features"]["viewer"]["dependencies"][0]["default-features"]
        faulty["feature par défaut"]["default-features"] = ["viewer"]
        for name, manifest in faulty.items():
            with self.subTest(faute=name):
                self.assertNotEqual(manifest_defects(manifest), [])
        # La recette d'origine de vcpkg : une seule demande sur trois corrigée ne suffit pas.
        port = {"features": {"a": {"dependencies": [{"name": "sdl3", "default-features": False}]},
                             "b": {"dependencies": ["sdl3"]}}}
        self.assertEqual(len(sdl_defects(port)), 1)

    def test_C13_controle_du_controle_workflow(self):
        """Contrôle de la vérification : le workflow conforme passe, chaque manquement est détecté."""
        self.assertEqual(ci_defects(VALID_CI), [])
        mesa_if = "        if: matrix.preset == 'release'\n"
        mesa_run = "        run: sudo apt-get install -y -q mesa-vulkan-drivers libvulkan1\n"
        # Sans condition, l'étape tourne aussi pour release.
        self.assertEqual(ci_defects(VALID_CI.replace(mesa_if, "")), [])
        option = " -DBIOME_BUILD_VIEWER=ON"
        faulty = {
            "jamais sous Linux": VALID_CI.replace("&& 'ON' || 'OFF'", "&& 'OFF' || 'OFF'"),
            "partout sous Linux": VALID_CI.replace("&& 'ON' || 'OFF'", "&& 'ON' || 'ON'"),
            "pour asan": VALID_CI.replace("matrix.preset == 'release'", "matrix.preset == 'asan'", 1),
            "Linux sans option": VALID_CI.replace("          -DBIOME_BUILD_VIEWER=${{ env.VIEWER }}\n", ""),
            "option en commentaire": VALID_CI.replace("win-debug" + option, "win-debug #" + option),
            "Windows Release sans": VALID_CI.replace("win-release" + option, "win-release"),
            "Windows Debug éteint": VALID_CI.replace("win-debug" + option, "win-debug -DBIOME_BUILD_VIEWER=OFF"),
            "integrite avec": VALID_CI.replace("release -DBIOME_BUILD_BENCHMARKS", f"release{option} -DX"),
            "clé Linux muette": VALID_CI.replace("linux-viewer-${{ env.VIEWER }}", "linux"),
            "clé Linux sans valeur": VALID_CI.replace("viewer-${{ env.VIEWER }}", "viewer"),
            "clé Windows muette": VALID_CI.replace("windows-viewer-ON", "windows"),
            "clé d'integrite de release": VALID_CI.replace("linux-viewer-OFF", "linux-viewer-ON"),
            "clé d'integrite à part": VALID_CI.replace("vcpkg-linux-viewer-OFF", "vcpkg-integrite-viewer-OFF"),
            "clé sans les recettes": VALID_CI.replace(", 'cmake/vcpkg-ports/**'", "", 1),
            "sans Mesa": VALID_CI.replace("      - name: Pilote graphique logiciel\n" + mesa_if + mesa_run, ""),
            "Mesa hors de release": VALID_CI.replace(mesa_if, mesa_if.replace("==", "!=")),
            "Mesa pour asan": VALID_CI.replace(mesa_if, mesa_if.replace("release", "asan")),
            "Mesa en commentaire": VALID_CI.replace("-q mesa-vulkan-drivers", "-q libvulkan1 # mesa-vulkan-drivers"),
            "Mesa sous un autre job": VALID_CI.replace(mesa_if + mesa_run, "        run: echo\n").replace(
                "      - run: python tools/check_style.py includes\n", "      - name: Mesa\n" + mesa_run),
            "sans cache": VALID_CI.replace("actions/cache@", "actions/autre@", 1),
        }
        for name, text in faulty.items():
            with self.subTest(faute=name):
                self.assertNotEqual(text, VALID_CI, "variante identique à l'exemple")
                self.assertNotEqual(ci_defects(text), [], text)


if __name__ == "__main__":
    unittest.main(verbosity=2)
