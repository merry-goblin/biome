# SPDX-License-Identifier: MIT
"""Invariants des nouvelles règles de blocage (T0.14, section « Invariants » de la fiche).

Entrées tirées avec ``random.Random(20261209)`` (graine fixe du projet, jamais
l'horloge), une centaine de cas par propriété. Racine RL ``/depot/biome`` sauf
mention ; RW ``C:\\depot\\biome`` ; RP ``C:\\Projets perso\\biome-principal``.
Cas exclus explicitement : noms de fichiers qui font geler un fichier partout
(``CMakeLists.txt``, ``*.cmake``) et segments générés en forme de nom court
(sauf quand la propriété en insère un).
"""

from __future__ import annotations

import unittest

import common

guard = common.import_tool("guard_paths")
LINUX_ROOT = common.FAKE_ROOT
WINDOWS_ROOT = common.FAKE_WINDOWS_ROOT
SPACED_ROOT = "C:\\Projets perso\\biome-principal"
LETTERS = "abcdefghijklmnopqrstuvwxyz"
EXTENSIONS = (".cpp", ".hpp", ".h", ".txt", ".md", ".toml")

#: Mots et chemins autorisés au rédacteur (tirés de la ligne C4 de la table de référence).
C4_WORDS = ("grep", "-rn", "-c", "-n", "version", "src", "ctest", "--preset", "debug", "-R", "\"^core:\"",
            "cmake", "--build", "git", "status", "log", "--oneline", "-5", "--stat", "HEAD~1", "--",
            "libs/core/include", "libs/core/tests", "libs/core/include/alife/core/version.hpp",
            "tools/tests/test_garde_redacteur.py", "python", "-B",
            "HEAD:libs/core/include/alife/core/version.hpp")
C4_COMMANDS = (
    "grep -rn version libs/core/include",
    "grep -rn version libs/core/tests",
    "rg version libs/core/tests",
    "git grep version -- libs/core/include",
    "git show HEAD:libs/core/include/alife/core/version.hpp",
    "git diff --stat",
    "git diff -- libs/core/tests",
    "git diff HEAD~1 -- libs/core/tests",
    "git show --stat HEAD",
    "git log --oneline -5",
    "git status",
    "grep -rn src libs/core/include",
    "grep -c version libs/core/include/alife/core/version.hpp",
    "ctest --preset debug -R \"^core:\"",
    "cmake --build --preset debug",
    "python -B tools/tests/test_garde_redacteur.py",
)


def random_name(dice, max_length: int = 8) -> str:
    return "".join(dice.choice(LETTERS + "_0123456789") for _ in range(dice.randint(1, max_length)))


def brick(dice) -> str:
    return "".join(dice.choice(LETTERS) for _ in range(dice.randint(1, 8)))


def file(dice) -> str:
    base = random_name(dice)
    while base.lower() == "cmakelists":
        base = random_name(dice)
    return base + dice.choice(EXTENSIONS)


def subpath(dice) -> str:
    return "/".join([*(random_name(dice) for _ in range(dice.randint(0, 2))), file(dice)])


def call_hook(role: str, root: str, tool: str, tool_input: dict) -> int:
    call = common.call_main(guard, ["--role", role, "--root", root],
                            common.hook_stdin(tool, tool_input))
    if call.output:
        raise AssertionError("sortie standard non vide")
    return call.code


def implementer_write(root: str, path: str) -> int:
    return call_hook("implementeur", root, "Write", {"file_path": path, "content": "x"})


def read_by_test_writer(root: str, path: str) -> int:
    return call_hook("redacteur-tests", root, "Read", {"file_path": path})


def random_relative_path(dice) -> tuple[str, int, int]:
    """Chemin relatif sous libs/<b>/src/, libs/<b>/tests/, cmake/ ou conception/, avec les codes attendus
    (Write de l'implémenteur, Read du rédacteur) selon les règles de T0.3."""
    kind = dice.randrange(4)
    if kind == 0:
        return f"libs/{brick(dice)}/src/{subpath(dice)}", 0, 2
    if kind == 1:
        return f"libs/{brick(dice)}/tests/{subpath(dice)}", 2, 0
    if kind == 2:
        return f"cmake/{subpath(dice)}", 2, 0
    return f"conception/{subpath(dice)}", 0, 0


