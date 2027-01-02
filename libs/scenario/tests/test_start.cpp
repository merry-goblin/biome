// SPDX-License-Identifier: MIT
// Le départ commun à biome-headless et à biome-viewer (tranche T1.3, C6) : setup_for_seed,
// submit_events, puis une avance par morceaux, donnent le monde de run_seed.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "scenario_helpers.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::command::AddParticle;
using alife::command::JournalEntry;
using alife::command::RemoveParticle;
using alife::command::SetParameter;
using alife::command::Simulation;
using alife::metrics::Registry;
using alife::scenario::Event;
using alife::scenario::read_scenario;
using alife::scenario::run_seed;
using alife::scenario::Scenario;
using alife::scenario::setup_for_seed;
using alife::scenario::submit_events;
using alife::world::Parameter;

/// Des événements dans le désordre, trois à la même date, entre deux pas. À date égale, l'ordre
/// décide : la particule 61, ajoutée par le premier, est retirée par le deuxième ; le troisième en
/// ajoute une autre. Un autre ordre ferait un refus et un autre monde.
Scenario same_date_scenario() {
  return {.name = "meme_date",
          .end = Instant{200'000},
          .start = Instant{60'000'000},
          .seeds = {11, 12},
          .setup = {.space = Space{{12.0F, 9.0F}, Topology::Walls},
                    .parameters = {.max_speed = 2.0, .agitation = 0.3},
                    .particle_count = 60,
                    .total_energy = Energy{200.0},
                    .max_initial_energy = Energy{2.5},
                    .movement_period = Step{10'000},
                    .exchange_period = Step{15'000}},
          .events = {
              {Instant{200'000}, SetParameter{Parameter::Agitation, 0.75}},
              {Instant{75'001}, AddParticle{{6.0F, 4.5F}, {0.5F, -1.25F}, Energy{3.0}}},
              {Instant{75'001}, RemoveParticle{EntityId{61}}},
              {Instant{75'001}, AddParticle{{2.0F, 1.0F}, {}, Energy{1.0}}},
              {Instant{0}, SetParameter{Parameter::MaxSpeed, 4.0}},
              {Instant{75'000}, RemoveParticle{EntityId{5}}},
          }};
}

Lines written(const std::vector<JournalEntry>& journal) {
  Lines lines;
  for (const JournalEntry& entry : journal) {
    lines.push_back("a " + to_text(entry.instant.microseconds()) + " us, " +
                    to_text(entry.command) + ", reponse " +
                    to_text(static_cast<int>(entry.response.rejection)));
  }
  return lines;
}

}  // namespace

TEST_CASE("C6 T1.3 - seule la graine change", "[scenario][start][C6]") {
  const Scenario scenario = same_date_scenario();
  Lines expected = describe(scenario);
  const auto seed_line = std::find(expected.begin(), expected.end(), "graine du depart 0");
  REQUIRE(seed_line != expected.end());
  // La première ne tient pas dans 32 bits, la deuxième est la plus grande possible.
  for (const std::uint64_t seed :
       {(std::uint64_t{1} << 40U) + 7U, std::uint64_t{std::numeric_limits<std::int64_t>::max()},
        std::uint64_t{0}}) {
    *seed_line = "graine du depart " + to_text(seed);
    Scenario changed = same_date_scenario();
    changed.setup = setup_for_seed(scenario, seed);
    CHECK(describe(changed) == expected);
  }
  CHECK(scenario.setup.seed == 0);
}

TEST_CASE("C6 T1.3 - evenements soumis dans l ordre du scenario", "[scenario][start][C6]") {
  const Scenario scenario = same_date_scenario();
  Simulation simulation{setup_for_seed(scenario, 11), 1};
  submit_events(scenario, simulation);
  // Celui de la date 0 est déjà appliqué ; les autres attendent, même à la date de la fin.
  CHECK(written(simulation.journal()) == Lines{"a 0 us, MaxSpeed = 4, reponse 0"});
  CHECK(simulation.world().now() == Instant{});
  simulation.advance_to(scenario.end);

  std::vector<Event> sorted = scenario.events;
  std::stable_sort(sorted.begin(), sorted.end(),
                   [](const Event& a, const Event& b) { return a.time < b.time; });
  Lines expected;
  for (const Event& event : sorted) {
    expected.push_back("a " + to_text(event.time.microseconds()) + " us, " +
                       to_text(event.command) + ", reponse 0");
  }
  CHECK(written(simulation.journal()) == expected);
}

TEST_CASE("C6 T1.3 - le monde regarde est celui de run_seed", "[scenario][start][C6]") {
  const std::filesystem::path root =
      std::filesystem::path{__FILE__}.parent_path().parent_path().parent_path().parent_path();
  const std::array<Scenario, 2> scenarios{
      read_scenario(root / "scenarios" / "p0" / "particles.toml"), same_date_scenario()};
  for (const Scenario& scenario : scenarios) {
    INFO(scenario.name);
    const std::uint64_t seed = scenario.seeds.front();
    Registry registry;
    const std::uint64_t expected = run_seed(scenario, seed, 1, registry).hash;
    // D'une image à l'autre, le visualiseur avance d'un nombre quelconque de microsecondes.
    for (const std::int64_t piece : {16'667, 9'999, 1'000'000'000}) {
      INFO(piece);
      Simulation simulation{setup_for_seed(scenario, seed), 1};
      submit_events(scenario, simulation);
      while (simulation.world().now() < scenario.end) {
        const std::int64_t next = simulation.world().now().microseconds() + piece;
        simulation.advance_to(std::min(Instant{next}, scenario.end));
      }
      CHECK(simulation.world().hash() == expected);
      CHECK(simulation.journal().size() == scenario.events.size());
    }
  }
}
