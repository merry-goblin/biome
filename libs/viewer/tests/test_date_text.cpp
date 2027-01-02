// SPDX-License-Identifier: MIT
// Les deux lignes du panneau qui disent où en est le monde (tranche T1.3, C11) : date du
// calendrier (table D) et temps écoulé.

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/calendar.hpp"
#include "alife/core/time.hpp"
#include "alife/viewer/date_text.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests, comme dans
// viewer_helpers.hpp.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace {

using alife::core::Calendar;
using alife::core::Instant;
using alife::core::Step;
using alife::viewer::date_text;
using alife::viewer::elapsed_text;

constexpr std::int64_t last_instant = std::numeric_limits<std::int64_t>::max();

/// Dates en microsecondes, calendrier par défaut : jour de 240 s.
std::string usual(std::int64_t now, std::int64_t start = 0) {
  return date_text(Instant{now}, Instant{start}, Calendar{});
}

/// Un nombre de deux chiffres à cette place d'un texte ; -1 si ce n'en est pas un.
std::int64_t two_digits(const std::string& text, std::size_t place) {
  const std::string digits = text.substr(place, 2);
  if (digits.size() != 2 || digits.find_first_not_of("0123456789") != std::string::npos) {
    return -1;
  }
  return std::stoll(digits);
}

}  // namespace

