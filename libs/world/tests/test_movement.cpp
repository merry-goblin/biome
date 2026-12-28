// SPDX-License-Identifier: MIT
// Mouvement (tranche T0.11) : table M, calculée à la main (C2), et aucune particule hors du monde
// (C3, critère du palier).

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "world_helpers.hpp"

namespace {

using namespace alife::world::tests;
using alife::world::ParticleWorld;
using alife::world::Particle;
using alife::world::Response;

/// Une ligne de la table M : côté 8 m, un pas de 0,5 s, sans hasard.
struct RowM {
  Topology topology;
  float x;
  float v;
  double max_speed;
  float x_after;
  float v_after;
};

constexpr std::array<RowM, 19> table_m{{
    {Topology::Torus, 1.0F, 2.0F, 1000.0, 2.0F, 2.0F},
    {Topology::Torus, 7.5F, 2.0F, 1000.0, 0.5F, 2.0F},
    {Topology::Torus, 0.5F, -2.0F, 1000.0, 7.5F, -2.0F},
    {Topology::Torus, 7.0F, 2.0F, 1000.0, 0.0F, 2.0F},
    {Topology::Torus, 1.0F, 80.0F, 1000.0, 1.0F, 80.0F},
    {Topology::Torus, 1.0F, -80.0F, 1000.0, 1.0F, -80.0F},
    {Topology::Torus, 1.0F, 4.0F, 1.0, 1.5F, 1.0F},
    {Topology::Torus, 1.0F, -4.0F, 1.0, 0.5F, -1.0F},
    {Topology::Torus, 1.0F, 4.0F, 0.0, 1.0F, 0.0F},
    {Topology::Walls, 1.0F, 2.0F, 1000.0, 2.0F, 2.0F},
    {Topology::Walls, 7.5F, 2.0F, 1000.0, 7.5F, -2.0F},
    {Topology::Walls, 0.5F, -2.0F, 1000.0, 0.5F, 2.0F},
    {Topology::Walls, 7.0F, 2.0F, 1000.0, 8.0F, 2.0F},
    {Topology::Walls, 8.0F, 2.0F, 1000.0, 7.0F, -2.0F},
    {Topology::Walls, 1.0F, 80.0F, 1000.0, 7.0F, -80.0F},
    {Topology::Walls, 1.0F, -80.0F, 1000.0, 7.0F, 80.0F},
    {Topology::Walls, 1.0F, 30.0F, 1000.0, 0.0F, 30.0F},
    {Topology::Walls, 1.0F, 36.0F, 1000.0, 3.0F, 36.0F},
    {Topology::Walls, 4.0F, -40.0F, 1000.0, 0.0F, -40.0F},
}};

/// Particule après un pas. L'axe essayé mesure 8 m, l'autre 32 m, où elle reste à 5 m.
Particle after_one_step(const RowM& row, bool on_x) {
  const Vec2<float> sides = on_x ? Vec2<float>{8.0F, 32.0F} : Vec2<float>{32.0F, 8.0F};
  const Vec2<float> position = on_x ? Vec2<float>{row.x, 5.0F} : Vec2<float>{5.0F, row.x};
  const Vec2<float> velocity = on_x ? Vec2<float>{row.v, 0.0F} : Vec2<float>{0.0F, row.v};
  ParticleWorld world{{.seed = 3,
                         .space = Space{sides, row.topology},
                         .parameters = {.max_speed = row.max_speed, .agitation = 0.0},
                         .total_energy = Energy{1.0},
                         .movement_period = Step{500'000}},
                        1};
  REQUIRE(world.add(position, velocity, Energy{1.0}) == Response{.entity = EntityId{1}});
  world.advance_to(Instant{1});
  REQUIRE(world.particles().size() == 1);
  return world.particles().front();
}

}  // namespace

TEST_CASE("C2 T11 - table M sur chaque axe", "[world][mouvement][C2]") {
  for (const RowM& row : table_m) {
    for (const bool on_x : {true, false}) {
      CAPTURE(name_of(row.topology), row.x, row.v, row.max_speed, on_x);
      const Particle item = after_one_step(row, on_x);
      CHECK((on_x ? item.position.x : item.position.y) == row.x_after);
      CHECK((on_x ? item.velocity.x : item.velocity.y) == row.v_after);
      CHECK((on_x ? item.position.y : item.position.x) == 5.0F);
      CHECK((on_x ? item.velocity.y : item.velocity.x) == 0.0F);
      CHECK(item.position.z == 0.0F);
      CHECK(item.velocity.z == 0.0F);
      CHECK_FALSE(std::signbit(item.position.x));  // jamais -0, que == ne distingue pas de 0
      CHECK_FALSE(std::signbit(item.position.y));
    }
  }
}

TEST_CASE("C3 T11 - aucune particule hors du monde", "[world][mouvement][C3]") {
  // Petit monde aux côtés sans valeur exacte : les bords sont franchis à tout instant. L'échange
  // n'a lieu qu'une fois : il n'est pas en cause ici.
  constexpr std::int64_t step_count = 100;
  constexpr std::int64_t step = 10'000;
  for (const Topology topology : both_topologies) {
    const Space space{{0.7F, 2.3F}, topology};
    for (const double max_speed : {5.0, 1'000'000.0}) {
      const float limit = static_cast<float>(max_speed);
      for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        ParticleWorld world{{.seed = seed,
                               .space = space,
                               .parameters = {.max_speed = max_speed},
                               .particle_count = 40,
                               .total_energy = Energy{40.0},
                               .max_initial_energy = Energy{1.0},
                               .movement_period = Step{step},
                               .exchange_period = Step{step_count * step}},
                              1};
        for (std::int64_t number = 0; number <= step_count; ++number) {
          world.advance_to(Instant{number * step});
          std::size_t good_count = 0;
          for (const Particle& item : world.particles()) {
            const bool inside = space.contains(alife::core::horizontal(item.position));
            const bool allowed =
                std::abs(item.velocity.x) <= limit && std::abs(item.velocity.y) <= limit;
            const bool is_flat = item.position.z == 0.0F && item.velocity.z == 0.0F;
            good_count += inside && allowed && is_flat ? 1U : 0U;
          }
          CAPTURE(name_of(topology), max_speed, seed, number);
          REQUIRE(good_count == 40);
        }
      }
    }
  }
}
