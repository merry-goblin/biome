# SPDX-License-Identifier: MIT
"""Définitions d'agents, procédure ``/tranche`` et gabarit de fiche (T0.14, rubrique T, critères C13 et C14).

Vérifications textuelles, sans bibliothèque YAML, des fichiers du dépôt de
travail : ``.claude/agents/<rôle>.md`` (sept rôles),
``.claude/skills/tranche/SKILL.md`` et ``conception/_gabarits/Gabarit tranche.md``.
Les marqueurs sont cherchés tels quels (sensibles à la casse, apostrophes
droites) ; texte et marqueurs sont seulement mis sous la même forme Unicode
(NFC), pour qu'un accent écrit en deux caractères ne fasse pas échouer à tort.
Chaque vérification est elle-même contrôlée sur des textes synthétiques.
"""

from __future__ import annotations

import re
import unicodedata
import unittest

import common

ROLES = ("architecte", "chercheur", "redacteur-tests", "implementeur", "relecteur", "validateur", "greffier")
ROLES_WITH_HOOKS = ("implementeur", "redacteur-tests")
#: Rôles qui ont Bash dans leurs outils (rubrique T, ligne « règle commune ») ; en-têtes inchangés (C13).
ROLES_WITH_BASH = ("redacteur-tests", "implementeur", "relecteur", "validateur", "greffier")
GIT_RULE = "Tu ne modifies ni l'index ni l'historique git"

AGENTS = common.ROOT / ".claude" / "agents"
SKILL = common.ROOT / ".claude" / "skills" / "tranche" / "SKILL.md"
TEMPLATE = common.ROOT / "conception" / "_gabarits" / "Gabarit tranche.md"

#: Marqueurs exacts de la rubrique T, par fichier (chemin relatif à la racine).
MARKERS: dict[str, tuple[str, ...]] = {
    ".claude/agents/architecte.md": ("réponses anticipées", "fiche de référence d'outil"),
    ".claude/agents/chercheur.md": ("fiche de référence d'outil", "non officiel", "date de consultation"),
    ".claude/agents/redacteur-tests.md": ("python tools/check_style.py format",
                                          "python tools/check_style.py includes", "Ambiguïtés relevées",
                                          "git grep", "tools/tests/"),
    ".claude/agents/implementeur.md": ("Consignes transmises", "git stash", "python tools/check_style.py includes"),
    ".claude/agents/relecteur.md": ("Consignes transmises", "ancienne porte"),
    ".claude/agents/validateur.md": ("scenarios/rapports/",),
    ".claude/agents/greffier.md": ("sans suite", "Porte 3"),
    ".claude/skills/tranche/SKILL.md": ("Réponses anticipées", "Consignes transmises", "Point d'avancement",
                                        "check_style.py includes", "ancienne porte", "SHA-256", "ruleset",
                                        "Essai autorisé", "ne transmets jamais au rédacteur", "tranche précédente"),
    "conception/_gabarits/Gabarit tranche.md": ("Réponses anticipées", "Ambiguïtés relevées", "Consignes transmises",
                                                "Mise en service"),
}


def nfc(text: str) -> str:
    return unicodedata.normalize("NFC", text)


def read(relative_path: str) -> str:
    return common.ROOT.joinpath(*relative_path.split("/")).read_text(encoding="utf-8")


def front_matter_of(text: str) -> str | None:
    """Texte entre la première ligne ``---`` (première ligne du fichier) et la ligne ``---`` suivante."""
    lines = text.splitlines()
    if not lines or lines[0].strip() != "---":
        return None
    for i in range(1, len(lines)):
        if lines[i].strip() == "---":
            return "\n".join(lines[1:i])
    return None


def value_of(front_matter: str, key: str) -> str | None:
    """Valeur (sans guillemets) d'une clé de premier niveau de l'en-tête, ``None`` si la clé est absente."""
    for line in front_matter.splitlines():
        found = re.match(rf"^{re.escape(key)}\s*:(.*)$", line)
        if found:
            return found.group(1).strip().strip("\"'").strip()
    return None


def tools_of(text: str) -> list[str]:
    """Outils de la ligne ``tools`` de l'en-tête (liste vide si absente)."""
    front_matter = front_matter_of(text) or ""
    raw = value_of(front_matter, "tools") or ""
    return [o.strip() for o in raw.strip("[]").split(",") if o.strip()]


