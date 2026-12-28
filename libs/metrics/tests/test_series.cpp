// SPDX-License-Identifier: MIT
// Séries en mémoire (tranche T0.10) : fenêtres exactes (C2), conformes à leur définition (C3),
// valeurs particulières (C4), mesures refusées (C5). Valeurs attendues : tables F, V et E de la
// fiche de tranche, section 1, dans la notation de la table F.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/time.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "metrics_helpers.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::metrics::SeriesDefinition;
using alife::metrics::Window;
using alife::metrics::Sample;
using alife::metrics::Registry;
using alife::metrics::Series;

using Texts = std::vector<std::string>;

SeriesDefinition with_period(std::int64_t period) {
  return {.name = "essai", .unit = "1", .description = "essai", .period = Step{period}};
}

}  // namespace

// --- C2 : séries exactes ------------------------------------------------------------------------

TEST_CASE("C2 T10 - table F etape par etape", "[metrics][series][C2]") {
  SECTION("neuf mesures") {
    Series series{with_period(10), 4};
    CHECK(windows_of(series).empty());
    CHECK(last_of(series) == "rien");
    // Mesure les valeurs suivantes de la table, jusqu'à en avoir reçu `nombre`.
    std::size_t received = 0;
    const auto record_until = [&](std::size_t count) {
      for (; received < count; ++received) {
        const double value = table_f_samples[received];
        series.record(Instant{10 * static_cast<std::int64_t>(received)}, value);
        CHECK(last_of(series) == to_text(value) + " a " + std::to_string(10 * received));
      }
    };
    record_until(4);
    CHECK(windows_of(series) == Texts{"[0, 10[ 1 ; 5 ; 5 ; 5", "[10, 20[ 1 ; 3 ; 3 ; 3",
                                       "[20, 30[ 1 ; 8 ; 8 ; 8", "[30, 40[ 1 ; 8 ; 8 ; 8"});
    record_until(5);
    CHECK(windows_of(series) ==
          Texts{"[0, 20[ 2 ; 8 ; 3 ; 5", "[20, 40[ 2 ; 16 ; 8 ; 8", "[40, 60[ 1 ; 1 ; 1 ; 1"});
    record_until(8);
    CHECK(windows_of(series) == Texts{"[0, 20[ 2 ; 8 ; 3 ; 5", "[20, 40[ 2 ; 16 ; 8 ; 8",
                                       "[40, 60[ 2 ; 10 ; 1 ; 9", "[60, 80[ 2 ; 9 ; 2 ; 7"});
    record_until(9);
    CHECK(windows_of(series) ==
          Texts{"[0, 40[ 4 ; 24 ; 3 ; 8", "[40, 80[ 4 ; 19 ; 1 ; 9", "[80, 120[ 1 ; 4 ; 4 ; 4"});
    REQUIRE(series.windows().size() == 3);
    CHECK(series.windows()[0].mean() == 6.0);
    CHECK(series.windows()[1].mean() == 4.75);
    CHECK(series.windows()[2].mean() == 4.0);
  }
  SECTION("mesures manquantes et double fusion") {
    Series series{with_period(10), 3};
    series.record(Instant{30}, 2.0);
    series.record(Instant{50}, 6.0);
    series.record(Instant{60}, -4.0);
    CHECK(windows_of(series) ==
          Texts{"[30, 40[ 1 ; 2 ; 2 ; 2", "[50, 60[ 1 ; 6 ; 6 ; 6", "[60, 70[ 1 ; -4 ; -4 ; -4"});
    series.record(Instant{200}, 10.0);
    CHECK(windows_of(series) == Texts{"[0, 40[ 1 ; 2 ; 2 ; 2", "[40, 80[ 2 ; 2 ; -4 ; 6",
                                       "[200, 240[ 1 ; 10 ; 10 ; 10"});
  }
  SECTION("bornes du temps") {
    constexpr std::int64_t last_instant = (std::numeric_limits<std::int64_t>::max)();
    Series short_series{with_period(1), 1};
    short_series.record(Instant{0}, 1.0);
    short_series.record(Instant{last_instant}, 3.0);
    CHECK(windows_of(short_series) == Texts{"[0, 9223372036854775807[ 2 ; 4 ; 1 ; 3"});

    constexpr std::int64_t half = std::int64_t{1} << 62U;
    Series huge{with_period(half), 2};
    huge.record(Instant{0}, 1.0);
    huge.record(Instant{half}, 3.0);
    CHECK(windows_of(huge) ==
          Texts{"[0, 4611686018427387904[ 1 ; 1 ; 1 ; 1",
                 "[4611686018427387904, 9223372036854775807[ 1 ; 3 ; 3 ; 3"});
  }
}

