// SPDX-License-Identifier: MIT
// Même résultat avec 1, 2, 8 et 16 threads (tranche T0.9) : hash d'une petite simulation (C9),
// identifiants des nouveau-nés (C10), vie des threads et ordonnanceurs simultanés (C15).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <thread>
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

// --- Petite simulation de C9 --------------------------------------------------------------------
// Un millier d'êtres rangés par identifiant. Tout ce qui peut dépendre des threads s'y trouve : une
// somme en flottant qui agit sur chacun, des tirages, des transferts entre voisins, des naissances.

struct Creature {
  EntityId id{};
  double energy{};
};

struct Population {
  IdGenerator ids{};
  std::vector<Creature> creatures{};
  double summary{};
};

/// Horloge de 10 ms : chacun gagne au hasard, et se rapproche de la moyenne de tous.
class Growth final : public System {
 public:
  Growth(Population& population, std::uint64_t seed, std::size_t chunk_size)
      : population_{&population}, random_{seed}, chunk_size_{chunk_size} {}

  void prepare(const Context& context) override {
    const std::vector<Creature>& creatures = population_->creatures;
    const Partition chunks{creatures.size(), chunk_size_};
    const double total = context.sum_chunks(chunks, 0.0, [&](const Chunk& chunk) {
      double partial = 0.0;
      for (std::size_t index = chunk.start; index < chunk.end; ++index) {
        partial += creatures[index].energy;
      }
      return partial;
    });
    mean_ = total / static_cast<double>(creatures.size());
    population_->summary += total;
  }

  void apply(const Context& context) override {
    std::vector<Creature>& creatures = population_->creatures;
    context.for_each_chunk(Partition{creatures.size(), chunk_size_}, [&](const Chunk& chunk) {
      for (std::size_t index = chunk.start; index < chunk.end; ++index) {
        Creature& creature = creatures[index];
        RandomStream stream = random_.stream(creature.id, Usage{240}, context.number());
        creature.energy = 0.9 * creature.energy + 0.1 * mean_ + stream.uniform() / 3.0;
      }
    });
  }

 private:
  Population* population_;
  Random random_;
  std::size_t chunk_size_;
  double mean_{};
};

/// Horloge de 15 ms : chacun donne une part de son énergie à un voisin ; quelques naissances.
class Exchange final : public System {
 public:
  Exchange(Population& population, std::uint64_t seed, std::size_t chunk_size)
      : population_{&population}, random_{seed}, chunk_size_{chunk_size} {}

  void prepare(const Context& context) override {
    const std::vector<Creature>& creatures = population_->creatures;
    const Partition chunks{creatures.size(), chunk_size_};
    slots_.assign(chunks.chunk_count(), {});
    context.for_each_chunk(chunks, [&](const Chunk& chunk) {
      Intentions& intentions = slots_[chunk.number];
      for (std::size_t index = chunk.start; index < chunk.end; ++index) {
        const Creature& creature = creatures[index];
        RandomStream stream = random_.stream(creature.id, Usage{241}, context.number());
        const std::size_t neighbor = (index + 1 + stream.uniform_int(5)) % creatures.size();
        intentions.transfers.push_back({index, neighbor, creature.energy * stream.uniform() / 7.0});
        if (stream.bernoulli(0.01)) {
          intentions.parents.push_back(index);
        }
      }
    });
  }

  void resolve(const Context& /*contexte*/) override {
    std::vector<Creature>& creatures = population_->creatures;
    for (const Intentions& intentions : slots_) {
      for (const Transfer& transfer : intentions.transfers) {
        creatures[transfer.donor].energy -= transfer.amount;
        creatures[transfer.recipient].energy += transfer.amount;
      }
    }
    for (const Intentions& intentions : slots_) {
      for (const std::size_t parent : intentions.parents) {
        const double half = creatures[parent].energy / 2.0;
        creatures[parent].energy = half;
        creatures.push_back({population_->ids.next(), half});
      }
    }
  }

 private:
  struct Transfer {
    std::size_t donor{};
    std::size_t recipient{};
    double amount{};
  };
  struct Intentions {
    std::vector<Transfer> transfers{};
    std::vector<std::size_t> parents{};
  };

  Population* population_;
  Random random_;
  std::size_t chunk_size_;
  std::vector<Intentions> slots_{};
};

