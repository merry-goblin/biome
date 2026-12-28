// SPDX-License-Identifier: MIT
// Calendrier (tranche T0.7, interface C) : temps écologique (C6), réglages (C7), dates (C8 et C9),
// début d'un jour (C10), facteurs de compression (C11).
//
// Les valeurs attendues viennent de la fiche de tranche, section 1, tables E, J et F.

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/calendar.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "time_helpers.hpp"
#include "test_helpers.hpp"

namespace {

using alife::core::Calendar;
using alife::core::Date;
using alife::core::EcologicalDuration;
using alife::core::AnnualFactor;
using alife::core::KFactor;
using alife::core::Instant;
using alife::core::Step;
using alife::core::Season;
using alife::core::to_duration;
using alife::core::to_ecological;
using alife::core::to_neural;
using alife::core::to_step;
using alife::core::tests::calendar_from;
using alife::core::tests::max_int;
using alife::core::tests::min_int;
using alife::core::tests::gen_int;
using alife::core::tests::hide_from_compiler;
using alife::core::tests::max_day;
using alife::core::tests::Settings;
using alife::core::tests::to_text;
using alife::core::tests::draw_settings;

}  // namespace

// --- C6 : temps écologique ----------------------------------------------------------------------

TEST_CASE("C6 T07 - temps ecologique du calendrier par defaut", "[core][calendrier][C6]") {
  const Calendar calendar;
  const KFactor k = calendar.k_factor();
  const double day = to_ecological(to_duration(calendar.day_duration()), k).value();
  INFO("un jour fait " << to_text(day) << " s écologiques");
  CHECK(day == 86'400.0);
  CHECK(to_step(to_neural(EcologicalDuration{3'600.0}, k)) == Step{10'000'000});
}

TEST_CASE("C6 T07 - propriete - un jour fait 86400 s ecologiques", "[core][calendrier][C6]") {
  rc::prop("C6 un jour dure 86 400 s écologiques, à 1e-15 près en relatif", [] {
    const Calendar calendar = calendar_from(draw_settings());
    const double duration =
        to_ecological(to_duration(calendar.day_duration()), calendar.k_factor()).value();
    RC_LOG() << "durée " << to_text(duration) << '\n';
    RC_ASSERT(std::abs(duration - 86'400.0) <= 1e-15 * 86'400.0);
  });

  rc::prop("C6 86 400 s écologiques redonnent exactement la durée du jour", [] {
    const Settings settings = draw_settings();
    const Calendar calendar = calendar_from(settings);
    const Step day = to_step(to_neural(EcologicalDuration{86'400.0}, calendar.k_factor()));
    RC_ASSERT(day == Step{settings.day});
  });
}

// --- C7 : réglages ------------------------------------------------------------------------------

// Passe dès la porte : calendrier par défaut et accesseurs définitifs, constructeur sans contrôle.
TEST_CASE("C7 T07 - calendrier par defaut et reglages acceptes", "[core][calendrier][C7]") {
  SECTION("C7 par défaut : 4 minutes et 24 jours") {
    const Calendar calendar;
    CHECK(calendar.day_duration() == Step{240'000'000});
    CHECK(calendar.days_per_year() == 24);
  }

  SECTION("C7 les accesseurs rendent les réglages donnés") {
    constexpr std::int64_t large_year = std::int64_t{1} << 62U;  // aucune limite dans le contrat
    for (const std::int64_t day : {std::int64_t{1}, std::int64_t{180'000'000}, max_day}) {
      for (const std::int64_t days :
           {std::int64_t{4}, std::int64_t{364}, std::int64_t{368}, large_year}) {
        CAPTURE(day, days);
        const Calendar calendar{Step{day}, days};
        CHECK(calendar.day_duration() == Step{day});
        CHECK(calendar.days_per_year() == days);
      }
    }
  }
}

TEST_CASE("C7 T07 - reglages refuses", "[core][calendrier][C7]") {
  SECTION("C7 un jour de plus de 86 400 secondes") {
    for (const std::int64_t day : {max_day + 1, max_int}) {
      CAPTURE(day);
      CHECK_THROWS_AS((Calendar{Step{day}, 24}), std::invalid_argument);
    }
  }

  SECTION("C7 un nombre de jours nul, négatif ou non multiple de 4") {
    constexpr std::array<std::int64_t, 10> rejected_values{-4, 0, 1,   2,          3,
                                                   5,  6, 365, min_int, max_int};
    for (const std::int64_t days : rejected_values) {
      CAPTURE(days);
      CHECK_THROWS_AS((Calendar{Step{240'000'000}, days}), std::invalid_argument);
    }
  }
}

// --- C8 : bornes des jours, des saisons et des années -------------------------------------------

namespace {

/// Une ligne de la table J.
struct DateRow {
  std::int64_t instant{};
  std::int64_t day{};
  std::int64_t year{};
  std::int64_t day_of_year{};
  Season season{};
  double fraction{};
};

void check_date(const Calendar& calendar, const DateRow& row) {
  CAPTURE(row.instant, calendar.day_duration(), calendar.days_per_year());
  const Date actual = calendar.date(Instant{row.instant});
  INFO("fraction " << to_text(actual.day_fraction) << ", attendue " << to_text(row.fraction));
  CHECK(actual.day == row.day);
  CHECK(actual.year == row.year);
  CHECK(actual.day_of_year == row.day_of_year);
  CHECK(actual.season == row.season);
  CHECK(actual.day_fraction == row.fraction);
}

}  // namespace

// Passe dès la porte : valeurs de l'en-tête.
TEST_CASE("C8 T07 - valeurs des saisons", "[core][calendrier][C8]") {
  CHECK(static_cast<int>(Season::Spring) == 0);
  CHECK(static_cast<int>(Season::Summer) == 1);
  CHECK(static_cast<int>(Season::Autumn) == 2);
  CHECK(static_cast<int>(Season::Winter) == 3);
  CHECK(std::is_same_v<std::underlying_type_t<Season>, std::uint8_t>);
}

TEST_CASE("C8 T07 - table des dates - calendrier par defaut", "[core][calendrier][C8]") {
  constexpr Season spring = Season::Spring;
  constexpr Season summer = Season::Summer;
  constexpr Season autumn = Season::Autumn;
  constexpr Season winter = Season::Winter;
  constexpr double last = 0x1.ffffffdc35673p-1;  // 239 999 999 / 240 000 000
  constexpr std::array<DateRow, 17> table{{
      {0, 0, 0, 0, spring, 0.0},
      {60'000'000, 0, 0, 0, spring, 0.25},
      {120'000'000, 0, 0, 0, spring, 0.5},
      {180'000'000, 0, 0, 0, spring, 0.75},
      {239'999'999, 0, 0, 0, spring, last},
      {240'000'000, 1, 0, 1, spring, 0.0},
      {1'439'999'999, 5, 0, 5, spring, last},
      {1'440'000'000, 6, 0, 6, summer, 0.0},
      {2'879'999'999, 11, 0, 11, summer, last},
      {2'880'000'000, 12, 0, 12, autumn, 0.0},
      {4'319'999'999, 17, 0, 17, autumn, last},
      {4'320'000'000, 18, 0, 18, winter, 0.0},
      {5'759'999'999, 23, 0, 23, winter, last},
      {5'760'000'000, 24, 1, 0, spring, 0.0},
      {575'999'999'999, 2'399, 99, 23, winter, last},
      {576'000'000'000, 2'400, 100, 0, spring, 0.0},
      {max_int, 38'430'716'820, 1'601'279'867, 12, autumn, 0x1.d36b93853bccfp-3},
  }};
  const Calendar calendar;
  for (const DateRow& row : table) {
    check_date(calendar, row);
  }
}

TEST_CASE("C8 T07 - table des dates - autres calendriers", "[core][calendrier][C8]") {
  SECTION("C8 jour de 3 minutes, année de 364 jours") {
    constexpr double last = 0x1.ffffffd047344p-1;  // 179 999 999 / 180 000 000
    const Calendar calendar{Step{180'000'000}, 364};
    check_date(calendar, {16'379'999'999, 90, 0, 90, Season::Spring, last});
    check_date(calendar, {16'380'000'000, 91, 0, 91, Season::Summer, 0.0});
    check_date(calendar, {65'519'999'999, 363, 0, 363, Season::Winter, last});
    check_date(calendar, {65'520'000'000, 364, 1, 0, Season::Spring, 0.0});
  }

  SECTION("C8 jour de 7 secondes, année de 8 jours") {
    const Calendar calendar{Step{7'000'000}, 8};
    check_date(calendar, {1'234'567'890, 176, 22, 0, Season::Spring, 0x1.77a5478a20fa9p-2});
  }

  SECTION("C8 jour réel, année de 4 jours") {
    const Calendar calendar{Step{86'400'000'000}, 4};
    check_date(calendar, {345'599'999'999, 3, 0, 3, Season::Winter, 0x1.ffffffffe68c6p-1});
    check_date(calendar, {345'600'000'000, 4, 1, 0, Season::Spring, 0.0});
  }

  SECTION("C8 jour d'une microseconde, année de 4 jours") {
    const Calendar calendar{Step{1}, 4};
    check_date(calendar,
                  {max_int, max_int, 2'305'843'009'213'693'951, 3, Season::Winter, 0.0});
  }
}

// --- C9 : dates quelconques ---------------------------------------------------------------------

namespace {

/// Instant quelconque ; une fois sur trois, le premier instant de son jour ; une fois sur trois,
/// le dernier (s'il est représentable).
Instant draw_instant(const Settings& settings) {
  const std::int64_t any_value = *gen_int(0, max_int).as("instant tiré");
  const std::int64_t midnight = any_value - any_value % settings.day;
  const int location = *rc::gen::resize(100, rc::gen::inRange(0, 3)).as("endroit du jour");
  if (location == 0) {
    return Instant{midnight};
  }
  if (location == 1 && midnight <= max_int - (settings.day - 1)) {
    return Instant{midnight + (settings.day - 1)};
  }
  return Instant{any_value};
}

}  // namespace

TEST_CASE("C9 T07 - propriete - dates quelconques", "[core][calendrier][C9]") {
  // Les produits ne sont calculés qu'après avoir vérifié qu'ils ne débordent pas.
  rc::prop("C9 jour, année, jour de l'année et saison sont cohérents avec l'instant", [] {
    const Settings settings = draw_settings();
    const Instant instant = draw_instant(settings);
    const Date date = calendar_from(settings).date(instant);
    const std::int64_t t = instant.microseconds();
    RC_LOG() << "instant " << t << ", jour " << date.day << ", année " << date.year
             << ", jour de l'année " << date.day_of_year << '\n';

    RC_ASSERT(date.day >= 0);
    RC_ASSERT(date.day <= max_int / settings.day);
    RC_ASSERT(date.day * settings.day <= t);
    RC_ASSERT(t - date.day * settings.day < settings.day);

    RC_ASSERT(date.day_of_year >= 0);
    RC_ASSERT(date.day_of_year < settings.year);
    RC_ASSERT(date.year >= 0);
    RC_ASSERT(date.year <= date.day / settings.year);
    RC_ASSERT(date.day_of_year == date.day - date.year * settings.year);

    RC_ASSERT(static_cast<std::int64_t>(date.season) == 4 * date.day_of_year / settings.year);
  });

  rc::prop("C9 fraction du jour = reste / jour, exactement, dans [0, 1)", [] {
    const Settings settings = draw_settings();
    const Instant instant = draw_instant(settings);
    const double fraction = calendar_from(settings).date(instant).day_fraction;
    const double expected = static_cast<double>(instant.microseconds() % settings.day) /
                            static_cast<double>(settings.day);
    RC_LOG() << "fraction " << to_text(fraction) << ", attendue " << to_text(expected) << '\n';
    RC_ASSERT(fraction == expected);
    RC_ASSERT(fraction >= 0.0);
    RC_ASSERT(fraction < 1.0);
  });
}

TEST_CASE("C9 T07 - annee gigantesque sans debordement", "[core][calendrier][C9]") {
  // Année de 2^62 jours d'une microseconde : 4 × jour de l'année dépasserait 2^63.
  constexpr std::int64_t year = std::int64_t{1} << 62U;
  const Calendar calendar{Step{1}, year};
  check_date(calendar, {year - 1, year - 1, 0, year - 1, Season::Winter, 0.0});
  check_date(calendar, {year, year, 1, 0, Season::Spring, 0.0});
  check_date(calendar, {max_int, max_int, 1, year - 1, Season::Winter, 0.0});
}

// --- C10 : début d'un jour ----------------------------------------------------------------------

TEST_CASE("C10 T07 - debut d un jour - calendrier par defaut", "[core][calendrier][C10]") {
  const Calendar calendar;

  SECTION("C10 jours acceptés, jusqu'au dernier") {
    struct Row {
      std::int64_t day;
      std::int64_t instant;
    };
    constexpr std::array<Row, 5> table{{
        {0, 0},
        {6, 1'440'000'000},
        {24, 5'760'000'000},
        {120, 28'800'000'000},
        {38'430'716'820, 9'223'372'036'800'000'000},
    }};
    for (const Row& row : table) {
      CAPTURE(row.day);
      CHECK(calendar.day_start(row.day) == Instant{row.instant});
    }
  }

  SECTION("C10 jours trop lointains") {
    for (const std::int64_t number : {std::int64_t{38'430'716'821}, max_int}) {
      CAPTURE(number);
      CHECK_THROWS_AS(calendar.day_start(number), std::overflow_error);
    }
  }

  SECTION("C10 jours négatifs") {
    for (const std::int64_t number : {std::int64_t{-1}, min_int}) {
      CAPTURE(number);
      CHECK_THROWS_AS(calendar.day_start(number), std::invalid_argument);
    }
  }
}

TEST_CASE("C10 T07 - propriete - debut d un jour", "[core][calendrier][C10]") {
  rc::prop("C10 le jour j commence à minuit ; l'instant précédent est la fin du jour j - 1", [] {
    const Settings settings = draw_settings();
    const Calendar calendar = calendar_from(settings);
    const std::int64_t j = *gen_int(0, max_int / settings.day).as("jour");
    const Instant midnight = calendar.day_start(j);
    RC_ASSERT(midnight.microseconds() == j * settings.day);
    const Date first = calendar.date(midnight);
    RC_ASSERT(first.day == j);
    RC_ASSERT(first.day_fraction == 0.0);
    if (j > 0) {  // aucun instant ne précède le jour 0
      const Date last = calendar.date(Instant{midnight.microseconds() - 1});
      RC_ASSERT(last.day == j - 1);
      RC_ASSERT(last.day_fraction ==
                static_cast<double>(settings.day - 1) / static_cast<double>(settings.day));
    }
  });

  rc::prop("C10 le premier jour dont le début n'est pas représentable est refusé", [] {
    Settings settings = draw_settings();
    if (settings.day == 1) {  // tous les jours d'une microseconde sont représentables
      settings.day = 2;
    }
    const Calendar calendar = calendar_from(settings);
    RC_ASSERT_THROWS_AS(static_cast<void>(calendar.day_start(max_int / settings.day + 1)),
                        std::overflow_error);
  });
}

// --- C11 : les deux facteurs --------------------------------------------------------------------

TEST_CASE("C11 T07 - table des facteurs", "[core][calendrier][C11]") {
  SECTION("C11 facteur K") {
    struct Row {
      std::int64_t day;
      double k;
    };
    constexpr std::array<Row, 5> table{{
        {240'000'000, 360.0},
        {180'000'000, 480.0},
        {86'400'000'000, 1.0},
        {7'000'000, 0x1.81b6db6db6db7p+13},
        {123'456'789, 0x1.5deb855424aa1p+9},
    }};
    for (const Row& row : table) {
      const double k = Calendar{Step{row.day}, 24}.k_factor().value();
      INFO("jour " << row.day << ", K " << to_text(k) << ", attendu " << to_text(row.k));
      CHECK(k == row.k);
    }
    CHECK(Calendar{}.k_factor().value() == 360.0);
  }

  SECTION("C11 facteur annuel") {
    struct Row {
      std::int64_t days;
      double factor;
    };
    constexpr std::array<Row, 5> table{{
        {24, 0x1.e6aaaaaaaaaabp+3},
        {4, 91.25},
        {12, 0x1.e6aaaaaaaaaabp+4},
        {100, 0x1.d333333333333p+1},
        {364, 0x1.00b40b40b40b4p+0},
    }};
    for (const Row& row : table) {
      const double factor = Calendar{Step{240'000'000}, row.days}.annual_factor().value();
      INFO("année de " << row.days << " jours, facteur " << to_text(factor) << ", attendu "
                       << to_text(row.factor));
      CHECK(factor == row.factor);
    }
    CHECK(Calendar{}.annual_factor().value() == 0x1.e6aaaaaaaaaabp+3);
  }
}

TEST_CASE("C11 T07 - propriete - une seule division", "[core][calendrier][C11]") {
  rc::prop("C11 K = 86 400 000 000 / jour, exactement", [] {
    const Settings settings = draw_settings();
    const double k = calendar_from(settings).k_factor().value();
    RC_LOG() << "K " << to_text(k) << '\n';
    RC_ASSERT(k == 86'400'000'000.0 / static_cast<double>(settings.day));
  });

  rc::prop("C11 facteur annuel = 365 / jours par an, exactement", [] {
    const Settings settings = draw_settings();
    const double factor = calendar_from(settings).annual_factor().value();
    RC_LOG() << "facteur " << to_text(factor) << '\n';
    RC_ASSERT(factor == 365.0 / static_cast<double>(settings.year));
  });
}

// Passe dès la porte : constructeur du squelette (sans contrôle), accesseur définitif.
TEST_CASE("C11 T07 - facteur annuel - valeurs acceptees", "[core][calendrier][C11]") {
  for (const double number : {1.0, 365.0 / 24.0, std::numeric_limits<double>::denorm_min(),
                              (std::numeric_limits<double>::max)()}) {
    CAPTURE(number);
    CHECK(AnnualFactor{number}.value() == number);
  }
  constexpr AnnualFactor constant{1.0};
  CHECK(constant.value() == 1.0);
}

TEST_CASE("C11 T07 - facteur annuel - valeurs refusees", "[core][calendrier][C11]") {
  constexpr double positive_infinity = std::numeric_limits<double>::infinity();
  constexpr auto positive_nan = std::bit_cast<double>(std::uint64_t{0x7FF8'0000'0000'0000U});
  constexpr auto negative_nan = std::bit_cast<double>(std::uint64_t{0xFFF8'0000'0000'0000U});
  for (const double number :
       {0.0, -0.0, -1.0, positive_infinity, -positive_infinity, positive_nan, negative_nan}) {
    CAPTURE(number);
    CHECK_THROWS_AS(AnnualFactor{hide_from_compiler(number)}, std::invalid_argument);
  }
}