def agent_structure_defects(text: str, role: str) -> list[str]:
    """Manquements au critère C13 pour une définition d'agent ; liste vide si conforme."""
    front_matter = front_matter_of(text)
    if front_matter is None:
        return ["en-tête YAML absent (premières lignes ---)"]
    defects: list[str] = []
    if value_of(front_matter, "name") != role:
        defects.append(f"name: {role} absent")
    if not value_of(front_matter, "description"):
        defects.append("description absente ou vide")
    for key in ("tools", "model"):
        if value_of(front_matter, key) is None:
            defects.append(f"clé {key} absente")
    disallowed = value_of(front_matter, "disallowedTools")
    if disallowed is None or "Agent" not in [o.strip() for o in disallowed.strip("[]").split(",")]:
        defects.append("disallowedTools ne contient pas Agent")
    has_hooks = value_of(front_matter, "hooks") is not None
    if has_hooks != (role in ROLES_WITH_HOOKS):
        defects.append("clé hooks présente à tort" if has_hooks else "clé hooks absente")
    return defects


def skill_structure_defects(text: str) -> list[str]:
    """Manquements au critère C13 pour ``SKILL.md`` ; liste vide si conforme."""
    front_matter = front_matter_of(text)
    if front_matter is None:
        return ["en-tête YAML absent (premières lignes ---)"]
    defects: list[str] = []
    if value_of(front_matter, "name") != "tranche":
        defects.append("name: tranche absent")
    if value_of(front_matter, "disable-model-invocation") != "true":
        defects.append("disable-model-invocation: true absent")
    return defects


def missing_markers(text: str, markers: tuple[str, ...]) -> list[str]:
    """Marqueurs absents du texte (recherche exacte, sensible à la casse, après NFC)."""
    content = nfc(text)
    return [m for m in markers if nfc(m) not in content]


def marker_defects(relative_path: str, text: str) -> list[str]:
    """Manquements au critère C14 pour un fichier : marqueurs de la rubrique T, et règle git commune pour un agent
    dont la ligne tools contient Bash."""
    expected = list(MARKERS.get(relative_path, ()))
    if relative_path.startswith(".claude/agents/") and "Bash" in tools_of(text):
        expected.append(GIT_RULE)
    return missing_markers(text, tuple(expected))


def synthetic_definition(role: str, body: str = "", tools: str = "Read, Grep, Glob, Write, Edit, Bash") -> str:
    hooks = ""
    if role in ROLES_WITH_HOOKS:
        hooks = ("hooks:\n  PreToolUse:\n    - hooks:\n        - type: command\n"
                 f"          command: 'python \"${{CLAUDE_PROJECT_DIR}}/tools/hooks/guard_paths.py\" --role {role}'\n"
                 "          onFailure: block\n")
    return (f"---\nname: {role}\ndescription: Agent d'essai.\ntools: {tools}\ndisallowedTools: Agent\n"
            f"model: opus\n{hooks}---\n\nTu es l'agent {role}.\n{body}\n")


class DefinitionStructure(unittest.TestCase):
    """C13 : en-têtes des sept définitions d'agents et de SKILL.md."""

    def test_C13_definitions_du_depot(self):
        """C13 : name, description non vide, tools, model, disallowedTools avec Agent ; hooks seulement pour deux rôles."""
        for role in ROLES:
            with self.subTest(role=role):
                defects = agent_structure_defects((AGENTS / f"{role}.md").read_text(encoding="utf-8"), role)
                self.assertEqual(defects, [], "\n".join(defects))

    def test_C13_skill_du_depot(self):
        """C13 : SKILL.md a name: tranche et disable-model-invocation: true."""
        defects = skill_structure_defects(SKILL.read_text(encoding="utf-8"))
        self.assertEqual(defects, [], "\n".join(defects))

    def test_C13_controle_du_controle(self):
        """Contrôle de la vérification C13 : un en-tête conforme passe, chaque manquement est détecté."""
        for role in ROLES:
            passed = synthetic_definition(role)
            with self.subTest(role=role, case="conforme"):
                self.assertEqual(agent_structure_defects(passed, role), [])
            faulty = {
                "sans en-tête": passed.replace("---\n", "", 1),
                "autre nom": passed.replace(f"name: {role}\n", "name: autre\n"),
                "description vide": passed.replace("description: Agent d'essai.\n", "description:\n"),
                "sans tools": re.sub(r"^tools:.*\n", "", passed, flags=re.M),
                "sans model": passed.replace("model: opus\n", ""),
                "sans disallowedTools": passed.replace("disallowedTools: Agent\n", ""),
                "disallowedTools sans Agent": passed.replace("disallowedTools: Agent\n", "disallowedTools: Write\n"),
                "clé hors de l'en-tête": passed.replace("model: opus\n", "", 1).replace(
                    "\nTu es", "\nmodel: opus\nTu es"),
            }
            if role in ROLES_WITH_HOOKS:
                faulty["sans hooks"] = re.sub(r"hooks:\n(  .*\n)+", "", passed, count=1)
            else:
                faulty["hooks à tort"] = passed.replace("model: opus\n", "model: opus\nhooks:\n  Stop: []\n")
            for name, text in faulty.items():
                with self.subTest(role=role, faute=name):
                    self.assertNotEqual(text, passed)
                    self.assertNotEqual(agent_structure_defects(text, role), [])
        skill = "---\nname: tranche\ndescription: Essai.\ndisable-model-invocation: true\n---\n\nCorps.\n"
        self.assertEqual(skill_structure_defects(skill), [])
        for name, text in {"autre nom": skill.replace("name: tranche", "name: autre"),
                           "invocation permise": skill.replace("invocation: true", "invocation: false"),
                           "sans la clé": skill.replace("disable-model-invocation: true\n", "")}.items():
            with self.subTest(skill=name):
                self.assertNotEqual(skill_structure_defects(text), [])


