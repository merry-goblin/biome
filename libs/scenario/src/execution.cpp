// SPDX-License-Identifier: MIT
#include "alife/scenario/execution.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/world/particles.hpp"

// Contrat : alife/scenario/execution.hpp, et fiche T0.12, section 1 (tables J et E).

namespace alife::scenario {

namespace {

// --- Juger --------------------------------------------------------------------------------------

/// Un NaN ne remplit aucune condition : toute comparaison avec lui est fausse.
bool satisfies(const Criterion& criterion, double x) {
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

/// Vrai si x est strictement plus défavorable que y : à égalité, le premier vu reste le pire.
bool is_worse(const Criterion& criterion, double x, double y) {
  if (std::isnan(x) || std::isnan(y)) {
    return !std::isnan(y);
  }
  switch (criterion.condition) {
    case Condition::AtLeast:
      return x < y;
    case Condition::AtMost:
      return x > y;
    case Condition::EqualTo:
      break;
  }
  return std::abs(x - criterion.value) > std::abs(y - criterion.value);
}

// --- Exécuter -----------------------------------------------------------------------------------

constexpr core::Step one_microsecond{1};

/// La série que juge chaque critère.
std::vector<const metrics::Series*> evaluated_series(const Scenario& scenario,
                                                     const metrics::Registry& registry) {
  std::vector<const metrics::Series*> series_list;
  for (const Criterion& criterion : scenario.criteria) {
    const metrics::Series* const series = registry.series(criterion.metric);
    if (series == nullptr) {
      throw std::invalid_argument("executer_graine : ce monde ne mesure pas « " + criterion.metric +
                                  " »");
    }
    series_list.push_back(series);
  }
  return series_list;
}

/// Juge la mesure de cette date, qui vient d'être faite. Une fenêtre de la série pourrait en
/// résumer plusieurs : seule la dernière mesure est encore entière.
Finding evaluate_last(const Criterion& criterion, const metrics::Series& series,
                      core::Instant time) {
  const std::optional<metrics::Sample> last = series.last();
  if (!last || last->instant != time) {
    return evaluate(criterion, {});
  }
  const std::array single{metrics::Window{.start = time,
                                          .end = time + one_microsecond,
                                          .count = 1,
                                          .sum = last->value,
                                          .minimum = last->value,
                                          .maximum = last->value}};
  return evaluate(criterion, single);
}

std::vector<command::JournalEntry> rejections_of(const command::Simulation& simulation) {
  std::vector<command::JournalEntry> rejections;
  for (const command::JournalEntry& entry : simulation.journal()) {
    if (entry.response.rejection != world::Rejection::None) {
      rejections.push_back(entry);
    }
  }
  return rejections;
}

}  // namespace

Finding evaluate(const Criterion& criterion, std::span<const metrics::Window> windows) {
  Finding finding{.passed = !windows.empty()};
  for (const metrics::Window& window : windows) {
    for (const double x : {window.minimum, window.maximum}) {
      finding.passed = finding.passed && satisfies(criterion, x);
      if (!finding.worst || is_worse(criterion, x, finding.worst->value)) {
        finding.worst = metrics::Sample{window.start, x};
      }
    }
  }
  return finding;
}

SeedResult run_seed(const Scenario& scenario, std::uint64_t seed, std::size_t thread_count,
                    metrics::Registry& registry) {
  world::Setup setup = scenario.setup;
  setup.seed = seed;
  command::Simulation simulation{setup, thread_count, &registry};
  const std::vector<const metrics::Series*> series_list = evaluated_series(scenario, registry);
  for (const Event& event : scenario.events) {
    simulation.submit(event.time, event.command);
  }

  SeedResult result{.seed = seed};
  result.findings.resize(scenario.criteria.size());
  const auto evaluate_at = [&](core::Instant time) {
    for (std::size_t index = 0; index < scenario.criteria.size(); ++index) {
      if (scenario.criteria[index].time == time) {
        result.findings[index] = evaluate_last(scenario.criteria[index], *series_list[index], time);
      }
    }
  };

  // Une mesure se fait dans le pas qui commence à sa date : elle existe une microseconde plus tard.
  std::set<core::Instant> times;
  for (const Criterion& criterion : scenario.criteria) {
    if (criterion.time && *criterion.time < scenario.end) {
      times.insert(*criterion.time);
    }
  }
  for (const core::Instant time : times) {
    simulation.advance_to(time + one_microsecond);
    evaluate_at(time);
  }

  // Le hash d'abord : à la microseconde suivante, le monde a déjà commencé le pas d'après.
  simulation.advance_to(scenario.end);
  result.hash = simulation.world().hash();
  result.rejections = rejections_of(simulation);
  simulation.advance_to(scenario.end + one_microsecond);
  evaluate_at(scenario.end);
  for (std::size_t index = 0; index < scenario.criteria.size(); ++index) {
    if (!scenario.criteria[index].time) {
      result.findings[index] = evaluate(scenario.criteria[index], series_list[index]->windows());
    }
  }
  return result;
}

Summary summarize(const Scenario& scenario, std::span<const SeedResult> results) {
  if (results.empty()) {
    throw std::invalid_argument("dresser_bilan : aucun résultat");
  }
  Summary summary{.criteria = std::vector<CriterionSummary>(scenario.criteria.size()),
                  .passed = true};
  for (const SeedResult& result : results) {
    if (result.findings.size() != scenario.criteria.size()) {
      throw std::invalid_argument("dresser_bilan : la graine " + std::to_string(result.seed) +
                                  " n'a pas un constat par critère");
    }
    for (std::size_t index = 0; index < summary.criteria.size(); ++index) {
      summary.criteria[index].passed_seeds += result.findings[index].passed ? 1U : 0U;
    }
    summary.passed = summary.passed && result.rejections.empty();
  }
  for (std::size_t index = 0; index < summary.criteria.size(); ++index) {
    CriterionSummary& criterion = summary.criteria[index];
    // Diviser, ne pas multiplier : 0,07 * 100 dépasse 7 en double.
    const double fraction =
        static_cast<double>(criterion.passed_seeds) / static_cast<double>(results.size());
    criterion.passed = fraction >= scenario.criteria[index].min_seed_fraction;
    summary.passed = summary.passed && criterion.passed;
  }
  return summary;
}

}  // namespace alife::scenario