def forbidden_token(dice) -> str:
    kind = dice.randrange(7)
    if kind == 0:
        return "."
    if kind == 1:
        return "libs"
    if kind == 2:
        return "apps"
    if kind == 3:
        return f"libs/{brick(dice)}"
    if kind == 4:
        return f"apps/{brick(dice)}"
    if kind == 5:
        return f"libs/{brick(dice)}/src/{subpath(dice)}"
    return f"HEAD:libs/{brick(dice)}/src/{file(dice)}"


def abbreviation(dice, segment: str) -> str:
    """Nom court plausible d'un segment : 1 à 6 premiers caractères, en majuscules, sans espaces ni points, ~, un chiffre."""
    letters = segment.upper().replace(" ", "").replace(".", "")
    return letters[:dice.randint(1, 6)] + "~" + str(dice.randint(1, 9))


def random_short_name(dice) -> str:
    alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-"
    stem = "".join(dice.choice(alphabet) for _ in range(dice.randint(1, 6)))
    tail = "~" + str(dice.randint(1, 99))
    if dice.random() < 0.5:
        tail += "." + "".join(dice.choice("ABCDEFGHIJKLMNOPQRSTUVWXYZ") for _ in range(dice.randint(0, 3)))
    return stem + tail


class TestWriterInvariants(unittest.TestCase):
    """Rédacteur, monotonie."""

    def test_P_monotonie_jeton_interdit_ajoute(self):
        """Ajouter un jeton interdit (., libs, apps, libs/<b>, apps/<b>, libs/<b>/src/…, HEAD:libs/<b>/src/…) à une commande
        faite de mots autorisés la fait refuser, avec Bash et avec PowerShell."""
        dice = common.random_generator()
        for number in range(common.CASE_COUNT):
            if dice.random() < 0.5:
                base = dice.choice(C4_COMMANDS)
            else:
                base = " ".join(dice.choice(C4_WORDS) for _ in range(dice.randint(1, 6)))
            command = base + " " + forbidden_token(dice)
            for tool in ("Bash", "PowerShell"):
                with self.subTest(case=number, tool=tool, command=command):
                    self.assertEqual(call_hook("redacteur-tests", LINUX_ROOT, tool, {"command": command}), 2)


class ImplementerInvariants(unittest.TestCase):
    """Implémenteur, options de l'interpréteur."""

    def test_P_options_simples_sans_effet(self):
        """Insérer des options simples (-B, -u, -I, -E, -OO, -s, -W ignore, -X utf8) entre python et le script ne change pas la décision."""
        dice = common.random_generator()
        scripts = ("tools/x.py", "tools/check_gate.py", "cmake/outil.py", "libs/core/src/gen.py", "conception/a.py",
                   "x.py", "/tmp/outil.py")
        arguments = ("files", "format", "-v", "cmake/AlifeBrick.cmake", "libs/core/tests/t.cpp",
                     "libs/core/src/x.cpp", "conception/x.md", "vcpkg.json", "build/debug", "CMakePresets.json")
        options = ("-B", "-u", "-I", "-E", "-OO", "-s", "-W ignore", "-X utf8")
        rejected_count = 0
        for number in range(common.CASE_COUNT):
            script = dice.choice(scripts)
            args = [dice.choice(arguments) for _ in range(dice.randint(0, 3))]
            inserted = [dice.choice(options) for _ in range(dice.randint(1, 4))]
            simple = " ".join(["python", script, *args])
            with_options = " ".join(["python", *inserted, script, *args])
            expected = call_hook("implementeur", LINUX_ROOT, "Bash", {"command": simple})
            rejected_count += expected == 2
            with self.subTest(case=number, simple=simple, with_options=with_options):
                self.assertEqual(call_hook("implementeur", LINUX_ROOT, "Bash", {"command": with_options}), expected)
        # Cas non dégénérés : des refus et des autorisations parmi les commandes tirées.
        self.assertGreater(rejected_count, 0)
        self.assertLess(rejected_count, common.CASE_COUNT)


