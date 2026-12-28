// SPDX-License-Identifier: MIT
// Petit trou des tests de T0.11, comblé en T0.12 (C16 ; remarque R5 de la revue, fiche T0.11,
// section 4) : refaire une commande prise dans le journal lui-même.

#include <cstddef>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "command_helpers.hpp"

namespace {

using namespace alife::command::tests;
using alife::command::AddParticle;
using alife::command::Command;
using alife::command::JournalEntry;
using alife::command::Simulation;
using alife::world::Particle;

}  // namespace

TEST_CASE("C16 T12 - refaire une commande du journal", "[command][journal][C16]") {
  constexpr std::size_t repeat = 200;  // le journal change de place plusieurs fois en grandissant
  Simulation simulation{{.seed = 1605,
                         .space = Space{{8.0F, 8.0F}, Topology::Torus},
                         .total_energy = Energy{100.0}},
                        1};
  const Command original = AddParticle{{1.5F, 2.5F}, {0.5F, -0.25F}, Energy{0.25}};
  simulation.submit(Instant{0}, original);
  while (simulation.journal().size() < repeat) {
    // La commande donnée est dans le journal, à qui l'on demande d'en écrire une de plus.
    simulation.submit(Instant{0}, simulation.journal().front().command);
  }
  CHECK(rejection_count(simulation.journal()) == 0);
  for (const JournalEntry& entry : simulation.journal()) {
    REQUIRE(to_text(entry.command) == to_text(original));
  }
  CHECK(simulation.world().particles().size() == repeat);
  for (const Particle& item : simulation.world().particles()) {
    REQUIRE(item.position.x == 1.5F);
    REQUIRE(item.position.y == 2.5F);
    REQUIRE(item.velocity.x == 0.5F);
    REQUIRE(item.energy == Energy{0.25});
  }
  CHECK(simulation.world().reservoir() == Energy{100.0 - 0.25 * static_cast<double>(repeat)});
}
