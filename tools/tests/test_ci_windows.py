# SPDX-License-Identifier: MIT
"""CI Windows en Release puis en Debug : job ``windows`` de ``.github/workflows/ci.yml`` (T0.15, interface G2, critère C14).

Vérification textuelle, sans bibliothèque YAML, avec le découpage en jobs du
module ``test_ci`` (T0.3, inchangé). La fonction ``defauts_windows`` rend la
liste des manquements du job ``windows`` d'un texte de workflow ; elle est
appliquée au fichier du dépôt de travail, et contrôlée sur un workflow
synthétique conforme et sur des variantes fautives (une des six commandes
manque, ordre inversé, étape Debug sans condition qui la fait tourner après un
échec, job ajouté ou renommé).
"""

from __future__ import annotations

import re
import unittest

import commun
import test_ci

CHEMIN_CI = commun.RACINE / ".github" / "workflows" / "ci.yml"
#: Jobs du workflow, inchangés (interface G2 : aucun job ajouté, renommé ni retiré).
JOBS = {"linux", "windows", "style", "integrite"}
#: Les six commandes de l'interface G2, dans l'ordre : Release, puis Debug.
COMMANDES = (
    ("cmake --preset win-release", r"cmake\s+--preset\s+win-release(?![\w-])"),
    ("cmake --build --preset win-release", r"cmake\s+--build\s+--preset\s+win-release(?![\w-])"),
    ("ctest --preset win-release", r"ctest\s+--preset\s+win-release(?![\w-])"),
    ("cmake --preset win-debug", r"cmake\s+--preset\s+win-debug(?![\w-])"),
    ("cmake --build --preset win-debug", r"cmake\s+--build\s+--preset\s+win-debug(?![\w-])"),
    ("ctest --preset win-debug", r"ctest\s+--preset\s+win-debug(?![\w-])"),
)
#: Fonctions d'état de GitHub Actions : sans l'une d'elles dans « if », une étape ne tourne pas après un échec.
FONCTIONS_ETAT = re.compile(r"\b(always|failure|cancelled)\s*\(\s*\)")


def sans_commentaires(texte: str) -> str:
    return "\n".join(re.sub(r"(^|\s)#.*$", "", ligne) for ligne in texte.splitlines())


def etapes(lignes: list[str]) -> list[str]:
    """Étapes d'un job (texte de chacune), d'après les lignes « - » au niveau de la liste steps."""
    debut = next((k for k, l in enumerate(lignes) if re.match(r"^\s*steps\s*:\s*$", l)), None)
    if debut is None:
        return []
    suite = lignes[debut + 1:]
    tirets = [len(l) - len(l.lstrip()) for l in suite if re.match(r"^\s*-\s", l)]
    if not tirets:
        return []
    niveau = min(tirets)
    resultat: list[list[str]] = []
    for ligne in suite:
        indentation = len(ligne) - len(ligne.lstrip())
        if ligne.strip() and indentation < niveau:
            break
        if re.match(r"^\s*-\s", ligne) and indentation == niveau:
            resultat.append([ligne])
        elif resultat:
            resultat[-1].append(ligne)
    return ["\n".join(etape) for etape in resultat]


def condition(etape: str) -> str:
    """Valeur de la clé ``if`` d'une étape (vide si absente)."""
    trouve = re.search(r"^\s*(?:-\s+)?if\s*:\s*(.*)$", etape, flags=re.M)
    return trouve.group(1).strip() if trouve else ""


def defauts_windows(texte: str) -> list[str]:
    """Manquements du job windows à l'interface G2 et au critère C14 ; liste vide si conforme."""
    defauts: list[str] = []
    propre = sans_commentaires(texte)
    trouves = test_ci.jobs(propre)
    if set(trouves) != JOBS:
        defauts.append(f"jobs {sorted(trouves)} au lieu de {sorted(JOBS)}")
    if "windows" not in trouves:
        return defauts + ["job windows absent"]
    lignes = trouves["windows"]
    if not any(re.match(r"^\s*runs-on\s*:\s*windows-2022\s*$", l) for l in lignes):
        defauts.append("job windows : runs-on n'est pas windows-2022")
    if test_ci.delais_du_job(lignes) != [60]:
        defauts.append("job windows : timeout-minutes n'est pas 60")
    liste = etapes(lignes)
    positions: list[int] = []
    for nom, motif in COMMANDES:
        indices = [k for k, etape in enumerate(liste) if re.search(motif, etape)]
        if len(indices) != 1:
            defauts.append(f"commande « {nom} » : {len(indices)} étape(s) au lieu d'une")
            continue
        positions.append(indices[0])
        if "win-debug" in nom and not FONCTIONS_ETAT.search(condition(liste[indices[0]])):
            defauts.append(f"étape « {nom} » : ne s'exécute pas après un échec d'une étape Release "
                           "(condition if sans always(), failure() ni cancelled())")
    if len(positions) == len(COMMANDES) and positions != sorted(positions):
        defauts.append(f"ordre des étapes {positions} : attendu Release (configuration, compilation, tests) puis Debug")
    if len(positions) == len(COMMANDES) and positions[3] <= positions[2]:
        defauts.append("les étapes Debug ne suivent pas les étapes Release")
    return defauts


