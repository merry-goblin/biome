// SPDX-License-Identifier: MIT
// Petit trou des tests de T0.11, comblé en T0.12 (C16 ; remarque R5 de la revue, fiche T0.11,
// section 4) : refaire une commande prise dans le journal lui-même.

#include <cstddef>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commandes.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/temps.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_command.hpp"

namespace {

using namespace alife::command::tests;
using alife::command::AjouterParticule;
using alife::command::Commande;
using alife::command::Entree;
using alife::command::Simulation;
using alife::world::Particule;

}  // namespace

TEST_CASE("C16 T12 - refaire une commande du journal", "[command][journal][C16]") {
  constexpr std::size_t fois = 200;  // le journal change de place plusieurs fois en grandissant
  Simulation simulation{{.graine = 1605,
                         .espace = Espace{{8.0F, 8.0F}, Topologie::Tore},
                         .energie_totale = Energie{100.0}},
                        1};
  const Commande originale = AjouterParticule{{1.5F, 2.5F}, {0.5F, -0.25F}, Energie{0.25}};
  simulation.soumettre(Instant{0}, originale);
  while (simulation.journal().size() < fois) {
    // La commande donnée est dans le journal, à qui l'on demande d'en écrire une de plus.
    simulation.soumettre(Instant{0}, simulation.journal().front().commande);
  }
  CHECK(nombre_de_refus(simulation.journal()) == 0);
  for (const Entree& entree : simulation.journal()) {
    REQUIRE(ecrire(entree.commande) == ecrire(originale));
  }
  CHECK(simulation.monde().particules().size() == fois);
  for (const Particule& une : simulation.monde().particules()) {
    REQUIRE(une.position.x == 1.5F);
    REQUIRE(une.position.y == 2.5F);
    REQUIRE(une.vitesse.x == 0.5F);
    REQUIRE(une.energie == Energie{0.25});
  }
  CHECK(simulation.monde().reservoir() == Energie{100.0 - 0.25 * static_cast<double>(fois)});
}
