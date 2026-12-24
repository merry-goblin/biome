# SPDX-License-Identifier: MIT
"""Conditions des étapes de la CI : ``.github/workflows/ci.yml`` (T0.8, interface W, critère C20 ; report de T0.17).

Vérifie que les étapes de contrôle tournent bien, et qu'aucun échec n'est
avalé. La fonction ``defauts_conditions`` procède par liste fermée : toute
condition ``if`` non prévue par l'interface W est un manquement, quelle que soit
sa forme. Vérification textuelle, avec le découpage des modules ``test_ci``,
``test_ci_windows`` et ``test_durees``, inchangés. Elle est appliquée au fichier
du dépôt de travail, et contrôlée sur un workflow synthétique conforme et sur des
variantes fautives.
"""

from __future__ import annotations

import re
import unittest

import test_ci
import test_ci_windows
import test_durees

#: Condition admise pour chaque job ; un job absent de la table n'en a aucune.
CONDITIONS_DE_JOB = {"integrite": ["github.event_name == 'pull_request'"]}
#: Conditions d'étape admises dans tous les jobs (chaîne vide : pas de condition).
CONDITIONS_COMMUNES = {"", "success() || failure()"}
#: Même chose après un échec, mais seulement si une étape précédente du job a réussi.
APRES_UNE_ETAPE = re.compile(r"\(success\(\) \|\| failure\(\)\) && steps\.([\w-]+)\.outcome == 'success'")
CONDITIONS_LINUX = {"matrix.preset == 'release'", "matrix.preset != 'release'"}
CONDITION_PORTE = "steps.porte.outputs.commit != ''"
#: Arguments de ctest dans le job integrite : la liste complète des tests, sans aucun filtre.
LISTE_COMPLETE = (["--preset", "release", "--show-only=json-v1"], ["--show-only=json-v1", "--preset", "release"])


def normaliser(condition: str) -> str:
    """Condition sans les espaces ni les ``${{ }}`` qui l'entourent."""
    condition = condition.strip()
    entouree = re.fullmatch(r"\$\{\{(.*)\}\}", condition)
    return entouree.group(1).strip() if entouree else condition


def commandes(etape: str) -> list[str]:
    """Commandes de la clé ``run`` d'une étape, une par ligne ; une ligne coupée par ``\\`` est recollée."""
    lignes = etape.splitlines()
    for k, ligne in enumerate(lignes):
        cle = re.match(r"^(\s*(?:-\s+)?)run\s*:\s*(.*)$", ligne)
        if cle:
            break
    else:
        return []
    suite: list[str] = []
    for ligne in lignes[k + 1:]:
        if ligne.strip() and len(ligne) - len(ligne.lstrip()) <= len(cle.group(1)):
            break
        if ligne.strip():
            suite.append(ligne.strip())
    if cle.group(2).startswith("|"):
        return re.sub(r"\\\n", " ", "\n".join(suite)).splitlines()
    return [" ".join([re.sub(r"^>[+-]?\s*$", "", cle.group(2)), *suite]).strip()]


def sans_redirection(arguments: list[str]) -> list[str]:
    """Arguments d'une commande, sans ``> fichier``."""
    reste: list[str] = []
    suite = iter(arguments)
    for argument in suite:
        if argument == ">":
            next(suite, "")
        elif not argument.startswith(">"):
            reste.append(argument)
    return reste


def conditions_du_job(lignes: list[str]) -> list[str]:
    """Clés ``if`` au premier niveau d'un job (pas celles des étapes)."""
    utiles = [ligne for ligne in lignes if ligne.strip()]
    niveau = min((len(ligne) - len(ligne.lstrip()) for ligne in utiles), default=0)
    trouves = [re.match(r"^(\s*)if\s*:(.*)$", ligne) for ligne in utiles]
    return [normaliser(t.group(2)) for t in trouves if t and len(t.group(1)) == niveau]


def condition_admise(condition: str, job: str, precedentes: set[str]) -> bool:
    """La condition d'une étape est-elle prévue par l'interface W ? ``precedentes`` : identifiants des étapes déjà
    passées dans ce job."""
    if condition in CONDITIONS_COMMUNES:
        return True
    apres = APRES_UNE_ETAPE.fullmatch(condition)
    if apres:
        return apres.group(1) in precedentes
    if job == "linux":
        return condition in CONDITIONS_LINUX
    return job == "integrite" and condition == CONDITION_PORTE and "porte" in precedentes


