// SPDX-License-Identifier: MIT
// Sous-cyclage (tranche T0.9, C11) : un système qui avance de plusieurs petits pas d'un coup donne
// le même résultat que le même système inscrit sur l'horloge fine, aux conditions écrites dans
// Inscription::periode_fine. Variantes : table S de la fiche de tranche, section 1. Une variante
// « non » doit donner un résultat différent : sans elle, l'égalité des autres ne prouverait rien.

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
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
using alife::core::StateHasher;
using alife::core::EntityId;
using alife::sched::Context;
using alife::sched::Partition;
using alife::sched::Registration;
using alife::sched::Chunk;
using alife::sched::Scheduler;
using alife::sched::System;

constexpr std::size_t entity_count = 30;
constexpr Step fine_clock{250};
constexpr int body_priority = 10;

/// État commun : le corps écrit les entrées des cerveaux, les cerveaux écrivent leurs sorties.
struct State {
  std::array<double, entity_count> positions{};
  std::array<double, entity_count> inputs{};
  std::array<double, entity_count> outputs{};
  double shared{};  ///< variante « somme commune »
  double accumulated{};    ///< variantes avec un lecteur
};

/// Fonction bornée sans exponentielle : mêmes valeurs sur toutes les plateformes.
double bounded(double x) {
  return x / (1.0 + std::abs(x));
}

/// Chaque corps bouge selon la sortie de son cerveau, et perçoit celle d'une autre entité.
class Body final : public System {
 public:
  explicit Body(State& state) : state_{&state} {}

  void apply(const Context& context) override {
    context.for_each_chunk(Partition{entity_count, 4}, [&](const Chunk& chunk) {
      for (std::size_t index = chunk.start; index < chunk.end; ++index) {
        const std::size_t other = (index + 7) % entity_count;
        state_->positions[index] += state_->outputs[index] / 3.0;
        state_->inputs[index] = bounded(state_->positions[index]) - state_->outputs[other];
      }
    });
  }

 private:
  State* state_;
};

/// Ce qu'un cerveau fait de travers dans sa boucle fine.
enum class Flaw : std::uint8_t { None, ReadsNeighbor, SharedSum, LargeStepDraws };

/// Une seule classe pour les cerveaux sous-cyclés et pour les cerveaux inscrits sur l'horloge fine.
class Brains final : public System {
 public:
  Brains(State& state, std::uint64_t seed, Flaw flaw)
      : state_{&state}, random_{seed}, flaw_{flaw} {}

  void apply(const Context& context) override {
    // Un seul lot dans les variantes où une entité touche aux autres : pas de course entre lots.
    const bool isolated = flaw_ == Flaw::None || flaw_ == Flaw::LargeStepDraws;
    const double dt = alife::core::to_duration(context.fine_period()).value();
    context.for_each_chunk(
        Partition{entity_count, isolated ? 4 : entity_count}, [&](const Chunk& chunk) {
          for (std::size_t entity = chunk.start; entity < chunk.end; ++entity) {
            for (std::uint64_t index = 0; index < context.substep_count(); ++index) {
              advance(entity, context.substep(index), context.number(), dt);
            }
          }
        });
  }

 private:
  void advance(std::size_t entity, StepNumber small_step, StepNumber large_step, double dt) {
    const StepNumber step = flaw_ == Flaw::LargeStepDraws ? large_step : small_step;
    const double noise =
        random_.stream(EntityId{entity + 1}, Usage::NeuralNoise, step).uniform() - 0.5;
    double& output = state_->outputs[entity];
    double input = state_->inputs[entity];
    if (flaw_ == Flaw::ReadsNeighbor) {
      input += state_->outputs[(entity + 1) % entity_count];
    }
    if (flaw_ == Flaw::SharedSum) {
      state_->shared += output;
      input += bounded(state_->shared);
    }
    output += (bounded(input) + 3.0 * noise - output) * (100.0 * dt);
  }

  State* state_;
  Random random_;
  Flaw flaw_;
};

/// Lit la sortie de tous les cerveaux.
class Reader final : public System {
 public:
  explicit Reader(State& state) : state_{&state} {}

  void apply(const Context& /*contexte*/) override {
    for (const double output : state_->outputs) {
      state_->accumulated = 0.99 * state_->accumulated + output;
    }
  }

 private:
  State* state_;
};

/// Lecteur d'une variante : sa période, en demi-périodes du corps, et sa priorité.
struct ReaderSetting {
  int half_periods{2};
  int priority{};
};

struct Variant {
  std::string name{};
  int brain_priority{90};
  Flaw flaw{Flaw::None};
  std::optional<ReaderSetting> reader{};
  int n{20};  ///< petits pas par pas du corps
};

