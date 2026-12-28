// SPDX-License-Identifier: MIT
// Échange d'énergie (tranche T0.11) : table Q, calculée à la main (C4), et conservation de
// l'énergie (C6, critère du palier).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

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
using alife::world::Rejection;

// --- Table Q ------------------------------------------------------------------------------------

/// Une ligne de la table Q. Énergies en joules ; une liste vide : topologie sans objet.
struct RowQ {
  int number{};
  std::vector<Vec2<float>> positions{};
  double fraction{1.0};
  double range{1.0};
  std::vector<double> before{};
  std::vector<double> after_torus{};
  std::vector<double> after_walls{};
};

std::vector<RowQ> table_q() {
  const std::vector<Vec2<float>> two{{1.0F, 1.0F}, {1.5F, 1.0F}};
  const std::vector<Vec2<float>> cross_shape{
      {4.0F, 4.0F}, {3.0F, 4.0F}, {5.0F, 4.0F}, {4.0F, 3.0F}, {4.0F, 5.0F}};
  const Vec2<float> center{4.0F, 4.0F};
  return {
      {1, two, 1.0, 1.0, {8, 4}, {6, 6}, {6, 6}},
      {2, two, 0.5, 1.0, {8, 4}, {7, 5}, {7, 5}},
      {3, two, 0.0, 1.0, {8, 4}, {8, 4}, {8, 4}},
      {4, {{1.0F, 1.0F}, {2.0F, 1.0F}, {3.0F, 1.0F}}, 1.0, 1.0, {9, 3, 0}, {7, 4, 1}, {7, 4, 1}},
      {5, cross_shape, 1.0, 1.0, {10, 0, 0, 0, 0}, {2, 2, 2, 2, 2}, {2, 2, 2, 2, 2}},
      {6, cross_shape, 1.0, 1.0, {0, 10, 10, 10, 10}, {8, 8, 8, 8, 8}, {8, 8, 8, 8, 8}},
      {7, {center, center, center, center}, 1.0, 1.0, {8, 4, 0, 0}, {3, 3, 3, 3}, {3, 3, 3, 3}},
      {8, {center, center, {4.25F, 4.0F}}, 1.0, 0.0, {8, 4, 1}, {6, 6, 1}, {6, 6, 1}},
      {9, {{1.0F, 1.0F}, {2.25F, 1.0F}}, 1.0, 1.0, {8, 4}, {8, 4}, {8, 4}},
      {10, {{1.0F, 1.0F}, {5.0F, 5.0F}}, 1.0, 1'000'000.0, {8, 2}, {5, 5}, {5, 5}},
      {11, {{0.25F, 4.0F}, {7.75F, 4.0F}}, 1.0, 1.0, {8, 4}, {6, 6}, {8, 4}},
      {12, {{0.25F, 0.25F}, {7.75F, 7.75F}}, 1.0, 1.0, {8, 4}, {6, 6}, {}},
      // Hors de la fiche : 0,1 arrondi en float est plus grand que 0,1 ; la portée se juge en
      // float.
      {13, {{0.0F, 1.0F}, {0.1F, 1.0F}}, 1.0, 0.1, {8, 4}, {6, 6}, {6, 6}},
  };
}

/// Énergies après un pas, puis, en dernier, celle du réservoir, qui part de 100 J.
std::vector<double> energies_after(const RowQ& row, Topology topology) {
  ParticleWorld world{{.seed = 5,
                         .space = Space{{8.0F, 8.0F}, topology},
                         .parameters = {.max_speed = 0.0,
                                        .exchange_range = row.range,
                                        .exchange_fraction = row.fraction},
                         .total_energy = Energy{100.0},
                         .movement_period = Step{10},
                         .exchange_period = Step{10}},
                        1};
  for (std::size_t index = 0; index < row.positions.size(); ++index) {
    REQUIRE(world.add(row.positions[index], {}, Energy{row.before[index]}).rejection ==
            Rejection::None);
  }
  world.advance_to(Instant{1});
  std::vector<double> energies;
  for (const Particle& item : world.particles()) {
    energies.push_back(item.energy.value());
  }
  energies.push_back(world.reservoir().value());
  return energies;
}

// --- Conservation -------------------------------------------------------------------------------

