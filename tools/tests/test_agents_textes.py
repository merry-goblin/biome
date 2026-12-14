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

import commun

ROLES = ("architecte", "chercheur", "redacteur-tests", "implementeur", "relecteur", "validateur", "greffier")
ROLES_AVEC_HOOKS = ("implementeur", "redacteur-tests")
#: Rôles qui ont Bash dans leurs outils (rubrique T, ligne « règle commune ») ; en-têtes inchangés (C13).
ROLES_AVEC_BASH = ("redacteur-tests", "implementeur", "relecteur", "validateur", "greffier")
REGLE_GIT = "Tu ne modifies ni l'index ni l'historique git"

AGENTS = commun.RACINE / ".claude" / "agents"
SKILL = commun.RACINE / ".claude" / "skills" / "tranche" / "SKILL.md"
GABARIT = commun.RACINE / "conception" / "_gabarits" / "Gabarit tranche.md"

#: Marqueurs exacts de la rubrique T, par fichier (chemin relatif à la racine).
MARQUEURS: dict[str, tuple[str, ...]] = {
    ".claude/agents/architecte.md": ("réponses anticipées", "fiche de référence d'outil"),
    ".claude/agents/chercheur.md": ("fiche de référence d'outil", "non officiel", "date de consultation"),
    ".claude/agents/redacteur-tests.md": ("python tools/verifier_style.py format",
                                          "python tools/verifier_style.py inclusions", "Ambiguïtés relevées",
                                          "git grep", "tools/tests/"),
    ".claude/agents/implementeur.md": ("Consignes transmises", "git stash", "python tools/verifier_style.py inclusions"),
    ".claude/agents/relecteur.md": ("Consignes transmises", "ancienne porte"),
    ".claude/agents/validateur.md": ("scenarios/rapports/",),
    ".claude/agents/greffier.md": ("sans suite", "Porte 3"),
    ".claude/skills/tranche/SKILL.md": ("Réponses anticipées", "Consignes transmises", "Point d'avancement",
                                        "verifier_style.py inclusions", "ancienne porte", "SHA-256", "ruleset",
                                        "Essai autorisé", "ne transmets jamais au rédacteur", "tranche précédente"),
    "conception/_gabarits/Gabarit tranche.md": ("Réponses anticipées", "Ambiguïtés relevées", "Consignes transmises",
                                                "Mise en service"),
}


def nfc(texte: str) -> str:
    return unicodedata.normalize("NFC", texte)


def lire(relatif: str) -> str:
    return commun.RACINE.joinpath(*relatif.split("/")).read_text(encoding="utf-8")


def en_tete(texte: str) -> str | None:
    """Texte entre la première ligne ``---`` (première ligne du fichier) et la ligne ``---`` suivante."""
    lignes = texte.splitlines()
    if not lignes or lignes[0].strip() != "---":
        return None
    for i in range(1, len(lignes)):
        if lignes[i].strip() == "---":
            return "\n".join(lignes[1:i])
    return None


def valeur(entete: str, cle: str) -> str | None:
    """Valeur (sans guillemets) d'une clé de premier niveau de l'en-tête, ``None`` si la clé est absente."""
    for ligne in entete.splitlines():
        trouve = re.match(rf"^{re.escape(cle)}\s*:(.*)$", ligne)
        if trouve:
            return trouve.group(1).strip().strip("\"'").strip()
    return None


def outils_de(texte: str) -> list[str]:
    """Outils de la ligne ``tools`` de l'en-tête (liste vide si absente)."""
    entete = en_tete(texte) or ""
    brut = valeur(entete, "tools") or ""
    return [o.strip() for o in brut.strip("[]").split(",") if o.strip()]


def defauts_structure_agent(texte: str, role: str) -> list[str]:
    """Manquements au critère C13 pour une définition d'agent ; liste vide si conforme."""
    entete = en_tete(texte)
    if entete is None:
        return ["en-tête YAML absent (premières lignes ---)"]
    defauts: list[str] = []
    if valeur(entete, "name") != role:
        defauts.append(f"name: {role} absent")
    if not valeur(entete, "description"):
        defauts.append("description absente ou vide")
    for cle in ("tools", "model"):
        if valeur(entete, cle) is None:
            defauts.append(f"clé {cle} absente")
    interdits = valeur(entete, "disallowedTools")
    if interdits is None or "Agent" not in [o.strip() for o in interdits.strip("[]").split(",")]:
        defauts.append("disallowedTools ne contient pas Agent")
    a_hooks = valeur(entete, "hooks") is not None
    if a_hooks != (role in ROLES_AVEC_HOOKS):
        defauts.append("clé hooks présente à tort" if a_hooks else "clé hooks absente")
    return defauts


