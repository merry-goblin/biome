# SPDX-License-Identifier: MIT
"""Règle des couches de ``alife_add_brick`` (T0.3, interface A, critères C1 à C4).

Chaque test configure le projet ``projets/couches`` avec un cas
(``projets/couches/cas/<cas>.cmake``) et examine le code de sortie de la
configuration et sa sortie. Comme CMake peut couper les longues lignes, on
cherche le code entre crochets et chaque nom séparément, jamais une phrase.
"""

from __future__ import annotations

import re
import unittest

import commun

CODES = (
    "ALIFE-ARGUMENTS",
    "ALIFE-COUCHE-INVALIDE",
    "ALIFE-DOUBLON",
    "ALIFE-DEP-INCONNUE",
    "ALIFE-COUCHE",
)


def codes_found(text: str) -> set[str]:
    """Codes d'erreur ``[ALIFE-…]`` présents dans la sortie (``ALIFE-COUCHE`` distinct de ``ALIFE-COUCHE-INVALIDE``)."""
    return set(re.findall(r"\[(ALIFE-[A-Z-]+)\]", text))


class LayerRule(unittest.TestCase):
    """Configuration du projet de test pour chaque cas de la règle des couches."""

    def configure(self, case: str) -> commun.Result:
        build = commun.fresh_directory("couches", case)
        project = commun.CMakeProject(commun.project_source("couches"), build)
        return project.configure({"ESSAI_CAS": case})

    def check_rejected(self, case: str, code: str, names: tuple[str, ...]) -> commun.Result:
        res = self.configure(case)
        self.assertNotEqual(res.code, 0, "la configuration aurait dû échouer\n" + res.summary())
        self.assertIn(f"[{code}]", res.all_output, res.summary())
        self.assertEqual(codes_found(res.all_output), {code},
                         "seule la première vérification en échec doit s'exprimer\n" + res.summary())
        for name in names:
            self.assertRegex(res.all_output, rf"\b{re.escape(name)}\b", f"le nom {name} manque\n" + res.summary())
        return res

    # --- C1 -----------------------------------------------------------------

    def test_C1_couche_superieure_refusee(self):
        """C1 : bas (couche 0) qui dépend de haut (couche 1) : ALIFE-COUCHE, bas et haut cités."""
        res = self.check_rejected("c1_couche_superieure", "ALIFE-COUCHE", ("bas", "haut"))
        # Le message cite aussi les deux couches (interface A, vérification 5).
        self.assertRegex(res.all_output, r"couche\s+0", res.summary())
        self.assertRegex(res.all_output, r"couche\s+1", res.summary())

    # --- C2 -----------------------------------------------------------------

    def test_C2_dependance_declaree_plus_loin_refusee(self):
        """C2 : dépendance vers une brique déclarée plus loin : ALIFE-DEP-INCONNUE et les deux noms."""
        self.check_rejected("c2_declaree_plus_loin", "ALIFE-DEP-INCONNUE", ("precoce", "tardive"))

    def test_C2_dependance_vers_nom_inexistant_refusee(self):
        """C2 : dépendance vers un nom inexistant : ALIFE-DEP-INCONNUE et les deux noms."""
        self.check_rejected("c2_nom_inexistant", "ALIFE-DEP-INCONNUE", ("isolee", "fantome"))

    def test_C2_dependance_vers_elle_meme_refusee(self):
        """Interface A, vérification 4 : une brique ne peut pas dépendre d'elle-même."""
        self.check_rejected("c2_elle_meme", "ALIFE-DEP-INCONNUE", ("narcisse",))

    # --- C3 -----------------------------------------------------------------

    def test_C3_doublon_refuse(self):
        """C3 : deux déclarations du même nom : ALIFE-DOUBLON et le nom."""
        self.check_rejected("c3_doublon", "ALIFE-DOUBLON", ("jumelle",))

    # --- C4 -----------------------------------------------------------------

    def test_C4_projet_valide_accepte_sans_message(self):
        """C4 : dépendances vers une couche inférieure et vers la même couche, déclarées avant : succès, aucun ALIFE-."""
        res = self.configure("c4_valide")
        self.assertEqual(res.code, 0, res.summary())
        self.assertNotIn("ALIFE-", res.all_output, res.summary())

    # --- Autres erreurs annoncées par l'interface A ---------------------------

    def test_A_argument_inconnu(self):
        """Interface A, vérification 1 : argument inconnu : ALIFE-ARGUMENTS, la brique et l'argument cités."""
        self.check_rejected("argument_inconnu", "ALIFE-ARGUMENTS", ("bavarde", "PRIORITE"))

    def test_A_couche_invalide(self):
        """Interface A, vérification 2 : COUCHE absente, hors bornes ou non entière : ALIFE-COUCHE-INVALIDE."""
        for case, name in (("couche_absente", "sanscouche"), ("couche_hors_bornes", "trophaute"),
                           ("couche_non_entiere", "bizarre")):
            with self.subTest(case=case):
                self.check_rejected(case, "ALIFE-COUCHE-INVALIDE", (name,))

    def test_A_ordre_des_verifications(self):
        """Interface A : la première vérification en échec, dans l'ordre 1 à 5, arrête seule la configuration."""
        expected = (
            ("ordre_couche_avant_doublon", "ALIFE-COUCHE-INVALIDE", ("jumelle",)),
            ("ordre_doublon_avant_dependance", "ALIFE-DOUBLON", ("jumelle",)),
            ("ordre_couche_avant_inconnue", "ALIFE-COUCHE", ("bas", "haut")),
            ("ordre_inconnue_avant_couche", "ALIFE-DEP-INCONNUE", ("bas", "fantome")),
        )
        for case, code, names in expected:
            with self.subTest(case=case):
                self.check_rejected(case, code, names)

    def test_A_enregistrement_des_briques(self):
        """Interface A, garanties : ALIFE_BRICKS, ALIFE_BRICK_COUCHE_<nom>, cibles alife_<nom> et alife::<nom>."""
        res = self.configure("enregistrement")
        self.assertEqual(res.code, 0, res.summary())
        match = re.search(r"ESSAI briques=\[([^\]]*)\] socle=\[([^\]]*)\] etage=\[([^\]]*)\]", res.all_output)
        self.assertIsNotNone(match, res.summary())
        assert match is not None
        self.assertEqual(match.group(1).split(";"), ["socle", "etage"])
        self.assertEqual(match.group(2), "0")
        self.assertEqual(match.group(3), "2")
        self.assertIn("ESSAI cibles=presentes", res.all_output, res.summary())


if __name__ == "__main__":
    unittest.main(verbosity=2)