class WindowsInvariants(unittest.TestCase):
    """Windows, formes équivalentes et noms courts."""

    def test_P_formes_equivalentes(self):
        """Pour un chemin du dépôt, C:\\depot\\biome\\…, \\\\?\\C:\\…, \\\\.\\C:\\…, \\\\<hôte>\\c$\\…, \\\\?\\UNC\\<hôte>\\c$\\…
        (avec \\ ou /) donnent les mêmes décisions (Write de l'implémenteur, Read du rédacteur)."""
        dice = common.random_generator()
        for number in range(common.CASE_COUNT):
            relative_path, expected_implementer, expected_test_writer = random_relative_path(dice)
            backslashed = relative_path.replace("/", "\\")
            host = dice.choice(("localhost", "127.0.0.1", "".join(dice.choice(LETTERS.upper() + "0123456789-")
                                                                    for _ in range(dice.randint(1, 12)))))
            # Un hôte généré ne doit pas commencer par « - » ni s'écrire « ? » ou « . » (préfixes).
            host = host.lstrip("-") or "PC"
            forms = [
                f"C:\\depot\\biome\\{backslashed}",
                f"\\\\?\\C:\\depot\\biome\\{backslashed}",
                f"\\\\.\\C:\\depot\\biome\\{backslashed}",
                f"\\\\{host}\\c$\\depot\\biome\\{backslashed}",
                f"\\\\?\\UNC\\{host}\\c$\\depot\\biome\\{backslashed}",
            ]
            forms += [form.replace("\\", "/") for form in forms]
            for form in forms:
                with self.subTest(case=number, form=form):
                    self.assertEqual(implementer_write(WINDOWS_ROOT, form), expected_implementer)
                    self.assertEqual(read_by_test_writer(WINDOWS_ROOT, form), expected_test_writer)

    def test_P_noms_courts_de_la_racine(self):
        """Remplacer un segment de la racine C:\\Projets perso\\biome-principal par une abréviation (dans le chemin, puis
        dans la racine donnée au blocage) ne change pas la décision."""
        dice = common.random_generator()
        segments = ("Projets perso", "biome-principal")
        for number in range(common.CASE_COUNT):
            relative_path, expected_implementer, expected_test_writer = random_relative_path(dice)
            backslashed = relative_path.replace("/", "\\")
            long = f"{SPACED_ROOT}\\{backslashed}"
            abbreviated = list(segments)
            replaced = dice.randrange(2)
            abbreviated[replaced] = abbreviation(dice, segments[replaced])
            short_root = "C:\\" + "\\".join(abbreviated)
            short = f"{short_root}\\{backslashed}"
            with self.subTest(case=number, path=short, root=SPACED_ROOT):
                self.assertEqual(implementer_write(SPACED_ROOT, short), expected_implementer)
                self.assertEqual(read_by_test_writer(SPACED_ROOT, short), expected_test_writer)
            with self.subTest(case=number, path=long, root=short_root):
                self.assertEqual(implementer_write(short_root, long), expected_implementer)
                self.assertEqual(read_by_test_writer(short_root, long), expected_test_writer)

    def test_P_nom_court_dans_le_depot_refuse(self):
        """Insérer un segment en forme de nom court dans la partie relative d'un chemin du dépôt fait refuser
        Write (implémenteur) et Read (rédacteur)."""
        dice = common.random_generator()
        for number in range(common.CASE_COUNT):
            relative_path, _, _ = random_relative_path(dice)
            pieces = relative_path.split("/")
            pieces.insert(dice.randrange(len(pieces)), random_short_name(dice))
            with_short_name = "/".join(pieces)
            forms = ((LINUX_ROOT, with_short_name), (LINUX_ROOT, f"{LINUX_ROOT}/{with_short_name}"),
                     (WINDOWS_ROOT, "C:\\depot\\biome\\" + with_short_name.replace("/", "\\")))
            for root, path in forms:
                with self.subTest(case=number, root=root, path=path):
                    self.assertEqual(implementer_write(root, path), 2)
                    self.assertEqual(read_by_test_writer(root, path), 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
