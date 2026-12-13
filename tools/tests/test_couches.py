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


def codes_presents(texte: str) -> set[str]:
    """Codes d'erreur ``[ALIFE-…]`` présents dans la sortie (``ALIFE-COUCHE`` distinct de ``ALIFE-COUCHE-INVALIDE``)."""
    return set(re.findall(r"\[(ALIFE-[A-Z-]+)\]", texte))


class RegleDesCouches(unittest.TestCase):
    """Configuration du projet de test pour chaque cas de la règle des couches."""

    def configurer(self, cas: str) -> commun.Resultat:
        build = commun.dossier_neuf("couches", cas)
        projet = commun.ProjetCMake(commun.projet_source("couches"), build)
        return projet.configurer({"ESSAI_CAS": cas})

    def verifier_refus(self, cas: str, code: str, noms: tuple[str, ...]) -> commun.Resultat:
        res = self.configurer(cas)
        self.assertNotEqual(res.code, 0, "la configuration aurait dû échouer\n" + res.resume())
        self.assertIn(f"[{code}]", res.tout, res.resume())
        self.assertEqual(codes_presents(res.tout), {code},
                         "seule la première vérification en échec doit s'exprimer\n" + res.resume())
        for nom in noms:
            self.assertRegex(res.tout, rf"\b{re.escape(nom)}\b", f"le nom {nom} manque\n" + res.resume())
        return res

    # --- C1 -----------------------------------------------------------------

    def test_C1_couche_superieure_refusee(self):
        """C1 : bas (couche 0) qui dépend de haut (couche 1) : ALIFE-COUCHE, bas et haut cités."""
        res = self.verifier_refus("c1_couche_superieure", "ALIFE-COUCHE", ("bas", "haut"))
        # Le message cite aussi les deux couches (interface A, vérification 5).
        self.assertRegex(res.tout, r"couche\s+0", res.resume())
        self.assertRegex(res.tout, r"couche\s+1", res.resume())

    # --- C2 -----------------------------------------------------------------

    def test_C2_dependance_declaree_plus_loin_refusee(self):
        """C2 : dépendance vers une brique déclarée plus loin : ALIFE-DEP-INCONNUE et les deux noms."""
        self.verifier_refus("c2_declaree_plus_loin", "ALIFE-DEP-INCONNUE", ("precoce", "tardive"))

    def test_C2_dependance_vers_nom_inexistant_refusee(self):
        """C2 : dépendance vers un nom inexistant : ALIFE-DEP-INCONNUE et les deux noms."""
        self.verifier_refus("c2_nom_inexistant", "ALIFE-DEP-INCONNUE", ("isolee", "fantome"))

    def test_C2_dependance_vers_elle_meme_refusee(self):
        """Interface A, vérification 4 : une brique ne peut pas dépendre d'elle-même."""
        self.verifier_refus("c2_elle_meme", "ALIFE-DEP-INCONNUE", ("narcisse",))

    # --- C3 -----------------------------------------------------------------

    def test_C3_doublon_refuse(self):
        """C3 : deux déclarations du même nom : ALIFE-DOUBLON et le nom."""
        self.verifier_refus("c3_doublon", "ALIFE-DOUBLON", ("jumelle",))

    # --- C4 -----------------------------------------------------------------

    def test_C4_projet_valide_accepte_sans_message(self):
        """C4 : dépendances vers une couche inférieure et vers la même couche, déclarées avant : succès, aucun ALIFE-."""
        res = self.configurer("c4_valide")
        self.assertEqual(res.code, 0, res.resume())
        self.assertNotIn("ALIFE-", res.tout, res.resume())

    # --- Autres erreurs annoncées par l'interface A ---------------------------

    def test_A_argument_inconnu(self):
        """Interface A, vérification 1 : argument inconnu : ALIFE-ARGUMENTS, la brique et l'argument cités."""
        self.verifier_refus("argument_inconnu", "ALIFE-ARGUMENTS", ("bavarde", "PRIORITE"))

    def test_A_couche_invalide(self):
        """Interface A, vérification 2 : COUCHE absente, hors bornes ou non entière : ALIFE-COUCHE-INVALIDE."""
        for cas, nom in (("couche_absente", "sanscouche"), ("couche_hors_bornes", "trophaute"),
                         ("couche_non_entiere", "bizarre")):
            with self.subTest(cas=cas):
                self.verifier_refus(cas, "ALIFE-COUCHE-INVALIDE", (nom,))

    def test_A_ordre_des_verifications(self):
        """Interface A : la première vérification en échec, dans l'ordre 1 à 5, arrête seule la configuration."""
        attendus = (
            ("ordre_couche_avant_doublon", "ALIFE-COUCHE-INVALIDE", ("jumelle",)),
            ("ordre_doublon_avant_dependance", "ALIFE-DOUBLON", ("jumelle",)),
            ("ordre_couche_avant_inconnue", "ALIFE-COUCHE", ("bas", "haut")),
            ("ordre_inconnue_avant_couche", "ALIFE-DEP-INCONNUE", ("bas", "fantome")),
        )
        for cas, code, noms in attendus:
            with self.subTest(cas=cas):
                self.verifier_refus(cas, code, noms)

    def test_A_enregistrement_des_briques(self):
        """Interface A, garanties : ALIFE_BRICKS, ALIFE_BRICK_COUCHE_<nom>, cibles alife_<nom> et alife::<nom>."""
        res = self.configurer("enregistrement")
        self.assertEqual(res.code, 0, res.resume())
        match = re.search(r"ESSAI briques=\[([^\]]*)\] socle=\[([^\]]*)\] etage=\[([^\]]*)\]", res.tout)
        self.assertIsNotNone(match, res.resume())
        assert match is not None
        self.assertEqual(match.group(1).split(";"), ["socle", "etage"])
        self.assertEqual(match.group(2), "0")
        self.assertEqual(match.group(3), "2")
        self.assertIn("ESSAI cibles=presentes", res.tout, res.resume())


if __name__ == "__main__":
    unittest.main(verbosity=2)
