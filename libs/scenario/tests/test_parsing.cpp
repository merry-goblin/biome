// SPDX-License-Identifier: MIT
// Lecture d'un scénario (tranche T0.12) : un scénario juste (C1), une faute à la fois (C2, table
// F), plusieurs fautes ensemble et leurs textes (C3, table G). Le format, clé par clé, est dans
// « scenarios/README.md » ; les tables sont dans la fiche de tranche, section 1.

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commands.hpp"
#include "alife/core/time.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "scenario_helpers.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::command::AddParticle;
using alife::command::RemoveParticle;
using alife::command::SetParameter;
using alife::scenario::Condition;
using alife::scenario::Error;
using alife::scenario::Scenario;
using alife::scenario::ScenarioRejected;
using alife::world::Parameter;

// --- C1 : un scénario juste ---------------------------------------------------------------------

/// L'exemple de « scenarios/README.md », avec une liste de graines.
constexpr const char* documented_example = R"([scenario]
name = "exemple"
duration_s = 5
seeds = [1, 2, 3]               # ou une liste : [1, 2, 3]

[world]
type = "particles"
size_m = [30, 30]
total_energy_j = 1000

[initial_population]
count = 200
max_energy_j = 4

[[events]]                      # autant de blocs que d'événements
time_s = 2.5
type = "add_particle"
position_m = [15, 15]
energy_j = 3

[[events]]
time_s = 4
type = "set_parameter"
parameter = "agitation"
value = 0.5

[[criteria]]                    # autant de blocs que de critères
metric = "total_energy"
condition = "equal_to"
value = 1000
relative_tolerance = 1e-12

[[criteria]]
metric = "particles"
condition = "at_least"
value = 201
at_s = 3
min_seed_fraction = 0.95
)";

/// Chaque clé du mode d'emploi y est écrite, avec une valeur qui n'est pas celle par défaut. Les
/// événements ne sont pas dans l'ordre du temps.
const Lines complete_scenario{
    "[scenario]",
    "name = \"tout_2\"",
    "duration_s = 1.5",
    "seeds = [9, 5000000000, 2]",
    "",
    "[world]",
    "type = \"particles\"",
    "size_m = [20, 11.5]",
    "topology = \"walls\"",
    "total_energy_j = 1e3",
    "max_speed_m_s = 2.5",
    "agitation = 0.25",
    "exchange_range_m = 0.75",
    "exchange_fraction = 1",
    "movement_period_s = 0.02",
    "exchange_period_s = 0.03",
    "",
    "[initial_population]",
    "count = 40",
    "max_energy_j = 2.5",
    "",
    "[[events]]",
    "time_s = 1.5",
    "type = \"add_particle\"",
    "position_m = [19.5, 3.5]",
    "velocity_m_s = [-1.5, 0.25]",
    "energy_j = 7.5",
    "",
    "[[events]]",
    "time_s = 0",
    "type = \"remove_particle\"",
    "particle = 12",
    "",
    "[[events]]",
    "time_s = 0.000001",
    "type = \"set_parameter\"",
    "parameter = \"max_speed_m_s\"",
    "value = 3",
    "",
    "[[criteria]]",
    "metric = \"total_energy\"",
    "condition = \"equal_to\"",
    "value = 1000.0",
    "relative_tolerance = 0.001",
    "at_s = 0.5",
    "min_seed_fraction = 0.75",
    "",
    "[[criteria]]",
    "metric = \"particles_outside_world\"",
    "condition = \"at_most\"",
    "value = 0",
    "",
    "[[criteria]]",
    "metric = \"reservoir_energy\"",
    "condition = \"at_least\"",
    "value = -12.5",
    "at_s = 0",
};

/// Le même, sections et clés dans un autre ordre ; l'ordre des événements entre eux, et des
/// critères entre eux, ne change pas.
constexpr const char* shuffled_complete_scenario = R"([[criteria]]
min_seed_fraction = 0.75
at_s = 0.5
relative_tolerance = 0.001
value = 1000.0
condition = "equal_to"
metric = "total_energy"

[initial_population]
max_energy_j = 2.5
count = 40

[[events]]
energy_j = 7.5
velocity_m_s = [-1.5, 0.25]
position_m = [19.5, 3.5]
type = "add_particle"
time_s = 1.5