/// Hash de l'état à chaque multiple de la période du corps, douze fois de suite.
std::vector<std::uint64_t> follow(const Variant& variant, std::uint64_t seed, bool substepped,
                                  std::size_t thread_count) {
  constexpr int body_steps = 12;  // multiple de toutes les périodes de lecteur
  const std::int64_t period = variant.n * fine_clock.microseconds();
  State state;
  for (std::size_t entity = 0; entity < entity_count; ++entity) {
    state.positions[entity] = 1.0 / static_cast<double>(entity + 1);
  }
  Body body{state};
  Brains brains{state, seed, variant.flaw};
  Reader reader{state};

  Scheduler scheduler{thread_count};
  scheduler.add({.name = "corps", .period = Step{period}, .priority = body_priority},
                       body);
  Registration registration{.name = "cerveaux",
                          .period = fine_clock,
                          .priority = variant.brain_priority,
                          .usages = {Usage::NeuralNoise}};
  if (substepped) {
    registration.period = Step{period};
    registration.fine_period = fine_clock;
  }
  scheduler.add(registration, brains);
  if (variant.reader) {
    scheduler.add({.name = "lecteur",
                          .period = Step{period * variant.reader->half_periods / 2},
                          .priority = variant.reader->priority},
                         reader);
  }

  std::vector<std::uint64_t> hash;
  for (int step = 1; step <= body_steps; ++step) {
    scheduler.advance_to(Instant{step * period});
    StateHasher hasher;
    for (std::size_t entity = 0; entity < entity_count; ++entity) {
      hasher.add(state.positions[entity]);
      hasher.add(state.inputs[entity]);
      hasher.add(state.outputs[entity]);
    }
    hasher.add(state.shared);
    hasher.add(state.accumulated);
    hash.push_back(hasher.value());
  }
  return hash;
}

constexpr std::array<std::uint64_t, 4> seeds{1, 2, 3, 20261224};

}  // namespace

TEST_CASE("C11 T09 - sous cyclage egal au calcul direct", "[sched][sous_cyclage][C11]") {
  const std::vector<Variant> table{
      {.name = "N = 1", .n = 1},
      {.name = "N = 2", .n = 2},
      {.name = "N = 80", .n = 80},
      {.name = "priorites egales, corps inscrit le premier", .brain_priority = body_priority},
      {.name = "lecteur de meme periode, avant les cerveaux", .reader = ReaderSetting{2, 50}},
      {.name = "lecteur trois fois plus lent, avant les cerveaux", .reader = ReaderSetting{6, 50}},
  };
  for (const Variant& variant : table) {
    for (const std::uint64_t seed : seeds) {
      INFO(variant.name << ", graine " << seed);
      CHECK(follow(variant, seed, true, 1) == follow(variant, seed, false, 1));
    }
  }
}

TEST_CASE("C11 T09 - sous cyclage de reference avec 1 2 8 et 16 threads",
          "[sched][sous_cyclage][C11]") {
  const Variant reference{.name = "N = 20"};
  for (const std::uint64_t seed : seeds) {
    const std::vector<std::uint64_t> expected = follow(reference, seed, false, 1);
    for (const std::size_t thread_count : thread_counts) {
      INFO("graine " << seed << ", " << thread_count << " threads");
      CHECK(follow(reference, seed, true, thread_count) == expected);
      CHECK(follow(reference, seed, false, thread_count) == expected);
    }
  }
}

TEST_CASE("C11 T09 - sous cyclage different quand une condition manque",
          "[sched][sous_cyclage][C11]") {
  const std::vector<Variant> table{
      {.name = "cerveaux avant le corps", .brain_priority = 0},
      {.name = "lecteur de meme periode, apres les cerveaux", .reader = ReaderSetting{2, 95}},
      {.name = "lecteur deux fois plus rapide", .reader = ReaderSetting{1, 50}},
      {.name = "lecteur de periode une fois et demie", .reader = ReaderSetting{3, 50}},
      {.name = "une entite lit la sortie d une autre", .flaw = Flaw::ReadsNeighbor},
      {.name = "somme commune a toutes les entites", .flaw = Flaw::SharedSum},
      {.name = "tirages indexes par le grand pas", .flaw = Flaw::LargeStepDraws},
  };
  for (const Variant& variant : table) {
    for (const std::uint64_t seed : seeds) {
      INFO(variant.name << ", graine " << seed);
      CHECK(follow(variant, seed, true, 1).back() != follow(variant, seed, false, 1).back());
    }
  }
}

TEST_CASE("C11 T09 - petits pas du contexte", "[sched][sous_cyclage][C11]") {
  std::vector<std::uint64_t> small_steps;
  std::vector<Error> out_of_range;
  int correct_contexts = 0;
  TestSystem fine{{.on_prepare = [&](const Context& context) {
    correct_contexts += context.substep_count() == 4 && context.period() == Step{1000} &&
                                context.fine_period() == Step{250}
                            ? 1
                            : 0;
    for (std::uint64_t index = 0; index < 4; ++index) {
      small_steps.push_back(context.substep(index).value);
    }
    for (const std::uint64_t index : {std::uint64_t{4}, ~std::uint64_t{0}}) {
      out_of_range.push_back(error_from([&] { static_cast<void>(context.substep(index)); }));
    }
  }}};
  TestSystem plain{{.on_prepare = [&](const Context& context) {
    correct_contexts += context.substep_count() == 1 && context.period() == Step{1000} &&
                                context.fine_period() == Step{1000} &&
                                context.substep(0) == context.number()
                            ? 1
                            : 0;
    out_of_range.push_back(error_from([&] { static_cast<void>(context.substep(1)); }));
  }}};
  Scheduler scheduler{1};
  scheduler.add({.name = "fin", .period = Step{1000}, .fine_period = Step{250}}, fine);
  scheduler.add({.name = "ordinaire", .period = Step{1000}}, plain);
  scheduler.advance_to(Instant{3000});
  CHECK(small_steps == std::vector<std::uint64_t>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
  CHECK(out_of_range == std::vector<Error>(9, Error::OutOfRange));
  CHECK(correct_contexts == 6);
}
