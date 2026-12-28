// SPDX-License-Identifier: MIT
// Juger un critère (tranche T0.12, C6) : table J, puis séries au hasard, où les fenêtres doivent
// dire ce que dirait chaque mesure. Bilan de plusieurs graines (C8).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/series.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/world/particles.hpp"
#include "scenario_helpers.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::command::JournalEntry;
using alife::command::RemoveParticle;
using alife::metrics::Sample;
using alife::metrics::Series;
using alife::metrics::Window;
using alife::scenario::Condition;
using alife::scenario::Criterion;
using alife::scenario::evaluate;
using alife::scenario::Finding;
using alife::scenario::Scenario;
using alife::scenario::SeedResult;
using alife::scenario::summarize;
using alife::scenario::Summary;
using alife::world::Rejection;

constexpr double infinity = std::numeric_limits<double>::infinity();
constexpr double quiet_nan = std::numeric_limits<double>::quiet_NaN();
constexpr double smallest_value = std::numeric_limits<double>::denorm_min();

// --- Table J ------------------------------------------------------------------------------------

/// Fenêtre de deux mesures, dans la notation de la table J : « début : minimum, maximum ».
Window window(std::int64_t start, double minimum, double maximum) {
  return {Instant{start}, Instant{start + 10}, 2, minimum + maximum, minimum, maximum};
}

Criterion at_least(double value) {
  return {.condition = Condition::AtLeast, .value = value};
}

Criterion at_most(double value) {
  return {.condition = Condition::AtMost, .value = value};
}

Criterion equal_to(double value, double tolerance) {
  return {.condition = Condition::EqualTo, .value = value, .relative_tolerance = tolerance};
}

/// « réussi ou échoué, pire valeur, date », comme dans la table J.
std::string finding_text(const Finding& finding) {
  return std::string{finding.passed ? "reussi, " : "echoue, "} +
         (finding.worst ? to_text(finding.worst->value) + ", " +
                              to_text(finding.worst->instant.microseconds())
                        : "aucune");
}

struct RowJ {
  Criterion criterion{};
  std::vector<Window> windows{};
  std::string expected{};
};

std::vector<RowJ> table_j() {
  return {
      {at_least(3), {window(0, 3, 9), window(10, 4, 5)}, "reussi, 3, 0"},
      {at_least(3), {window(0, 4, 9), window(10, 2, 5), window(20, 2, 3)}, "echoue, 2, 10"},
      {at_most(9), {window(0, 3, 9), window(10, 4, 5)}, "reussi, 9, 0"},
      {at_most(8), {window(0, 3, 7), window(10, 4, 9)}, "echoue, 9, 10"},
      {equal_to(100, 0.25), {window(0, 75, 125)}, "reussi, 75, 0"},
      {equal_to(100, 0.25), {window(0, 100, 100), window(10, 74, 125)}, "echoue, 74, 10"},
      {equal_to(100, 0.25), {window(0, 90, 126)}, "echoue, 126, 0"},
      {equal_to(-100, 0.25), {window(0, -125, -75)}, "reussi, -125, 0"},
      {equal_to(0, 1), {window(0, 0, 0)}, "reussi, 0, 0"},
      {equal_to(0, 1), {window(0, 0, smallest_value)}, "echoue, 5e-324, 0"},
      {at_least(3),
       {window(0, 1, 9), window(10, quiet_nan, quiet_nan), window(20, 0, 5)},
       "echoue, nan, 10"},
      {at_most(3), {window(0, quiet_nan, quiet_nan)}, "echoue, nan, 0"},
      {equal_to(3, 1), {window(0, quiet_nan, quiet_nan)}, "echoue, nan, 0"},
      {at_least(3), {window(0, 5, infinity)}, "reussi, 5, 0"},
      {at_most(3), {window(0, 3, infinity)}, "echoue, inf, 0"},
      {equal_to(3, 1), {window(0, 3, infinity)}, "echoue, inf, 0"},
      {at_least(3), {}, "echoue, aucune"},
      {at_most(3), {}, "echoue, aucune"},
      {equal_to(3, 1), {}, "echoue, aucune"},
      // Hors de la fiche. Sans tolérance, le nombre voisin échoue ; la valeur, elle, réussit.
      {equal_to(0.1, 0), {window(0, 0.1, 0.1)}, "reussi, 0.1, 0"},
      {equal_to(0.1, 0), {window(0, 0.1, 0.10000000000000002)}, "echoue, 0.10000000000000002, 0"},
      // Un NaN reste le pire, même suivi de l'infini ; de deux NaN, le premier.
      {at_most(3),
       {window(0, quiet_nan, quiet_nan), window(10, 1, infinity), window(20, quiet_nan, quiet_nan)},
       "echoue, nan, 0"},
  };
}

}  // namespace

