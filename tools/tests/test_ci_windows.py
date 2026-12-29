# SPDX-License-Identifier: MIT
"""CI Windows en Release puis en Debug : job ``windows`` de ``.github/workflows/ci.yml`` (T0.15, interface G2, critère C14).

Vérification textuelle, sans bibliothèque YAML, avec le découpage en jobs du
module ``test_ci`` (T0.3, inchangé). La fonction ``windows_defects`` rend la
liste des manquements du job ``windows`` d'un texte de workflow ; elle est
appliquée au fichier du dépôt de travail, et contrôlée sur un workflow
synthétique conforme et sur des variantes fautives (une des six commandes
manque, ordre inversé, étape Debug sans condition qui la fait tourner après un
échec, job ajouté ou renommé).
"""

from __future__ import annotations

import re
import unittest

import common
import test_ci

CI_PATH = common.ROOT / ".github" / "workflows" / "ci.yml"
#: Jobs du workflow, inchangés (interface G2 : aucun job ajouté, renommé ni retiré).
JOBS = {"linux", "windows", "style", "integrite"}
#: Les six commandes de l'interface G2, dans l'ordre : Release, puis Debug.
COMMANDS = (
    ("cmake --preset win-release", r"cmake\s+--preset\s+win-release(?![\w-])"),
    ("cmake --build --preset win-release", r"cmake\s+--build\s+--preset\s+win-release(?![\w-])"),
    ("ctest --preset win-release", r"ctest\s+--preset\s+win-release(?![\w-])"),
    ("cmake --preset win-debug", r"cmake\s+--preset\s+win-debug(?![\w-])"),
    ("cmake --build --preset win-debug", r"cmake\s+--build\s+--preset\s+win-debug(?![\w-])"),
    ("ctest --preset win-debug", r"ctest\s+--preset\s+win-debug(?![\w-])"),
)
#: Fonctions d'état de GitHub Actions : sans l'une d'elles dans « if », une étape ne tourne pas après un échec.
STATUS_FUNCTIONS = re.compile(r"\b(always|failure|cancelled)\s*\(\s*\)")


def without_comments(text: str) -> str:
    return "\n".join(re.sub(r"(^|\s)#.*$", "", line) for line in text.splitlines())


def steps(lines: list[str]) -> list[str]:
    """Étapes d'un job (texte de chacune), d'après les lignes « - » au niveau de la liste steps."""
    start = next((k for k, l in enumerate(lines) if re.match(r"^\s*steps\s*:\s*$", l)), None)
    if start is None:
        return []
    following = lines[start + 1:]
    dashes = [len(l) - len(l.lstrip()) for l in following if re.match(r"^\s*-\s", l)]
    if not dashes:
        return []
    level = min(dashes)
    result: list[list[str]] = []
    for line in following:
        indentation = len(line) - len(line.lstrip())
        if line.strip() and indentation < level:
            break
        if re.match(r"^\s*-\s", line) and indentation == level:
            result.append([line])
        elif result:
            result[-1].append(line)
    return ["\n".join(stage) for stage in result]


def condition(stage: str) -> str:
    """Valeur de la clé ``if`` d'une étape (vide si absente)."""
    found = re.search(r"^\s*(?:-\s+)?if\s*:\s*(.*)$", stage, flags=re.M)
    return found.group(1).strip() if found else ""


def windows_defects(text: str) -> list[str]:
    """Manquements du job windows à l'interface G2 et au critère C14 ; liste vide si conforme."""
    defects: list[str] = []
    clean = without_comments(text)
    found = test_ci.jobs(clean)
    if set(found) != JOBS:
        defects.append(f"jobs {sorted(found)} au lieu de {sorted(JOBS)}")
    if "windows" not in found:
        return defects + ["job windows absent"]
    lines = found["windows"]
    if not any(re.match(r"^\s*runs-on\s*:\s*windows-2022\s*$", l) for l in lines):
        defects.append("job windows : runs-on n'est pas windows-2022")
    if test_ci.job_timeouts(lines) != [60]:
        defects.append("job windows : timeout-minutes n'est pas 60")
    all_steps = steps(lines)
    positions: list[int] = []
    for name, pattern in COMMANDS:
        indices = [k for k, stage in enumerate(all_steps) if re.search(pattern, stage)]
        if len(indices) != 1:
            defects.append(f"commande « {name} » : {len(indices)} étape(s) au lieu d'une")
            continue
        positions.append(indices[0])
        if "win-debug" in name and not STATUS_FUNCTIONS.search(condition(all_steps[indices[0]])):
            defects.append(f"étape « {name} » : ne s'exécute pas après un échec d'une étape Release "
                           "(condition if sans always(), failure() ni cancelled())")
    if len(positions) == len(COMMANDS) and positions != sorted(positions):
        defects.append(f"ordre des étapes {positions} : attendu Release (configuration, compilation, tests) puis Debug")
    if len(positions) == len(COMMANDS) and positions[3] <= positions[2]:
        defects.append("les étapes Debug ne suivent pas les étapes Release")
    return defects


