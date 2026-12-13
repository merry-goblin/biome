# SPDX-License-Identifier: MIT
"""Déclaration des blocages dans les définitions d'agents (T0.3, section J, critère C23).

Vérification textuelle de l'en-tête YAML (entre les deux premières lignes
``---``) de ``.claude/agents/implementeur.md`` et ``.claude/agents/redacteur-tests.md``,
sans bibliothèque YAML. La fonction ``defauts_agent`` est contrôlée sur des
en-têtes synthétiques conformes (forme shell et forme ``command`` + ``args``)
et sur des variantes fautives.
"""

from __future__ import annotations

import re
import unittest

import commun

ROLES = ("implementeur", "redacteur-tests")


def en_tete(texte: str) -> str | None:
    """Texte entre la première ligne ``---`` (première ligne du fichier) et la ligne ``---`` suivante."""
    lignes = texte.splitlines()
    if not lignes or lignes[0].strip() != "---":
        return None
    for i in range(1, len(lignes)):
        if lignes[i].strip() == "---":
            return "\n".join(lignes[1:i])
    return None


def bloc_hooks(entete: str) -> str | None:
    """Lignes de la clé ``hooks`` de premier niveau et de ses lignes indentées."""
    lignes = entete.splitlines()
    for i, ligne in enumerate(lignes):
        if re.match(r"^hooks\s*:\s*$", ligne):
            bloc = [ligne]
            for suite in lignes[i + 1:]:
                if suite.strip() and not suite[0].isspace():
                    break
                bloc.append(suite)
            return "\n".join(bloc)
    return None


def defauts_agent(texte: str, role: str) -> list[str]:
    """Manquements de la définition d'agent au critère C23 (et à la section J) ; liste vide si conforme."""
    entete = en_tete(texte)
    if entete is None:
        return ["en-tête YAML absent (premières lignes ---)"]
    defauts: list[str] = []
    hooks = bloc_hooks(entete)
    if hooks is None:
        return ["clé hooks absente de l'en-tête"]
    if not re.search(r"^\s+PreToolUse\s*:\s*$", hooks, flags=re.M):
        defauts.append("événement PreToolUse absent")
    if not re.search(r"^\s+-\s+hooks\s*:\s*$", hooks, flags=re.M):
        defauts.append("groupe « - hooks: » absent")
    types = re.findall(r"^\s*-?\s*type\s*:\s*['\"]?(\w+)['\"]?\s*$", hooks, flags=re.M)
    if types != ["command"]:
        defauts.append(f"un seul gestionnaire « type: command » attendu, trouvé : {types}")
    if not re.search(r"^\s*-?\s*command\s*:", hooks, flags=re.M):
        defauts.append("champ command absent")
    for attendu in ("tools/hooks/garde_chemins.py", "CLAUDE_PROJECT_DIR", "--role"):
        if attendu not in hooks:
            defauts.append(f"la commande ne cite pas {attendu}")
    if not re.search(rf"(?<![\w-]){re.escape(role)}(?![\w-])", hooks):
        defauts.append(f"la commande ne cite pas le rôle {role}")
    for autre in ROLES:
        if autre != role and re.search(rf"(?<![\w-]){re.escape(autre)}(?![\w-])", hooks):
            defauts.append(f"la commande cite le rôle d'un autre agent : {autre}")
    if not re.search(r"^\s*-?\s*onFailure\s*:\s*(block|\"block\"|'block')\s*$", hooks, flags=re.M):
        defauts.append("ligne « onFailure: block » absente")
    if re.search(r"^\s*-?\s*matcher\s*:", entete, flags=re.M):
        defauts.append("clé matcher présente")
    return defauts


def definition(role: str, hooks: str) -> str:
    return (f"---\nname: {role}\ndescription: Agent d'essai.\ntools: Read, Grep, Glob, Write, Edit, Bash\n"
            f"disallowedTools: Agent\nmodel: opus\n{hooks}---\n\nTu es l'agent {role}.\n")


def hooks_forme_shell(role: str) -> str:
    return ("hooks:\n  PreToolUse:\n    - hooks:\n        - type: command\n"
            f"          command: 'python \"${{CLAUDE_PROJECT_DIR}}/tools/hooks/garde_chemins.py\" --role {role}'\n"
            "          onFailure: block\n")


def hooks_forme_args(role: str) -> str:
    return ("hooks:\n  PreToolUse:\n    - hooks:\n        - type: command\n          command: py\n"
            "          args:\n            - \"${CLAUDE_PROJECT_DIR}/tools/hooks/garde_chemins.py\"\n"
            f"            - \"--role\"\n            - \"{role}\"\n          onFailure: \"block\"\n")


class DeclarationDesBlocages(unittest.TestCase):
    """C23 : en-têtes des deux définitions d'agents du dépôt de travail."""

    def test_C23_definitions_du_depot(self):
        """C23 : hooks, PreToolUse, groupe « - hooks: », type: command, commande qui cite le script, CLAUDE_PROJECT_DIR, --role et le rôle, onFailure: block, aucun matcher."""
        for role in ROLES:
            with self.subTest(role=role):
                chemin = commun.RACINE / ".claude" / "agents" / f"{role}.md"
                defauts = defauts_agent(chemin.read_text(encoding="utf-8"), role)
                self.assertEqual(defauts, [], "\n".join(defauts))

    def test_C23_controle_du_controle(self):
        """Contrôle de la vérification : les deux formes admises passent, chaque manquement est détecté."""
        for role in ROLES:
            for forme in (hooks_forme_shell, hooks_forme_args):
                with self.subTest(role=role, forme=forme.__name__):
                    self.assertEqual(defauts_agent(definition(role, forme(role)), role), [])
            conforme = hooks_forme_shell(role)
            fautes = {
                "sans hooks": "",
                "hors de l'en-tête": None,
                "sans groupe": conforme.replace("    - hooks:\n        - type: command\n          command:",
                                                "    - type: command\n      command:").replace(
                                                    "          onFailure", "      onFailure"),
                "avec matcher": conforme.replace("    - hooks:\n", "    - matcher: \"*\"\n      hooks:\n"),
                "sans onFailure": conforme.replace("          onFailure: block\n", ""),
                "onFailure continue": conforme.replace("onFailure: block", "onFailure: continue"),
                "sans CLAUDE_PROJECT_DIR": conforme.replace("${CLAUDE_PROJECT_DIR}/", ""),
                "sans --role": conforme.replace(f"--role {role}", role),
                "autre rôle": conforme.replace(f"--role {role}", "--role " + [r for r in ROLES if r != role][0]),
                "autre script": conforme.replace("garde_chemins.py", "autre.py"),
                "type prompt": conforme.replace("type: command", "type: prompt"),
                "deux gestionnaires": conforme + "        - type: command\n          command: echo\n",
                "PostToolUse": conforme.replace("PreToolUse", "PostToolUse"),
            }
            for nom, hooks in fautes.items():
                with self.subTest(role=role, faute=nom):
                    if hooks is None:
                        texte = definition(role, "") + "\n" + conforme
                    else:
                        self.assertNotEqual(hooks, conforme)
                        texte = definition(role, hooks)
                    self.assertNotEqual(defauts_agent(texte, role), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
