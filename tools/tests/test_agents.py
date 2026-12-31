# SPDX-License-Identifier: MIT
"""Déclaration des blocages dans les définitions d'agents (T0.3, section J, critère C23).

Vérification textuelle de l'en-tête YAML (entre les deux premières lignes
``---``) de ``.claude/agents/implementeur.md`` et ``.claude/agents/redacteur-tests.md``,
sans bibliothèque YAML. La fonction ``agent_defects`` est contrôlée sur des
en-têtes synthétiques conformes (forme shell et forme ``command`` + ``args``)
et sur des variantes fautives.
"""

from __future__ import annotations

import re
import unittest

import common

ROLES = ("implementeur", "redacteur-tests")


def front_matter_of(text: str) -> str | None:
    """Texte entre la première ligne ``---`` (première ligne du fichier) et la ligne ``---`` suivante."""
    lines = text.splitlines()
    if not lines or lines[0].strip() != "---":
        return None
    for i in range(1, len(lines)):
        if lines[i].strip() == "---":
            return "\n".join(lines[1:i])
    return None


def hooks_block(front_matter: str) -> str | None:
    """Lignes de la clé ``hooks`` de premier niveau et de ses lignes indentées."""
    lines = front_matter.splitlines()
    for i, line in enumerate(lines):
        if re.match(r"^hooks\s*:\s*$", line):
            block = [line]
            for following in lines[i + 1:]:
                if following.strip() and not following[0].isspace():
                    break
                block.append(following)
            return "\n".join(block)
    return None


def agent_defects(text: str, role: str) -> list[str]:
    """Manquements de la définition d'agent au critère C23 (et à la section J) ; liste vide si conforme."""
    front_matter = front_matter_of(text)
    if front_matter is None:
        return ["en-tête YAML absent (premières lignes ---)"]
    defects: list[str] = []
    hooks = hooks_block(front_matter)
    if hooks is None:
        return ["clé hooks absente de l'en-tête"]
    if not re.search(r"^\s+PreToolUse\s*:\s*$", hooks, flags=re.M):
        defects.append("événement PreToolUse absent")
    if not re.search(r"^\s+-\s+hooks\s*:\s*$", hooks, flags=re.M):
        defects.append("groupe « - hooks: » absent")
    types = re.findall(r"^\s*-?\s*type\s*:\s*['\"]?(\w+)['\"]?\s*$", hooks, flags=re.M)
    if types != ["command"]:
        defects.append(f"un seul gestionnaire « type: command » attendu, trouvé : {types}")
    if not re.search(r"^\s*-?\s*command\s*:", hooks, flags=re.M):
        defects.append("champ command absent")
    for expected in ("tools/hooks/guard_paths.py", "CLAUDE_PROJECT_DIR", "--role"):
        if expected not in hooks:
            defects.append(f"la commande ne cite pas {expected}")
    if not re.search(rf"(?<![\w-]){re.escape(role)}(?![\w-])", hooks):
        defects.append(f"la commande ne cite pas le rôle {role}")
    for other in ROLES:
        if other != role and re.search(rf"(?<![\w-]){re.escape(other)}(?![\w-])", hooks):
            defects.append(f"la commande cite le rôle d'un autre agent : {other}")
    if not re.search(r"^\s*-?\s*onFailure\s*:\s*(block|\"block\"|'block')\s*$", hooks, flags=re.M):
        defects.append("ligne « onFailure: block » absente")
    if re.search(r"^\s*-?\s*matcher\s*:", front_matter, flags=re.M):
        defects.append("clé matcher présente")
    return defects


def definition(role: str, hooks: str) -> str:
    return (f"---\nname: {role}\ndescription: Agent d'essai.\ntools: Read, Grep, Glob, Write, Edit, Bash\n"
            f"disallowedTools: Agent\nmodel: opus\n{hooks}---\n\nTu es l'agent {role}.\n")


def shell_form_hooks(role: str) -> str:
    return ("hooks:\n  PreToolUse:\n    - hooks:\n        - type: command\n"
            f"          command: 'python \"${{CLAUDE_PROJECT_DIR}}/tools/hooks/guard_paths.py\" --role {role}'\n"
            "          onFailure: block\n")


def args_form_hooks(role: str) -> str:
    return ("hooks:\n  PreToolUse:\n    - hooks:\n        - type: command\n          command: py\n"
            "          args:\n            - \"${CLAUDE_PROJECT_DIR}/tools/hooks/guard_paths.py\"\n"
            f"            - \"--role\"\n            - \"{role}\"\n          onFailure: \"block\"\n")


class GuardDeclaration(unittest.TestCase):
    """C23 : en-têtes des deux définitions d'agents du dépôt de travail."""

    def test_C23_definitions_du_depot(self):
        """C23 : hooks, PreToolUse, groupe « - hooks: », type: command, commande qui cite le script, CLAUDE_PROJECT_DIR, --role et le rôle, onFailure: block, aucun matcher."""
        for role in ROLES:
            with self.subTest(role=role):
                path = common.ROOT / ".claude" / "agents" / f"{role}.md"
                defects = agent_defects(path.read_text(encoding="utf-8"), role)
                self.assertEqual(defects, [], "\n".join(defects))

    def test_C23_controle_du_controle(self):
        """Contrôle de la vérification : les deux formes admises passent, chaque manquement est détecté."""
        for role in ROLES:
            for form in (shell_form_hooks, args_form_hooks):
                with self.subTest(role=role, form=form.__name__):
                    self.assertEqual(agent_defects(definition(role, form(role)), role), [])
            passed = shell_form_hooks(role)
            faulty = {
                "sans hooks": "",
                "hors de l'en-tête": None,
                "sans groupe": passed.replace("    - hooks:\n        - type: command\n          command:",
                                              "    - type: command\n      command:").replace(
                                                    "          onFailure", "      onFailure"),
                "avec matcher": passed.replace("    - hooks:\n", "    - matcher: \"*\"\n      hooks:\n"),
                "sans onFailure": passed.replace("          onFailure: block\n", ""),
                "onFailure continue": passed.replace("onFailure: block", "onFailure: continue"),
                "sans CLAUDE_PROJECT_DIR": passed.replace("${CLAUDE_PROJECT_DIR}/", ""),
                "sans --role": passed.replace(f"--role {role}", role),
                "autre rôle": passed.replace(f"--role {role}", "--role " + [r for r in ROLES if r != role][0]),
                "autre script": passed.replace("guard_paths.py", "autre.py"),
                "type prompt": passed.replace("type: command", "type: prompt"),
                "deux gestionnaires": passed + "        - type: command\n          command: echo\n",
                "PostToolUse": passed.replace("PreToolUse", "PostToolUse"),
            }
            for name, hooks in faulty.items():
                with self.subTest(role=role, faute=name):
                    if hooks is None:
                        text = definition(role, "") + "\n" + passed
                    else:
                        self.assertNotEqual(hooks, passed)
                        text = definition(role, hooks)
                    self.assertNotEqual(agent_defects(text, role), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
