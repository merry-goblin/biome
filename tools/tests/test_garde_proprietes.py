# SPDX-License-Identifier: MIT
"""Invariants des blocages d'agents (T0.3, interface E, section « Invariants » de la fiche).

Entrées tirées avec ``random.Random`` à la graine fixe du projet, une
centaine de cas par propriété ; racine fictive ``/depot/biome``.
"""

from __future__ import annotations

import json
import unittest

import common

guard = common.import_tool("guard_paths")
LINUX_ROOT = common.FAKE_ROOT
LETTERS = "abcdefghijklmnopqrstuvwxyz"
EXTENSIONS = (".cpp", ".hpp", ".h", ".ipp", ".txt", ".md", ".toml")


def random_name(dice, max_length: int = 8) -> str:
    return "".join(dice.choice(LETTERS + "_0123456789") for _ in range(dice.randint(1, max_length)))


def brick(dice) -> str:
    return "".join(dice.choice(LETTERS) for _ in range(dice.randint(1, 8)))


def subpath(dice) -> str:
    """Sous-chemin de fichier ; cas exclus : noms qui font geler un fichier partout (CMakeLists.txt, *.cmake)."""
    directories = [random_name(dice) for _ in range(dice.randint(0, 2))]
    file = random_name(dice)
    while file.lower() == "cmakelists":
        file = random_name(dice)
    return "/".join([*directories, file + dice.choice(EXTENSIONS)])


def random_spelling(dice, relative_path: str) -> str:
    """Écriture tirée au sort d'un chemin du dépôt : relative, absolue, avec « \\ »."""
    form = dice.randrange(4)
    if form == 0:
        path = relative_path
    elif form == 1:
        path = f"{LINUX_ROOT}/{relative_path}"
    elif form == 2:
        path = relative_path.replace("/", "\\")
    else:
        path = "./" + relative_path
    return path


def full_input(tool: str, tool_input: dict, **others) -> dict:
    data = {"tool_name": tool, "tool_input": tool_input}
    data.update(others)
    return data


class DecideInvariants(unittest.TestCase):
    """Propriétés de ``decide``."""

    def test_P_sources_lecture_refusee_ecriture_autorisee(self):
        """Invariant : sous libs/<b>/src/, Read est refusé au rédacteur et Write autorisé à l'implémenteur."""
        dice = common.random_generator()
        for _ in range(common.CASE_COUNT):
            relative_path = f"libs/{brick(dice)}/src/{subpath(dice)}"
            path = random_spelling(dice, relative_path)
            with self.subTest(path=path):
                read_decision = guard.decide("redacteur-tests", full_input("Read", {"file_path": path}), LINUX_ROOT)
                self.assertFalse(read_decision.allowed)
                self.assertTrue(read_decision.message.startswith("BLOQUE"), read_decision.message)
                written = guard.decide("implementeur", full_input("Write", {"file_path": path, "content": "x"}),
                                       LINUX_ROOT)
                self.assertTrue(written.allowed, written.message)
                self.assertEqual(written.message, "")

    def test_P_tests_ecriture_refusee_lecture_autorisee(self):
        """Invariant : sous libs/<b>/tests/, Write est refusé à l'implémenteur et Read autorisé au rédacteur."""
        dice = common.random_generator()
        for _ in range(common.CASE_COUNT):
            relative_path = f"libs/{brick(dice)}/tests/{subpath(dice)}"
            path = random_spelling(dice, relative_path)
            with self.subTest(path=path):
                written = guard.decide("implementeur", full_input("Write", {"file_path": path, "content": "x"}),
                                       LINUX_ROOT)
                self.assertFalse(written.allowed)
                self.assertTrue(written.message.startswith("BLOQUE"), written.message)
                read_decision = guard.decide("redacteur-tests", full_input("Read", {"file_path": path}), LINUX_ROOT)
                self.assertTrue(read_decision.allowed, read_decision.message)

    def test_P_cles_permutees_ou_inconnues_sans_effet(self):
        """Invariant : permuter les clés de l'entrée ou ajouter des clés inconnues ne change pas la décision."""
        dice = common.random_generator()
        tools = (("Write", "file_path"), ("Edit", "file_path"), ("Read", "file_path"), ("Grep", "path"),
                 ("NotebookEdit", "notebook_path"), ("Bash", "command"), ("PowerShell", "command"), ("Glob", "path"))
        prefixes = ("libs/core/src", "libs/core/tests", "cmake", "conception", "libs", "scenarios/rapports", "tools")
        for _ in range(common.CASE_COUNT):
            tool, field = dice.choice(tools)
            relative_path = f"{dice.choice(prefixes)}/{subpath(dice)}"
            value = ("cat " + relative_path) if field == "command" else random_spelling(dice, relative_path)
            role = dice.choice(("implementeur", "redacteur-tests"))
            base = {"tool_name": tool, "tool_input": {field: value, "description": "x"}, "cwd": LINUX_ROOT}
            reference = guard.decide(role, base, LINUX_ROOT)
            keys = list(base.items())
            dice.shuffle(keys)
            permuted = dict(keys)
            tool_input = list(permuted["tool_input"].items())
            dice.shuffle(tool_input)
            permuted["tool_input"] = dict(tool_input)
            enriched = dict(permuted)
            enriched.update({"session_id": random_name(dice), "hook_event_name": "PreToolUse", "agent_type": role,
                             "agent_id": random_name(dice), "transcript_path": "/x/" + random_name(dice),
                             random_name(dice) + "_inconnue": 3})
            enriched["tool_input"] = dict(permuted["tool_input"], **{random_name(dice) + "_x": [1, {"a": None}]})
            with self.subTest(role=role, full_input=base):
                self.assertEqual(guard.decide(role, permuted, LINUX_ROOT).allowed, reference.allowed)
                self.assertEqual(guard.decide(role, enriched, LINUX_ROOT).allowed, reference.allowed)

    def test_P_bash_et_powershell_meme_decision(self):
        """Invariant : pour toute commande générée, Bash et PowerShell reçoivent la même décision."""
        dice = common.random_generator()
        prefixes = ("libs/core/src", "libs/core/tests", "cmake", "conception", "libs", "apps/x/src", "tools",
                    "scenarios", "build/debug", "/tmp", f"{LINUX_ROOT}/libs/core", "..")
        words = ("cat", "ls", "echo", "rm", "-rf", "git", "python", "py", "x", "CMakeLists.txt", "vcpkg.json",
                 "a.cmake")
        separators = (" ", " ; ", " | ", " && ", " > ", " < ", "(", ")", "'", "\"", "=", "`")
        for _ in range(common.CASE_COUNT):
            pieces = []
            for _ in range(dice.randint(1, 6)):
                if dice.random() < 0.5:
                    token = f"{dice.choice(prefixes)}/{subpath(dice)}"
                    if dice.random() < 0.4:
                        token = token.replace("/", "\\")
                else:
                    token = dice.choice(words)
                pieces.append(token)
                pieces.append(dice.choice(separators))
            command = "".join(pieces)
            for role in ("implementeur", "redacteur-tests"):
                with self.subTest(role=role, command=command):
                    bash = guard.decide(role, full_input("Bash", {"command": command}), LINUX_ROOT)
                    powershell = guard.decide(role, full_input("PowerShell", {"command": command}), LINUX_ROOT)
                    self.assertEqual(bash.allowed, powershell.allowed)