EXEMPLE_CONFORME = test_ci.EXEMPLE_CONFORME.replace(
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


class CIWindows(unittest.TestCase):
    """C14 : le job windows compile et teste en Release puis en Debug."""

    def test_C14_workflow_du_depot(self):
        """C14 : le job windows du workflow contient les six commandes (cmake --preset, cmake --build --preset,
        ctest --preset, pour win-release puis win-debug), les étapes Debug tournent aussi après un échec en Release,
        et les jobs, le système et le délai sont inchangés."""
        defauts = defauts_windows(CHEMIN_CI.read_text(encoding="utf-8"))
        self.assertEqual(defauts, [], "\n".join(defauts))

    def test_C14_controle_du_controle(self):
        """Contrôle de la vérification : le workflow synthétique conforme passe (et passe aussi les vérifications de
        outils:ci) ; chaque manquement est détecté."""
        self.assertNotEqual(EXEMPLE_CONFORME, test_ci.EXEMPLE_CONFORME, "exemple non construit")
        self.assertEqual(defauts_windows(EXEMPLE_CONFORME), [])
        self.assertEqual(test_ci.defauts_ci(EXEMPLE_CONFORME, test_ci.BASELINE_EXEMPLE), [])
        self.assertEqual(test_ci.defauts_jobs(EXEMPLE_CONFORME), [])
        fautes: dict[str, str] = {}
        for nom, _ in COMMANDES:
            fautes[f"sans « {nom} »"] = EXEMPLE_CONFORME.replace(f" {nom}\n", " echo\n", 1)
        fautes["Release et Debug inversés"] = (
            EXEMPLE_CONFORME.replace("win-release", "@@").replace("win-debug", "win-release").replace("@@", "win-debug"))
        fautes["Debug sans condition"] = EXEMPLE_CONFORME.replace("        if: success() || failure()\n", "")
        fautes["Debug avec success() seul"] = EXEMPLE_CONFORME.replace("if: always()", "if: success()")
        fautes["condition en commentaire"] = EXEMPLE_CONFORME.replace("if: always()", "if: true # always()")
        fautes["compilation avant configuration"] = EXEMPLE_CONFORME.replace(
            "run: cmake --preset win-debug\n", "run: @@\n").replace(
            "run: cmake --build --preset win-debug\n", "run: cmake --preset win-debug\n").replace(
            "run: @@\n", "run: cmake --build --preset win-debug\n")
        fautes["commande en double"] = EXEMPLE_CONFORME.replace(
            "        run: ctest --preset win-release\n",
            "        run: ctest --preset win-release\n      - run: ctest --preset win-release\n")
        fautes["job ajouté"] = EXEMPLE_CONFORME.replace(
            "  style:\n", "  windows-debug:\n    runs-on: windows-2022\n    timeout-minutes: 60\n  style:\n")
        fautes["job renommé"] = EXEMPLE_CONFORME.replace("  windows:\n", "  windows-msvc:\n")
        fautes["autre système"] = EXEMPLE_CONFORME.replace("runs-on: windows-2022", "runs-on: windows-2025")
        fautes["autre délai"] = EXEMPLE_CONFORME.replace(
            "    runs-on: windows-2022\n    timeout-minutes: 60\n", "    runs-on: windows-2022\n    timeout-minutes: 90\n")
        fautes["preset voisin"] = EXEMPLE_CONFORME.replace("ctest --preset win-debug\n", "ctest --preset win-debug-x\n")
        for nom, texte in fautes.items():
            with self.subTest(faute=nom):
                self.assertNotEqual(texte, EXEMPLE_CONFORME, "variante identique à l'exemple")
                self.assertNotEqual(defauts_windows(texte), [], texte)


if __name__ == "__main__":
    unittest.main(verbosity=2)