def defauts_conditions(texte: str) -> list[str]:
    """Manquements du workflow à l'interface W ; liste vide si conforme."""
    propre = test_ci_windows.sans_commentaires(texte)
    defauts = [f"continue-on-error interdit : {ligne.strip()}" for ligne in propre.splitlines()
               if "continue-on-error" in ligne]
    listes_completes = 0
    trouves = test_ci.jobs(propre)
    for job, lignes in trouves.items():
        attendues = CONDITIONS_DE_JOB.get(job, [])
        if conditions_du_job(lignes) != attendues:
            defauts.append(f"job {job} : conditions {conditions_du_job(lignes)} au lieu de {attendues}")
        precedentes: set[str] = set()
        for etape in test_ci_windows.etapes(lignes):
            condition = normaliser(test_ci_windows.condition(etape))
            if not condition_admise(condition, job, precedentes):
                defauts.append(f"job {job} : condition d'étape non prévue « {condition} »")
            precedentes |= set(re.findall(r"^\s*(?:-\s+)?id\s*:\s*([\w-]+)\s*$", etape, flags=re.M))
            for commande in commandes(etape):
                if "||" in commande or re.search(r"\bset\s+\+(\w*e|o\s+errexit)", commande):
                    defauts.append(f"job {job} : échec avalé par « {commande} »")
            if job == "integrite":
                for arguments in map(sans_redirection, test_durees.appels_ctest(etape, "")):
                    listes_completes += arguments in LISTE_COMPLETE
                    if arguments not in LISTE_COMPLETE:
                        defauts.append(f"job integrite : ctest {arguments} au lieu de {LISTE_COMPLETE[0]}")
    if not listes_completes:
        defauts.append("job integrite : aucune liste complète des tests")
    return defauts


#: Étapes du job integrite, avec la mesure du coût des benchmarks (interface G de T0.8).
ETAPES_INTEGRITE = """\
      - uses: actions/checkout@{hash} # v4.2.2
      - name: Commit de la porte
        id: porte
        run: |
          porte="$(python tete/tools/check_porte2.py commit --depot tete)"
          echo "commit=$porte" >> "$GITHUB_OUTPUT"
      - name: Fichiers gelés depuis la porte
        if: steps.porte.outputs.commit != ''
        run: python tete/tools/check_porte2.py fichiers --depot tete
      - name: Outils de compilation
        if: steps.porte.outputs.commit != ''
        run: |
          sudo apt-get update -q
          sudo apt-get install -y -q ninja-build clang-18 clang-format-18 valgrind
      - name: Tests découverts au commit de la porte et à la tête
        if: steps.porte.outputs.commit != ''
        run: |
          for arbre in porte tete; do
            (
              cd "$arbre"
              cmake --preset release -DCMAKE_CXX_COMPILER=clang++-18 -DBIOME_BUILD_BENCHMARKS=ON
              cmake --build --preset release
              ctest --preset release --show-only=json-v1 > "$GITHUB_WORKSPACE/tests-$arbre.json"
            )
          done
      - name: Aucun test disparu depuis la porte
        if: steps.porte.outputs.commit != ''
        run: python tete/tools/check_porte2.py tests --porte tests-porte.json --courant tests-tete.json
      - name: Coût des benchmarks depuis la porte
        if: steps.porte.outputs.commit != ''
        run: |
          python tete/tools/mesurer_instructions.py mesurer --build porte/build/release --sortie instructions-porte.json
          python tete/tools/mesurer_instructions.py mesurer --build tete/build/release --sortie instructions-tete.json
          python tete/tools/mesurer_instructions.py comparer --base instructions-porte.json --tete instructions-tete.json
""".replace("{hash}", test_ci.HASH)

#: Workflow conforme aux interfaces W et G : celui de ``outils:durees``, avec les conditions Debug du dépôt et les
#: étapes ci-dessus. Employé aussi par ``outils:mesure_instructions`` (C19).
CI_CONFORME = re.sub(
    r"(  integrite:\n.*?    steps:\n).*", lambda debut: debut.group(1) + ETAPES_INTEGRITE,
    test_durees.CI_CONFORME.replace(
        "      - name: Configuration (Debug)\n", "      - name: Configuration (Debug)\n        id: cfg\n").replace(
        "if: ${{ !cancelled() && steps.cfg.outcome == 'success' }}",
        "if: ${{ (success() || failure()) && steps.cfg.outcome == 'success' }}").replace(
        "if: always()", "if: success() || failure()"),
    flags=re.S)


