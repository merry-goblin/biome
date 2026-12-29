# SPDX-License-Identifier: MIT
"""Hygiène du workflow de CI : ``.github/workflows/ci.yml`` (T0.3, interface G, critère C21).

Vérification textuelle, sans bibliothèque YAML. La fonction ``ci_defects``
rend la liste des manquements d'un texte de workflow ; elle est appliquée au
fichier du dépôt de travail, et contrôlée sur un workflow synthétique
conforme et sur des variantes fautives (pour qu'un manquement ne puisse pas
passer inaperçu faute de détection).
"""

from __future__ import annotations

import json
import re
import unittest

import commun

CI_PATH = commun.ROOT / ".github" / "workflows" / "ci.yml"
COMMANDS = ("check_porte2.py fichiers", "check_porte2.py tests", "verifier_style.py format",
            "verifier_style.py inclusions", "verifier_style.py tidy")
EXPECTED_JOBS = {"linux": 60, "windows": 60, "style": 15, "integrite": 90}


def top_level_blocks(text: str) -> dict[str, list[str]]:
    """Clés de premier niveau (sans indentation) et leurs lignes indentées."""
    blocks: dict[str, list[str]] = {}
    head: str | None = None
    for line in text.splitlines():
        if not line.strip() or line.lstrip().startswith("#"):
            if head is not None:
                blocks[head].append(line)
            continue
        match = re.match(r"^([A-Za-z_][\w-]*)\s*:(.*)$", line)
        if match and not line[0].isspace():
            head = match.group(1)
            blocks[head] = [match.group(2)]
        elif head is not None:
            blocks[head].append(line)
    return blocks


def jobs(text: str) -> dict[str, list[str]]:
    """Jobs du workflow : nom → lignes de leur bloc."""
    lines = top_level_blocks(text).get("jobs", [])[1:]
    indentations = [len(l) - len(l.lstrip()) for l in lines if l.strip() and not l.lstrip().startswith("#")]
    if not indentations:
        return {}
    level = min(indentations)
    result: dict[str, list[str]] = {}
    head: str | None = None
    for line in lines:
        indentation = len(line) - len(line.lstrip())
        match = re.match(r"^\s*([A-Za-z_][\w-]*)\s*:\s*$", line)
        if match and indentation == level:
            head = match.group(1)
            result[head] = []
        elif head is not None:
            result[head].append(line)
    return result


def job_timeouts(lines: list[str]) -> list[int]:
    """Valeurs de timeout-minutes au premier niveau du job (pas celles des étapes)."""
    useful = [l for l in lines if l.strip() and not l.lstrip().startswith("#")]
    if not useful:
        return []
    level = min(len(l) - len(l.lstrip()) for l in useful)
    values = []
    for line in useful:
        match = re.match(r"^(\s*)timeout-minutes\s*:\s*(\d+)\s*$", line)
        if match and len(match.group(1)) == level:
            values.append(int(match.group(2)))
    return values


def ci_defects(text: str, baseline: str) -> list[str]:
    """Manquements du workflow au critère C21 et aux règles communes de l'interface G ; liste vide si conforme."""
    defects: list[str] = []
    without_comments = "\n".join(re.sub(r"(^|\s)#.*$", "", l) for l in text.splitlines())
    blocks = top_level_blocks(without_comments)

    # permissions au niveau du workflow, contents: read, aucune écriture nulle part.
    if "permissions" not in blocks:
        defects.append("permissions absentes au niveau du workflow")
    elif not any(re.match(r"^\s+contents\s*:\s*read\s*$", l) for l in blocks["permissions"]):
        defects.append("permissions du workflow sans contents: read")
    for line in without_comments.splitlines():
        if re.search(r":\s*write\s*$", line) or re.search(r"\bwrite-all\b", line):
            defects.append(f"permission en écriture : {line.strip()}")

    # actions épinglées par hash.
    for value in re.findall(r"^\s*-?\s*uses\s*:\s*['\"]?([^\s'\"]+)", without_comments, flags=re.M):
        if not re.fullmatch(r"[^@\s]+@[0-9a-f]{40}", value):
            defects.append(f"action non épinglée par un hash de 40 caractères : {value}")

    # timeout-minutes dans chaque job ; jobs attendus.
    found = jobs(without_comments)
    if not found:
        defects.append("aucun job")
    for name, lines in found.items():
        if not job_timeouts(lines):
            defects.append(f"job {name} sans timeout-minutes")

    # outils Clang toujours nommés avec leur version.
    for match in re.finditer(r"clang(\+\+|-format|-tidy)(?!-\d)", text):
        defects.append(f"{match.group(0)} sans numéro de version (position {match.start()})")

    # commit de vcpkg lu dans vcpkg.json.
    if baseline and baseline in text:
        defects.append("la valeur de builtin-baseline est recopiée dans le workflow")
    if "builtin-baseline" not in text:
        defects.append("le nom builtin-baseline n'apparaît pas")

    # commandes de contrôle.
    for command in COMMANDS:
        script, subcommand = command.split()
        if not re.search(rf"{re.escape(script)}\s+{subcommand}\b", text):
            defects.append(f"commande absente : {command}")
    return defects


