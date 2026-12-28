// SPDX-License-Identifier: MIT
// Petits trous des tests de T0.11, comblés en T0.12 (C16 ; remarque R4 de la revue, fiche T0.11,
// section 4) : grande graine, longue simulation, foule, monde vidé, valeurs extrêmes d'un ajout.

#include <cmath>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "world_helpers.hpp"
#include "naive_reference.hpp"

namespace {

using namespace alife::world::tests;
using alife::world::Setup;
using alife::world::ParticleWorld;
using alife::world::Particle;
using alife::world::Rejection;
using alife::world::Response;

}  // namespace

TEST_CASE("C16 T12 - grande graine et plus de 256 pas", "[world][reference][C16]") {
  // La graine a des chiffres dans ses 32 bits hauts, et le mouvement tire au sort à chaque pas : un
  // tirage qui perdrait ces chiffres, ou qui recommencerait au bout de 256 pas, se verrait.
  constexpr std::uint64_t seed = 0x1234'5678'9ABC'DEF0U;
  for (const Topology topology : both_topologies) {
    const Setup setup{.seed = seed,
                        .space = Space{{9.0F, 7.0F}, topology},
                        .parameters = {.max_speed = 3.0, .agitation = 0.4},
                        .particle_count = 20,
                        .total_energy = Energy{100.0},
                        .max_initial_energy = Energy{4.0}};
    NaiveWorld reference{setup};
    ParticleWorld world{setup, 2};
    for (std::int64_t step = 1; step <= 600; ++step) {
      const Instant instant{step * setup.movement_period.microseconds()};
      reference.advance_to(instant);
      world.advance_to(instant);
      CAPTURE(name_of(topology), step);
      REQUIRE(hash_difference(world, reference) == "");
    }
  }
}

TEST_CASE("C16 T12 - plus de cent voisines", "[world][reference][C16]") {
  // Trois cents particules qui se touchent toutes : 299 voisines chacune, plus que n'en compte un
  // entier de 8 bits.
  for (const Topology topology : both_topologies) {
    const Setup setup{.seed = 1602,
                        .space = Space{{2.0F, 2.0F}, topology},
                        .parameters = {.exchange_range = 3.0, .exchange_fraction = 1.0},
                        .particle_count = 300,
                        .total_energy = Energy{1200.0},
                        .max_initial_energy = Energy{4.0},
                        .exchange_period = Step{10'000}};
    NaiveWorld reference{setup};
    ParticleWorld world{setup, 2};
    for (std::int64_t step = 1; step <= 3; ++step) {
      const Instant instant{step * setup.movement_period.microseconds()};
      reference.advance_to(instant);
      world.advance_to(instant);
      CAPTURE(name_of(topology), step);
      REQUIRE(hash_difference(world, reference) == "");
    }
  }
}

TEST_CASE("C16 T12 - un monde vide rend toute son energie", "[world][modifications][C16]") {
  for (const Topology topology : both_topologies) {
    ParticleWorld world{{.seed = 1603,
                           .space = Space{{8.0F, 6.0F}, topology},
                           .particle_count = 5,
                           .total_energy = Energy{10.0},
                           .max_initial_energy = Energy{1.7}},
                          1};
    world.advance_to(Instant{100'000});
    const auto views = world.particles();
    const std::vector<Particle> present{views.begin(), views.end()};
    CHECK(world.reservoir().value() < 9.0);
    for (const Particle& item : present) {
      CHECK(world.remove(item.id) == Response{Rejection::None, item.id});
    }
    CAPTURE(name_of(topology));
    CHECK(world.particles().empty());
    CHECK(std::abs(world.reservoir().value() - 10.0) <= 1e-12);
  }
}

TEST_CASE("C16 T12 - position nulle negative et grande vitesse", "[world][modifications][C16]") {
  for (const Topology topology : both_topologies) {
    ParticleWorld world{{.seed = 1604,
                           .space = Space{{8.0F, 6.0F}, topology},
                           .total_energy = Energy{10.0}},
                          1};
    REQUIRE(world.add({-0.0F, 3.0F}, {2.5e6F, -3e30F}, Energy{1.0}).rejection == Rejection::None);
    REQUIRE(world.add({3.0F, -0.0F}, {-1.5e7F, -0.0F}, Energy{1.0}).rejection == Rejection::None);
    // Gardées au bit près, signe du zéro compris.
    State expected = state_of(world);
    expected.present = {{EntityId{1}, {-0.0F, 3.0F, 0.0F}, {2.5e6F, -3e30F, 0.0F}, Energy{1.0}},
                         {EntityId{2}, {3.0F, -0.0F, 0.0F}, {-1.5e7F, -0.0F, 0.0F}, Energy{1.0}}};
    CAPTURE(name_of(topology));
    CHECK(difference(state_of(world), expected) == "");
  }
}