TEST_CASE("C2 T10 - reglage par defaut et ordre des additions", "[metrics][series][C2]") {
  SECTION("4096 fenetres par serie si rien n est demande") {
    Registry registry;
    Series& series = registry.add_series(with_period(1));
    for (std::int64_t instant = 0; instant < 4096; ++instant) {
      series.record(Instant{instant}, 1.0);
    }
    CHECK(series.windows().size() == 4096);
    series.record(Instant{4096}, 1.0);
    CHECK(series.windows().size() == 2049);
  }
  SECTION("une fusion additionne la somme de gauche et celle de droite") {
    // Sommes exactes, à la suite, ou deux par deux : les trois derniers chiffres diffèrent.
    Series series{with_period(1), 2};
    std::int64_t instant = 0;
    for (const double value : {0.1, 0.3, 0.7, 0.6, 1.0}) {
      series.record(Instant{instant++}, value);
    }
    CHECK(windows_of(series) ==
          Texts{"[0, 4[ 4 ; 1.6999999999999997 ; 0.1 ; 0.7", "[4, 8[ 1 ; 1 ; 1 ; 1"});
  }
}

// --- C3 : fenêtres conformes à leur définition --------------------------------------------------

namespace {

/// Définition des fenêtres (Serie::fenetres), appliquée à la liste complète des mesures : la plus
/// petite durée période × 2^k qui donne au plus C fenêtres non vides.
std::vector<Window> compute_directly(const std::vector<Sample>& samples, std::int64_t period,
                                   std::size_t max_windows) {
  for (std::int64_t duration = period;; duration *= 2) {
    std::vector<Window> windows;
    for (const Sample& sample : samples) {
      const std::int64_t start = sample.instant.microseconds() / duration * duration;
      if (windows.empty() || windows.back().start != Instant{start}) {
        windows.push_back({.start = Instant{start},
                            .end = Instant{start + duration},
                            .minimum = sample.value,
                            .maximum = sample.value});
      }
      Window& window = windows.back();
      ++window.count;
      window.sum += sample.value;
      window.minimum = (std::min)(window.minimum, sample.value);
      window.maximum = (std::max)(window.maximum, sample.value);
    }
    if (windows.size() <= max_windows) {
      return windows;
    }
  }
}

/// Périodes jusqu'à la mesure suivante : une le plus souvent, sinon 2, 12 ou 40.
rc::Gen<std::int64_t> gen_gap() {
  return rc::gen::resize(100, rc::gen::map(rc::gen::inRange(0, 24), [](int choice) {
                           constexpr std::array<std::int64_t, 4> differences{1, 2, 12, 40};
                           return choice < 4 ? differences[static_cast<std::size_t>(choice)] : 1;
                         }));
}

}  // namespace

