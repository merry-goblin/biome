// SPDX-License-Identifier: MIT
// Les deux textes qui résument une exécution (tranche T0.12) : verdict.toml, octet pour octet
// (C9, table V) ; rapport.md, dont la mise en page est libre (C10).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <toml++/toml.hpp>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "alife/headless/outputs.hpp"
#include "alife/metrics/series.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "headless_helpers.hpp"

namespace {

using namespace alife::headless::tests;
using alife::command::JournalEntry;
using alife::command::RemoveParticle;
using alife::core::EntityId;
using alife::core::Instant;
using alife::headless::report_text;
using alife::headless::verdict_text;
using alife::metrics::Sample;
using alife::scenario::Condition;
using alife::scenario::Criterion;
using alife::scenario::Finding;
using alife::scenario::Scenario;
using alife::scenario::SeedResult;
using alife::spatial::Space;
using alife::spatial::Topology;
using alife::world::Rejection;

constexpr double infinity = std::numeric_limits<double>::infinity();
constexpr double quiet_nan = std::numeric_limits<double>::quiet_NaN();

// --- Table V ------------------------------------------------------------------------------------

Finding finding(bool passed, double worst, std::int64_t time = 0) {
  return {passed, Sample{Instant{time}, worst}};
}

JournalEntry removal_rejection(std::int64_t time, std::uint64_t particle,
                               Rejection reason = Rejection::UnknownParticle) {
  return {Instant{time}, RemoveParticle{EntityId{particle}}, {.rejection = reason}};
}

Scenario table_v_scenario() {
  return {
      .name = "exemple",
      .end = Instant{2'000'000},
      .seeds = {7, 9'223'372'036'854'775'807U},
      .setup = {.space = Space{{8.0F, 8.0F}, Topology::Torus}},
      .criteria = {{.metric = "energie_totale",
                    .condition = Condition::EqualTo,
                    .value = 100.0,
                    .relative_tolerance = 1e-12},
                   {.metric = "particules",
                    .condition = Condition::AtLeast,
                    .value = 2.5,
                    .time = Instant{500'000},
                    .min_seed_fraction = 0.5},
                   {.metric = "energie_reservoir", .condition = Condition::AtMost, .value = 1e23}}};
}

std::vector<SeedResult> table_v_results() {
  return {{.seed = 7,
           .hash = 0x2A,
           .findings = {finding(true, 100.00000000000001), finding(true, 3.0, 500'000),
                        finding(true, 1e6)}},
          {.seed = 9'223'372'036'854'775'807U,
           .hash = 0xFEDCBA9876543210U,
           .findings = {finding(false, quiet_nan), {false, std::nullopt}, finding(true, -0.5)},
           .rejections = {removal_rejection(30, 1)}}};
}

constexpr std::string_view table_v = R"(scenario = "exemple"
reussi = false
duree_us = 2000000

[[criteres]]
metrique = "energie_totale"
condition = "constant_a"
valeur = 100.0
tolerance_relative = 1e-12
proportion_graines_min = 1.0
graines_reussies = 1
reussi = false

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = 2.5
au_us = 500000
proportion_graines_min = 0.5
graines_reussies = 1
reussi = true

[[criteres]]
metrique = "energie_reservoir"
condition = "au_plus"
valeur = 1e+23
proportion_graines_min = 1.0
graines_reussies = 2
reussi = true

[[graines]]
graine = 7
hash = "0x000000000000002a"
refus = 0
reussis = [true, true, true]
valeurs = [100.00000000000001, 3.0, 1e+06]

[[graines]]
graine = 9223372036854775807
hash = "0xfedcba9876543210"
refus = 1
reussis = [false, false, true]
valeurs = [nan, nan, -0.5]
)";

/// Première ligne différente ; vide si les deux textes sont égaux octet pour octet.
std::string first_difference(const std::string& actual, std::string_view expected) {
  return difference({{"texte", actual}}, {{"texte", std::string{expected}}});
}

}  // namespace

TEST_CASE("C9 T12 - table V octet par octet", "[headless][sorties][C9]") {
  const std::string actual = verdict_text(table_v_scenario(), table_v_results());
  CHECK(first_difference(actual, table_v) == "");
  CHECK(actual == table_v);

  // Une seule graine, sans refus : le scénario réussit, et le fichier le dit.
  std::vector<SeedResult> only_one = table_v_results();
  only_one.pop_back();
  const Lines lines = lines_of(verdict_text(table_v_scenario(), only_one));
  REQUIRE(lines.size() > 1);
  CHECK(lines[1] == "reussi = true");

  CHECK(throws_invalid_argument([] { return verdict_text(table_v_scenario(), {}); }));
}

TEST_CASE("C9 T12 - un reel reste un reel une fois relu", "[headless][sorties][C9]") {
  struct Row {
    double value;
    const char* written;
  };
  const std::vector<Row> table{
      {0.0, "0.0"},
      {1.0, "1.0"},
      {-3.0, "-3.0"},
      {0.1 + 0.2, "0.30000000000000004"},
      {0.00001, "1e-05"},
      {123456.0, "123456.0"},
      {1234567.0, "1.234567e+06"},
      {(std::numeric_limits<double>::max)(), "1.7976931348623157e+308"},
      {infinity, "inf"},
      {-infinity, "-inf"},
      {quiet_nan, "nan"},
      {-quiet_nan, "nan"},
  };
  Scenario scenario = table_v_scenario();
  scenario.criteria.assign(table.size(), Criterion{.metric = "particules", .value = 1.0});
  SeedResult result{.seed = 1};
  std::string expected = "valeurs = [";
  for (const Row& row : table) {
    result.findings.push_back(finding(true, row.value));
    expected += (expected.ends_with("[") ? "" : ", ") + std::string{row.written};
  }
  expected += "]";
  const std::string verdict = verdict_text(scenario, std::vector<SeedResult>{result});
  CHECK(last_line(verdict) == expected);

  const toml::table read_back = toml::parse(verdict);
  const toml::array* const values = read_back["graines"][0]["valeurs"].as_array();
  REQUIRE(values != nullptr);
  REQUIRE(values->size() == table.size());
  for (std::size_t index = 0; index < table.size(); ++index) {
    INFO(table[index].written);
    const std::optional<double> parsed = (*values)[index].value_exact<double>();
    REQUIRE(parsed.has_value());
    CHECK(
        (*parsed == table[index].value || (std::isnan(*parsed) && std::isnan(table[index].value))));
  }
  CHECK(read_back["criteres"][0]["valeur"].value_exact<double>() == 1.0);
  CHECK(read_back["criteres"][0]["proportion_graines_min"].value_exact<double>() == 1.0);
}

// --- C10 : le rapport ---------------------------------------------------------------------------

namespace {

bool contains(const std::string& contents, std::string_view piece) {
  return contents.find(piece) != std::string::npos;
}

std::size_t line_count(const std::string& contents) {
  return lines_of(contents).size();
}

}  // namespace

TEST_CASE("C10 T12 - contenu du rapport", "[headless][sorties][C10]") {
  const Scenario scenario = table_v_scenario();
  std::vector<SeedResult> results = table_v_results();
  // Des valeurs qui s'écrivent de la même façon partout : la mise en page est libre.
  results[0].findings[1] = finding(true, 3.25, 500'000);
  results[0].findings[2] = finding(true, 1234.5);
  const std::string time = "2026-12-25 14:03:12 UTC";
  const std::string report = report_text(scenario, results, time);

  CHECK(contains(report, "exemple"));
  for (const auto& criterion : scenario.criteria) {
    CHECK(contains(report, criterion.metric));
  }
  for (const char* const piece : {"9223372036854775807", "000000000000002a", "fedcba9876543210",
                                  "100.00000000000001", "3.25", "1234.5", "-0.5"}) {
    INFO(piece);
    CHECK(contains(report, piece));
  }
  CHECK((contains(report, "nan") || contains(report, "NaN")));
  CHECK_FALSE(contains(report, "\r"));
  CHECK(report.ends_with("\n"));

  // Mêmes arguments, même texte ; la date ne change que sa ligne, qui la porte telle quelle.
  CHECK(first_difference(report_text(scenario, results, time), report) == "");
  const Lines lines = lines_of(report);
  CHECK(std::count(lines.begin(), lines.end(), "Date : " + time) == 1);
  const std::string later = report_text(scenario, results, "un autre jour");
  CHECK(contains(later, "\nDate : un autre jour\n"));
  CHECK(first_difference(without_date(later), without_date(report)) == "");
  CHECK(line_count(later) == line_count(report));

  // Le verdict d'un critère y est : le changer change le texte.
  std::vector<SeedResult> others = results;
  others[0].findings[0].passed = false;
  CHECK(report_text(scenario, others, time) != report);

  CHECK(throws_invalid_argument([&] { return report_text(scenario, {}, time); }));
}

TEST_CASE("C10 T12 - une ligne par refus dans le rapport", "[headless][sorties][C10]") {
  const Scenario scenario = table_v_scenario();
  const auto report = [&](std::size_t index, const std::vector<JournalEntry>& rejections) {
    std::vector<SeedResult> results = table_v_results();
    results[1].rejections.clear();
    results[index].rejections = rejections;
    return report_text(scenario, results, "un jour");
  };
  const JournalEntry first = removal_rejection(30, 1);
  const JournalEntry second = removal_rejection(1'234'567, 1);
  const std::string with_one = report(0, {first});
  CHECK(line_count(with_one) > line_count(report(0, {})));
  CHECK(line_count(report(0, {first, second})) == line_count(with_one) + 1);
  CHECK(line_count(report(0, {first, second, second})) == line_count(with_one) + 2);
  // La ligne dit quand, et pourquoi.
  CHECK(report(0, {second}) != with_one);
  CHECK(report(0, {removal_rejection(30, 1, Rejection::InsufficientReservoir)}) != with_one);
}