[[criteria]]
value = 0
condition = "at_most"
metric = "particles_outside_world"

[world]
exchange_period_s = 0.03
movement_period_s = 0.02
exchange_fraction = 1
exchange_range_m = 0.75
agitation = 0.25
max_speed_m_s = 2.5
total_energy_j = 1e3
topology = "walls"
size_m = [20, 11.5]
type = "particles"

[[events]]
particle = 12
type = "remove_particle"
time_s = 0

[[criteria]]
at_s = 0
value = -12.5
condition = "at_least"
metric = "reservoir_energy"

[scenario]
seeds = [9, 5000000000, 2]
duration_s = 1.5
name = "tout_2"

[[events]]
value = 3
parameter = "max_speed_m_s"
type = "set_parameter"
time_s = 0.000001
)";

std::string join_lines(const Lines& lines, const std::string& line_ending = "\n") {
  std::string contents;
  for (const std::string& line : lines) {
    contents += line + line_ending;
  }
  return contents;
}

}  // namespace

TEST_CASE("C1 T12 - exemple du mode d emploi", "[scenario][parsing][C1]") {
  // Ce que l'exemple n'écrit pas vaut ce que valent, sans rien écrire, Setup et Parameters.
  const Scenario expected{
      .name = "exemple",
      .end = Instant{5'000'000},
      .seeds = {1, 2, 3},
      .setup = {.space = Space{{30.0F, 30.0F}, Topology::Torus},
                .particle_count = 200,
                .total_energy = Energy{1000.0},
                .max_initial_energy = Energy{4.0}},
      .events = {{Instant{2'500'000}, AddParticle{{15.0F, 15.0F}, {}, Energy{3.0}}},
                 {Instant{4'000'000}, SetParameter{Parameter::Agitation, 0.5}}},
      .criteria = {{.metric = "total_energy",
                    .condition = Condition::EqualTo,
                    .value = 1000.0,
                    .relative_tolerance = 1e-12},
                   {.metric = "particles",
                    .condition = Condition::AtLeast,
                    .value = 201.0,
                    .time = Instant{3'000'000},
                    .min_seed_fraction = 0.95}}};
  CHECK(parsed_lines(documented_example) == describe(expected));
}