# ---------------------------------------------------------------------------
# Refus par défaut
# ---------------------------------------------------------------------------

KEYS = ("tool_name", "tool_input", "cwd", "file_path", "notebook_path", "path", "command", "x", "")
TOOLS = ("Write", "Edit", "Read", "Grep", "Glob", "Bash", "PowerShell", "Monitor", "NotebookEdit", "WebSearch", "")


def random_json(dice, depth: int = 0):
    """Valeur JSON tirée au sort : scalaires, tableaux, objets imbriqués, avec ou sans tool_name et tool_input."""
    choice = dice.randrange(8 if depth < 3 else 5)
    if choice == 0:
        return None
    if choice == 1:
        return dice.choice((True, False))
    if choice == 2:
        return dice.choice((0, -1, 3, 2**70, 1.5, -0.0))
    if choice == 3:
        return dice.choice(TOOLS + ("libs/core/src/x.cpp", "/depot/biome/cmake", "C:\\x", "é测试", ""))
    if choice == 4:
        return dice.choice(("libs/core/tests/t.cpp", "rm -rf libs/core/tests", "..", "\\\\serveur\\x"))
    if choice == 5:
        return [random_json(dice, depth + 1) for _ in range(dice.randint(0, 3))]
    data = {}
    if dice.random() < 0.6:
        data["tool_name"] = dice.choice(TOOLS) if dice.random() < 0.7 else random_json(dice, depth + 1)
    if dice.random() < 0.6:
        data["tool_input"] = random_json(dice, depth + 1)
    for _ in range(dice.randint(0, 3)):
        data[dice.choice(KEYS)] = random_json(dice, depth + 1)
    return data


class DefaultRejectionInvariants(unittest.TestCase):
    """``decide`` renvoie toujours une décision ; ``main`` renvoie 0 ou 2 sans rien écrire sur la sortie standard."""

    def test_P_decider_ne_leve_jamais(self):
        """Invariant : pour toute valeur JSON générée, decide renvoie une Decision sans lever."""
        dice = common.random_generator()
        for _ in range(common.CASE_COUNT):
            value = random_json(dice)
            role = dice.choice(("implementeur", "redacteur-tests", "relecteur", ""))
            with self.subTest(role=role, value=value):
                decision = guard.decide(role, value, LINUX_ROOT)
                self.assertIsInstance(decision, guard.Decision)
                if decision.allowed:
                    self.assertEqual(decision.message, "")
                else:
                    self.assertTrue(decision.message.startswith("BLOQUE"), decision.message)
                    self.assertNotIn("\n", decision.message.rstrip("\n"))

    def test_P_main_octets_quelconques(self):
        """Invariant : pour toute suite d'octets générée, main renvoie 0 ou 2, sans lever, sortie standard vide."""
        dice = common.random_generator()
        for i in range(common.CASE_COUNT):
            if i % 2 == 0:
                data = bytes(dice.randrange(256) for _ in range(dice.randint(0, 64)))
            else:
                # Octets d'un JSON généré, éventuellement altérés.
                data = bytearray(json.dumps(random_json(dice), ensure_ascii=dice.random() < 0.5).encode("utf-8"))
                for _ in range(dice.randint(0, 2)):
                    if data:
                        data[dice.randrange(len(data))] = dice.randrange(256)
                data = bytes(data)
            role = dice.choice(("implementeur", "redacteur-tests"))
            with self.subTest(role=role, data=data):
                try:
                    call = common.call_main(guard, ["--role", role, "--root", LINUX_ROOT], data)
                except BaseException as exc:  # noqa: BLE001 - main ne doit jamais lever
                    self.fail(f"main a levé {type(exc).__name__} : {exc!r}")
                self.assertIn(call.code, (0, 2))
                self.assertEqual(call.output, b"")
                if call.code == 2:
                    self.assertTrue(call.message.startswith("BLOQUE"), call.message)
                else:
                    self.assertEqual(call.error_output, b"")


if __name__ == "__main__":
    unittest.main(verbosity=2)
