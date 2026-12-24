// SPDX-License-Identifier: MIT
// Événements en mémoire (tranche T0.10) : valeurs particulières (C4), refus et relecture (C5).
// Erreurs attendues : table E de la fiche de tranche, section 1.

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/registre.hpp"
#include "outils_metrics.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::metrics::DefinitionEvenements;
using alife::metrics::Evenements;
using alife::metrics::Registre;

using Textes = std::vector<std::string>;

DefinitionEvenements a_deux_champs() {
  return {.nom = "naissance",
          .description = "nouvel etre",
          .champs = {{.nom = "parent", .unite = "1", .description = "identifiant du parent"},
                     {.nom = "energie", .unite = "J", .description = "recue du parent"}}};
}

}  // namespace

TEST_CASE("C4 T10 - valeurs particulieres dans un evenement", "[metrics][evenements][C4]") {
  Evenements naissances{a_deux_champs()};
  const Erreur erreur = erreur_de([&] {
    naissances.noter(Instant{0}, IdEntite{1}, {-0.0, nan_negatif()});
    naissances.noter(Instant{0}, IdEntite{2}, {infini, -infini});
  });
  CHECK(erreur == Erreur::Aucune);
  CHECK(evenements_de(naissances) == Textes{"0 ; 1 ; 0 ; nan", "0 ; 2 ; inf ; -inf"});
}

TEST_CASE("C5 T10 - evenements gardes ou refuses", "[metrics][evenements][C5]") {
  constexpr std::size_t rang_max = (std::numeric_limits<std::size_t>::max)();
  Registre registre{4};
  Evenements& naissances = registre.ajouter_evenements(a_deux_champs());
  CHECK(naissances.nombre() == 0);
  CHECK(erreur_de([&] { static_cast<void>(naissances.evenement(0)); }) == Erreur::HorsBornes);

  const auto noter = [&](std::int64_t instant, std::initializer_list<double> valeurs) {
    return erreur_de([&] { naissances.noter(Instant{instant}, IdEntite{9}, valeurs); });
  };
  // Un instant quelconque ; deux événements identiques, puis un troisième, au même instant.
  CHECK(noter(25, {7.0, 0.5}) == Erreur::Aucune);
  CHECK(noter(25, {7.0, 0.5}) == Erreur::Aucune);
  CHECK(noter(25, {8.0, 0.25}) == Erreur::Aucune);
  Textes gardes{"25 ; 9 ; 7 ; 0.5", "25 ; 9 ; 7 ; 0.5", "25 ; 9 ; 8 ; 0.25"};
  CHECK(evenements_de(naissances) == gardes);

  // Après chaque refus, rien n'a changé ; puis un nouvel événement, d'une autre entité, garde bien
  // ses propres valeurs : un reste de l'événement refusé les décalerait.
  std::uint64_t entite = 100;
  const auto verifier_apres_refus = [&] {
    CHECK(evenements_de(naissances) == gardes);
    const std::string numero = std::to_string(entite);
    const double parent = static_cast<double>(entite) + 0.5;
    naissances.noter(Instant{30}, IdEntite{entite}, {parent, -parent});
    gardes.push_back("30 ; " + numero + " ; " + numero + ".5 ; -" + numero + ".5");
    CHECK(evenements_de(naissances) == gardes);
    ++entite;
  };
  CHECK(noter(40, {}) == Erreur::ArgumentInvalide);
  verifier_apres_refus();
  CHECK(noter(40, {1.0}) == Erreur::ArgumentInvalide);
  verifier_apres_refus();
  CHECK(noter(40, {1.0, 2.0, 3.0}) == Erreur::ArgumentInvalide);
  verifier_apres_refus();
  CHECK(noter(24, {1.0, 2.0}) == Erreur::ArgumentInvalide);  // avant le premier
  verifier_apres_refus();
  CHECK(noter(29, {1.0, 2.0}) == Erreur::ArgumentInvalide);  // après lui, mais avant le dernier
  verifier_apres_refus();
  REQUIRE(naissances.nombre() == 8);
  for (const std::size_t rang : {std::size_t{8}, rang_max}) {
    INFO("rang " << rang);
    CHECK(erreur_de([&] { static_cast<void>(naissances.evenement(rang)); }) == Erreur::HorsBornes);
  }

  // L'ordre des dates ne compte que dans un même type.
  Evenements& averses =
      registre.ajouter_evenements({.nom = "averse", .description = "pluie sur tous"});
  CHECK(erreur_de([&] { averses.noter(Instant{3}, IdEntite{}, {1.0}); }) ==
        Erreur::ArgumentInvalide);
  averses.noter(Instant{3}, IdEntite{}, {});
  CHECK(evenements_de(averses) == Textes{"3 ; 0"});
}