TEST_CASE("C1 T12 - chaque cle ecrite et dans un autre ordre", "[scenario][parsing][C1]") {
  const Scenario expected{
      .name = "tout_2",
      .end = Instant{1'500'000},
      .seeds = {9, 5'000'000'000, 2},
      .setup = {.space = Space{{20.0F, 11.5F}, Topology::Walls},
                .parameters = {.max_speed = 2.5,
                               .agitation = 0.25,
                               .exchange_range = 0.75,
                               .exchange_fraction = 1.0},
                .particle_count = 40,
                .total_energy = Energy{1000.0},
                .max_initial_energy = Energy{2.5},
                .movement_period = Step{20'000},
                .exchange_period = Step{30'000}},
      .events = {{Instant{1'500'000}, AddParticle{{19.5F, 3.5F}, {-1.5F, 0.25F}, Energy{7.5}}},
                 {Instant{0}, RemoveParticle{EntityId{12}}},
                 {Instant{1}, SetParameter{Parameter::MaxSpeed, 3.0}}},
      .criteria = {
          {.metric = "total_energy",
           .condition = Condition::EqualTo,
           .value = 1000.0,
           .relative_tolerance = 0.001,
           .time = Instant{500'000},
           .min_seed_fraction = 0.75},
          {.metric = "particles_outside_world", .condition = Condition::AtMost, .value = 0.0},
          {.metric = "reservoir_energy",
           .condition = Condition::AtLeast,
           .value = -12.5,
           .time = Instant{0}}}};
  const Lines description = describe(expected);
  CHECK(parsed_lines(join_lines(complete_scenario)) == description);
  CHECK(parsed_lines(shuffled_complete_scenario) == description);
  CHECK(parsed_lines(join_lines(complete_scenario, "\r\n")) == description);
  CHECK(parsed_lines("\xEF\xBB\xBF" + join_lines(complete_scenario)) == description);
}

// --- C2 : une faute à la fois -------------------------------------------------------------------

namespace {

struct TestCase {
  std::vector<Replacement> replacements{};
  std::string error{};  ///< « ligne clé »
};

/// Les refus de la table F, dans son ordre.
std::vector<TestCase> table_f_rejections() {
  const std::string syntax = "TOML mal formé";
  std::vector<TestCase> test_case{
      {{{3, "duration_s = 1,5"}}, "3 " + syntax},
      {{{3, "name = \"autre\""}}, "3 " + syntax},
      {{{2, "name = essai"}}, "2 " + syntax},
      {{{2, "name = \"essai"}}, "2 " + syntax},
      {{{4, "seeds = [9223372036854775808]"}}, "4 " + syntax},
      {{{7, "type ="}}, "7 " + syntax},
      {{{11, "[world]"}}, "11 " + syntax},
      {{{20, "[[criteria]"}}, "20 " + syntax},
      {{{20, "[criteria]"}}, "20 criteria"},
      {{{15, "[events]"}}, "15 events"},
      // Un nom d'avant T0.18 (section, valeur, clé) est inconnu, comme n'importe quel autre.
      {{{11, "[population_initiale]"}}, "11 population_initiale"},
      {{{1, ""}, {2, ""}, {3, ""}, {4, ""}}, "0 scenario"},
      {{{6, ""}, {7, ""}, {8, ""}, {9, ""}}, "0 world"},
      {{{20, ""}, {21, ""}, {22, ""}, {23, ""}, {24, ""}}, "0 criteria"},
      {{{2, ""}}, "1 scenario.name"},
      {{{3, "duration_s = 0.49"}}, "16 events.time_s"},
      {{{4, "seeds = [1,\n2,\n1]"}}, "6 scenario.seeds"},
      {{{7, "type = \"biome\""}}, "7 world.type"},
      {{{7, "type = \"biome\""}, {18, "x = 3"}, {21, "metric = \"biomass\""}}, "7 world.type"},
      {{{9, "total_energy_j = -1"}}, "9 world.total_energy_j"},
      {{{9, "total_energy_j = 79.9"}}, "13 initial_population.max_energy_j"},
      {{{10, "topology = \"sphere\""}}, "10 world.topology"},
      {{{10, "agitation = 1.5"}}, "10 world.agitation"},
      {{{10, "agitation = nan"}}, "10 world.agitation"},
      {{{10, "agitatoin = 0.1"}}, "10 world.agitatoin"},
      {{{10, "start_date = \"summer\""}}, "10 world.start_date"},
      {{{10, "movement_period_s = 0"}}, "10 world.movement_period_s"},
      {{{10, "movement_period_s = 0.3"}}, "3 scenario.duration_s"},
      {{{12, "count = 20.0"}}, "12 initial_population.count"},
      {{{12, "count = -1"}}, "12 initial_population.count"},
      {{{12, ""}}, "11 initial_population.count"},
      {{{16, ""}}, "15 events.time_s"},
      {{{16, "time_s = -0.5"}}, "16 events.time_s"},
      {{{16, "time_s = 1.000001"}}, "16 events.time_s"},
      {{{17, "type = \"kill\""}}, "17 events.type"},
      {{{18, "particle = 0"}}, "18 events.particle"},
      {{{19, "energy_j = 1"}}, "19 events.energy_j"},
      {{{17, "type = \"add_particle\""}, {18, "position_m = [8, 1]"}, {19, "energy_j = 1"}},
       "18 events.position_m"},
      {{{17, "type = \"add_particle\""}, {18, "position_m = [1, 1]"}, {19, "energy_j = -1"}},
       "19 events.energy_j"},
      {{{17, "type = \"add_particle\""}, {18, "position_m = [1, 1]"}, {19, ""}},
       "15 events.energy_j"},
      {{{17, "type = \"set_parameter\""}, {18, "parameter = \"max_speed\""}, {19, "value = 1"}},
       "18 events.parameter"},
      {{{17, "type = \"set_parameter\""}, {18, "parameter = \"agitation\""}, {19, "value = 2"}},
       "19 events.value"},
      {{{21, "metric = \"energy\""}}, "21 criteria.metric"},
      {{{22, "condition = \"au_moins\""}}, "22 criteria.condition"},
      {{{22, "condition = \"at_least\""}}, "24 criteria.relative_tolerance"},
      {{{23, ""}}, "20 criteria.value"},
      {{{23, "value = inf"}}, "23 criteria.value"},
      {{{24, "relative_tolerance = -1"}}, "24 criteria.relative_tolerance"},
      {{{24, "relative_tolerance = 1.5"}}, "24 criteria.relative_tolerance"},
      {{{25, "at_s = 1.01"}}, "25 criteria.at_s"},
      {{{25, "at_s = 0.015"}}, "25 criteria.at_s"},
      {{{25, "min_seed_fraction = 0"}}, "25 criteria.min_seed_fraction"},
      {{{25, "min_seed_fraction = 1.1"}}, "25 criteria.min_seed_fraction"},
      {{{25, "proportion_graines_min = 0.9"}}, "25 criteria.proportion_graines_min"},
  };
  for (const std::string& name :
       {std::string{"\"\""}, std::string{"\"Essai\""}, std::string{"\"été\""},
        std::string{"\"mon essai\""}, std::string{"\"2x\""}, "\"" + std::string(65, 'a') + "\"",
        std::string{"12"}}) {
    test_case.push_back({{{2, "name = " + name}}, "2 scenario.name"});
  }
  for (const char* const duration :
       {"0", "-1", "1000000000.01", "1.0000001", "0.505", "\"1\"", "true", "nan", "inf"}) {
    test_case.push_back({{{3, std::string{"duration_s = "} + duration}}, "3 scenario.duration_s"});
  }
  for (const char* const seeds :
       {"[]", "[1, 2, 1]", "[-1]", "[1.0]", "5", "\"absent_partout\"", "\"../x\""}) {
    test_case.push_back({{{4, std::string{"seeds = "} + seeds}}, "4 scenario.seeds"});
  }
  for (const char* const size : {"8", "[8]", "[8, 0]", "[8, \"8\"]"}) {
    test_case.push_back({{{8, std::string{"size_m = "} + size}}, "8 world.size_m"});
  }
  return test_case;
}

/// Hors de la fiche : ce que la table F ne montre pas.
std::vector<TestCase> other_rejections() {
  std::vector<TestCase> test_case{
      // Une clé hors de toute section, et une faute dans ce que décide un `world.type` inconnu.
      {{{1, "x = 1\n[scenario]"}}, "1 x"},
      // Deux sections d'avant T0.18, à côté des nouvelles : inconnues, et citées seules.
      {{{10, "[monde]"}}, "10 monde"},
      {{{25, "[[criteres]]"}}, "25 criteres"},
      {{{7, "type = \"biome\""}, {12, "count = -1"}, {16, "time_s = -1"}}, "7 world.type"},
      // La durée est refusée : l'événement, daté après elle, n'est pas en cause.
      {{{3, "duration_s = 0.495"}}, "3 scenario.duration_s"},
      {{{8, "size_m = [8, 8, 8]"}}, "8 world.size_m"},
      {{{8, "size_m = [8,\n0]"}}, "9 world.size_m"},
  };
  // Dans une liste de deux nombres, un élément qui n'en est pas un.
  const auto add = [&](const std::string& position, const std::string& velocity) {
    return std::vector<Replacement>{{17, "type = \"add_particle\""},
                                    {18, "position_m = " + position},
                                    {19, "energy_j = 1\nvelocity_m_s = " + velocity}};
  };
  test_case.push_back({add("[1, \"1\"]", "[0, 0]"), "18 events.position_m"});
  test_case.push_back({add("[1, 1]", "[true, 0]"), "20 events.velocity_m_s"});
  // Plus loin que ne va un float.
  test_case.push_back({add("[1, 1e300]", "[0, 0]"), "18 events.position_m"});
  // Tous les noms que Windows se réserve.
  std::vector<std::string> reserved_names{"con", "prn", "aux", "nul"};
  for (int number = 1; number <= 9; ++number) {
    reserved_names.push_back("com" + std::to_string(number));
    reserved_names.push_back("lpt" + std::to_string(number));
  }
  for (const std::string& name : reserved_names) {
    test_case.push_back({{{2, "name = \"" + name + "\""}}, "2 scenario.name"});
  }
  return test_case;
}

}  // namespace

TEST_CASE("C2 T12 - refus de la table F avec leur ligne", "[scenario][parsing][C2]") {
  // Le texte de départ est juste : chaque refus vient donc de ce qu'on y change.
  REQUIRE(errors_in(scenario_with({})) == Lines{});
  std::vector<TestCase> all = table_f_rejections();
  const std::vector<TestCase> others = other_rejections();
  all.insert(all.end(), others.begin(), others.end());
  for (const TestCase& test_case : all) {
    INFO(describe_replacements(test_case.replacements));
    CHECK(errors_in(scenario_with(test_case.replacements)) == Lines{test_case.error});
  }
}

TEST_CASE("C2 T12 - textes acceptes de la table F", "[scenario][parsing][C2]") {
  const std::vector<std::vector<Replacement>> accepted{
      {{2, "name = \"" + std::string(64, 'a') + "\""}},
      {{2, "name = \"com10\""}},
      {{3, "duration_s = 0.5"}},
      {{3, "duration_s = 1000000000"}},
      {{4, "seeds = [0, 9223372036854775807]"}},
      {{8, "size_m = [0.001, 1000000]"}},
      {{9, "total_energy_j = 80"}},
      {{10, "movement_period_s = 0.5"}},
      {{16, "time_s = 0"}},
      {{16, "time_s = 0.123456"}},
      {{16, "time_s = 1"}},
      {{25, "at_s = 1"}},
      {{10, "topology = \"torus\""}},
      {{10, "topology = \"walls\""},
       {17, "type = \"add_particle\""},
       {18, "position_m = [8, 1]"},
       {19, "energy_j = 1"}},
  };
  for (const std::vector<Replacement>& replacements : accepted) {
    INFO(describe_replacements(replacements));
    CHECK(errors_in(scenario_with(replacements)) == Lines{});
  }
  // Le tore écrit en toutes lettres est celui qu'on a sans rien écrire.
  CHECK(parsed_lines(scenario_with({{10, "topology = \"torus\""}})) ==
        parsed_lines(scenario_with({})));
  // Fins de ligne CRLF, et fichier précédé d'un BOM : le numéro de ligne reste juste.
  const std::string faulty = scenario_with({{21, "metric = \"energy\""}});
  std::string with_crlf;
  for (const char byte : faulty) {
    with_crlf += byte == '\n' ? std::string{"\r\n"} : std::string{byte};
  }
  CHECK(errors_in(with_crlf) == Lines{"21 criteria.metric"});
  CHECK(errors_in("\xEF\xBB\xBF" + faulty) == Lines{"21 criteria.metric"});
}

namespace {

/// Clés obligatoires dans leur section, d'après les tables de « scenarios/README.md ».
const std::set<std::string> required_keys{"scenario.name",
                                          "scenario.duration_s",
                                          "scenario.seeds",
                                          "world.type",
                                          "world.size_m",
                                          "world.total_energy_j",
                                          "events.time_s",
                                          "events.type",
                                          "events.particle",
                                          "events.position_m",
                                          "events.energy_j",
                                          "events.parameter",
                                          "events.value",
                                          "criteria.metric",
                                          "criteria.condition",
                                          "criteria.value",
                                          "initial_population.count",
                                          "initial_population.max_energy_j"};

/// Ces deux clés décident de ce que sont les autres : sans elles, leur section n'est pas regardée.
const std::set<std::string> decisive_keys{"world.type", "events.type"};

}  // namespace

TEST_CASE("C2 T12 - chaque cle du mode d emploi est controlee", "[scenario][parsing][C2]") {
  REQUIRE(errors_in(join_lines(complete_scenario)) == Lines{});
  std::string section;
  std::size_t header_line = 0;
  std::size_t key_count = 0;
  for (std::size_t index = 0; index < complete_scenario.size(); ++index) {
    const std::string& line = complete_scenario[index];
    const std::string number = std::to_string(index + 1);
    if (line.starts_with("[")) {
      section = line.substr(line.find_last_of('[') + 1);
      section.erase(section.find(']'));
      header_line = index + 1;
      continue;
    }
    const std::size_t equals_sign = line.find(" = ");
    if (equals_sign == std::string::npos) {
      continue;
    }
    ++key_count;
    const std::string key = section + "." + line.substr(0, equals_sign);
    INFO("ligne " << number << ", " << key);

    // Une valeur du mauvais type : jamais convertie, et une seule faute.
    Lines modified = complete_scenario;
    modified[index] = line.substr(0, equals_sign) + " = true";
    CHECK(errors_in(join_lines(modified)) == Lines{number + " " + key});

    // Une lettre de trop dans le nom de la clé : elle est inconnue, et la vraie manque si elle est
    // obligatoire.
    modified[index] = line.substr(0, equals_sign) + "x" + line.substr(equals_sign);
    Lines expected_values;
    if (required_keys.contains(key)) {
      expected_values.push_back(std::to_string(header_line) + " " + key);
    }
    if (!decisive_keys.contains(key)) {
      expected_values.push_back(number + " " + key + "x");
    }
    CHECK(errors_in(join_lines(modified)) == expected_values);
  }
  CHECK(key_count == 40);  // toutes ont bien été essayées
}

// --- C3 : plusieurs fautes ----------------------------------------------------------------------

namespace {

constexpr const char* table_g = R"([world]
type = "particles"
zeta = 1
size_m = [8, 8]
alpha = 2
total_energy_j = -5
agitation = nan

[scenario]
name = "Essai"
duration_s = 1
seeds = "absent"

[[criteria]]
metric = "energy"
condition = "equal_to"

[[criteria]]
metric = "particles"
condition = "at_least"
value = true
)";

Lines lines_of(const std::string& contents) {
  Lines lines;
  std::istringstream stream{contents};
  for (std::string line; std::getline(stream, line);) {
    lines.push_back(line);
  }
  return lines;
}

}  // namespace

TEST_CASE("C3 T12 - table G dans l ordre du fichier", "[scenario][parsing][C3]") {
  CHECK(errors_in(table_g) == Lines{"3 world.zeta", "5 world.alpha", "6 world.total_energy_j",
                                    "7 world.agitation", "10 scenario.name", "12 scenario.seeds",
                                    "14 criteria.value", "15 criteria.metric",
                                    "21 criteria.value"});
  // Un fichier vide : trois fautes de ligne 0, dans un ordre libre.
  Lines sections = errors_in("");
  std::sort(sections.begin(), sections.end());
  CHECK(sections == Lines{"0 criteria", "0 scenario", "0 world"});
  // Une section absente passe devant ; une faute de syntaxe est seule.
  CHECK(errors_in(
            scenario_with({{8, "size_m = 8"}, {20, ""}, {21, ""}, {22, ""}, {23, ""}, {24, ""}})) ==
        Lines{"0 criteria", "8 world.size_m"});
  CHECK(errors_in(scenario_with({{2, "name = \"Essai\""}, {24, "relative_tolerance = 1,5"}})) ==
        Lines{"24 TOML mal formé"});
  // D'un événement de type inconnu, il reste sa date à juger, et rien d'autre.
  CHECK(errors_in(scenario_with(
            {{16, "time_s = -1"}, {17, "type = \"kill\""}, {18, "x = 0"}, {25, "y = 0"}})) ==
        Lines{"16 events.time_s", "17 events.type", "25 criteria.y"});
}

TEST_CASE("C3 T12 - texte d une erreur et liste vide", "[scenario][parsing][C3]") {
  using alife::scenario::error_text;
  const std::filesystem::path path = std::filesystem::path{"a"} / "b.toml";
  const Error with_line{path, 3, "message"};
  const Error without_line{std::filesystem::path{u8"forêt/c.toml"}, 0, "scenario : manque"};
  CHECK(error_text(with_line) == "a/b.toml:3: message");
  CHECK(error_text(without_line) == "forêt/c.toml: scenario : manque");

  const ScenarioRejected rejection{std::vector<Error>{without_line, with_line}};
  CHECK(lines_of(rejection.what()) ==
        Lines{"forêt/c.toml: scenario : manque", "a/b.toml:3: message"});
  REQUIRE(rejection.errors().size() == 2);
  CHECK(rejection.errors()[1].message == "message");
  CHECK(thrown_by([] { return ScenarioRejected{std::vector<Error>{}}; }) ==
        Thrown::InvalidArgument);
}
