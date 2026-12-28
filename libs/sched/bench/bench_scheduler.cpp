// SPDX-License-Identifier: MIT
// Coût propre de l'ordonnanceur (tranche T0.9, interface B, C17), en nombre d'instructions. Un seul
// thread : Cachegrind fait tourner les threads l'un après l'autre, et le compte varierait d'un
// passage à l'autre. Nombre fixe d'itérations, aucune horloge, préparation hors de la zone mesurée
// ; après la zone, le résultat est vérifié.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/time.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/scheduler.hpp"
#include "alife/sched/system.hpp"
#include "measured_region.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé, comme dans les tests de la brique :
// avant l'implémentation, une boucle par lots lève toujours une erreur.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace {

using alife::core::Instant;
using alife::core::Step;
using alife::sched::Context;
using alife::sched::Partition;
using alife::sched::Chunk;
using alife::sched::Scheduler;
using alife::sched::System;

/// Compte ses pas ; ajoute 1 à chacun de ses éléments, en un seul lot.
class Population final : public System {
 public:
  explicit Population(std::size_t count) : elements_(count) {}

  void apply(const Context& context) override {
    ++step_count_;
    context.for_each_chunk(Partition{elements_.size(), 10}, [&](const Chunk& chunk) {
      for (std::size_t index = chunk.start; index < chunk.end; ++index) {
        ++elements_[index];
      }
    });
  }

  [[nodiscard]] std::uint64_t step() const { return step_count_; }

  /// Vrai si chaque élément a été servi une fois par pas.
  [[nodiscard]] bool all_served() const {
    return std::all_of(elements_.begin(), elements_.end(),
                       [&](std::uint64_t count) { return count == step_count_; });
  }

 private:
  std::uint64_t step_count_{};
  std::vector<std::uint64_t> elements_;
};

/// Une boucle de mille lots ; chacun écrit dans sa case.
class ThousandChunks final : public System {
 public:
  static constexpr std::size_t count = 1000;

  void apply(const Context& context) override {
    context.for_each_chunk(Partition{count, 1}, [&](const Chunk& chunk) {
      slots_[chunk.number] += context.number().value + chunk.start;
    });
  }

  [[nodiscard]] const std::array<std::uint64_t, count>& slots() const { return slots_; }

 private:
  std::array<std::uint64_t, count> slots_{};
};

}  // namespace

TEST_CASE("100000 instants de quatre systemes", "[sched][ordonnanceur][C17]") {
  // Deux populations vides : le cas d'une simulation sans animaux.
  Population fast{0};
  Population medium{10};
  Population slow{0};
  Population very_slow{10};
  Scheduler scheduler{1};
  scheduler.add({.name = "rapide", .period = Step{10}, .priority = 3}, fast);
  scheduler.add({.name = "moyenne", .period = Step{20}, .priority = 2}, medium);
  scheduler.add({.name = "lente", .period = Step{1000}, .priority = 1}, slow);
  scheduler.add({.name = "tres lente", .period = Step{5000}}, very_slow);

  CACHEGRIND_START_INSTRUMENTATION;
  scheduler.advance_to(Instant{1'000'000});
  CACHEGRIND_STOP_INSTRUMENTATION;

  CHECK(fast.step() == 100'000);
  CHECK(medium.step() == 50'000);
  CHECK(slow.step() == 1'000);
  CHECK(very_slow.step() == 200);
  CHECK(medium.all_served());
  CHECK(very_slow.all_served());
}

TEST_CASE("1000 boucles de 1000 lots", "[sched][boucles][C17]") {
  ThousandChunks thousand_chunks;
  Scheduler scheduler{1};
  scheduler.add({.name = "mille lots", .period = Step{10}}, thousand_chunks);

  CACHEGRIND_START_INSTRUMENTATION;
  scheduler.advance_to(Instant{10'000});
  CACHEGRIND_STOP_INSTRUMENTATION;

  std::size_t correct_count = 0;
  for (std::size_t number = 0; number < ThousandChunks::count; ++number) {
    // Somme des pas 0 à 999, plus mille fois le numéro du lot.
    correct_count += thousand_chunks.slots()[number] == 499'500U + 1000U * number ? 1U : 0U;
  }
  CHECK(correct_count == ThousandChunks::count);
}