def defauts_structure_skill(texte: str) -> list[str]:
    """Manquements au critère C13 pour ``SKILL.md`` ; liste vide si conforme."""
    entete = en_tete(texte)
    if entete is None:
        return ["en-tête YAML absent (premières lignes ---)"]
    defauts: list[str] = []
    if valeur(entete, "name") != "tranche":
        defauts.append("name: tranche absent")
    if valeur(entete, "disable-model-invocation") != "true":
        defauts.append("disable-model-invocation: true absent")
    return defauts


def marqueurs_manquants(texte: str, marqueurs: tuple[str, ...]) -> list[str]:
    """Marqueurs absents du texte (recherche exacte, sensible à la casse, après NFC)."""
    contenu = nfc(texte)
    return [m for m in marqueurs if nfc(m) not in contenu]


def defauts_marqueurs(relatif: str, texte: str) -> list[str]:
    """Manquements au critère C14 pour un fichier : marqueurs de la rubrique T, et règle git commune pour un agent
    dont la ligne tools contient Bash."""
    attendus = list(MARQUEURS.get(relatif, ()))
    if relatif.startswith(".claude/agents/") and "Bash" in outils_de(texte):
        attendus.append(REGLE_GIT)
    return marqueurs_manquants(texte, tuple(attendus))


def definition_synthetique(role: str, corps: str = "", outils: str = "Read, Grep, Glob, Write, Edit, Bash") -> str:
    hooks = ""
    if role in ROLES_AVEC_HOOKS:
        hooks = ("hooks:\n  PreToolUse:\n    - hooks:\n        - type: command\n"
                 f"          command: 'python \"${{CLAUDE_PROJECT_DIR}}/tools/hooks/garde_chemins.py\" --role {role}'\n"
                 "          onFailure: block\n")
    return (f"---\nname: {role}\ndescription: Agent d'essai.\ntools: {outils}\ndisallowedTools: Agent\n"
            f"model: opus\n{hooks}---\n\nTu es l'agent {role}.\n{corps}\n")


class StructureDesDefinitions(unittest.TestCase):
    """C13 : en-têtes des sept définitions d'agents et de SKILL.md."""

    def test_C13_definitions_du_depot(self):
        """C13 : name, description non vide, tools, model, disallowedTools avec Agent ; hooks seulement pour deux rôles."""
        for role in ROLES:
            with self.subTest(role=role):
                defauts = defauts_structure_agent((AGENTS / f"{role}.md").read_text(encoding="utf-8"), role)
                self.assertEqual(defauts, [], "\n".join(defauts))

    def test_C13_skill_du_depot(self):
        """C13 : SKILL.md a name: tranche et disable-model-invocation: true."""
        defauts = defauts_structure_skill(SKILL.read_text(encoding="utf-8"))
        self.assertEqual(defauts, [], "\n".join(defauts))

    def test_C13_controle_du_controle(self):
        """Contrôle de la vérification C13 : un en-tête conforme passe, chaque manquement est détecté."""
        for role in ROLES:
            conforme = definition_synthetique(role)
            with self.subTest(role=role, cas="conforme"):
                self.assertEqual(defauts_structure_agent(conforme, role), [])
            fautes = {
                "sans en-tête": conforme.replace("---\n", "", 1),
                "autre nom": conforme.replace(f"name: {role}\n", "name: autre\n"),
                "description vide": conforme.replace("description: Agent d'essai.\n", "description:\n"),
                "sans tools": re.sub(r"^tools:.*\n", "", conforme, flags=re.M),
                "sans model": conforme.replace("model: opus\n", ""),
                "sans disallowedTools": conforme.replace("disallowedTools: Agent\n", ""),
                "disallowedTools sans Agent": conforme.replace("disallowedTools: Agent\n", "disallowedTools: Write\n"),
                "clé hors de l'en-tête": conforme.replace("model: opus\n", "", 1).replace(
                    "\nTu es", "\nmodel: opus\nTu es"),
            }
            if role in ROLES_AVEC_HOOKS:
                fautes["sans hooks"] = re.sub(r"hooks:\n(  .*\n)+", "", conforme, count=1)
            else:
                fautes["hooks à tort"] = conforme.replace("model: opus\n", "model: opus\nhooks:\n  Stop: []\n")
            for nom, texte in fautes.items():
                with self.subTest(role=role, faute=nom):
                    self.assertNotEqual(texte, conforme)
                    self.assertNotEqual(defauts_structure_agent(texte, role), [])
        skill = "---\nname: tranche\ndescription: Essai.\ndisable-model-invocation: true\n---\n\nCorps.\n"
        self.assertEqual(defauts_structure_skill(skill), [])
        for nom, texte in {"autre nom": skill.replace("name: tranche", "name: autre"),
                           "invocation permise": skill.replace("invocation: true", "invocation: false"),
                           "sans la clé": skill.replace("disable-model-invocation: true\n", "")}.items():
            with self.subTest(skill=nom):
                self.assertNotEqual(defauts_structure_skill(texte), [])


