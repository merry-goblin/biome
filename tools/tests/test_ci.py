# SPDX-License-Identifier: MIT
"""Hygiène du workflow de CI : ``.github/workflows/ci.yml`` (T0.3, interface G, critère C21).

Vérification textuelle, sans bibliothèque YAML. La fonction ``defauts_ci``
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

CHEMIN_CI = commun.RACINE / ".github" / "workflows" / "ci.yml"
COMMANDES = ("check_porte2.py fichiers", "check_porte2.py tests", "verifier_style.py format",
             "verifier_style.py inclusions", "verifier_style.py tidy")
JOBS_ATTENDUS = {"linux": 60, "windows": 60, "style": 15, "integrite": 90}


def blocs_de_premier_niveau(texte: str) -> dict[str, list[str]]:
    """Clés de premier niveau (sans indentation) et leurs lignes indentées."""
    blocs: dict[str, list[str]] = {}
    courant: str | None = None
    for ligne in texte.splitlines():
        if not ligne.strip() or ligne.lstrip().startswith("#"):
            if courant is not None:
                blocs[courant].append(ligne)
            continue
        match = re.match(r"^([A-Za-z_][\w-]*)\s*:(.*)$", ligne)
        if match and not ligne[0].isspace():
            courant = match.group(1)
            blocs[courant] = [match.group(2)]
        elif courant is not None:
            blocs[courant].append(ligne)
    return blocs


def jobs(texte: str) -> dict[str, list[str]]:
    """Jobs du workflow : nom → lignes de leur bloc."""
    lignes = blocs_de_premier_niveau(texte).get("jobs", [])[1:]
    indentations = [len(l) - len(l.lstrip()) for l in lignes if l.strip() and not l.lstrip().startswith("#")]
    if not indentations:
        return {}
    niveau = min(indentations)
    resultat: dict[str, list[str]] = {}
    courant: str | None = None
    for ligne in lignes:
        indentation = len(ligne) - len(ligne.lstrip())
        match = re.match(r"^\s*([A-Za-z_][\w-]*)\s*:\s*$", ligne)
        if match and indentation == niveau:
            courant = match.group(1)
            resultat[courant] = []
        elif courant is not None:
            resultat[courant].append(ligne)
    return resultat


def delais_du_job(lignes: list[str]) -> list[int]:
    """Valeurs de timeout-minutes au premier niveau du job (pas celles des étapes)."""
    utiles = [l for l in lignes if l.strip() and not l.lstrip().startswith("#")]
    if not utiles:
        return []
    niveau = min(len(l) - len(l.lstrip()) for l in utiles)
    valeurs = []
    for ligne in utiles:
        match = re.match(r"^(\s*)timeout-minutes\s*:\s*(\d+)\s*$", ligne)
        if match and len(match.group(1)) == niveau:
            valeurs.append(int(match.group(2)))
    return valeurs


def defauts_ci(texte: str, baseline: str) -> list[str]:
    """Manquements du workflow au critère C21 et aux règles communes de l'interface G ; liste vide si conforme."""
    defauts: list[str] = []
    sans_commentaires = "\n".join(re.sub(r"(^|\s)#.*$", "", l) for l in texte.splitlines())
    blocs = blocs_de_premier_niveau(sans_commentaires)

    # permissions au niveau du workflow, contents: read, aucune écriture nulle part.
    if "permissions" not in blocs:
        defauts.append("permissions absentes au niveau du workflow")
    elif not any(re.match(r"^\s+contents\s*:\s*read\s*$", l) for l in blocs["permissions"]):
        defauts.append("permissions du workflow sans contents: read")
    for ligne in sans_commentaires.splitlines():
        if re.search(r":\s*write\s*$", ligne) or re.search(r"\bwrite-all\b", ligne):
            defauts.append(f"permission en écriture : {ligne.strip()}")

    # actions épinglées par hash.
    for valeur in re.findall(r"^\s*-?\s*uses\s*:\s*['\"]?([^\s'\"]+)", sans_commentaires, flags=re.M):
        if not re.fullmatch(r"[^@\s]+@[0-9a-f]{40}", valeur):
            defauts.append(f"action non épinglée par un hash de 40 caractères : {valeur}")

    # timeout-minutes dans chaque job ; jobs attendus.
    trouves = jobs(sans_commentaires)
    if not trouves:
        defauts.append("aucun job")
    for nom, lignes in trouves.items():
        if not delais_du_job(lignes):
            defauts.append(f"job {nom} sans timeout-minutes")

    # outils Clang toujours nommés avec leur version.
    for match in re.finditer(r"clang(\+\+|-format|-tidy)(?!-\d)", texte):
        defauts.append(f"{match.group(0)} sans numéro de version (position {match.start()})")

    # commit de vcpkg lu dans vcpkg.json.
    if baseline and baseline in texte:
        defauts.append("la valeur de builtin-baseline est recopiée dans le workflow")
    if "builtin-baseline" not in texte:
        defauts.append("le nom builtin-baseline n'apparaît pas")

    # commandes de contrôle.
    for commande in COMMANDES:
        script, sous_commande = commande.split()
        if not re.search(rf"{re.escape(script)}\s+{sous_commande}\b", texte):
            defauts.append(f"commande absente : {commande}")
    return defauts


