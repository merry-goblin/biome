// SPDX-License-Identifier: MIT
// Observer ne change rien (tranche T0.10, C11, seconde moitié) : un système qui mesure comme le
// fera celui de world (fiche T0.10, « Branchement ») ne change pas l'état simulé, avec 1, 2, 8 et
// 16 threads. La première moitié est dans libs/metrics/tests/test_observation.cpp.

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/random.hpp"
#include "alife/core/hashing.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/scheduler.hpp"
#include "alife/sched/system.hpp"
#include "sched_helpers.hpp"

namespace {

using namespace alife::sched::tests;
using alife::core::Random;
using alife::core::RandomStream;
using alife::core::IdGenerator;
using alife::core::StateHasher;
using alife::core::EntityId;
using alife::sched::Context;
using alife::sched::Partition;
using alife::sched::Chunk;
using alife::sched::Scheduler;
using alife::sched::System;

// --- Simulation ---------------------------------------------------------------------------------

struct Creature {
  EntityId id{};
  double energy{};
};

struct World {
  IdGenerator ids{};
  std::vector<Creature> creatures{};
};

constexpr std::int64_t period = 10;
constexpr std::int64_t step_count = 20;
constexpr std::size_t initial_population = 200;
constexpr std::size_t chunk_size = 16;

double energy_sum(const Context& context, const std::vector<Creature>& creatures) {
  return context.sum_chunks(Partition{creatures.size(), chunk_size}, 0.0, [&](const Chunk& chunk) {
    double partial = 0.0;
    for (std::size_t index = chunk.start; index < chunk.end; ++index) {
      partial += creatures[index].energy;
    }
    return partial;
  });
}

/// Chacun se rapproche de la moyenne de tous et gagne au hasard ; quelques-uns partagent leur
/// énergie avec un nouveau-né.
class Life final : public System {
 public:
  explicit Life(World& world) : world_{&world} {}

  void prepare(const Context& context) override {
    const std::vector<Creature>& creatures = world_->creatures;
    mean_ = energy_sum(context, creatures) / static_cast<double>(creatures.size());
  }

  void resolve(const Context& context) override {
    const std::size_t count = world_->creatures.size();
    for (std::size_t index = 0; index < count; ++index) {
      Creature& parent = world_->creatures[index];
      if (random_.stream(parent.id, Usage{241}, context.number()).bernoulli(0.02)) {
        parent.energy /= 2.0;
        world_->creatures.push_back({world_->ids.next(), parent.energy});
      }
    }
  }

  void apply(const Context& context) override {
    std::vector<Creature>& creatures = world_->creatures;
    context.for_each_chunk(Partition{creatures.size(), chunk_size}, [&](const Chunk& chunk) {
      for (std::size_t index = chunk.start; index < chunk.end; ++index) {
        RandomStream stream = random_.stream(creatures[index].id, Usage{240}, context.number());
        creatures[index].energy = 0.9 * creatures[index].energy + 0.1 * mean_ + stream.uniform() / 3.0;
      }
    });
  }

 private:
  World* world_;
  Random random_{1110};
  double mean_{};
};

/// Mesure l'énergie totale, comme le fera world : la somme dans preparer, le relevé dans resoudre.
/// Ne voit le monde que par référence constante.
class Observer final : public System {
 public:
  explicit Observer(const World& world) : world_{&world} {}

  void prepare(const Context& context) override {
    total_ = energy_sum(context, world_->creatures);
  }
  void resolve(const Context& context) override {
    snapshots_.emplace_back(context.now().microseconds(), total_);
  }

  using Snapshots = std::vector<std::pair<std::int64_t, double>>;
  [[nodiscard]] const Snapshots& snapshots() const { return snapshots_; }

