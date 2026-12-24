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
  const Textes gardes{"25 ; 9 ; 7 ; 0.5", "25 ; 9 ; 7 ; 0.5", "25 ; 9 ; 8 ; 0.25"};
  CHECK(evenements_de(naissances) == gardes);

  const auto verifier_inchanges = [&] { CHECK(evenements_de(naissances) == gardes); };
  CHECK(noter(30, {}) == Erreur::ArgumentInvalide);
  verifier_inchanges();
  CHECK(noter(30, {1.0}) == Erreur::ArgumentInvalide);
  verifier_inchanges();
  CHECK(noter(30, {1.0, 2.0, 3.0}) == Erreur::ArgumentInvalide);
  verifier_inchanges();
  CHECK(noter(24, {1.0, 2.0}) == Erreur::ArgumentInvalide);
  verifier_inchanges();
  for (const std::size_t rang : {std::size_t{3}, rang_max}) {
    INFO("rang " << rang);
    CHECK(erreur_de([&] { static_cast<void>(naissances.evenement(rang)); }) == Erreur::HorsBornes);
  }

  // Les refus n'ont pas avancé la date ; l'ordre des dates ne compte que dans un même type.
  CHECK(noter(26, {1.0, 2.0}) == Erreur::Aucune);
  CHECK(naissances.nombre() == 4);
  Evenements& averses =
      registre.ajouter_evenements({.nom = "averse", .description = "pluie sur tous"});
  CHECK(erreur_de([&] { averses.noter(Instant{3}, IdEntite{}, {1.0}); }) ==
        Erreur::ArgumentInvalide);
  averses.noter(Instant{3}, IdEntite{}, {});
  CHECK(evenements_de(averses) == Textes{"3 ; 0"});
}
