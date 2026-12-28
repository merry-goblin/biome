// SPDX-License-Identifier: MIT
// Coût de l'aléatoire à compteur (tranche T0.8, interface B, C17), en nombre d'instructions.
// Nombre fixe d'itérations, aucune horloge : la macro BENCHMARK de Catch2, qui règle ses itérations
// sur le temps, n'est pas employée. Après chaque zone, la moyenne des tirages est vérifiée : sans
// cela, le compilateur pourrait supprimer un calcul dont le résultat ne sert pas. Graine fixe, donc
// tirages fixes ; tolérances d'au moins neuf écarts-types.

#include <cstdint>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/random.hpp"
#include "measured_region.hpp"

namespace {

using alife::core::EntityId;
using alife::core::Random;
using alife::core::RandomStream;
using alife::core::StepNumber;
using alife::core::Usage;

constexpr std::uint64_t seed = 20261209;
constexpr int draws = 100000;
constexpr double count = draws;
constexpr double two_pow_32 = 4294967296.0;

RandomStream make_stream() {
  return Random{seed}.stream(EntityId{1}, Usage::Test, StepNumber{0});
}

/// Moyenne d'une somme de mots, ramenée à [0, 1).
double word_mean(std::uint64_t sum) {
  return static_cast<double>(sum) / count / two_pow_32;
}

}  // namespace

TEST_CASE("100000 tirages mot", "[core][aleatoire][C17]") {
  RandomStream stream = make_stream();
  std::uint64_t sum = 0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < draws; ++i) {
    sum += stream.word();
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  const double mean = word_mean(sum);
  CHECK(mean > 0.49);
  CHECK(mean < 0.51);
}

TEST_CASE("100000 tirages uniforme", "[core][aleatoire][C17]") {
  RandomStream stream = make_stream();
  double sum = 0.0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < draws; ++i) {
    sum += stream.uniform();
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  CHECK(sum / count > 0.49);
  CHECK(sum / count < 0.51);
}

TEST_CASE("100000 tirages normale", "[core][aleatoire][C17]") {
  RandomStream stream = make_stream();
  double sum = 0.0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < draws; ++i) {
    sum += stream.normal(10.0, 1.0);
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  CHECK(sum / count > 9.95);
  CHECK(sum / count < 10.05);
}

TEST_CASE("100000 tirages entier", "[core][aleatoire][C17]") {
  RandomStream stream = make_stream();
  std::uint64_t sum = 0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < draws; ++i) {
    sum += stream.uniform_int(6);
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  CHECK(static_cast<double>(sum) / count > 2.45);
  CHECK(static_cast<double>(sum) / count < 2.55);
}

TEST_CASE("100000 flux ouverts puis un mot", "[core][aleatoire][C17]") {
  const Random random{seed};
  std::uint64_t sum = 0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (std::uint64_t entity = 1; entity <= static_cast<std::uint64_t>(draws); ++entity) {
    sum += random.stream(EntityId{entity}, Usage::Test, StepNumber{0}).word();
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  const double mean = word_mean(sum);
  CHECK(mean > 0.49);
  CHECK(mean < 0.51);
}
