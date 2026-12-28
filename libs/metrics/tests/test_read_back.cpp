// SPDX-License-Identifier: MIT
// Fichiers relus et contrôlés contre leur schéma (tranche T0.10, C8) : tout ce que le registre a en
// mémoire se retrouve dans les fichiers, au bit près, pour des registres tirés au hasard.

#include <bit>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/random.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "metrics_helpers.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::metrics::EventField;
using alife::metrics::EventDefinition;
using alife::metrics::Event;
using alife::metrics::EventLog;
using alife::metrics::export_csv;
using alife::metrics::Window;
using alife::metrics::Registry;
using alife::metrics::Series;

// --- Lecture ------------------------------------------------------------------------------------

std::vector<std::string_view> split(std::string_view line, char separator) {
  std::vector<std::string_view> pieces;
  std::size_t start = 0;
  for (std::size_t end = line.find(separator); end != std::string_view::npos;
       end = line.find(separator, start)) {
    pieces.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  pieces.push_back(line.substr(start));
  return pieces;
}

/// Lignes d'un fichier dont la dernière finit par LF, elle aussi ; sinon, rien.
std::vector<std::string_view> lines_of(std::string_view bytes) {
  if (bytes.empty() || bytes.back() != '\n') {
    return {};
  }
  bytes.remove_suffix(1);
  return split(bytes, '\n');
}

/// Une valeur d'une colonne « entier » ou « reel », donnée par ses bits ; tous les NaN sont
/// confondus.
struct Cell {
  bool integer{};
  std::uint64_t bits{};

  friend bool operator==(const Cell&, const Cell&) = default;
};

Cell integer(std::uint64_t count) {
  return {true, count};
}

Cell real(double count) {
  return {false, std::bit_cast<std::uint64_t>(std::isnan(count) ? positive_nan : count)};
}

/// Relit tout le champ : « 1,5 » se lirait 1 sans erreur, en s'arrêtant à la virgule.
template <class Number>
bool read_back(std::string_view field, Number& count) {
  const char* const end = field.data() + field.size();
  const auto parsed = std::from_chars(field.data(), end, count);
  return parsed.ec == std::errc{} && parsed.ptr == end;
}

bool read_back(std::string_view field, std::string_view type, Cell& value) {
  if (type == "entier") {
    std::uint64_t count = 0;
    const bool parsed = read_back(field, count);
    value = integer(count);
    return parsed;
  }
  double count = 0.0;
  const bool parsed = type == "reel" && read_back(field, count);
  value = real(count);
  return parsed;
}

// --- Mémoire ------------------------------------------------------------------------------------

using Table = std::vector<std::vector<Cell>>;

/// Ce que doit contenir chaque fichier, sauf schema.csv.
std::map<std::string, Table> tables_of(const Registry& registry) {
  std::map<std::string, Table> tables;
  for (const Series& series : registry.series_list()) {
    Table& table = tables["serie_" + series.definition().name + ".csv"];
    for (const Window& window : series.windows()) {
      table.push_back({integer(static_cast<std::uint64_t>(window.start.microseconds())),
                         integer(static_cast<std::uint64_t>(window.end.microseconds())),
                         integer(window.count), real(window.mean()), real(window.minimum),
                         real(window.maximum)});
    }
  }
  for (const EventLog& events : registry.event_logs()) {
    Table& table = tables["evenements_" + events.definition().name + ".csv"];
    for (std::size_t index = 0; index < events.count(); ++index) {
      const Event event = events.event(index);
      table.push_back({integer(static_cast<std::uint64_t>(event.instant.microseconds())),
                         integer(event.entity.value)});
      for (const double value : event.values) {
        table.back().push_back(real(value));
      }
    }
  }
  return tables;
}

// --- Contrôle -----------------------------------------------------------------------------------

struct Column {
  std::string_view name;
  std::string_view type;
};

/// Contrôle un fichier : ses colonnes d'après le schéma, ses valeurs d'après la mémoire. Rend le
/// premier défaut, en clair, ou un texte vide.
std::string file_defect(const std::string& bytes, const std::vector<Column>& columns,
                              const Table& table) {
  const std::vector<std::string_view> lines = lines_of(bytes);
  if (lines.size() != table.size() + 1) {
    return std::to_string(lines.size()) + " lignes, pour " + std::to_string(table.size()) +
           " attendues sous celle des noms";
  }
  std::string names;
  for (const Column& column : columns) {
    names += (names.empty() ? "" : ",") + std::string{column.name};
  }
  if (lines.front() != names) {
    return "noms <" + std::string{lines.front()} + "> au lieu de <" + names + ">";
  }
  for (std::size_t index = 0; index < table.size(); ++index) {
    const std::string line{lines[index + 1]};
    const std::vector<std::string_view> fields = split(line, ',');
    if (fields.size() != columns.size() || fields.size() != table[index].size()) {
      return "nombre de champs : <" + line + ">";
    }
    for (std::size_t number = 0; number < fields.size(); ++number) {
      Cell parsed;
      if (!read_back(fields[number], columns[number].type, parsed)) {
        return std::string{columns[number].name} + " illisible : <" + line + ">";
      }
      if (parsed != table[index][number]) {
        return std::string{columns[number].name} + " different de la memoire : <" + line + ">";
      }
    }
  }
  return {};
}

/// Exporte dans ce dossier, puis relit tout. Rend le premier défaut, en clair, ou un texte vide.
std::string export_defect(const Registry& registry, const std::filesystem::path& directory) {
  export_csv(registry, directory);
  Contents files = contents_of(directory);
  const std::string schema = files["schema.csv"];
  files.erase("schema.csv");
  const std::vector<std::string_view> lines = lines_of(schema);
  if (lines.empty() || std::string{lines.front()} + "\n" != schema_header) {
    return "schema.csv : premiere ligne";
  }
  std::map<std::string, std::vector<Column>> columns;
  for (std::size_t index = 1; index < lines.size(); ++index) {
    const std::vector<std::string_view> fields = split(lines[index], ',');
    if (fields.size() != 5) {
      return "schema.csv : <" + std::string{lines[index]} + ">";
    }
    columns[std::string{fields[0]}].push_back({fields[1], fields[2]});
  }

  const std::map<std::string, Table> tables = tables_of(registry);
  if (files.size() != tables.size() || columns.size() != tables.size()) {
    return std::to_string(files.size()) + " fichiers, " + std::to_string(columns.size()) +
           " dans le schema, " + std::to_string(tables.size()) + " attendus";
  }
  for (const auto& [name, table] : tables) {
    if (!files.contains(name) || !columns.contains(name)) {
      return name + " manque, ou n'est pas dans le schema";
    }
    const std::string defect = file_defect(files[name], columns[name], table);
    if (!defect.empty()) {
      return name + " : " + defect;
    }
  }
  return {};
}

/// Pour chaque fenêtre sans NaN : minimum <= moyenne <= maximum.
bool means_within_bounds(const Registry& registry) {
  for (const Series& series : registry.series_list()) {
    for (const Window& window : series.windows()) {
      const double mean = window.mean();
      if (mean < window.minimum || mean > window.maximum) {
        return false;
      }
    }
  }
  return true;
}

// --- Registres tirés au hasard ------------------------------------------------------------------

/// Double donné par 64 bits quelconques ; une fois sur quatre, une valeur particulière.
rc::Gen<double> gen_double() {
  return rc::gen::resize(100, rc::gen::apply(
                                  [](int choice, std::uint64_t bits) -> double {
                                    switch (choice) {
                                      case 0:
                                        return positive_nan;
                                      case 1:
                                        return negative_nan();
                                      case 2:
                                        return infinity;
                                      case 3:
                                        return -infinity;
                                      case 4:
                                        return -0.0;
                                      default:
                                        return std::bit_cast<double>(bits);
                                    }
                                  },
                                  rc::gen::inRange(0, 20), rc::gen::arbitrary<std::uint64_t>()));
}

/// Note un événement de zéro à trois valeurs, toutes tirées de `valeur`.
void append(EventLog& events, std::int64_t instant, std::uint64_t entity, double value) {
  const Instant time{instant};
  const EntityId id{entity};
  switch (events.definition().fields.size()) {
    case 0:
      events.append(time, id, {});
      break;
    case 1:
      events.append(time, id, {value});
      break;
    case 2:
      events.append(time, id, {value, -value});
      break;
    default:
      events.append(time, id, {value, -value, value / 3.0});
      break;
  }
}

EventDefinition definition_with_fields(std::size_t count) {
  EventDefinition definition{.name = "essai", .description = "essai"};
  for (std::size_t number = 0; number < count; ++number) {
    definition.fields.push_back(
        EventField{.name = "c" + std::to_string(number), .unit = "1", .description = "champ"});
  }
  return definition;
}

}  // namespace

