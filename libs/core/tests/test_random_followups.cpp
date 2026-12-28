// SPDX-License-Identifier: MIT
// Reports de la tranche T0.6, sur l'aléatoire à compteur (tranche T0.7) : échec d'uniform_int()
// après des rejets qui franchissent un bloc (C18), poisson() comparé à sa formule (C19), précisions
// de contrat de stream() (C20).
//
// Tous ces tests passent dès la porte : le code éprouvé est celui de T0.6.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/entity_id.hpp"
#include "alife/core/random.hpp"
#include "random_helpers.hpp"
#include "test_helpers.hpp"

namespace {

using alife::core::EntityId;
using alife::core::Random;
using alife::core::RandomStream;
using alife::core::StepNumber;
using alife::core::Usage;
using alife::core::tests::Arguments;
using alife::core::tests::base;
using alife::core::tests::draw_arguments;
using alife::core::tests::draw_snapshot;
using alife::core::tests::hide_from_compiler;
using alife::core::tests::open_stream;
using alife::core::tests::skip;
using alife::core::tests::Snapshot;
using alife::core::tests::to_text;
using alife::core::tests::v_max;

/// Contrat de poisson(), écrit en double, dans l'ordre du contrat.
std::uint32_t poisson_formula(double u, double mean) {
  double p = std::exp(-mean);
  double f = p;
  std::uint32_t x = 0;
  while (u >= f) {
    x = x + 1U;
    p = p * (mean / static_cast<double>(x));
    if (f + p == f) {
      return x;
    }
    f = f + p;
  }
  return x;
}

/// Uniforme de ce flux, puis tirage de Poisson du même flux : le flux est rouvert à chaque fois.
double stream_uniform(const Arguments& a) {
  RandomStream stream = open_stream(a);
  return stream.uniform();
}

std::uint32_t stream_poisson(const Arguments& a, double mean) {
  RandomStream stream = open_stream(a);
  return stream.poisson(mean);
}

}  // namespace

// --- C18 : uniform_int() échoue après des rejets qui franchissent un bloc -----------------------

TEST_CASE("C18 T07 - entier echoue apres des rejets sur deux blocs", "[core][aleatoire][C18]") {
  // Avant-dernier bloc, dernier mot : ce mot et les quatre du dernier bloc sont tous rejetés.
  RandomStream stream = open_stream({1, 1, Usage::Test, 1, 0xFFFF'FFFEU});
  skip(stream, 3);
  CHECK_THROWS_AS(stream.uniform_int(0x8000'0001U), std::overflow_error);
  CHECK_THROWS_AS(stream.uniform_int(0x8000'0001U), std::overflow_error);
  CHECK(stream.word() == 0x9F43'7A8BU);
  CHECK(stream.word() == 0xAEE5'CCE1U);
}

// --- C19 : poisson() suit sa formule ------------------------------------------------------------

TEST_CASE("C19 T07 - propriete - poisson pres d une bascule", "[core][aleatoire][C19]") {
  rc::prop("C19 poisson égale sa formule de part et d'autre de la moyenne où elle change", [] {
    constexpr double max_mean = RandomStream::max_poisson_mean;
    const Arguments a = draw_arguments(1);
    const double u = stream_uniform(a);
    const std::uint32_t max_index = poisson_formula(u, max_mean);
    RC_PRE(max_index >= 1U);  // u < exp(-10) : aucune bascule, moins d'un cas sur 20 000
    const auto index = static_cast<std::uint32_t>(
        *rc::gen::resize(100, rc::gen::inRange(1, static_cast<int>(max_index) + 1)).as("rang"));

    // Dichotomie : la formule donne moins de `index` à la moyenne basse, au moins `index` à la
    // haute.
    double low = 0.0;
    double high = max_mean;
    for (int round = 0; round < 100; ++round) {
      const double middle = low + (high - low) / 2.0;
      if (poisson_formula(u, middle) >= index) {
        high = middle;
      } else {
        low = middle;
      }
    }
    const double before = high * (1.0 - 1e-10);
    const double after = (std::min)(high * (1.0 + 1e-10), max_mean);
    RC_LOG() << "u " << to_text(u) << ", moyennes " << to_text(before) << " et " << to_text(after)
             << '\n';

    // Sans bascule entre les deux moyennes, le cas ne prouverait rien.
    RC_ASSERT(poisson_formula(u, before) == index - 1U);
    RC_ASSERT(poisson_formula(u, after) == index);
    RC_ASSERT(stream_poisson(a, before) == index - 1U);
    RC_ASSERT(stream_poisson(a, after) == index);
  });
}

TEST_CASE("C19 T07 - poisson avec les mots maximaux", "[core][aleatoire][C19]") {
  const double u = stream_uniform(v_max);
  CHECK(u == 1.0 - 0x1p-53);
  constexpr int count = 10000;
  int matching = 0;
  int first_anomaly = 0;
  for (int k = 1; k <= count; ++k) {
    const double mean = hide_from_compiler(static_cast<double>(k) / 1000.0);
    if (stream_poisson(v_max, mean) == poisson_formula(u, mean)) {
      ++matching;
    } else if (first_anomaly == 0) {
      first_anomaly = k;
    }
  }
  CAPTURE(first_anomaly);  // en millièmes ; 0 : aucune
  CHECK(matching == count);
}

// --- C20 : précisions du contrat de stream() ----------------------------------------------------

TEST_CASE("C20 T07 - entite nulle et pas trop grand", "[core][aleatoire][C20]") {
  const Random random{1};
  constexpr StepNumber too_large{std::uint64_t{1} << 48U};
  CHECK_THROWS_AS(random.stream(EntityId{0}, Usage::Test, too_large), std::invalid_argument);
  // Chaque erreur seule, pour comparaison.
  CHECK_THROWS_AS(random.stream(EntityId{0}, Usage::Test, StepNumber{0}), std::invalid_argument);
  CHECK_THROWS_AS(random.stream(EntityId{1}, Usage::Test, too_large), std::out_of_range);
}

TEST_CASE("C20 T07 - flux valable apres la destruction de sa source", "[core][aleatoire][C20]") {
  // Source allouée puis libérée : ASan signalerait un flux qui la lirait encore.
  auto source = std::make_unique<Random>(base.seed);
  RandomStream stream = source->stream(EntityId{base.entity}, base.usage, StepNumber{base.step});
  RandomStream world = source->world_stream(Usage::Test, StepNumber{0});

  const Random witness{base.seed};
  RandomStream witness_stream =
      witness.stream(EntityId{base.entity}, base.usage, StepNumber{base.step});
  RandomStream world_witness = witness.world_stream(Usage::Test, StepNumber{0});

  CHECK(stream.word() == 0x439F'79A6U);  // table V de T0.6, V-a
  skip(witness_stream, 1);
  source.reset();
  CHECK(stream.word() == 0x1443'80D1U);
  skip(witness_stream, 1);
  CHECK(world.word() == 0x5DC6'7DBFU);  // table V de T0.6, V-m
  skip(world_witness, 1);

  int identical = 0;
  for (int i = 0; i < 20; ++i) {
    const Snapshot expected = draw_snapshot(witness_stream);
    const Snapshot expected_world = draw_snapshot(world_witness);
    identical += draw_snapshot(stream) == expected ? 1 : 0;
    identical += draw_snapshot(world) == expected_world ? 1 : 0;
  }
  CHECK(identical == 40);
}