class MarqueursDesTextes(unittest.TestCase):
    """C14 : marqueurs exacts de la rubrique T."""

    def test_C14_marqueurs_des_fichiers_du_depot(self):
        """C14 : chaque fichier de la rubrique T contient chacun de ses marqueurs (et la règle git pour un agent avec Bash)."""
        for relatif in MARQUEURS:
            with self.subTest(fichier=relatif):
                manquants = defauts_marqueurs(relatif, lire(relatif))
                self.assertEqual(manquants, [], f"marqueurs absents de {relatif} : {manquants}")

    def test_C14_regle_git_des_agents_avec_bash(self):
        """C14 : chaque définition d'agent dont la ligne tools contient Bash contient la règle git commune ; ces agents
        sont exactement ceux de la rubrique T."""
        avec_bash = [r for r in ROLES if "Bash" in outils_de((AGENTS / f"{r}.md").read_text(encoding="utf-8"))]
        self.assertEqual(sorted(avec_bash), sorted(ROLES_AVEC_BASH))
        for role in avec_bash:
            with self.subTest(role=role):
                texte = (AGENTS / f"{role}.md").read_text(encoding="utf-8")
                self.assertTrue(nfc(REGLE_GIT) in nfc(texte), f"« {REGLE_GIT} » absent de {role}.md")

    def test_C14_controle_du_controle(self):
        """Contrôle de la vérification C14 : un texte conforme passe ; retirer un marqueur, changer sa casse ou son
        apostrophe le fait détecter ; la règle git n'est exigée que si tools contient Bash."""
        for relatif, marqueurs in MARQUEURS.items():
            corps = "\n".join(f"- {m}" for m in marqueurs)
            if relatif.startswith(".claude/agents/"):
                role = relatif.rsplit("/", 1)[1][:-3]
                conforme = definition_synthetique(role, corps + "\n- " + REGLE_GIT + " (règle commune).")
            else:
                conforme = "---\nname: x\n---\n\n" + corps + "\n"
            with self.subTest(fichier=relatif, cas="conforme"):
                self.assertEqual(defauts_marqueurs(relatif, conforme), [])
            with self.subTest(fichier=relatif, cas="conforme en NFD"):
                self.assertEqual(defauts_marqueurs(relatif, unicodedata.normalize("NFD", conforme)), [])
            for marqueur in marqueurs:
                variantes = {"absent": conforme.replace(f"- {marqueur}\n", "- \n")}
                if marqueur.lower() != marqueur:
                    variantes["casse"] = conforme.replace(f"- {marqueur}\n", f"- {marqueur.lower()}\n")
                else:
                    variantes["casse"] = conforme.replace(f"- {marqueur}\n", f"- {marqueur.upper()}\n")
                if "'" in marqueur:
                    variantes["apostrophe courbe"] = conforme.replace(f"- {marqueur}\n",
                                                                       f"- {marqueur.replace(chr(39), chr(8217))}\n")
                for nom, texte in variantes.items():
                    with self.subTest(fichier=relatif, marqueur=marqueur, variante=nom):
                        self.assertNotEqual(texte, conforme)
                        # Un marqueur peut en contenir un autre : on vérifie que celui-ci est signalé.
                        self.assertIn(marqueur, defauts_marqueurs(relatif, texte))
        # Règle git commune : exigée avec Bash, pas sans.
        sans_regle = definition_synthetique("relecteur", "\n".join(MARQUEURS[".claude/agents/relecteur.md"]))
        self.assertEqual(defauts_marqueurs(".claude/agents/relecteur.md", sans_regle), [REGLE_GIT])
        courbe = sans_regle + REGLE_GIT.replace("'", "’") + "\n"
        self.assertEqual(defauts_marqueurs(".claude/agents/relecteur.md", courbe), [REGLE_GIT])
        sans_bash = definition_synthetique("architecte", "\n".join(MARQUEURS[".claude/agents/architecte.md"]),
                                           outils="Read, Grep, Glob, Write, Edit")
        self.assertEqual(defauts_marqueurs(".claude/agents/architecte.md", sans_bash), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)