TEST_CASE("C6 T12 - table J", "[scenario][evaluation][C6]") {
  for (const RowJ& row : table_j()) {
    std::string windows;
    for (const Window& item : row.windows) {
      windows += to_text(item.start.microseconds()) + " : " + to_text(item.minimum) + ", " +
                 to_text(item.maximum) + " ; ";
    }
    INFO(to_text(row.criterion) << " ; fenetres " << windows);
    CHECK(finding_text(evaluate(row.criterion, row.windows)) == row.expected);
  }
}

// --- Séries au hasard ---------------------------------------------------------------------------

namespace {

/// À quel point une mesure est défavorable : plus ce nombre est grand, pire elle est ; un NaN l'est
/// plus que tout.
double severity(const Criterion& criterion, double x) {
  if (std::isnan(x)) {
    return quiet_nan;
  }
  switch (criterion.condition) {
    case Condition::AtLeast:
      return -x;
    case Condition::AtMost:
      return x;
    case Condition::EqualTo:
      break;
  }
  return std::abs(x - criterion.value);
}

/// La définition d'un critère, mesure par mesure (scenario.hpp, Condition).
bool is_satisfied(const Criterion& criterion, double x) {
  switch (criterion.condition) {
    case Condition::AtLeast:
      return x >= criterion.value;
    case Condition::AtMost:
      return x <= criterion.value;
    case Condition::EqualTo:
      break;
  }
  return std::abs(x - criterion.value) <= criterion.relative_tolerance * std::abs(criterion.value);
}

}  // namespace

TEST_CASE("C6 T12 - fenetres jugees comme chaque mesure", "[scenario][evaluation][C6]") {
  rc::prop("même verdict et même pire valeur, quel que soit le nombre de fenêtres", [] {
    // Peu de valeurs différentes : les égalités, les bornes et les extrêmes reviennent souvent.
    const auto value = rc::gen::weightedOneOf<double>(
        {{8, rc::gen::element(-4.0, -3.0, -0.5, 0.0, 0.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0)},
         {1, rc::gen::element(infinity, -infinity, quiet_nan)}});
    const auto criterion = *rc::gen::apply(
        [](Condition condition, double threshold, double tolerance) {
          return Criterion{.condition = condition,
                           .value = threshold,
                           .relative_tolerance = condition == Condition::EqualTo ? tolerance : 0.0};
        },
        rc::gen::element(Condition::AtLeast, Condition::AtMost, Condition::EqualTo),
        rc::gen::element(-3.0, 0.0, 1.0, 3.0, 4.0), rc::gen::element(0.0, 0.5, 1.0));
    const auto max_windows = *rc::gen::resize(100, rc::gen::inRange<std::size_t>(1, 9));
    const auto count = *rc::gen::resize(100, rc::gen::inRange<std::size_t>(1, 40));
    const auto samples = *rc::gen::container<std::vector<double>>(count, value);

    Series series{{.name = "essai", .unit = "1", .description = "essai", .period = Step{10}},
                  max_windows};
    std::int64_t instant = 0;
    bool all = true;
    double worst = -infinity;
    for (const double x : samples) {
      series.record(Instant{instant}, x);
      instant += 10;
      all = all && is_satisfied(criterion, x);
      worst = std::isnan(worst) || std::isnan(x) ? quiet_nan
                                                 : (std::max)(worst, severity(criterion, x));
    }
    const Finding finding = evaluate(criterion, series.windows());
    RC_LOG() << to_text(criterion) << ", " << max_windows << " fenetres au plus ; "
             << finding_text(finding) << '\n';
    RC_ASSERT(finding.passed == all);
    RC_ASSERT(finding.worst.has_value());
    RC_ASSERT(to_text(severity(criterion, finding.worst->value)) == to_text(worst));
    // Datée du début d'une fenêtre, dont elle est le minimum ou le maximum.
    const auto windows = series.windows();
    RC_ASSERT(std::any_of(windows.begin(), windows.end(), [&](const Window& item) {
      return item.start == finding.worst->instant &&
             (to_text(item.minimum) == to_text(finding.worst->value) ||
              to_text(item.maximum) == to_text(finding.worst->value));
    }));
  });
}