class TextMarkers(unittest.TestCase):
    """C14 : marqueurs exacts de la rubrique T."""

    def test_C14_marqueurs_des_fichiers_du_depot(self):
        """C14 : chaque fichier de la rubrique T contient chacun de ses marqueurs (et la règle git pour un agent avec Bash)."""
        for relative_path in MARKERS:
            with self.subTest(file=relative_path):
                missing = marker_defects(relative_path, read(relative_path))
                self.assertEqual(missing, [], f"marqueurs absents de {relative_path} : {missing}")

    def test_C14_regle_git_des_agents_avec_bash(self):
        """C14 : chaque définition d'agent dont la ligne tools contient Bash contient la règle git commune ; ces agents
        sont exactement ceux de la rubrique T."""
        with_bash = [r for r in ROLES if "Bash" in tools_of((AGENTS / f"{r}.md").read_text(encoding="utf-8"))]
        self.assertEqual(sorted(with_bash), sorted(ROLES_WITH_BASH))
        for role in with_bash:
            with self.subTest(role=role):
                text = (AGENTS / f"{role}.md").read_text(encoding="utf-8")
                self.assertTrue(nfc(GIT_RULE) in nfc(text), f"« {GIT_RULE} » absent de {role}.md")

    def test_C14_controle_du_controle(self):
        """Contrôle de la vérification C14 : un texte conforme passe ; retirer un marqueur, changer sa casse ou son
        apostrophe le fait détecter ; la règle git n'est exigée que si tools contient Bash."""
        for relative_path, markers in MARKERS.items():
            body = "\n".join(f"- {m}" for m in markers)
            if relative_path.startswith(".claude/agents/"):
                role = relative_path.rsplit("/", 1)[1][:-3]
                passed = synthetic_definition(role, body + "\n- " + GIT_RULE + " (règle commune).")
            else:
                passed = "---\nname: x\n---\n\n" + body + "\n"
            with self.subTest(file=relative_path, case="conforme"):
                self.assertEqual(marker_defects(relative_path, passed), [])
            with self.subTest(file=relative_path, case="conforme en NFD"):
                self.assertEqual(marker_defects(relative_path, unicodedata.normalize("NFD", passed)), [])
            for marker in markers:
                variants = {"absent": passed.replace(f"- {marker}\n", "- \n")}
                if marker.lower() != marker:
                    variants["casse"] = passed.replace(f"- {marker}\n", f"- {marker.lower()}\n")
                else:
                    variants["casse"] = passed.replace(f"- {marker}\n", f"- {marker.upper()}\n")
                if "'" in marker:
                    variants["apostrophe courbe"] = passed.replace(f"- {marker}\n",
                                                                    f"- {marker.replace(chr(39), chr(8217))}\n")
                for name, text in variants.items():
                    with self.subTest(file=relative_path, marker=marker, variant=name):
                        self.assertNotEqual(text, passed)
                        # Un marqueur peut en contenir un autre : on vérifie que celui-ci est signalé.
                        self.assertIn(marker, marker_defects(relative_path, text))
        # Règle git commune : exigée avec Bash, pas sans.
        without_rule = synthetic_definition("relecteur", "\n".join(MARKERS[".claude/agents/relecteur.md"]))
        self.assertEqual(marker_defects(".claude/agents/relecteur.md", without_rule), [GIT_RULE])
        curly = without_rule + GIT_RULE.replace("'", "’") + "\n"
        self.assertEqual(marker_defects(".claude/agents/relecteur.md", curly), [GIT_RULE])
        without_bash = synthetic_definition("architecte", "\n".join(MARKERS[".claude/agents/architecte.md"]),
                                            tools="Read, Grep, Glob, Write, Edit")
        self.assertEqual(marker_defects(".claude/agents/architecte.md", without_bash), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