TEST_CASE("C3 T10 - propriete - fenetres du calcul direct", "[metrics][series][C3]") {
  rc::prop("C3 après chaque mesure, les fenêtres sont celles du calcul sur la liste complète", [] {
    const auto max_windows =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(1, 10)).as("C, nombre de fenêtres");
    const auto period = *rc::gen::resize(100, rc::gen::inRange<std::int64_t>(1, 6)).as("période");
    const auto first =
        *rc::gen::resize(100, rc::gen::inRange<std::int64_t>(0, 21)).as("rang de la première");
    const auto count =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 81)).as("nombre de mesures");
    const auto differences =
        *rc::gen::container<std::vector<std::int64_t>>(count, gen_gap()).as("écarts");
    const auto values = *rc::gen::container<std::vector<int>>(
                              count, rc::gen::resize(100, rc::gen::inRange(-1000, 1001)))
                              .as("valeurs");

    Series series{with_period(period), max_windows};
    std::vector<Sample> samples;
    std::int64_t index = first;
    RC_ASSERT(series.windows().empty());
    for (std::size_t number = 0; number < count; ++number) {
      samples.push_back({Instant{index * period}, static_cast<double>(values[number])});
      index += differences[number];
      series.record(samples.back().instant, samples.back().value);

      Texts expected_values;
      for (const Window& window : compute_directly(samples, period, max_windows)) {
        expected_values.push_back(to_text(window));
      }
      RC_ASSERT(windows_of(series) == expected_values);
    }
  });
}

// --- C4 : valeurs particulières -----------------------------------------------------------------

namespace {

/// « somme ; moyenne ; minimum ; maximum », dans l'ordre des colonnes de la table V.
std::string digest(const Window& window) {
  return to_text(window.sum) + " ; " + to_text(window.mean()) + " ; " + to_text(window.minimum) +
         " ; " + to_text(window.maximum);
}

/// Mesure finie dont le double dépasse le plus grand nombre possible.
constexpr double gigantic = 1.7e308;

}  // namespace

TEST_CASE("C4 T10 - table V", "[metrics][series][C4]") {
  struct Row {
    std::vector<double> samples;
    std::string expected;  ///< voir resume
  };
  const std::string all_nan = "nan ; nan ; nan ; nan";
  const std::string all_zero = "0 ; 0 ; 0 ; 0";  // -0 s'écrirait « -0 »
  const std::vector<Row> table{
      {{2.0, positive_nan, 4.0}, all_nan},
      {{negative_nan(), 4.0}, all_nan},
      {{4.0, positive_nan}, all_nan},
      {{2.0, infinity}, "inf ; inf ; 2 ; inf"},
      {{-infinity, infinity}, "nan ; nan ; -inf ; inf"},
      {{-0.0}, all_zero},
      {{-0.0, 0.0}, all_zero},
      {{0.0, -0.0}, all_zero},
      {{0.1, 0.1, 0.1}, to_text(0.1 + 0.1 + 0.1) + " ; 0.1 ; 0.1 ; 0.1"},
      // La somme déborde : la moyenne est la borne du même côté.
      {{gigantic, gigantic}, "inf ; 1.7e+308 ; 1.7e+308 ; 1.7e+308"},
      {{-gigantic, -gigantic}, "-inf ; -1.7e+308 ; -1.7e+308 ; -1.7e+308"},
  };
  for (const Row& row : table) {
    Series series{with_period(1), 1};
    std::int64_t instant = 0;
    for (const double value : row.samples) {
      INFO("mesure a " << instant << " : " << to_text(value));
      REQUIRE(error_from([&] { series.record(Instant{instant}, value); }) == Error::None);
      // La dernière mesure, telle que reçue ; -0 y est aussi devenu 0.
      const std::string received = value == 0.0 ? "0" : to_text(value);
      CHECK(last_of(series) == received + " a " + std::to_string(instant));
      ++instant;
    }
    REQUIRE(series.windows().size() == 1);
    CHECK(digest(series.windows().front()) == row.expected);
  }

  // Débordements opposés : deux sommes infinies de signes contraires, réunies par une fusion.
  Series series{with_period(1), 2};
  std::int64_t instant = 0;
  for (const double value : {gigantic, gigantic, -gigantic, -gigantic}) {
    series.record(Instant{instant++}, value);
  }
  CHECK(windows_of(series) ==
        Texts{"[0, 2[ 2 ; inf ; 1.7e+308 ; 1.7e+308", "[2, 4[ 2 ; -inf ; -1.7e+308 ; -1.7e+308"});
  series.record(Instant{4}, 0.0);
  CHECK(windows_of(series) ==
        Texts{"[0, 4[ 4 ; nan ; -1.7e+308 ; 1.7e+308", "[4, 8[ 1 ; 0 ; 0 ; 0"});
  CHECK(digest(series.windows().front()) == "nan ; nan ; -1.7e+308 ; 1.7e+308");
}