constexpr std::size_t initial_population = 1000;
constexpr std::size_t reference_chunk_size = 64;

struct Summary {
  std::uint64_t hash{};
  std::size_t count{};
};

/// Simulation de 0,2 s : 20 pas de croissance, 14 pas d'échange.
Summary simulate(std::uint64_t seed, std::size_t thread_count, std::size_t chunk_size) {
  Population population;
  for (std::size_t index = 0; index < initial_population; ++index) {
    population.creatures.push_back(
        {population.ids.next(), 1.0 / static_cast<double>(index + 1)});
  }
  Growth growth{population, seed, chunk_size};
  Exchange exchange{population, seed, chunk_size};
  Scheduler scheduler{thread_count};
  scheduler.add({.name = "echange", .period = Step{15'000}, .usages = {Usage{241}}}, exchange);
  scheduler.add(
      {.name = "croissance", .period = Step{10'000}, .priority = -1, .usages = {Usage{240}}},
      growth);
  scheduler.advance_to(Instant{200'000});

  StateHasher hasher;
  hasher.add(population.summary);
  hasher.add(population.creatures.size());
  for (const Creature& creature : population.creatures) {
    hasher.add(creature.id.value);
    hasher.add(creature.energy);
  }
  return {hasher.value(), population.creatures.size()};
}

}  // namespace

// --- C9 : hash identique ------------------------------------------------------------------------

TEST_CASE("C9 T09 - meme hash avec 1 2 8 et 16 threads", "[sched][determinisme][C9]") {
  constexpr std::uint64_t seed = 909;
  const Summary reference = simulate(seed, 1, reference_chunk_size);
  CHECK(reference.count > initial_population);  // il y a eu des naissances
  for (const std::size_t thread_count : thread_counts) {
    for (int pass = 0; pass < 3; ++pass) {
      INFO(thread_count << " threads, passage " << pass);
      CHECK(simulate(seed, thread_count, reference_chunk_size).hash == reference.hash);
    }
  }
  // Contre-épreuve : le hash voit une différence aussi petite que les derniers chiffres d'une
  // somme, et les naissances sont les mêmes.
  const Summary other_chunks = simulate(seed, 1, 50);
  CHECK(other_chunks.hash != reference.hash);
  CHECK(other_chunks.count == reference.count);
}

// --- C10 : naissances ---------------------------------------------------------------------------

namespace {

/// Un nouveau-né et son parent.
using Birth = std::pair<std::uint64_t, std::uint64_t>;

constexpr std::uint64_t birth_seed = 1009;
constexpr std::uint64_t generations = 4;

/// Nombre d'enfants de cet être à ce pas : aucun quatre fois sur cinq, sinon un ou deux.
std::uint32_t child_count(EntityId parent, StepNumber step) {
  RandomStream stream = Random{birth_seed}.stream(parent, Usage::Test, step);
  return stream.bernoulli(0.2) ? 1U + stream.uniform_int(2) : 0U;
}

/// Naissances attendues, sans ordonnanceur ni lots : les parents un par un, par identifiant.
std::vector<Birth> naive_births() {
  std::vector<Birth> births;
  std::uint64_t last = initial_population;
  for (std::uint64_t step = 0; step < generations; ++step) {
    const std::uint64_t last_parent = last;
    for (std::uint64_t parent = 1; parent <= last_parent; ++parent) {
      for (std::uint32_t remaining = child_count(EntityId{parent}, StepNumber{step}); remaining > 0; --remaining) {
        births.emplace_back(++last, parent);
      }
    }
  }
  return births;
}

std::vector<Birth> births_by_chunks(std::size_t thread_count, std::size_t chunk_size) {
  IdGenerator ids;
  std::vector<EntityId> creatures;
  for (std::size_t index = 0; index < initial_population; ++index) {
    creatures.push_back(ids.next());
  }
  std::vector<std::vector<EntityId>> slots;  // parents des nouveau-nés, une case par lot
  std::vector<Birth> births;
  TestSystem reproduction{
      {.on_prepare =
           [&](const Context& context) {
             const Partition chunks{creatures.size(), chunk_size};
             slots.assign(chunks.chunk_count(), {});
             context.for_each_chunk(chunks, [&](const Chunk& chunk) {
               for (std::size_t index = chunk.start; index < chunk.end; ++index) {
                 const std::uint32_t count = child_count(creatures[index], context.number());
                 slots[chunk.number].insert(slots[chunk.number].end(), count, creatures[index]);
               }
             });
           },
       .on_resolve =
           [&](const Context&) {
             for (const std::vector<EntityId>& parents : slots) {
               for (const EntityId parent : parents) {
                 creatures.push_back(ids.next());
                 births.emplace_back(creatures.back().value, parent.value);
               }
             }
           }}};
  Scheduler scheduler{thread_count};
  scheduler.add({.name = "reproduction", .period = Step{1000}, .usages = {Usage::Test}},
                       reproduction);
  scheduler.advance_to(Instant{4000});
  return births;
}

}  // namespace

TEST_CASE("C10 T09 - memes nouveau nes pour tous les threads et tous les lots",
          "[sched][determinisme][C10]") {
  const std::vector<Birth> expected_values = naive_births();
  CHECK(expected_values.size() > 1000);
  for (const std::size_t thread_count : thread_counts) {
    for (const std::size_t chunk_size : {1U, 7U, 64U, 1000U, 5000U}) {
      INFO(thread_count << " threads, lots de " << chunk_size);
      const std::vector<Birth> actual_values = births_by_chunks(thread_count, chunk_size);
      CHECK(actual_values.size() == expected_values.size());
      CHECK((actual_values == expected_values));  // sans afficher les deux listes
    }
  }
}

// --- C15 : vie et endurance ---------------------------------------------------------------------

// Passe dès la porte.
TEST_CASE("C15 T09 - cinquante ordonnanceurs crees sans servir", "[sched][determinisme][C15]") {
  int created = 0;
  for (int round = 0; round < 50; ++round) {
    const Scheduler scheduler{16};
    ++created;
  }
  CHECK(created == 50);
}

TEST_CASE("C15 T09 - trois mille boucles tres courtes", "[sched][determinisme][C15]") {
  constexpr std::size_t loops = 3000;
  constexpr std::size_t max_chunks = 9;
  std::size_t correct_count = 0;
  run_in_phase(8, [&](const Context& context) {
    for (std::size_t loop = 0; loop < loops; ++loop) {
      // Données locales à ce tour, à la même adresse qu'au tour précédent : un ouvrier en retard
      // d'une boucle y écrirait.
      std::array<std::size_t, max_chunks> slots{};
      const std::size_t count = loop % (max_chunks + 1);
      context.for_each_chunk(Partition{count, 1},
                               [&](const Chunk& chunk) { slots[chunk.number] += loop + chunk.number; });
      bool is_correct = true;
      for (std::size_t number = 0; number < max_chunks; ++number) {
        is_correct = is_correct && slots[number] == (number < count ? loop + number : 0U);
      }
      correct_count += is_correct ? 1U : 0U;
    }
  });
  CHECK(correct_count == loops);
}

TEST_CASE("C15 T09 - quatre ordonnanceurs dans quatre threads", "[sched][determinisme][C15]") {
  constexpr std::array<std::uint64_t, 4> seeds{909, 910, 911, 912};
  std::array<std::uint64_t, seeds.size()> expected_values{};
  for (std::size_t number = 0; number < seeds.size(); ++number) {
    expected_values[number] = simulate(seeds[number], 1, reference_chunk_size).hash;
  }
  std::array<std::array<std::uint64_t, 3>, seeds.size()> actual_values{};
  std::array<std::string, seeds.size()> errors{};
  {
    std::vector<std::jthread> threads;
    for (std::size_t number = 0; number < seeds.size(); ++number) {
      threads.emplace_back([&, number] {
        // Une erreur qui sortirait d'ici arrêterait tout le programme.
        errors[number] = test_error_message([&] {
          for (std::uint64_t& hash : actual_values[number]) {
            hash = simulate(seeds[number], 4, reference_chunk_size).hash;
          }
        });
      });
    }
  }
  for (std::size_t number = 0; number < seeds.size(); ++number) {
    INFO("ordonnanceur " << number);
    CHECK(errors[number] == "aucune erreur");
    for (const std::uint64_t hash : actual_values[number]) {
      CHECK(hash == expected_values[number]);
    }
  }
}