TEST_CASE("C11 T1.3 - table D", "[viewer][date_text][C11]") {
  CHECK(usual(0) == "Jour 0, 00 h 00");
  CHECK(usual(12'000'000, 60'000'000) == "Jour 0, 07 h 12");
  CHECK(usual(180'000'000, 60'000'000) == "Jour 1, 00 h 00");
  CHECK(usual(239'999'999) == "Jour 0, 23 h 59");
  CHECK(usual(166'666) == "Jour 0, 00 h 00");
  CHECK(usual(166'667) == "Jour 0, 00 h 01");
  CHECK(usual(0, 1'440'000'000) == "Jour 6, 00 h 00");
  CHECK(usual(28'800'000'000) == "Jour 120, 00 h 00");
  // Pas d'année, ni de séparateur de milliers.
  CHECK(usual(24 * 240'000'000LL) == "Jour 24, 00 h 00");
  CHECK(usual(1'234'567 * 240'000'000LL) == "Jour 1234567, 00 h 00");
}

TEST_CASE("C11 T1.3 - un autre calendrier", "[viewer][date_text][C11]") {
  // Un jour aussi long qu'un vrai : les heures sont de vraies heures.
  const Calendar real{Step{86'400'000'000}, 8};
  CHECK(date_text(Instant{3'661'000'000}, Instant{}, real) == "Jour 0, 01 h 01");
  CHECK(date_text(Instant{86'399'999'999}, Instant{1}, real) == "Jour 1, 00 h 00");
  CHECK(date_text(Instant{86'399'999'999}, Instant{}, real) == "Jour 0, 23 h 59");
  // Un jour de 7 us : 3 / 7 de jour font 617 minutes et quelque, 1 / 7 en fait 205.
  const Calendar tiny{Step{7}, 4};
  CHECK(date_text(Instant{3}, Instant{}, tiny) == "Jour 0, 10 h 17");
  CHECK(date_text(Instant{2}, Instant{6}, tiny) == "Jour 1, 03 h 25");
}

TEST_CASE("C11 T1.3 - dernier instant et debordement", "[viewer][date_text][C11]") {
  // 2^63 - 1 us font 38 430 716 820 jours de 240 s, et 328 minutes.
  const std::string expected = "Jour 38430716820, 05 h 28";
  CHECK(usual(last_instant) == expected);
  CHECK(usual(0, last_instant) == expected);
  CHECK(usual(last_instant - 5, 5) == expected);
  CHECK_THROWS_AS(usual(last_instant, 1), std::overflow_error);
  CHECK_THROWS_AS(usual(1, last_instant), std::overflow_error);
  CHECK_THROWS_AS(usual(last_instant, last_instant), std::overflow_error);
}

TEST_CASE("C11 T1.3 - temps ecoule", "[viewer][date_text][C11]") {
  const auto elapsed = [](std::int64_t now) { return elapsed_text(Instant{now}); };
  CHECK(elapsed(0) == "Temps : 0,00 s");
  CHECK(elapsed(9'999) == "Temps : 0,00 s");
  CHECK(elapsed(10'000) == "Temps : 0,01 s");
  CHECK(elapsed(19'999) == "Temps : 0,01 s");
  CHECK(elapsed(50'000) == "Temps : 0,05 s");
  CHECK(elapsed(999'999) == "Temps : 0,99 s");
  CHECK(elapsed(1'000'000) == "Temps : 1,00 s");
  CHECK(elapsed(12'000'000) == "Temps : 12,00 s");
  CHECK(elapsed(100'340'000) == "Temps : 100,34 s");
  CHECK(elapsed(10'000'000'000) == "Temps : 10000,00 s");
  CHECK(elapsed(last_instant) == "Temps : 9223372036854,77 s");
}

TEST_CASE("C11 T1.3 - vingt cinq caracteres au plus", "[viewer][date_text][C11]") {
  // Le dernier instant des bornes du contrat : le texte le plus long. Un octet par caractère.
  constexpr std::int64_t day = 24'000'000;  // jour de 24 s, pour que 10^10 jours tiennent
  const std::string date =
      date_text(Instant{10'000'000'000 * day - 1}, Instant{}, Calendar{Step{day}, 24});
  CHECK(date == "Jour 9999999999, 23 h 59");
  CHECK(date.size() <= 25);
  const std::string elapsed = elapsed_text(Instant{1'000'000'000'000'000'000 - 1});
  CHECK(elapsed == "Temps : 999999999999,99 s");
  CHECK(elapsed.size() <= 25);
}

TEST_CASE("C11 T1.3 - jour du calendrier et heure arrondie vers le bas",
          "[viewer][date_text][C11][property]") {
  rc::prop("même jour que Calendar::date, minute entière déjà passée", [] {
    // Un calendrier sur deux est celui par défaut. Des instants de toute taille, sans débordement.
    const auto instants = rc::gen::resize(
        rc::kNominalSize, rc::gen::oneOf(rc::gen::inRange<std::int64_t>(0, 2'000'000'000),
                                         rc::gen::inRange<std::int64_t>(0, last_instant / 2)));
    const std::int64_t now = *instants;
    const std::int64_t start = *instants;
    const std::int64_t day_duration = *rc::gen::resize(
        rc::kNominalSize, rc::gen::oneOf(rc::gen::just(std::int64_t{240'000'000}),
                                         rc::gen::inRange<std::int64_t>(1, 86'400'000'001)));
    const Calendar calendar{Step{day_duration}, 24};
    const std::string text = date_text(Instant{now}, Instant{start}, calendar);

    const std::int64_t day = calendar.date(Instant{start + now}).day;
    const std::string beginning = "Jour " + std::to_string(day) + ", ";
    RC_ASSERT(text.size() == beginning.size() + 7);
    RC_ASSERT(text.substr(0, beginning.size()) == beginning);
    RC_ASSERT(text.substr(beginning.size() + 2, 3) == " h ");
    const std::int64_t hours = two_digits(text, beginning.size());
    const std::int64_t minutes = two_digits(text, beginning.size() + 5);
    RC_ASSERT(hours >= 0);
    RC_ASSERT(hours < 24);
    RC_ASSERT(minutes >= 0);
    RC_ASSERT(minutes < 60);
    // minute / 1440 <= fraction du jour < (minute + 1) / 1440, sans division.
    const std::int64_t minute = hours * 60 + minutes;
    const std::int64_t since_midnight = start + now - calendar.day_start(day).microseconds();
    RC_ASSERT(minute * day_duration <= since_midnight * 1440);
    RC_ASSERT(since_midnight * 1440 < (minute + 1) * day_duration);
  });
}
