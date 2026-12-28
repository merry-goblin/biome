// SPDX-License-Identifier: MIT
// Observer ne change rien (tranche T0.10, C11, première moitié) : une petite simulation, écrite ici
// avec core seul, donne le même hash à chaque pas avec et sans registre. L'autre moitié, avec des
// threads, est dans libs/sched/tests/test_observateur.cpp ; l'ensemble viendra en T0.11.

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/hashing.hpp"
#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "metrics_helpers.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::core::IdGenerator;
using alife::core::Random;
using alife::core::RandomStream;
using alife::core::StateHasher;
using alife::core::StepNumber;
using alife::core::Usage;
using alife::metrics::EventLog;
using alife::metrics::export_csv;
using alife::metrics::Registry;
using alife::metrics::Series;

// --- Simulation jouet ---------------------------------------------------------------------------

struct Creature {
  EntityId id{};
  EntityId parent{};
  double energy{};
};

struct World {
  IdGenerator ids{};
  std::vector<Creature> creatures{};
  double reservoir{1000.0};
};

constexpr std::uint64_t step_count = 60;
constexpr std::size_t initial_population = 50;

double total_energy(const World& world) {
  double total = world.reservoir;
  for (const Creature& creature : world.creatures) {
    total += creature.energy;
  }
  return total;
}

/// Un pas : chacun prend au réservoir une part tirée au hasard et se rapproche de la moyenne ;
/// quelques-uns partagent leur énergie avec un nouveau-né.
void advance(World& world, std::uint64_t step) {
  const double mean = total_energy(world) / static_cast<double>(world.creatures.size());
  const std::size_t count = world.creatures.size();
  for (std::size_t index = 0; index < count; ++index) {
    RandomStream stream =
        Random{1010}.stream(world.creatures[index].id, Usage::Test, StepNumber{step});
    const double intake = stream.uniform() / 3.0;
    world.reservoir -= intake;
    world.creatures[index].energy = 0.9 * world.creatures[index].energy + 0.1 * mean + intake;
    if (stream.bernoulli(0.02)) {
      const double half = world.creatures[index].energy / 2.0;
      world.creatures[index].energy = half;
      world.creatures.push_back({world.ids.next(), world.creatures[index].id, half});
    }
  }
}

std::uint64_t hash_of(const World& world) {
  StateHasher hasher;
  hasher.add(world.ids.state().last);
  hasher.add(world.reservoir);
  hasher.add(world.creatures.size());
  for (const Creature& creature : world.creatures) {
    hasher.add(creature.id.value);
    hasher.add(creature.parent.value);
    hasher.add(creature.energy);
  }
  return hasher.value();
}

/// Hash après chaque pas. `avant_le_pas` est appelée au début de chaque pas.
template <class Function>
std::vector<std::uint64_t> simulate(const Function& before_step) {
  World world;
  for (std::size_t index = 0; index < initial_population; ++index) {
    world.creatures.push_back({world.ids.next(), EntityId{}, 1.0 / static_cast<double>(index + 1)});
  }
  std::vector<std::uint64_t> hash;
  for (std::uint64_t step = 0; step < step_count; ++step) {
    before_step(world, step);
    advance(world, step);
    hash.push_back(hash_of(world));
  }
  return hash;
}

// --- Observateur --------------------------------------------------------------------------------

/// Mesure, note et exporte. Ne reçoit l'état que par référence constante.
class Observer {
 public:
  explicit Observer(const std::filesystem::path& root) : root_{root} {}

  void observe(const World& world, std::uint64_t step) {
    const Instant instant{static_cast<std::int64_t>(step) * 10};
    constexpr std::array<double, 5> odd_values{positive_nan, infinity, -infinity, -0.0, 1e308};
    energy_.record(instant, total_energy(world));
    odd_.record(instant, odd_values[step % odd_values.size()]);
    for (; seen_ < world.creatures.size(); ++seen_) {
      const Creature& creature = world.creatures[seen_];
      births_.append(instant, creature.id,
                     {static_cast<double>(creature.parent.value), creature.energy});
    }
    if (step % 20 == 10) {
      export_csv(registry_, root_ / std::to_string(step));
      ++exports_;
    }
    if (step % 20 == 15) {  // dans le dossier du premier export, déjà occupé
      const Error error = error_from([&] { export_csv(registry_, root_ / "10"); });
      rejection_count_ += error == Error::File ? 1 : 0;
    }
  }

  /// L'observateur a bien fait tout cela.
  void check() const {
    CHECK(last_of(odd_) == "1e+308 a 590");
    CHECK(energy_.windows().size() <= 3);
    CHECK(births_.count() > initial_population);
    CHECK(exports_ == 3);
    CHECK(rejection_count_ == 3);
  }

 private:
  std::filesystem::path root_;
  Registry registry_{3};
  Series& energy_{registry_.add_series(
      {.name = "energie", .unit = "J", .description = "energie totale", .period = Step{10}})};
  Series& odd_{registry_.add_series(
      {.name = "etrange", .unit = "1", .description = "valeurs etranges", .period = Step{10}})};
  EventLog& births_{registry_.add_event_log(
      {.name = "naissance",
       .description = "nouvel etre",
       .fields = {{.name = "parent", .unit = "1", .description = "identifiant du parent"},
                  {.name = "energie", .unit = "J", .description = "recue du parent"}}})};
  std::size_t seen_{};
  int exports_{};
  int rejection_count_{};
};

}  // namespace

TEST_CASE("C11 T10 - meme hash avec et sans registre", "[metrics][observation][C11]") {
  const std::vector<std::uint64_t> without =
      simulate([](const World& /*monde*/, std::uint64_t /*pas*/) {});

  const TemporaryDirectory temporary;
  Observer observer{temporary.path()};
  const std::vector<std::uint64_t> with =
      simulate([&](const World& world, std::uint64_t step) { observer.observe(world, step); });
  CHECK(with == without);
  observer.check();

  // Contre-épreuve : un observateur qui prend un identifiant au pas 30, ce que metrics ne peut pas
  // faire, change le hash à partir de ce pas, et pas avant.
  const std::vector<std::uint64_t> faulty = simulate([](World& world, std::uint64_t step) {
    if (step == 30) {
      static_cast<void>(world.ids.next());
    }
  });
  REQUIRE(without.size() == step_count);
  REQUIRE(faulty.size() == step_count);
  std::size_t first_difference = 0;
  std::size_t equal_afterwards = 0;
  while (first_difference < step_count && faulty[first_difference] == without[first_difference]) {
    ++first_difference;
  }
  for (std::size_t step = first_difference; step < step_count; ++step) {
    equal_afterwards += faulty[step] == without[step] ? 1U : 0U;
  }
  CHECK(first_difference == 30);
  CHECK(equal_afterwards == 0);
}