// --- C8 : bilan ---------------------------------------------------------------------------------

namespace {

/// Un scénario réduit à ses critères, connus par leurs seules proportions.
Scenario scenario_with(const std::vector<double>& proportions) {
  Scenario scenario{.name = "bilan", .setup = {.space = Space{{8.0F, 8.0F}, Topology::Torus}}};
  for (const double proportion : proportions) {
    scenario.criteria.push_back({.min_seed_fraction = proportion});
  }
  return scenario;
}

/// Résultats de `total` graines, dont les premières remplissent chaque critère : `passed_counts[c]`
/// pour le critère c.
std::vector<SeedResult> results_with(std::size_t total,
                                     const std::vector<std::size_t>& passed_counts) {
  std::vector<SeedResult> results(total);
  for (std::size_t index = 0; index < total; ++index) {
    results[index].seed = index;
    for (const std::size_t count : passed_counts) {
      results[index].findings.push_back({index < count, Sample{Instant{0}, 1.0}});
    }
  }
  return results;
}

/// « reussi : 19 oui, 3 non » : le verdict, puis chaque critère.
std::string summary_text(const Summary& summary) {
  std::string plain_text = summary.passed ? "reussi :" : "echoue :";
  for (const auto& criterion : summary.criteria) {
    plain_text += " " + to_text(criterion.passed_seeds) + (criterion.passed ? " oui" : " non");
  }
  return plain_text;
}

}  // namespace

TEST_CASE("C8 T12 - proportion de graines", "[scenario][summary][C8]") {
  const auto summary = [](const std::vector<double>& proportions, std::size_t total,
                          const std::vector<std::size_t>& passed_counts) {
    return summary_text(summarize(scenario_with(proportions), results_with(total, passed_counts)));
  };
  CHECK(summary({0.95}, 20, {19}) == "reussi : 19 oui");
  CHECK(summary({0.95}, 20, {18}) == "echoue : 18 non");
  CHECK(summary({0.07}, 100, {7}) == "reussi : 7 oui");
  CHECK(summary({0.07}, 100, {6}) == "echoue : 6 non");
  CHECK(summary({0.66}, 3, {2}) == "reussi : 2 oui");
  CHECK(summary({0.67}, 3, {2}) == "echoue : 2 non");
  CHECK(summary({1.0}, 3, {3}) == "reussi : 3 oui");
  CHECK(summary({1.0}, 3, {2}) == "echoue : 2 non");
  // Plusieurs critères : un seul en échec suffit, où qu'il soit.
  CHECK(summary({0.5, 1.0, 0.5}, 4, {2, 4, 3}) == "reussi : 2 oui 4 oui 3 oui");
  CHECK(summary({0.5, 1.0, 0.5}, 4, {1, 4, 3}) == "echoue : 1 non 4 oui 3 oui");
  CHECK(summary({0.5, 1.0, 0.5}, 4, {2, 4, 1}) == "echoue : 2 oui 4 oui 1 non");
}

TEST_CASE("C8 T12 - un refus fait echouer", "[scenario][summary][C8]") {
  const Scenario scenario = scenario_with({0.5, 1.0});
  std::vector<SeedResult> results = results_with(5, {4, 5});
  REQUIRE(summary_text(summarize(scenario, results)) == "reussi : 4 oui 5 oui");
  // Une seule fois, dans une seule graine : tous les critères restent remplis.
  results[2].rejections.push_back(JournalEntry{
      Instant{30}, RemoveParticle{EntityId{1}}, {.rejection = Rejection::UnknownParticle}});
  CHECK(summary_text(summarize(scenario, results)) == "echoue : 4 oui 5 oui");
}

TEST_CASE("C8 T12 - bilans impossibles", "[scenario][summary][C8]") {
  const Scenario scenario = scenario_with({0.5, 1.0});
  const std::vector<SeedResult> none;
  CHECK(thrown_by([&] { return summarize(scenario, none); }) == Thrown::InvalidArgument);
  for (const std::size_t finding_count : {std::size_t{0}, std::size_t{2}}) {
    std::vector<SeedResult> results = results_with(3, {3, 3});
    results[finding_count].findings.pop_back();
    CHECK(thrown_by([&] { return summarize(scenario, results); }) == Thrown::InvalidArgument);
  }
  std::vector<SeedResult> one_too_many = results_with(3, {3, 3});
  one_too_many[1].findings.push_back({});
  CHECK(thrown_by([&] { return summarize(scenario, one_too_many); }) == Thrown::InvalidArgument);
}
