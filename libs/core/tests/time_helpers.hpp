// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests du temps et du calendrier (tranche T0.7) : bornes, affichage par Catch2,
// générateurs RapidCheck du domaine de la fiche (section 1, « Invariants »).
//
// Aucun <random> ni horloge : RapidCheck tire avec la graine fixe du projet (RC_PARAMS, posée par
// alife_add_brick).

#include <bit>
#include <cstdint>
#include <limits>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/calendar.hpp"
#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "test_helpers.hpp"

namespace alife::core::tests {

/// 2^63 - 1 : dernier instant, plus grand pas.
inline constexpr std::int64_t max_int = (std::numeric_limits<std::int64_t>::max)();

/// -2^63.
inline constexpr std::int64_t min_int = (std::numeric_limits<std::int64_t>::min)();

/// Jour le plus long : 86 400 s, en microsecondes.
inline constexpr std::int64_t max_day = 86'400'000'000;

// --- Domaines (fiche, section 1, « Invariants ») ------------------------------------------------

/// Entier de `minimum` à `maximum` (0 <= minimum <= maximum) : chaque borne une fois sur douze
/// environ ; sinon minimum + un nombre d'au plus L bits, L tiré de 1 au nombre de bits de
/// l'intervalle (petites valeurs aussi bien que grandes).
inline rc::Gen<std::int64_t> gen_int(std::int64_t minimum, std::int64_t maximum) {
  const auto extent = static_cast<std::uint64_t>(maximum - minimum);
  const int bits = extent == 0U ? 1 : static_cast<int>(std::bit_width(extent));
  return rc::gen::resize(100,
                         rc::gen::apply(
                             [=](int choice, int width, std::uint64_t raw) -> std::int64_t {
                               if (choice == 0) {
                                 return minimum;
                               }
                               if (choice == 1) {
                                 return maximum;
                               }
                               const std::uint64_t count =
                                   raw & (~std::uint64_t{0} >> static_cast<unsigned>(64 - width));
                               return minimum + static_cast<std::int64_t>(count % (extent + 1U));
                             },
                             rc::gen::inRange(0, 12), rc::gen::inRange(1, bits + 1),
                             rc::gen::arbitrary<std::uint64_t>()));
}

/// Réglages d'un calendrier, en nombres.
struct Settings {
  std::int64_t day{};   ///< durée d'un jour, en microsecondes
  std::int64_t year{};  ///< nombre de jours par an
};

inline Calendar calendar_from(const Settings& r) {
  return Calendar{Step{r.day}, r.year};
}

/// Calendrier du domaine : jour de 1 à 86 400 000 000 microsecondes, année de 4 à 1 000 jours,
/// multiple de 4.
inline Settings draw_settings() {
  Settings r;
  r.day = *gen_int(1, max_day).as("microsecondes par jour");
  r.year = 4 * *gen_int(1, 250).as("jours par saison");
  return r;
}

}  // namespace alife::core::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::core::Instant> {
  static std::string convert(const alife::core::Instant& instant) {
    return "Instant{" + std::to_string(instant.microseconds()) + "}";
  }
};

template <>
struct StringMaker<alife::core::Step> {
  static std::string convert(const alife::core::Step& step) {
    return "Step{" + std::to_string(step.microseconds()) + "}";
  }
};

template <>
struct StringMaker<alife::core::StepNumber> {
  static std::string convert(const alife::core::StepNumber& number) {
    return "StepNumber{" + std::to_string(number.value) + "}";
  }
};

template <>
struct StringMaker<alife::core::Season> {
  static std::string convert(alife::core::Season season) {
    switch (season) {
      case alife::core::Season::Spring:
        return "printemps";
      case alife::core::Season::Summer:
        return "ete";
      case alife::core::Season::Autumn:
        return "automne";
      case alife::core::Season::Winter:
        return "hiver";
    }
    return "saison inconnue";
  }
};

}  // namespace Catch
