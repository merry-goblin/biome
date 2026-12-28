// SPDX-License-Identifier: MIT
// Temps de simulation (tranche T0.7, interface T) : valeurs acceptées et refusées (C1), avancer
// (C2), instants et numéros de pas (C3), microsecondes vers secondes (C4), secondes vers pas (C5).
//
// Les valeurs attendues viennent de la fiche de tranche, section 1, tables E, P et S.

#include <array>
#include <bit>
#include <cstdint>
#include <limits>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "test_helpers.hpp"
#include "time_helpers.hpp"

namespace {

using alife::core::EntityId;
using alife::core::Instant;
using alife::core::NeuralDuration;
using alife::core::Random;
using alife::core::Step;
using alife::core::step_number;
using alife::core::step_start;
using alife::core::StepNumber;
using alife::core::to_duration;
using alife::core::to_step;
using alife::core::Usage;
using alife::core::tests::gen_int;
using alife::core::tests::hide_from_compiler;
using alife::core::tests::max_int;
using alife::core::tests::min_int;
using alife::core::tests::to_text;

}  // namespace

// --- C1 : valeurs du temps ----------------------------------------------------------------------

// Passe dès la porte : constructeurs des squelettes (sans contrôle) et comparaisons définitives.
TEST_CASE("C1 T07 - valeurs acceptees et ordre", "[core][temps][C1]") {
  SECTION("C1 instants") {
    CHECK(Instant{}.microseconds() == 0);
    CHECK(Instant{} == Instant{0});
    for (const std::int64_t n : {std::int64_t{0}, std::int64_t{1}, max_int}) {
      CAPTURE(n);
      CHECK(Instant{n}.microseconds() == n);
    }
  }

  SECTION("C1 pas") {
    for (const std::int64_t n : {std::int64_t{1}, std::int64_t{2}, max_int}) {
      CAPTURE(n);
      CHECK(Step{n}.microseconds() == n);
    }
  }

  SECTION("C1 l'ordre est celui des nombres") {
    constexpr std::array<std::int64_t, 5> increasing{1, 2, 250, max_int - 1, max_int};
    for (const std::int64_t a : increasing) {
      for (const std::int64_t b : increasing) {
        CAPTURE(a, b);
        CHECK((Instant{a} == Instant{b}) == (a == b));
        CHECK((Instant{a} != Instant{b}) == (a != b));
        CHECK((Instant{a} < Instant{b}) == (a < b));
        CHECK((Instant{a} <= Instant{b}) == (a <= b));
        CHECK((Instant{a} > Instant{b}) == (a > b));
        CHECK((Instant{a} >= Instant{b}) == (a >= b));
        CHECK((Step{a} == Step{b}) == (a == b));
        CHECK((Step{a} != Step{b}) == (a != b));
        CHECK((Step{a} < Step{b}) == (a < b));
        CHECK((Step{a} <= Step{b}) == (a <= b));
        CHECK((Step{a} > Step{b}) == (a > b));
        CHECK((Step{a} >= Step{b}) == (a >= b));
      }
    }
    CHECK(Instant{} < Instant{1});
  }

  SECTION("C1 emploi dans une variable constexpr") {
    constexpr Instant start;
    constexpr Instant last{max_int};
    constexpr Step period{10'000};
    constexpr std::int64_t microseconds = period.microseconds();
    CHECK(start.microseconds() == 0);
    CHECK(last.microseconds() == max_int);
    CHECK(microseconds == 10'000);
  }
}

TEST_CASE("C1 T07 - valeurs refusees", "[core][temps][C1]") {
  SECTION("C1 un pas nul ou négatif") {
    for (const std::int64_t n : {std::int64_t{0}, std::int64_t{-1}, min_int}) {
      CAPTURE(n);
      CHECK_THROWS_AS(Step{hide_from_compiler(n)}, std::invalid_argument);
    }
  }

  SECTION("C1 un instant négatif") {
    for (const std::int64_t n : {std::int64_t{-1}, min_int}) {
      CAPTURE(n);
      CHECK_THROWS_AS(Instant{hide_from_compiler(n)}, std::invalid_argument);
    }
  }
}

// --- C2 : avancer -------------------------------------------------------------------------------

TEST_CASE("C2 T07 - instant plus pas", "[core][temps][C2]") {
  SECTION("C2 sommes, jusqu'au dernier instant compris") {
    CHECK(Instant{5} + Step{7} == Instant{12});
    CHECK(Instant{} + Step{1} == Instant{1});
    CHECK(Instant{max_int - 1} + Step{1} == Instant{max_int});
    CHECK(Instant{} + Step{max_int} == Instant{max_int});
  }

  SECTION("C2 une microseconde de trop, ou beaucoup plus") {
    CHECK_THROWS_AS(Instant{max_int} + Step{1}, std::overflow_error);
    CHECK_THROWS_AS(Instant{max_int - 1} + Step{2}, std::overflow_error);
    CHECK_THROWS_AS(Instant{1} + Step{max_int}, std::overflow_error);
    CHECK_THROWS_AS(Instant{max_int} + Step{max_int}, std::overflow_error);
  }
}

// --- C3 : instants et numéros de pas ------------------------------------------------------------

TEST_CASE("C3 T07 - numero de pas - table P", "[core][temps][C3]") {
  struct Row {
    std::int64_t instant;
    std::int64_t period;
    std::uint64_t number;
  };
  constexpr std::array<Row, 12> table{{
      {0, 250, 0U},
      {249, 250, 0U},
      {250, 250, 1U},
      {251, 250, 1U},
      {9'999, 10'000, 0U},
      {10'000, 10'000, 1U},
      {5'759'999'999, 250, 23'039'999U},
      {5'760'000'000, 250, 23'040'000U},
      {max_int, 1, 9'223'372'036'854'775'807U},
      {max_int, 250, 36'893'488'147'419'103U},
      {max_int - 1, max_int, 0U},
      {max_int, max_int, 1U},
  }};
  for (const Row& row : table) {
    CAPTURE(row.instant, row.period);
    CHECK(step_number(Instant{row.instant}, Step{row.period}) == StepNumber{row.number});
  }
}

TEST_CASE("C3 T07 - debut d un pas - table P", "[core][temps][C3]") {
  struct Row {
    std::uint64_t number;
    std::int64_t period;
    std::int64_t instant;
  };

  SECTION("C3 débuts de pas, jusqu'au plus grand numéro accepté") {
    constexpr std::array<Row, 9> table{{
        {0U, 250, 0},
        {1U, 250, 250},
        {23'040'000U, 250, 5'760'000'000},
        {36'893'488'147'419'103U, 250, 9'223'372'036'854'775'750},
        {922'337'203'685'477U, 10'000, 9'223'372'036'854'770'000},
        {0U, max_int, 0},
        {1U, max_int, max_int},
        {0U, 1, 0},
        {9'223'372'036'854'775'807U, 1, max_int},
    }};
    for (const Row& row : table) {
      CAPTURE(row.number, row.period);
      CHECK(step_start(StepNumber{row.number}, Step{row.period}) == Instant{row.instant});
    }
  }

  SECTION("C3 numéros refusés : le suivant, 2^64 - 1, et un produit qui reviendrait à 0") {
    struct Rejection {
      std::uint64_t number;
      std::int64_t period;
    };
    constexpr std::uint64_t max_number = 0xFFFF'FFFF'FFFF'FFFFU;
    constexpr std::array<Rejection, 9> rejection{{
        {36'893'488'147'419'104U, 250},
        {922'337'203'685'478U, 10'000},
        {2U, max_int},
        {0x8000'0000'0000'0000U, 1},
        {0x8000'0000'0000'0000U, 2},
        {max_number, 1},
        {max_number, 2},
        {max_number, 250},
        {max_number, max_int},
    }};
    for (const Rejection& test_case : rejection) {
      CAPTURE(test_case.number, test_case.period);
      CHECK_THROWS_AS(step_start(StepNumber{test_case.number}, Step{test_case.period}),
                      std::overflow_error);
    }
  }
}

TEST_CASE("C3 T07 - numero au dela du maximum des flux", "[core][temps][C3]") {
  const Random random{1};
  constexpr Step period{250};
  // 2^48 - 1 et 2^48 pas de 250 µs.
  constexpr Instant last_accepted{70'368'744'177'663'750};
  constexpr Instant first_rejected{70'368'744'177'664'000};

  const StepNumber accepted = step_number(last_accepted, period);
  CHECK(accepted == Random::max_step);
  CHECK_NOTHROW(random.stream(EntityId{1}, Usage::Test, accepted));

  for (const Instant instant : {first_rejected, Instant{max_int}}) {
    CAPTURE(instant);
    const StepNumber rejected = step_number(instant, period);
    CHECK(rejected.value == static_cast<std::uint64_t>(instant.microseconds()) / 250U);
    CHECK_THROWS_AS(random.stream(EntityId{1}, Usage::Test, rejected), std::out_of_range);
  }
}

TEST_CASE("C3 T07 - propriete - pas en cours", "[core][temps][C3]") {
  rc::prop("C3 le pas en cours commence au plus à l'instant, et dure jusqu'après lui", [] {
    const Instant instant{*gen_int(0, max_int).as("instant")};
    const Step period{*gen_int(1, max_int).as("période")};
    const Instant start = step_start(step_number(instant, period), period);
    RC_ASSERT(start <= instant);
    RC_ASSERT(instant.microseconds() - start.microseconds() < period.microseconds());
  });
}

TEST_CASE("C3 T07 - propriete - debut puis numero de pas", "[core][temps][C3]") {
  rc::prop("C3 numero_pas(debut_pas(n, p), p) = n, et l'instant précédent est au pas n - 1", [] {
    const std::int64_t p = *gen_int(1, max_int).as("période");
    const std::int64_t n = *gen_int(0, max_int / p).as("numéro");
    const Step period{p};
    const StepNumber number{static_cast<std::uint64_t>(n)};
    const Instant start = step_start(number, period);
    RC_ASSERT(start.microseconds() == n * p);
    RC_ASSERT(step_number(start, period) == number);
    if (n > 0) {  // aucun instant ne précède le pas 0
      const Instant previous{start.microseconds() - 1};
      RC_ASSERT(step_number(previous, period) == StepNumber{number.value - 1U});
    }
  });

  rc::prop("C3 le premier numéro dont le début n'est pas représentable est refusé", [] {
    const std::int64_t p = *gen_int(1, max_int).as("période");
    const StepNumber number{static_cast<std::uint64_t>(max_int / p) + 1U};
    RC_ASSERT_THROWS_AS(static_cast<void>(step_start(number, Step{p})), std::overflow_error);
  });
}

// --- C4 : du temps aux secondes -----------------------------------------------------------------

TEST_CASE("C4 T07 - microsecondes vers secondes - table S", "[core][temps][C4]") {
  struct Row {
    std::int64_t microseconds;
    double seconds;
  };
  constexpr std::array<Row, 8> table{{
      {1, 0x1.0c6f7a0b5ed8dp-20},
      {5, 0x1.4f8b588e368f1p-18},
      {250, 0x1.0624dd2f1a9fcp-12},
      {10'000, 0.01},
      {239'999'999, 0x1.dfffffde7210cp+7},
      {240'000'000, 240.0},
      {4'294'967'296'000'000, 4294967296.0},
      {max_int, 0x1.0c6f7a0b5ed8dp+43},
  }};
  for (const Row& row : table) {
    const double from_step = to_duration(Step{row.microseconds}).value();
    const double from_instant = to_duration(Instant{row.microseconds}).value();
    INFO(row.microseconds << " µs : pas " << to_text(from_step) << ", instant "
                          << to_text(from_instant) << ", attendu " << to_text(row.seconds));
    CHECK(from_step == row.seconds);
    CHECK(from_instant == row.seconds);
  }
  CHECK(to_duration(Instant{}).value() == 0.0);
}

TEST_CASE("C4 T07 - propriete - une seule division", "[core][temps][C4]") {
  rc::prop("C4 durée = (nombre converti en double) / 1 000 000, exactement", [] {
    const std::int64_t n = *gen_int(1, max_int).as("microsecondes");
    const double expected = static_cast<double>(n) / 1'000'000.0;
    const double from_step = to_duration(Step{n}).value();
    const double from_instant = to_duration(Instant{n}).value();
    RC_LOG() << "attendu " << to_text(expected) << ", pas " << to_text(from_step) << ", instant "
             << to_text(from_instant) << '\n';
    RC_ASSERT(from_step == expected);
    RC_ASSERT(from_instant == expected);
  });
}

// --- C5 : des secondes au pas -------------------------------------------------------------------

TEST_CASE("C5 T07 - secondes vers pas - table S", "[core][temps][C5]") {
  struct Row {
    double seconds;
    std::int64_t microseconds;
  };
  constexpr std::array<Row, 9> table{{
      {0.00025, 250},
      {0.0003, 300},
      {0.01, 10'000},
      {1.4e-6, 1},
      {1.5e-6, 2},
      {2.5e-6, 3},
      {5e-7, 1},
      {0x1.0c6f7a0b5ed8ep+32, 4'503'599'627'370'497},
      {0x1.0c6f7a0b5ed8cp+43, 9'223'372'036'854'773'760},
  }};
  for (const Row& row : table) {
    INFO("secondes : " << to_text(row.seconds));
    CHECK(to_step(NeuralDuration{row.seconds}) == Step{row.microseconds});
  }
}

TEST_CASE("C5 T07 - secondes refusees - table S", "[core][temps][C5]") {
  constexpr double positive_infinity = std::numeric_limits<double>::infinity();
  constexpr auto positive_nan = std::bit_cast<double>(std::uint64_t{0x7FF8'0000'0000'0000U});
  constexpr auto negative_nan = std::bit_cast<double>(std::uint64_t{0xFFF8'0000'0000'0000U});
  constexpr double max_double = (std::numeric_limits<double>::max)();

  SECTION("C5 durées sans valeur en microsecondes") {
    for (const double seconds : {0.0, -0.0, -1.0, 1e-9, 0x1.0c6f7a0b5ed8cp-21, positive_nan,
                                 negative_nan, positive_infinity, -positive_infinity}) {
      CAPTURE(seconds);
      CHECK_THROWS_AS(to_step(NeuralDuration{seconds}), std::invalid_argument);
    }
  }

  SECTION("C5 durées trop longues") {
    for (const double seconds : {0x1.0c6f7a0b5ed8dp+43, 1e13, 1e305, max_double}) {
      CAPTURE(seconds);
      CHECK_THROWS_AS(to_step(NeuralDuration{seconds}), std::overflow_error);
    }
  }
}

TEST_CASE("C5 T07 - aller retour exact", "[core][temps][C5]") {
  constexpr std::int64_t limit = 4'294'967'296'000'000;  // 2^32 s
  for (const std::int64_t n : {std::int64_t{1}, std::int64_t{250}, std::int64_t{239'999'999},
                               std::int64_t{5'760'000'000}, limit - 1, limit}) {
    CAPTURE(n);
    CHECK(to_step(to_duration(Step{n})) == Step{n});
  }
}

TEST_CASE("C5 T07 - propriete - aller retour exact", "[core][temps][C5]") {
  rc::prop("C5 vers_pas(vers_duree(p)) = p, jusqu'à 2^32 secondes", [] {
    const Step step{*gen_int(1, 4'294'967'296'000'000).as("microsecondes")};
    RC_ASSERT(to_step(to_duration(step)) == step);
  });
}
