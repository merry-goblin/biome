// SPDX-License-Identifier: MIT
// Rejeu d'une simulation d'après son départ et son journal (tranche T0.11, C15, critère du palier),
// et même simulation avec et sans mesures (C16).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/world/particles.hpp"
#include "command_helpers.hpp"

namespace {

using namespace alife::command::tests;
using alife::command::JournalEntry;
using alife::command::Simulation;
using alife::metrics::EventLog;
using alife::metrics::Registry;
using alife::metrics::Series;

/// Cinquante avancements de 5 ms : un après chaque pas du mouvement ou de l'échange.
constexpr std::int64_t small_step = 5'000;
constexpr std::int64_t advance_count = 50;

}  // namespace

TEST_CASE("C15 T11 - rejeu d apres le depart et le journal", "[command][replay][C15]") {
  for (const Topology topology : both_topologies) {
    for (std::uint64_t seed = 1501; seed <= 1505; ++seed) {
      CAPTURE(name_of(topology), seed);
      const Setup setup = test_setup(seed, topology);
      // Comme un utilisateur : une commande nouvelle ou deux à chaque avancement, pour tout de
      // suite ou pour plus tard. Une date déjà passée devient maintenant.
      const std::vector<TimedCommand> commands = random_commands(seed, 60);
      Simulation original{setup, 1};
      std::vector<std::uint64_t> original_hashes;
      std::size_t next = 0;
      for (std::int64_t number = 0; number <= advance_count; ++number) {
        const Instant instant{number * small_step};
        original.advance_to(instant);
        for (int repeat = 0; repeat < 2 && next < commands.size(); ++repeat) {
          const TimedCommand& timed = commands[next];
          original.submit(std::max(timed.instant, instant), timed.command);
          ++next;
        }
        original_hashes.push_back(original.world().hash());
      }
      const std::vector<JournalEntry>& journal = original.journal();
      REQUIRE(journal.size() == commands.size());
      CHECK(rejection_count(journal) > 5);
      CHECK(rejection_count(journal) < 40);

      Simulation copy{original.world().setup(), 3};
      for (const JournalEntry& entry : journal) {
        copy.submit(entry.instant, entry.command);
      }
      for (std::size_t index = 0; index < original_hashes.size(); ++index) {
        const Instant instant{static_cast<std::int64_t>(index) * small_step};
        copy.advance_to(instant);
        CAPTURE(instant.microseconds());
        REQUIRE(copy.world().hash() == original_hashes[index]);
      }
      CHECK(difference(copy.journal(), journal) == "");

      // Contre-épreuve : sans les commandes, ce n'est pas la même simulation.
      Simulation without_commands{setup, 1};
      without_commands.advance_to(original.world().now());
      CHECK(without_commands.world().hash() != original.world().hash());
    }
  }
}

TEST_CASE("C16 T11 - meme hash avec et sans mesures", "[command][replay][C16]") {
  for (const Topology topology : both_topologies) {
    constexpr std::uint64_t seed = 1601;
    const Setup setup = test_setup(seed, topology);
    const std::vector<TimedCommand> commands = random_commands(seed, 60);
    std::array<Registry, 2> registries;
    Simulation without{setup, 1};
    Simulation with{setup, 1, &registries[0]};
    Simulation without_on_eight{setup, 8};
    Simulation with_on_eight{setup, 8, &registries[1]};
    const std::array<Simulation*, 4> all{&without, &with, &without_on_eight, &with_on_eight};
    for (Simulation* const item : all) {
      submit_all(*item, commands);
    }
    for (std::int64_t number = 0; number <= advance_count; ++number) {
      const Instant instant{number * small_step};
      for (Simulation* const item : all) {
        item->advance_to(instant);
      }
      CAPTURE(name_of(topology), seed, instant.microseconds());
      REQUIRE(with.world().hash() == without.world().hash());
      REQUIRE(without_on_eight.world().hash() == without.world().hash());
      REQUIRE(with_on_eight.world().hash() == without.world().hash());
    }
    CHECK(difference(with.journal(), without.journal()) == "");

    // Les deux registres ont bien tout reçu : une mesure par pas de mouvement, un événement par
    // ajout ou retrait accepté.
    std::size_t accepted = 0;
    for (const JournalEntry& entry : without.journal()) {
      accepted += entry.response.entity != EntityId{} ? 1U : 0U;
    }
    for (const Registry& registry : registries) {
      std::size_t logged = 0;
      for (const EventLog& type : registry.event_logs()) {
        logged += type.count();
      }
      CHECK(logged == accepted);
      for (const Series& series : registry.series_list()) {
        CHECK(series.windows().size() == 25);
      }
    }
  }
}