struct Summary {
  double relative_error{};    ///< |réservoir + particules - énergie totale|, en relatif
  double minimum{};  ///< plus petite énergie, réservoir compris
  double maximum{};  ///< plus grande énergie d'une particule
};

Summary summary_of(const ParticleWorld& world) {
  Summary summary;
  double sum = world.reservoir().value();
  summary.minimum = sum;
  for (const Particle& item : world.particles()) {
    const double energy = item.energy.value();
    sum += energy;
    summary.minimum = std::min(summary.minimum, energy);
    summary.maximum = std::max(summary.maximum, energy);
  }
  const double total = world.setup().total_energy.value();
  summary.relative_error = std::abs(sum - total) / total;
  return summary;
}

constexpr double tolerance = 1e-12;
constexpr std::uint64_t seed_count = 20;

}  // namespace

TEST_CASE("C4 T11 - table Q en tore et entre des murs", "[world][echange][C4]") {
  for (const RowQ& row : table_q()) {
    for (const Topology topology : both_topologies) {
      std::vector<double> expected_values =
          topology == Topology::Torus ? row.after_torus : row.after_walls;
      if (expected_values.empty()) {
        continue;
      }
      double reservoir = 100.0;
      for (const double energy : row.before) {
        reservoir -= energy;
      }
      expected_values.push_back(reservoir);
      CAPTURE(row.number, name_of(topology));
      CHECK(energies_after(row, topology) == expected_values);
    }
  }
}

TEST_CASE("C6 T11 - energie conservee avec une commande a chaque pas", "[world][echange][C6]") {
  constexpr std::size_t count = 60;
  constexpr std::int64_t step_count = 200;
  for (const Topology topology : both_topologies) {
    for (std::uint64_t seed = 1; seed <= seed_count; ++seed) {
      const Space space{{8.0F, 9.0F}, topology};
      ParticleWorld world{{.seed = seed,
                             .space = space,
                             .particle_count = count,
                             .total_energy = Energy{4.0 * static_cast<double>(count)},
                             .max_initial_energy = Energy{4.0}},
                            1};
      Draws draws{seed};
      std::uint64_t last = count;
      const auto check = [&](std::int64_t number) {
        const Summary summary = summary_of(world);
        CAPTURE(name_of(topology), seed, number);
        REQUIRE(summary.relative_error <= tolerance);
        REQUIRE(summary.minimum >= 0.0);
      };
      for (std::int64_t number = 0; number < step_count; ++number) {
        if (draws.index(2) == 0) {
          const Vec2<float> position = draws.point(space);
          const Vec2<float> velocity = draws.velocity(1.0F);
          const auto response = world.add(position, velocity, draws.energy(4.0));
          last += response.rejection == Rejection::None ? 1U : 0U;
        } else {
          world.remove(EntityId{draws.index(last) + 1});
        }
        check(number);
        world.advance_to(Instant{(number + 1) * 10'000});
        check(number);
      }
      CHECK(last > count);
    }
  }
}

TEST_CASE("C6 T11 - energie conservee dans une foule", "[world][echange][C6]") {
  // Chacune a une soixantaine de voisines, et la part échangée est la plus forte. Deux échanges
  // suffisent : ensuite, toutes les énergies se ressemblent.
  for (const Topology topology : both_topologies) {
    for (std::uint64_t seed = 1; seed <= seed_count; ++seed) {
      ParticleWorld world{{.seed = seed,
                             .space = Space{{30.0F, 30.0F}, topology},
                             .parameters = {.exchange_range = 8.0, .exchange_fraction = 1.0},
                             .particle_count = 300,
                             .total_energy = Energy{1200.0},
                             .max_initial_energy = Energy{4.0},
                             .exchange_period = Step{10'000}},
                            1};
      const double largest = summary_of(world).maximum;
      for (std::int64_t number = 0; number < 2; ++number) {
        world.advance_to(Instant{(number + 1) * 10'000});
        const Summary summary = summary_of(world);
        CAPTURE(name_of(topology), seed, number);
        REQUIRE(summary.relative_error <= tolerance);
        REQUIRE(summary.minimum >= 0.0);
        REQUIRE(summary.maximum <= largest * (1.0 + tolerance));
      }
    }
  }
}
