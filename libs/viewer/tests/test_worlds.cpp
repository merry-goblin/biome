// SPDX-License-Identifier: MIT
// Mondes de biome-viewer et mire (tranche T1.2, C11) : valeurs de worlds.hpp, acceptées par une
// vraie simulation ; disques de la mire, calculés à la main (table M de la fiche, section 1).

#include <array>
#include <cstddef>
#include <cstdint>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/viewer/disks.hpp"
#include "alife/viewer/worlds.hpp"
#include "alife/world/particles.hpp"
#include "viewer_helpers.hpp"

namespace {

using alife::command::AddParticle;
using alife::command::JournalEntry;
using alife::command::Simulation;
using alife::core::Energy;
using alife::core::EntityId;
using alife::core::Instant;
using alife::core::Step;
using alife::core::Vec2;
using alife::spatial::Topology;
using alife::viewer::Camera;
using alife::viewer::Color;
using alife::viewer::Disk;
using alife::viewer::TestCard;
using alife::viewer::tests::is_near;
using alife::viewer::tests::widened;
using alife::world::Parameters;
using alife::world::Rejection;
using alife::world::Setup;

/// Ce que les deux mondes ont en commun.
void check_common(const Setup& setup) {
  CHECK(setup.seed == 1);
  CHECK(setup.space.topology() == Topology::Torus);
  CHECK(setup.max_initial_energy == Energy{4.0});
  // Agitation 0 ; le reste par défaut : 1 m/s, portée 1 m, part 0,5 ; 10 et 20 ms.
  CHECK(setup.parameters == Parameters{.agitation = 0.0});
  CHECK(setup.movement_period == Step{10'000});
  CHECK(setup.exchange_period == Step{20'000});
}

}  // namespace

TEST_CASE("C11 T1.2 - monde de depart", "[viewer][worlds][C11]") {
  const Setup setup = alife::viewer::starting_world();
  check_common(setup);
  CHECK(setup.space.size() == Vec2<float>{30.0F, 30.0F});
  CHECK(setup.particle_count == 400);
  CHECK(setup.total_energy == Energy{2'000.0});

  Simulation simulation{setup, 1};
  simulation.advance_to(Instant{1'000'000});
  CHECK(simulation.world().particles().size() == 400);
}

TEST_CASE("C11 T1.2 - monde de la mesure", "[viewer][worlds][C11]") {
  const Setup setup = alife::viewer::crowded_world();
  check_common(setup);
  CHECK(setup.space.size() == Vec2<float>{100.0F, 100.0F});
  CHECK(setup.particle_count == 11'000);
  CHECK(setup.total_energy == Energy{50'000.0});

  Simulation simulation{setup, 1};
  simulation.advance_to(Instant{30'000});
  CHECK(simulation.world().particles().size() == 11'000);
}

TEST_CASE("C11 T1.2 - mire acceptee par la simulation", "[viewer][worlds][C11]") {
  const TestCard card = alife::viewer::test_card();
  CHECK(card.setup.seed == 0);
  CHECK(card.setup.space.size() == Vec2<float>{8.0F, 6.0F});
  CHECK(card.setup.space.topology() == Topology::Torus);
  CHECK(card.setup.particle_count == 0);
  CHECK(card.setup.total_energy == Energy{100.0});
  CHECK(card.setup.max_initial_energy == Energy{4.0});
  CHECK(card.setup.parameters == Parameters{});
  CHECK(card.setup.movement_period == Step{10'000});
  CHECK(card.setup.exchange_period == Step{20'000});
  CHECK(card.image_size == Vec2<float>{640.0F, 480.0F});

  const std::vector<AddParticle> expected{{{2.0F, 1.5F}, {}, Energy{0.0}},
                                          {{6.0F, 1.5F}, {}, Energy{4.0}},
                                          {{4.0F, 4.5F}, {}, Energy{1.0}},
                                          {{4.25F, 4.5F}, {}, Energy{4.0}}};
  REQUIRE(card.commands.size() == expected.size());
  Simulation simulation{card.setup, 1};
  for (std::size_t index = 0; index < expected.size(); ++index) {
    CAPTURE(index);
    const AddParticle* const addition = std::get_if<AddParticle>(&card.commands[index]);
    REQUIRE(addition != nullptr);
    CHECK((*addition == expected[index]));
    simulation.submit(Instant{}, card.commands[index]);
  }
  REQUIRE(simulation.journal().size() == expected.size());
  std::uint64_t id = 0;
  for (const JournalEntry& entry : simulation.journal()) {
    ++id;
    CAPTURE(id);
    CHECK((entry.response.rejection == Rejection::None));
    CHECK((entry.response.entity == EntityId{id}));
  }
}

TEST_CASE("C11 T1.2 - disques de la mire", "[viewer][worlds][C11][C4]") {
  const TestCard card = alife::viewer::test_card();
  Simulation simulation{card.setup, 1};
  for (const alife::command::Command& command : card.commands) {
    simulation.submit(Instant{}, command);
  }
  const Camera camera{card.setup.space.size(), card.image_size};
  std::vector<Disk> disks;
  alife::viewer::prepare_disks(simulation.world().particles(), card.setup.max_initial_energy,
                               camera, disks);
  REQUIRE(disks.size() == 4);
  const std::array<Vec2<double>, 4> centers{
      {{168.0, 354.0}, {472.0, 354.0}, {320.0, 126.0}, {339.0, 126.0}}};
  const std::array<Color, 4> colors{
      {{40, 80, 200}, {240, 200, 40}, {90, 110, 160}, {240, 200, 40}}};
  for (std::size_t index = 0; index < disks.size(); ++index) {
    CAPTURE(index);
    CHECK(is_near(widened(disks[index].center), centers.at(index), 1e-3));
    CHECK(is_near(static_cast<double>(disks[index].radius), 19.0, 1e-5));
    CHECK(disks[index].color == colors.at(index));
  }
}