TEST_CASE("C4 T10 - NaN limite a sa fenetre jusqu a la fusion", "[metrics][series][C4]") {
  Series series{with_period(1), 2};
  series.record(Instant{0}, 1.0);
  series.record(Instant{1}, positive_nan);
  CHECK(windows_of(series) == Texts{"[0, 1[ 1 ; 1 ; 1 ; 1", "[1, 2[ 1 ; nan ; nan ; nan"});
  series.record(Instant{2}, 3.0);
  CHECK(windows_of(series) == Texts{"[0, 2[ 2 ; nan ; nan ; nan", "[2, 4[ 1 ; 3 ; 3 ; 3"});

  // NaN dans la fenêtre de gauche, cette fois : une fusion ne le perd pas non plus.
  Series other{with_period(1), 2};
  other.record(Instant{0}, positive_nan);
  other.record(Instant{1}, 1.0);
  CHECK(windows_of(other) == Texts{"[0, 1[ 1 ; nan ; nan ; nan", "[1, 2[ 1 ; 1 ; 1 ; 1"});
  other.record(Instant{2}, 3.0);
  CHECK(windows_of(other) == Texts{"[0, 2[ 2 ; nan ; nan ; nan", "[2, 4[ 1 ; 3 ; 3 ; 3"});
}

// --- C5 : mesures refusées ----------------------------------------------------------------------

TEST_CASE("C5 T10 - mesures refusees sans rien changer", "[metrics][series][C5]") {
  Series series{with_period(10), 4};
  const auto record = [&](std::int64_t instant) {
    return error_from([&] { series.record(Instant{instant}, 99.0); });
  };
  CHECK(record(5) == Error::InvalidArgument);
  CHECK(windows_of(series).empty());
  CHECK(last_of(series) == "rien");

  series.record(Instant{20}, 7.0);
  for (const std::int64_t rejected : {0, 10, 20, 25, 31}) {  // en retard, en double, hors période
    INFO("instant " << rejected);
    CHECK(record(rejected) == Error::InvalidArgument);
    CHECK(windows_of(series) == Texts{"[20, 30[ 1 ; 7 ; 7 ; 7"});
    CHECK(last_of(series) == "7 a 20");
  }
  series.record(Instant{30}, 8.0);
  CHECK(windows_of(series) == Texts{"[20, 30[ 1 ; 7 ; 7 ; 7", "[30, 40[ 1 ; 8 ; 8 ; 8"});
  CHECK(last_of(series) == "8 a 30");

  // Fenêtres pleines : une mesure refusée ne doit ni les fusionner, ni préparer une fusion. Les
  // valeurs sont celles de la table F (1), qui reprend ensuite.
  Series full{with_period(10), 4};
  for (std::size_t index = 0; index < 4; ++index) {
    full.record(Instant{10 * static_cast<std::int64_t>(index)}, table_f_samples[index]);
  }
  const Texts four = windows_of(full);
  CHECK(four.size() == 4);
  for (const std::int64_t rejected : {0, 5, 20, 30, 45, 1005}) {
    INFO("instant " << rejected);
    CHECK(error_from([&] { full.record(Instant{rejected}, 99.0); }) == Error::InvalidArgument);
    CHECK(windows_of(full) == four);
    CHECK(last_of(full) == "8 a 30");
  }
  full.record(Instant{40}, table_f_samples[4]);
  CHECK(windows_of(full) ==
        Texts{"[0, 20[ 2 ; 8 ; 3 ; 5", "[20, 40[ 2 ; 16 ; 8 ; 8", "[40, 60[ 1 ; 1 ; 1 ; 1"});
}