 private:
  const World* world_;
  double total_{};
  Snapshots snapshots_{};
};

/// Où se place un système ajouté à la simulation.
struct Placement {
  const char* what;
  bool registered_before;
  int priority;
};

/// Hash après chaque pas. `ajoute` rend le système à ajouter, qui reçoit le monde, ou nullptr.
std::vector<std::uint64_t> simulate(std::size_t thread_count, World& world, System* added,
                                   const Placement& placement) {
  for (std::size_t index = 0; index < initial_population; ++index) {
    world.creatures.push_back({world.ids.next(), 1.0});
  }
  Life life{world};
  Scheduler scheduler{thread_count};
  const auto add = [&] {
    scheduler.add(
        {.name = "observateur", .period = Step{2 * period}, .priority = placement.priority}, *added);
  };
  if (added != nullptr && placement.registered_before) {
    add();
  }
  scheduler.add({.name = "vie", .period = Step{period}, .usages = {Usage{240}, Usage{241}}},
                       life);
  if (added != nullptr && !placement.registered_before) {
    add();
  }
  std::vector<std::uint64_t> hash;
  for (std::int64_t step = 1; step <= step_count; ++step) {
    scheduler.advance_to(Instant{step * period});
    StateHasher hasher;
    hasher.add(world.ids.state().last);
    hasher.add(world.creatures.size());
    for (const Creature& creature : world.creatures) {
      hasher.add(creature.id.value);
      hasher.add(creature.energy);
    }
    hash.push_back(hasher.value());
  }
  return hash;
}

}  // namespace

TEST_CASE("C11 T10 - meme hash avec et sans systeme qui observe", "[sched][observateur][C11]") {
  constexpr std::array<Placement, 3> placements{{
      {"passe le premier, inscrit le premier", true, -100},
      {"passe le premier, inscrit le dernier", false, -100},
      {"passe le dernier", false, 100},
  }};
  World alone;
  const std::vector<std::uint64_t> without = simulate(1, alone, nullptr, placements[0]);
  CHECK(alone.creatures.size() > initial_population);  // il y a eu des naissances

  std::array<Observer::Snapshots, placements.size()> expected_values{};  // relevés avec un seul thread
  for (const std::size_t thread_count : thread_counts) {
    INFO(thread_count << " threads");
    World without_observer;
    CHECK(simulate(thread_count, without_observer, nullptr, placements[0]) == without);
    for (std::size_t number = 0; number < placements.size(); ++number) {
      INFO(placements[number].what);
      World world;
      Observer observer{world};
      CHECK(simulate(thread_count, world, &observer, placements[number]) == without);
      if (thread_count == 1) {
        expected_values[number] = observer.snapshots();
      }
      CHECK((observer.snapshots() == expected_values[number]));
    }
  }
  for (const Observer::Snapshots& snapshots : expected_values) {
    REQUIRE(snapshots.size() == 10);  // un pas sur deux
    CHECK(snapshots.front().first == 0);
    CHECK(snapshots.back().first == 180);
  }
  // Le premier voit l'état de départ, 200 énergies de 1, où qu'il soit inscrit ; le dernier, non.
  CHECK(expected_values[0].front().second == 200.0);
  CHECK((expected_values[1] == expected_values[0]));
  CHECK(expected_values[2].front().second != 200.0);
}

TEST_CASE("C11 T10 - hash change par le dernier chiffre d une valeur",
          "[sched][observateur][C11]") {
  // Il passe le dernier : le hash du pas porte sur l'état qu'il vient de changer. Plus tard, les
  // arrondis des pas suivants peuvent effacer un si petit écart.
  constexpr Placement placement{"passe le dernier", false, 100};
  World alone;
  const std::vector<std::uint64_t> without = simulate(1, alone, nullptr, placement);
  World world;
  TestSystem faulty{{.on_resolve = [&](const Context& context) {
    if (context.now() == Instant{60}) {
      double& energy = world.creatures.front().energy;
      energy = std::nextafter(energy, std::numeric_limits<double>::infinity());
    }
  }}};
  const std::vector<std::uint64_t> with = simulate(1, world, &faulty, placement);
  REQUIRE(with.size() == without.size());
  for (std::size_t step = 0; step < 6; ++step) {
    INFO("pas " << step);
    CHECK(with[step] == without[step]);
  }
  CHECK(with[6] != without[6]);  // le pas qui commence à 60
}