VALID_EXAMPLE = test_ci.VALID_EXAMPLE.replace(
    "    runs-on: windows-2022\n    timeout-minutes: 60\n    steps:\n"
    f"      - uses: actions/checkout@{test_ci.HASH} # v4.2.2\n",
    "    runs-on: windows-2022\n    timeout-minutes: 60\n    steps:\n"
    f"      - uses: actions/checkout@{test_ci.HASH} # v4.2.2\n"
    "      - name: Configuration (Release)\n"
    "        run: cmake --preset win-release\n"
    "      - name: Compilation (Release)\n"
    "        run: cmake --build --preset win-release\n"
    "      - name: Tests (Release)\n"
    "        run: ctest --preset win-release\n"
    "      - name: Configuration (Debug)\n"
    "        if: success() || failure()\n"
    "        run: cmake --preset win-debug\n"
    "      - name: Compilation (Debug)\n"
    "        if: ${{ !cancelled() && steps.cfg.outcome == 'success' }}\n"
    "        run: cmake --build --preset win-debug\n"
    "      - name: Tests (Debug)\n"
    "        if: always()\n"
    "        run: >-\n"
    "          ctest --preset win-debug\n")


class CiWindows(unittest.TestCase):
    """C14 : le job windows compile et teste en Release puis en Debug."""

    def test_C14_workflow_du_depot(self):
        """C14 : le job windows du workflow contient les six commandes (cmake --preset, cmake --build --preset,
        ctest --preset, pour win-release puis win-debug), les étapes Debug tournent aussi après un échec en Release,
        et les jobs, le système et le délai sont inchangés."""
        defects = windows_defects(CI_PATH.read_text(encoding="utf-8"))
        self.assertEqual(defects, [], "\n".join(defects))

    def test_C14_controle_du_controle(self):
        """Contrôle de la vérification : le workflow synthétique conforme passe (et passe aussi les vérifications de
        outils:ci) ; chaque manquement est détecté."""
        self.assertNotEqual(VALID_EXAMPLE, test_ci.VALID_EXAMPLE, "exemple non construit")
        self.assertEqual(windows_defects(VALID_EXAMPLE), [])
        self.assertEqual(test_ci.ci_defects(VALID_EXAMPLE, test_ci.EXAMPLE_BASELINE), [])
        self.assertEqual(test_ci.job_defects(VALID_EXAMPLE), [])
        faulty: dict[str, str] = {}
        for name, _ in COMMANDS:
            faulty[f"sans « {name} »"] = VALID_EXAMPLE.replace(f" {name}\n", " echo\n", 1)
        faulty["Release et Debug inversés"] = (
            VALID_EXAMPLE.replace("win-release", "@@").replace("win-debug", "win-release").replace("@@", "win-debug"))
        faulty["Debug sans condition"] = VALID_EXAMPLE.replace("        if: success() || failure()\n", "")
        faulty["Debug avec success() seul"] = VALID_EXAMPLE.replace("if: always()", "if: success()")
        faulty["condition en commentaire"] = VALID_EXAMPLE.replace("if: always()", "if: true # always()")
        faulty["compilation avant configuration"] = VALID_EXAMPLE.replace(
            "run: cmake --preset win-debug\n", "run: @@\n").replace(
            "run: cmake --build --preset win-debug\n", "run: cmake --preset win-debug\n").replace(
            "run: @@\n", "run: cmake --build --preset win-debug\n")
        faulty["commande en double"] = VALID_EXAMPLE.replace(
            "        run: ctest --preset win-release\n",
            "        run: ctest --preset win-release\n      - run: ctest --preset win-release\n")
        faulty["job ajouté"] = VALID_EXAMPLE.replace(
            "  style:\n", "  windows-debug:\n    runs-on: windows-2022\n    timeout-minutes: 60\n  style:\n")
        faulty["job renommé"] = VALID_EXAMPLE.replace("  windows:\n", "  windows-msvc:\n")
        faulty["autre système"] = VALID_EXAMPLE.replace("runs-on: windows-2022", "runs-on: windows-2025")
        faulty["autre délai"] = VALID_EXAMPLE.replace(
            "    runs-on: windows-2022\n    timeout-minutes: 60\n", "    runs-on: windows-2022\n    timeout-minutes: 90\n")
        faulty["preset voisin"] = VALID_EXAMPLE.replace("ctest --preset win-debug\n", "ctest --preset win-debug-x\n")
        for name, text in faulty.items():
            with self.subTest(faute=name):
                self.assertNotEqual(text, VALID_EXAMPLE, "variante identique à l'exemple")
                self.assertNotEqual(windows_defects(text), [], text)


if __name__ == "__main__":
    unittest.main(verbosity=2)