def defauts_jobs(texte: str) -> list[str]:
    """Jobs et délais attendus par l'interface G."""
    defauts: list[str] = []
    trouves = jobs(texte)
    for nom, delai in JOBS_ATTENDUS.items():
        if nom not in trouves:
            defauts.append(f"job {nom} absent")
            continue
        valeurs = delais_du_job(trouves[nom])
        if valeurs != [delai]:
            defauts.append(f"job {nom} : timeout-minutes {valeurs} au lieu de {delai}")
    return defauts


BASELINE_EXEMPLE = "0123456789abcdef0123456789abcdef01234567"
HASH = "a" * 40
EXEMPLE_CONFORME = f"""# SPDX-License-Identifier: MIT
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


class HygieneCI(unittest.TestCase):
    """C21 : workflow du dépôt de travail."""

    def baseline(self) -> str:
        return json.loads((commun.RACINE / "vcpkg.json").read_text(encoding="utf-8"))["builtin-baseline"]

    def test_C21_workflow_du_depot(self):
        """C21 : permissions en lecture, actions épinglées, délais, versions de Clang, baseline, commandes de contrôle."""
        texte = CHEMIN_CI.read_text(encoding="utf-8")
        defauts = defauts_ci(texte, self.baseline())
        self.assertEqual(defauts, [], "\n".join(defauts))

    def test_G_jobs_et_delais(self):
        """Interface G : jobs linux, windows, style, integrite avec leurs délais (60, 60, 15, 90 minutes)."""
        defauts = defauts_jobs(CHEMIN_CI.read_text(encoding="utf-8"))
        self.assertEqual(defauts, [], "\n".join(defauts))

    def test_C21_controle_du_controle(self):
        """Contrôle de la vérification : un workflow conforme passe, chaque manquement est détecté."""
        self.assertEqual(defauts_ci(EXEMPLE_CONFORME, BASELINE_EXEMPLE), [])
        self.assertEqual(defauts_jobs(EXEMPLE_CONFORME), [])
        fautes = {
            "sans permissions": EXEMPLE_CONFORME.replace("permissions:\n  contents: read\n", ""),
            "permission write": EXEMPLE_CONFORME.replace("  contents: read\n", "  contents: read\n  packages: write\n"),
            "write-all au job": EXEMPLE_CONFORME.replace("    runs-on: windows-2022\n",
                                                         "    runs-on: windows-2022\n    permissions: write-all\n"),
            "action par étiquette": EXEMPLE_CONFORME.replace(f"actions/checkout@{HASH}", "actions/checkout@v4", 1),
            "hash court": EXEMPLE_CONFORME.replace(f"@{HASH}", "@" + "a" * 39, 1),
            "sans délai": EXEMPLE_CONFORME.replace("    timeout-minutes: 15\n", ""),
            "délai d'étape seulement": EXEMPLE_CONFORME.replace(
                "    timeout-minutes: 15\n    steps:\n", "    steps:\n      - timeout-minutes: 15\n"),
            "clang++ sans version": EXEMPLE_CONFORME.replace("clang++-18", "clang++"),
            "clang-format sans version": EXEMPLE_CONFORME.replace("--outil clang-format-18", "--outil clang-format"),
            "clang-tidy sans version": EXEMPLE_CONFORME.replace("clang-tidy-18", "clang-tidy"),
            "baseline recopiée": EXEMPLE_CONFORME + f"env:\n  VCPKG_COMMIT: {BASELINE_EXEMPLE}\n",
            "sans builtin-baseline": EXEMPLE_CONFORME.replace('.["builtin-baseline"]', ".baseline"),
            "sans tidy": EXEMPLE_CONFORME.replace("verifier_style.py tidy", "verifier_style.py"),
            "sans tests": EXEMPLE_CONFORME.replace("check_porte2.py tests", "check_porte2.py"),
        }
        for nom, texte in fautes.items():
            with self.subTest(faute=nom):
                self.assertNotEqual(texte, EXEMPLE_CONFORME)
                self.assertNotEqual(defauts_ci(texte, BASELINE_EXEMPLE), [])
        with self.subTest(faute="délai différent"):
            self.assertNotEqual(defauts_jobs(EXEMPLE_CONFORME.replace("timeout-minutes: 90", "timeout-minutes: 30")), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