def job_defects(text: str) -> list[str]:
    """Jobs et délais attendus par l'interface G."""
    defects: list[str] = []
    found = jobs(text)
    for name, timeout in EXPECTED_JOBS.items():
        if name not in found:
            defects.append(f"job {name} absent")
            continue
        values = job_timeouts(found[name])
        if values != [timeout]:
            defects.append(f"job {name} : timeout-minutes {values} au lieu de {timeout}")
    return defects


EXAMPLE_BASELINE = "0123456789abcdef0123456789abcdef01234567"
HASH = "a" * 40
VALID_EXAMPLE = f"""# SPDX-License-Identifier: MIT
name: CI
on:
  push:
  pull_request:
permissions:
  contents: read
jobs:
  linux:
    runs-on: ubuntu-24.04
    timeout-minutes: 60
    steps:
      - uses: actions/checkout@{HASH} # v4.2.2
      - name: vcpkg
        run: echo "commit=$(jq -r '.["builtin-baseline"]' vcpkg.json)"
      - run: cmake --preset release -DCMAKE_CXX_COMPILER=clang++-18
      - run: python tools/verifier_style.py tidy --outil clang-tidy-18 --base origin/main
  windows:
    runs-on: windows-2022
    timeout-minutes: 60
    steps:
      - uses: actions/checkout@{HASH} # v4.2.2
  style:
    runs-on: ubuntu-24.04
    timeout-minutes: 15
    steps:
      - run: python tools/verifier_style.py format --outil clang-format-18
      - run: python tools/verifier_style.py inclusions
  integrite:
    if: github.event_name == 'pull_request'
    runs-on: ubuntu-24.04
    timeout-minutes: 90
    steps:
      - run: |
          python tools/check_porte2.py commit --branche x --cible y
          python tools/check_porte2.py fichiers --branche x --cible y
          python tools/check_porte2.py tests --porte a.json --courant b.json
"""


class CiHygiene(unittest.TestCase):
    """C21 : workflow du dépôt de travail."""

    def baseline(self) -> str:
        return json.loads((commun.ROOT / "vcpkg.json").read_text(encoding="utf-8"))["builtin-baseline"]

    def test_C21_workflow_du_depot(self):
        """C21 : permissions en lecture, actions épinglées, délais, versions de Clang, baseline, commandes de contrôle."""
        text = CI_PATH.read_text(encoding="utf-8")
        defects = ci_defects(text, self.baseline())
        self.assertEqual(defects, [], "\n".join(defects))

    def test_G_jobs_et_delais(self):
        """Interface G : jobs linux, windows, style, integrite avec leurs délais (60, 60, 15, 90 minutes)."""
        defects = job_defects(CI_PATH.read_text(encoding="utf-8"))
        self.assertEqual(defects, [], "\n".join(defects))

    def test_C21_controle_du_controle(self):
        """Contrôle de la vérification : un workflow conforme passe, chaque manquement est détecté."""
        self.assertEqual(ci_defects(VALID_EXAMPLE, EXAMPLE_BASELINE), [])
        self.assertEqual(job_defects(VALID_EXAMPLE), [])
        faulty = {
            "sans permissions": VALID_EXAMPLE.replace("permissions:\n  contents: read\n", ""),
            "permission write": VALID_EXAMPLE.replace("  contents: read\n", "  contents: read\n  packages: write\n"),
            "write-all au job": VALID_EXAMPLE.replace("    runs-on: windows-2022\n",
                                                      "    runs-on: windows-2022\n    permissions: write-all\n"),
            "action par étiquette": VALID_EXAMPLE.replace(f"actions/checkout@{HASH}", "actions/checkout@v4", 1),
            "hash court": VALID_EXAMPLE.replace(f"@{HASH}", "@" + "a" * 39, 1),
            "sans délai": VALID_EXAMPLE.replace("    timeout-minutes: 15\n", ""),
            "délai d'étape seulement": VALID_EXAMPLE.replace(
                "    timeout-minutes: 15\n    steps:\n", "    steps:\n      - timeout-minutes: 15\n"),
            "clang++ sans version": VALID_EXAMPLE.replace("clang++-18", "clang++"),
            "clang-format sans version": VALID_EXAMPLE.replace("--outil clang-format-18", "--outil clang-format"),
            "clang-tidy sans version": VALID_EXAMPLE.replace("clang-tidy-18", "clang-tidy"),
            "baseline recopiée": VALID_EXAMPLE + f"env:\n  VCPKG_COMMIT: {EXAMPLE_BASELINE}\n",
            "sans builtin-baseline": VALID_EXAMPLE.replace('.["builtin-baseline"]', ".baseline"),
            "sans tidy": VALID_EXAMPLE.replace("verifier_style.py tidy", "verifier_style.py"),
            "sans tests": VALID_EXAMPLE.replace("check_porte2.py tests", "check_porte2.py"),
        }
        for name, text in faulty.items():
            with self.subTest(faute=name):
                self.assertNotEqual(text, VALID_EXAMPLE)
                self.assertNotEqual(ci_defects(text, EXAMPLE_BASELINE), [])
        with self.subTest(faute="délai différent"):
            self.assertNotEqual(job_defects(VALID_EXAMPLE.replace("timeout-minutes: 90", "timeout-minutes: 30")), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
