// SPDX-License-Identifier: MIT
#include "alife/scenario/parsing.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

#include "alife/command/commands.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/series.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/space.hpp"
#include "document.hpp"
#include "seeds.hpp"
#include "particles.hpp"
#include "section.hpp"

// Contrat : alife/scenario/lecture.hpp, « scenarios/README.md », et fiche T0.12, section 1.
//
// Ici, ce qui est commun à tous les mondes : la section `scenario`, les dates, les critères. Une
// valeur refusée devient un `optional` vide : tout ce qui en dépend se tait, et une faute n'en fait
// pas apparaître d'autres.

namespace alife::scenario {

namespace {

std::string all_lines(const std::vector<Error>& list) {
  if (list.empty()) {
    throw std::invalid_argument("ScenarioRefuse : il faut au moins une faute");
  }
  std::string lines;
  for (const Error& error : list) {
    lines += (lines.empty() ? "" : "\n") + error_text(error);
  }
  return lines;
}

/// Une date du scénario, qui ne dépasse pas sa fin si elle est connue.
std::optional<core::Instant> read_time(Section& block, std::string_view key,
                                       std::optional<core::Instant> end) {
  const std::optional<std::int64_t> time = block.microseconds(key, allowed_time);
  if (!time) {
    return std::nullopt;
  }
  if (end && *time > end->microseconds()) {
    block.reject(key, "est après la fin du scénario, scenario.duree_s = " +
                          format_seconds(end->microseconds()));
    return std::nullopt;
  }
  return core::Instant{*time};
}

/// Lit `monde` et `population_initiale`. Vide si le type du monde n'est pas connu : rien de ce
/// qu'il décide n'est alors regardé.
std::optional<ParsedSetup> read_world(Section& root) {
  constexpr std::array<std::string_view, 1> types{"particules"};
  std::optional<Section> world = root.section("monde", true);
  if (!world || !world->choice("type", types)) {
    return std::nullopt;
  }
  return read_setup(*world, root);
}

struct Header {
  std::string name{};
  std::optional<core::Instant> end{};  ///< vide si la durée est refusée
  std::vector<std::uint64_t> seeds{};
};

/// Lit la section `scenario`. `periode` : celle des mesures, si elle est connue.
Header read_header(Section& root, const std::filesystem::path& path,
                    std::optional<core::Step> period, std::vector<Error>& seed_set_errors) {
  Header parsed;
  std::optional<Section> section = root.section("scenario", true);
  if (!section) {
    return parsed;
  }
  parsed.name = section->file_name("nom").value_or("");
  if (const std::optional<std::int64_t> duration = section->microseconds("duree_s", allowed_duration)) {
    if (period && *duration % period->microseconds() != 0) {
      section->reject("duree_s", "doit être un multiple de monde.periode_mouvement_s, " +
                                      format_seconds(period->microseconds()) +
                                      ", car l'état final est mesuré");
    } else {
      parsed.end = core::Instant{*duration};
    }
  }
  parsed.seeds = read_seeds(*section, path, seed_set_errors);
  section->reject_unknown_keys();
  return parsed;
}

std::vector<Event> read_events(Section& root,
                                       const std::optional<spatial::Space>& space,
                                       std::optional<core::Instant> end) {
  std::vector<Event> events;
  for (Section& block : root.blocks("evenements", false)) {
    const std::optional<core::Instant> time = read_time(block, "date_s", end);
    const std::optional<command::Command> command = read_command(block, space);
    if (time && command) {
      events.push_back({*time, *command});
    }
  }
  return events;
}

/// `series` : celles que mesure le monde ; aucune si on ne le connaît pas.
Criterion read_criterion(Section& block, const std::vector<metrics::SeriesDefinition>& series_list,
                     bool period_known, std::optional<core::Instant> end) {
  constexpr std::array<std::string_view, 3> conditions{"au_moins", "au_plus", "constant_a"};
  Criterion criterion;

  const metrics::SeriesDefinition* series = nullptr;
  if (series_list.empty()) {
    static_cast<void>(block.require("metrique"));
  } else {
    std::vector<std::string_view> names;
    names.reserve(series_list.size());
    for (const metrics::SeriesDefinition& item : series_list) {
      names.push_back(item.name);
    }
    if (const std::optional<std::size_t> index = block.choice("metrique", names)) {
      series = &series_list.at(*index);
      criterion.metric = series->name;
    }
  }

  const std::optional<std::size_t> condition = block.choice("condition", conditions);
  if (condition) {
    criterion.condition = std::array{Condition::AtLeast, Condition::AtMost, Condition::EqualTo}.at(
        *condition);  // dans l'ordre de `conditions`
  }
  criterion.value = block.real("valeur", finite_number).value_or(0.0);
  if (condition && criterion.condition != Condition::EqualTo &&
      block.contains("tolerance_relative")) {
    block.reject("tolerance_relative", "n'a de sens qu'avec la condition constant_a");
  } else {
    criterion.relative_tolerance = block.real("tolerance_relative", zero_to_one, 0.0).value_or(0.0);
  }

  if (block.contains("au_s")) {
    criterion.time = read_time(block, "au_s", end);
    if (criterion.time && series != nullptr && period_known &&
        criterion.time->microseconds() % series->period.microseconds() != 0) {
      block.reject("au_s", "n'est pas la date d'une mesure ; " + series->name +
                               " se mesure toutes les " +
                               format_seconds(series->period.microseconds()));
    }
  }

  constexpr Domain proportion{just_above_zero, 1.0,
                               "doit être plus grande que 0, et 1 au plus"};
  criterion.min_seed_fraction =
      block.real("proportion_graines_min", proportion, 1.0).value_or(1.0);
  block.reject_unknown_keys();
  return criterion;
}

std::vector<Criterion> read_criteria(Section& root, const std::optional<ParsedSetup>& world,
                                   std::optional<core::Instant> end) {
  const std::vector<metrics::SeriesDefinition> series_list =
      world ? recorded_series(*world) : std::vector<metrics::SeriesDefinition>{};
  const bool period_known = world && world->movement_period;
  std::vector<Criterion> criteria;
  for (Section& block : root.blocks("criteres", true)) {
    criteria.push_back(read_criterion(block, series_list, period_known, end));
  }
  return criteria;
}

/// Lit tout le fichier. Vide si une faute empêche même de construire le scénario ; plein, il n'est
/// juste que si aucune faute n'est notée.
std::optional<Scenario> read_root(Section& root, const std::filesystem::path& path,
                                    std::vector<Error>& seed_set_errors) {
  for (const char* const key :
       {"scenario", "monde", "population_initiale", "evenements", "criteres"}) {
    root.mark_known(key);
  }
  const std::optional<ParsedSetup> world = read_world(root);
  const std::optional<core::Step> period = world ? world->movement_period : std::nullopt;
  Header header = read_header(root, path, period, seed_set_errors);

  const std::vector<Event> events =
      world ? read_events(root, world->space, header.end) : std::vector<Event>{};
  const std::vector<Criterion> criteria = read_criteria(root, world, header.end);
  root.reject_unknown_keys();

  std::optional<Scenario> parsed;
  if (world && header.end) {
    parsed = Scenario{.name = std::move(header.name),
                  .end = *header.end,
                  .seeds = std::move(header.seeds),
                  .setup = world->setup,
                  .events = events,
                  .criteria = criteria};
  }
  return parsed;
}

}  // namespace

// --- Erreurs ------------------------------------------------------------------------------------

std::string error_text(const Error& error) {
  return to_utf8(error.file) + (error.line == 0 ? "" : ":" + std::to_string(error.line)) +
         ": " + error.message;
}

ScenarioRejected::ScenarioRejected(std::vector<Error> list)
    : std::runtime_error{all_lines(list)}, errors_{std::move(list)} {}

const std::vector<Error>& ScenarioRejected::errors() const noexcept {
  return errors_;
}

// --- Lecture ------------------------------------------------------------------------------------

Scenario parse_scenario(std::string_view contents, const std::filesystem::path& path) {
  ErrorList error_list{path};
  std::vector<Error> seed_set_errors;
  std::optional<Scenario> parsed;
  if (const std::optional<toml::table> table = parse_toml(contents, error_list)) {
    Section root{*table, error_list};
    parsed = read_root(root, path, seed_set_errors);
  }
  std::vector<Error> all;
  error_list.append_to(all);
  all.insert(all.end(), seed_set_errors.begin(), seed_set_errors.end());
  if (!parsed || !all.empty()) {
    throw ScenarioRejected{std::move(all)};
  }
  return *std::move(parsed);
}

Scenario read_scenario(const std::filesystem::path& path) {
  ErrorList error_list{path};
  const std::optional<std::string> contents = read_bytes(path, error_list);
  if (!contents) {
    std::vector<Error> all;
    error_list.append_to(all);
    throw ScenarioRejected{std::move(all)};
  }
  return parse_scenario(*contents, path);
}

}  // namespace alife::scenario