class ConditionsCI(unittest.TestCase):
    """C20 : les étapes de contrôle de la CI tournent, et un échec y reste un échec."""

    def test_C20_workflow_du_depot(self):
        """C20 : conditions du workflow du dépôt toutes prévues par l'interface W, aucun continue-on-error, aucun
        échec avalé, liste complète des tests dans le job integrite."""
        defauts = defauts_conditions(test_ci.CHEMIN_CI.read_text(encoding="utf-8"))
        self.assertEqual(defauts, [], "\n".join(defauts))

    def test_C20_controle_du_controle(self):
        """Contrôle de la vérification : le workflow conforme passe (et passe aussi outils:ci, outils:ci_windows et
        outils:durees), de même que deux écritures équivalentes ; chaque variante fautive est détectée."""
        self.assertEqual(defauts_conditions(CI_CONFORME), [])
        for fonction, arguments in ((test_ci.defauts_ci, (test_ci.BASELINE_EXEMPLE,)), (test_ci.defauts_jobs, ()),
                                    (test_ci_windows.defauts_windows, ()), (test_durees.defauts_etapes, ())):
            self.assertEqual(fonction(CI_CONFORME, *arguments), [], fonction.__name__)

        def remplacer(ancien: str, nouveau: str) -> str:
            self.assertIn(ancien, CI_CONFORME)
            return CI_CONFORME.replace(ancien, nouveau, 1)

        for nom, texte in (
            ("accolades", remplacer("if: matrix.preset == 'release'", "if: ${{matrix.preset == 'release'}}")),
            ("autre ordre", remplacer("ctest --preset release --show-only=json-v1 > ",
                                      "ctest --show-only=json-v1 --preset release >")),
        ):
            with self.subTest(admis=nom):
                self.assertEqual(defauts_conditions(texte), [])

        debug = "if: success() || failure()"
        apres = "steps.cfg.outcome == 'success' }}"
        liste = "ctest --preset release --show-only=json-v1"
        porte = "if: " + CONDITION_PORTE
        etape_windows = "      - name: Tests (Release)\n"
        etape_linux = "      - name: Avec\n"
        fautes = {
            "Debug en failure()": remplacer(debug, "if: failure()"),
            "Debug en always()": remplacer(debug, "if: always()"),
            "&& false": remplacer(debug, debug + " && false"),
            "outcome == 'failure'": remplacer(apres, apres.replace("success", "failure")),
            "identifiant inconnu": remplacer(apres, apres.replace("cfg", "configuration")),
            "identifiant d'une étape suivante": remplacer("        id: cfg\n", "").replace(
                "      - name: Tests (Debug)\n", "      - name: Tests (Debug)\n        id: cfg\n"),
            "condition sur plusieurs lignes": remplacer(debug, "if: >-\n          failure()"),
            "condition ajoutée": remplacer(etape_windows, etape_windows + "        if: false\n"),
            "condition de matrice hors de linux": remplacer(
                etape_windows, etape_windows + "        if: matrix.preset == 'release'\n"),
            "autre preset": remplacer("if: matrix.preset == 'release'", "if: matrix.preset == 'debug'"),
            "continue-on-error sous Windows": remplacer(etape_windows, etape_windows + "        continue-on-error: true\n"),
            "continue-on-error sous Linux": remplacer(etape_linux, etape_linux + "        continue-on-error: true\n"),
            "continue-on-error au niveau du job": remplacer(
                "    runs-on: windows-2022\n", "    runs-on: windows-2022\n    continue-on-error: true\n"),
            "job windows sauté": remplacer("    runs-on: windows-2022\n", "    runs-on: windows-2022\n    if: false\n"),
            "job integrite toujours lancé": remplacer("    if: github.event_name == 'pull_request'\n", ""),
            "job integrite sauté": remplacer("== 'pull_request'", "== 'pull_request' && false"),
            "étape porte absente": remplacer("        id: porte\n", ""),
            "condition de la porte inversée": remplacer(porte, porte.replace("!=", "==")),
            "--label-exclude avec une espace": remplacer(liste, liste + " --label-exclude outils"),
            "--label-exclude avec =": remplacer(liste, liste + " --label-exclude=outils"),
            "-LE": remplacer(liste, liste + " -LE outils"),
            "liste des tests absente": remplacer(liste, "echo"),
            "|| true": remplacer("run: ctest --preset win-release -LE '^outils$'",
                                 "run: ctest --preset win-release -LE '^outils$' || true"),
            "set +e": remplacer("          for arbre in", "          set +e\n          for arbre in"),
        }
        for nom, texte in fautes.items():
            with self.subTest(faute=nom):
                self.assertNotEqual(texte, CI_CONFORME, "variante identique au workflow conforme")
                self.assertNotEqual(defauts_conditions(texte), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