TEST_CASE("C8 T10 - propriete - fichiers relus contre leur schema", "[metrics][export][C8]") {
  const TemporaryDirectory temporary;
  int directory_count = 0;  // un dossier par registre ; tout s'efface à la fin
  rc::prop("C8 les fichiers relus d'après le schéma redonnent la mémoire, bits compris", [&] {
    const auto max_windows =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(1, 20)).as("nombre de fenêtres");
    const auto series_count =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 3)).as("nombre de séries");
    const auto field_count =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 4)).as("nombre de champs");

    Registry registry{max_windows};
    for (std::size_t number = 0; number < series_count; ++number) {
      Series& series = registry.add_series({.name = "s" + std::to_string(number),
                                             .unit = "1",
                                             .description = "essai",
                                             .period = Step{250}});
      std::int64_t instant = 0;
      for (const double value : *rc::gen::container<std::vector<double>>(gen_double())) {
        series.record(Instant{instant}, value);
        instant += 250;
      }
    }
    EventLog& events = registry.add_event_log(definition_with_fields(field_count));
    std::int64_t instant = 0;
    for (const double value : *rc::gen::container<std::vector<double>>(gen_double())) {
      const auto entity = *rc::gen::resize(100, rc::gen::arbitrary<std::uint64_t>());
      append(events, instant, entity, value);
      instant += static_cast<std::int64_t>(entity % 3U);  // parfois, plusieurs au même instant
    }

    RC_ASSERT(export_defect(registry, temporary.path() / std::to_string(directory_count++)) == "");
    RC_ASSERT(means_within_bounds(registry));
  });
}

TEST_CASE("C8 T10 - vingt mille evenements relus", "[metrics][export][C8]") {
  constexpr std::int64_t count = 20'000;
  Registry registry;
  EventLog& events = registry.add_event_log(definition_with_fields(1));
  alife::core::RandomStream stream =
      alife::core::Random{1008}.world_stream(alife::core::Usage::Test, alife::core::StepNumber{0});
  for (std::int64_t instant = 0; instant < count; ++instant) {
    const std::uint64_t high = stream.word();
    const std::uint64_t bits = (high << 32U) | stream.word();
    events.append(Instant{instant}, EntityId{stream.word()}, {std::bit_cast<double>(bits)});
  }
  const TemporaryDirectory temporary;
  const std::filesystem::path directory = temporary.path() / "essai";
  CHECK(export_defect(registry, directory) == "");
  // Bien plus que tout tampon d'écriture raisonnable.
  CHECK(std::filesystem::file_size(directory / "evenements_essai.csv") > 500'000U);
}
