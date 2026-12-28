// SPDX-License-Identifier: MIT
// Reports de la tranche T0.7 (tranche T0.9) : hash de longues suites (C18) ; hash d'un NaN en
// simple précision, durée juste sous une demi-microseconde, année gigantesque au dernier instant
// (C19). Valeurs attendues : critères C18 et C19 de la fiche T0.9, section 1.
//
// Tous ces tests passent dès la porte : le code éprouvé est celui de T0.7.

#include <bit>
#include <cstdint>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/calendar.hpp"
#include "alife/core/hashing.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "time_helpers.hpp"

namespace {

using alife::core::Calendar;
using alife::core::Date;
using alife::core::NeuralDuration;
using alife::core::StateHasher;
using alife::core::Instant;
using alife::core::Step;
using alife::core::Season;
using alife::core::to_step;
using alife::core::tests::max_int;
using alife::core::tests::hide_from_compiler;

}  // namespace

// --- C18 : hash de plus de cinquante valeurs ----------------------------------------------------

TEST_CASE("C18 T09 - hash de longues suites", "[core][hachage][C18]") {
  StateHasher zeros;
  for (int index = 0; index < 1000; ++index) {
    zeros.add(0);
  }
  CHECK(zeros.value() == 0xAD16'AEEC'D1F9'9A3FU);

  StateHasher integers;
  for (int count = 0; count < 100'000; ++count) {
    integers.add(count);
  }
  CHECK(integers.value() == 0x7907'E351'9F69'59F6U);
}

// --- C19 : trois petits trous -------------------------------------------------------------------

TEST_CASE("C19 T09 - hash d un NaN en simple precision", "[core][hachage][C19]") {
  StateHasher hasher;
  hasher.add(std::bit_cast<float>(std::uint32_t{0x7FC0'0000U}));
  CHECK(hasher.value() == 0x736B'FDD1'84DE'E596U);
}

TEST_CASE("C19 T09 - secondes vers pas juste sous une demie", "[core][temps][C19]") {
  // 0,0001245 * 1 000 000 est un peu inférieur à 124,5 en double.
  CHECK(to_step(NeuralDuration{hide_from_compiler(0.0001245)}) == Step{124});
}

TEST_CASE("C19 T09 - annee gigantesque au dernier instant", "[core][calendrier][C19]") {
  const Calendar calendar{Step{240'000'000}, std::int64_t{1} << 40};
  const Date date = calendar.date(Instant{max_int});
  CHECK(date.day == 38'430'716'820);
  CHECK(date.year == 0);
  CHECK(date.day_of_year == 38'430'716'820);
  CHECK(date.season == Season::Spring);
  CHECK(date.day_fraction == 54'775'807.0 / 240'000'000.0);
}
