// SPDX-License-Identifier: MIT
// Découpage en lots de taille fixe (tranche T0.9, C1). Valeurs attendues : table L de la fiche de
// tranche, section 1.

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/sched/chunks.hpp"
#include "sched_helpers.hpp"

namespace {

using namespace alife::sched::tests;
using alife::sched::Decoupage;
using alife::sched::Lot;

/// 2^64 - 1.
constexpr std::size_t entier_max = (std::numeric_limits<std::size_t>::max)();

}  // namespace

TEST_CASE("C1 T09 - lots de la table L", "[sched][lots][C1]") {
  struct Ligne {
    std::size_t elements;
    std::size_t taille;
    std::size_t nombre;
    std::vector<Lot> lots;  ///< les lots à vérifier, donnés par leur numéro
  };
  const std::vector<Ligne> table{
      {0, 4, 0, {}},
      {8, 4, 2, {{0, 0, 4}, {1, 4, 8}}},
      {10, 4, 3, {{0, 0, 4}, {1, 4, 8}, {2, 8, 10}}},
      {10, entier_max, 1, {{0, 0, 10}}},
      {entier_max, entier_max - 1, 2, {{0, 0, entier_max - 1}, {1, entier_max - 1, entier_max}}},
      {entier_max,
       2,
       entier_max / 2 + 1,
       {{0, 0, 2}, {entier_max / 2, entier_max - 1, entier_max}}},
      {entier_max, 1, entier_max, {{0, 0, 1}, {entier_max - 1, entier_max - 1, entier_max}}},
  };
  for (const Ligne& ligne : table) {
    INFO(ligne.elements << " elements, lots de " << ligne.taille);
    const Decoupage decoupage{ligne.elements, ligne.taille};
    CHECK(decoupage.nombre_lots() == ligne.nombre);
    for (const Lot& attendu : ligne.lots) {
      CHECK(decoupage.lot(attendu.numero) == attendu);
    }
    // Premier numéro refusé, et le plus grand.
    CHECK(erreur_de([&] { static_cast<void>(decoupage.lot(ligne.nombre)); }) == Erreur::HorsBornes);
    CHECK(erreur_de([&] { static_cast<void>(decoupage.lot(entier_max)); }) == Erreur::HorsBornes);
  }
}

TEST_CASE("C1 T09 - taille de lot nulle refusee", "[sched][lots][C1]") {
  for (const std::size_t elements : {std::size_t{0}, std::size_t{10}, entier_max}) {
    CHECK(erreur_de([&] { static_cast<void>(Decoupage{elements, 0}); }) ==
          Erreur::ArgumentInvalide);
  }
}

TEST_CASE("C1 T09 - propriete - les lots se suivent sans trou", "[sched][lots][C1]") {
  rc::prop("C1 lots de la taille donnée, sauf le dernier, sans trou ni recouvrement", [] {
    const auto elements =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 2001)).as("éléments");
    const auto taille = *rc::gen::resize(100, rc::gen::weightedOneOf<std::size_t>(
                                                  {{1, rc::gen::inRange<std::size_t>(1, 20)},
                                                   {1, rc::gen::inRange<std::size_t>(1, 2501)}}))
                             .as("taille de lot");
    const Decoupage decoupage{elements, taille};
    std::size_t suivant = 0;  // premier élément qui n'est encore dans aucun lot
    for (std::size_t numero = 0; numero < decoupage.nombre_lots(); ++numero) {
      const Lot lot = decoupage.lot(numero);
      RC_ASSERT(lot.numero == numero);
      RC_ASSERT(lot.debut == suivant);
      RC_ASSERT(lot.debut < elements);
      RC_ASSERT(lot.fin == lot.debut + (std::min)(taille, elements - lot.debut));
      suivant = lot.fin;
    }
    RC_ASSERT(suivant == elements);
  });
}
