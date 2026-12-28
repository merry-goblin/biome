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
using alife::command::SetParameter;
using alife::command::RemoveParticle;
using alife::scenario::Condition;
using alife::scenario::Error;
using alife::scenario::Scenario;
using alife::scenario::ScenarioRejected;
using alife::world::Parameter;

// --- C1 : un scénario juste ---------------------------------------------------------------------

/// L'exemple de « scenarios/README.md », avec une liste de graines.
constexpr const char* documented_example = R"([scenario]
nom = "exemple"
duree_s = 5
graines = [1, 2, 3]             # ou une liste : [1, 2, 3]

[monde]
type = "particules"
taille_m = [30, 30]
energie_totale_j = 1000

[population_initiale]
nombre = 200
energie_max_j = 4

[[evenements]]                  # autant de blocs que d'événements
date_s = 2.5
type = "ajouter_particule"
position_m = [15, 15]
energie_j = 3

[[evenements]]
date_s = 4
type = "modifier_parametre"
parametre = "agitation"
valeur = 0.5

[[criteres]]                    # autant de blocs que de critères
metrique = "energie_totale"
condition = "constant_a"
valeur = 1000
tolerance_relative = 1e-12

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = 201
au_s = 3
proportion_graines_min = 0.95
)";

/// Chaque clé du mode d'emploi y est écrite, avec une valeur qui n'est pas celle par défaut. Les
/// événements ne sont pas dans l'ordre du temps.
const Lines complete_scenario{
    "[scenario]",
    "nom = \"tout_2\"",
    "duree_s = 1.5",
    "graines = [9, 5000000000, 2]",
    "",
    "[monde]",
    "type = \"particules\"",
    "taille_m = [20, 11.5]",
    "topologie = \"murs\"",
    "energie_totale_j = 1e3",
    "vitesse_max_m_s = 2.5",
    "agitation = 0.25",
    "portee_echange_m = 0.75",
    "part_echangee = 1",
    "periode_mouvement_s = 0.02",
    "periode_echange_s = 0.03",
    "",
    "[population_initiale]",
    "nombre = 40",
    "energie_max_j = 2.5",
    "",
    "[[evenements]]",
    "date_s = 1.5",
    "type = \"ajouter_particule\"",
    "position_m = [19.5, 3.5]",
    "vitesse_m_s = [-1.5, 0.25]",
    "energie_j = 7.5",
    "",
    "[[evenements]]",
    "date_s = 0",
    "type = \"retirer_particule\"",
    "particule = 12",
    "",
    "[[evenements]]",
    "date_s = 0.000001",
    "type = \"modifier_parametre\"",
    "parametre = \"vitesse_max_m_s\"",
    "valeur = 3",
    "",
    "[[criteres]]",
    "metrique = \"energie_totale\"",
    "condition = \"constant_a\"",
    "valeur = 1000.0",
    "tolerance_relative = 0.001",
    "au_s = 0.5",
    "proportion_graines_min = 0.75",
    "",
    "[[criteres]]",
    "metrique = \"particules_hors_monde\"",
    "condition = \"au_plus\"",
    "valeur = 0",
    "",
    "[[criteres]]",
    "metrique = \"energie_reservoir\"",
    "condition = \"au_moins\"",
    "valeur = -12.5",
    "au_s = 0",
};

/// Le même, sections et clés dans un autre ordre ; l'ordre des événements entre eux, et des
/// critères entre eux, ne change pas.
constexpr const char* shuffled_complete_scenario = R"([[criteres]]
proportion_graines_min = 0.75
au_s = 0.5
tolerance_relative = 0.001
valeur = 1000.0
condition = "constant_a"
metrique = "energie_totale"

[population_initiale]
energie_max_j = 2.5
nombre = 40

[[evenements]]
energie_j = 7.5
vitesse_m_s = [-1.5, 0.25]
position_m = [19.5, 3.5]
type = "ajouter_particule"
date_s = 1.5

[[criteres]]
valeur = 0
condition = "au_plus"
metrique = "particules_hors_monde"

[monde]
periode_echange_s = 0.03
periode_mouvement_s = 0.02
part_echangee = 1
portee_echange_m = 0.75
agitation = 0.25
vitesse_max_m_s = 2.5
energie_totale_j = 1e3
topologie = "murs"
taille_m = [20, 11.5]
type = "particules"

[[evenements]]
particule = 12
type = "retirer_particule"
date_s = 0

[[criteres]]
au_s = 0
valeur = -12.5
condition = "au_moins"
metrique = "energie_reservoir"

[scenario]
graines = [9, 5000000000, 2]
duree_s = 1.5
nom = "tout_2"

[[evenements]]
valeur = 3
parametre = "vitesse_max_m_s"
type = "modifier_parametre"
date_s = 0.000001
)";

std::string join_lines(const Lines& lines, const std::string& line_ending = "\n") {
  std::string contents;
  for (const std::string& line : lines) {
    contents += line + line_ending;
  }
  return contents;
}

}  // namespace

TEST_CASE("C1 T12 - exemple du mode d emploi", "[scenario][lecture][C1]") {
  // Ce que l'exemple n'écrit pas vaut ce que valent, sans rien écrire, Depart et Parametres.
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
      .criteria = {{.metric = "energie_totale",
                    .condition = Condition::EqualTo,
                    .value = 1000.0,
                    .relative_tolerance = 1e-12},
                   {.metric = "particules",
                    .condition = Condition::AtLeast,
                    .value = 201.0,
                    .time = Instant{3'000'000},
                    .min_seed_fraction = 0.95}}};
  CHECK(parsed_lines(documented_example) == describe(expected));
}

TEST_CASE("C1 T12 - chaque cle ecrite et dans un autre ordre", "[scenario][lecture][C1]") {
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
      .events = {{Instant{1'500'000},
                      AddParticle{{19.5F, 3.5F}, {-1.5F, 0.25F}, Energy{7.5}}},
                     {Instant{0}, RemoveParticle{EntityId{12}}},
                     {Instant{1}, SetParameter{Parameter::MaxSpeed, 3.0}}},
      .criteria = {
          {.metric = "energie_totale",
           .condition = Condition::EqualTo,
           .value = 1000.0,
           .relative_tolerance = 0.001,
           .time = Instant{500'000},
           .min_seed_fraction = 0.75},
          {.metric = "particules_hors_monde", .condition = Condition::AtMost, .value = 0.0},
          {.metric = "energie_reservoir",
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
      {{{3, "duree_s = 1,5"}}, "3 " + syntax},
      {{{3, "nom = \"autre\""}}, "3 " + syntax},
      {{{2, "nom = essai"}}, "2 " + syntax},
      {{{2, "nom = \"essai"}}, "2 " + syntax},
      {{{4, "graines = [9223372036854775808]"}}, "4 " + syntax},
      {{{7, "type ="}}, "7 " + syntax},
      {{{11, "[monde]"}}, "11 " + syntax},
      {{{20, "[[criteres]"}}, "20 " + syntax},
      {{{20, "[criteres]"}}, "20 criteres"},
      {{{15, "[evenements]"}}, "15 evenements"},
      {{{11, "[population_initial]"}}, "11 population_initial"},
      {{{1, ""}, {2, ""}, {3, ""}, {4, ""}}, "0 scenario"},
      {{{6, ""}, {7, ""}, {8, ""}, {9, ""}}, "0 monde"},
      {{{20, ""}, {21, ""}, {22, ""}, {23, ""}, {24, ""}}, "0 criteres"},
      {{{2, ""}}, "1 scenario.nom"},
      {{{3, "duree_s = 0.49"}}, "16 evenements.date_s"},
      {{{4, "graines = [1,\n2,\n1]"}}, "6 scenario.graines"},
      {{{7, "type = \"biome\""}}, "7 monde.type"},
      {{{7, "type = \"biome\""}, {18, "x = 3"}, {21, "metrique = \"biomasse\""}}, "7 monde.type"},
      {{{9, "energie_totale_j = -1"}}, "9 monde.energie_totale_j"},
      {{{9, "energie_totale_j = 79.9"}}, "13 population_initiale.energie_max_j"},
      {{{10, "topologie = \"sphere\""}}, "10 monde.topologie"},
      {{{10, "agitation = 1.5"}}, "10 monde.agitation"},
      {{{10, "agitation = nan"}}, "10 monde.agitation"},
      {{{10, "agitatoin = 0.1"}}, "10 monde.agitatoin"},
      {{{10, "date_depart = \"ete\""}}, "10 monde.date_depart"},
      {{{10, "periode_mouvement_s = 0"}}, "10 monde.periode_mouvement_s"},
      {{{10, "periode_mouvement_s = 0.3"}}, "3 scenario.duree_s"},
      {{{12, "nombre = 20.0"}}, "12 population_initiale.nombre"},
      {{{12, "nombre = -1"}}, "12 population_initiale.nombre"},
      {{{12, ""}}, "11 population_initiale.nombre"},
      {{{16, ""}}, "15 evenements.date_s"},
      {{{16, "date_s = -0.5"}}, "16 evenements.date_s"},
      {{{16, "date_s = 1.000001"}}, "16 evenements.date_s"},
      {{{17, "type = \"tuer\""}}, "17 evenements.type"},
      {{{18, "particule = 0"}}, "18 evenements.particule"},
      {{{19, "energie_j = 1"}}, "19 evenements.energie_j"},
      {{{17, "type = \"ajouter_particule\""}, {18, "position_m = [8, 1]"}, {19, "energie_j = 1"}},
       "18 evenements.position_m"},
      {{{17, "type = \"ajouter_particule\""}, {18, "position_m = [1, 1]"}, {19, "energie_j = -1"}},
       "19 evenements.energie_j"},
      {{{17, "type = \"ajouter_particule\""}, {18, "position_m = [1, 1]"}, {19, ""}},
       "15 evenements.energie_j"},
      {{{17, "type = \"modifier_parametre\""}, {18, "parametre = \"vitesse\""}, {19, "valeur = 1"}},
       "18 evenements.parametre"},
      {{{17, "type = \"modifier_parametre\""},
        {18, "parametre = \"agitation\""},
        {19, "valeur = 2"}},
       "19 evenements.valeur"},
      {{{21, "metrique = \"energie\""}}, "21 criteres.metrique"},
      {{{22, "condition = \"superieur_a\""}}, "22 criteres.condition"},
      {{{22, "condition = \"au_moins\""}}, "24 criteres.tolerance_relative"},
      {{{23, ""}}, "20 criteres.valeur"},
      {{{23, "valeur = inf"}}, "23 criteres.valeur"},
      {{{24, "tolerance_relative = -1"}}, "24 criteres.tolerance_relative"},
      {{{24, "tolerance_relative = 1.5"}}, "24 criteres.tolerance_relative"},
      {{{25, "au_s = 1.01"}}, "25 criteres.au_s"},
      {{{25, "au_s = 0.015"}}, "25 criteres.au_s"},
      {{{25, "proportion_graines_min = 0"}}, "25 criteres.proportion_graines_min"},
      {{{25, "proportion_graines_min = 1.1"}}, "25 criteres.proportion_graines_min"},
      {{{25, "proportion_graine_min = 0.9"}}, "25 criteres.proportion_graine_min"},
  };
  for (const std::string& name :
       {std::string{"\"\""}, std::string{"\"Essai\""}, std::string{"\"été\""},
        std::string{"\"mon essai\""}, std::string{"\"2x\""}, "\"" + std::string(65, 'a') + "\"",
        std::string{"12"}}) {
    test_case.push_back({{{2, "nom = " + name}}, "2 scenario.nom"});
  }
  for (const char* const duration :
       {"0", "-1", "1000000000.01", "1.0000001", "0.505", "\"1\"", "true", "nan", "inf"}) {
    test_case.push_back({{{3, std::string{"duree_s = "} + duration}}, "3 scenario.duree_s"});
  }
  for (const char* const seeds :
       {"[]", "[1, 2, 1]", "[-1]", "[1.0]", "5", "\"absent_partout\"", "\"../x\""}) {
    test_case.push_back({{{4, std::string{"graines = "} + seeds}}, "4 scenario.graines"});
  }
  for (const char* const size : {"8", "[8]", "[8, 0]", "[8, \"8\"]"}) {
    test_case.push_back({{{8, std::string{"taille_m = "} + size}}, "8 monde.taille_m"});
  }
  return test_case;
}

/// Hors de la fiche : ce que la table F ne montre pas.
std::vector<TestCase> other_rejections() {
  std::vector<TestCase> test_case{
      // Une clé hors de toute section, et une faute dans ce que décide un `monde.type` inconnu.
      {{{1, "x = 1\n[scenario]"}}, "1 x"},
      {{{7, "type = \"biome\""}, {12, "nombre = -1"}, {16, "date_s = -1"}}, "7 monde.type"},
      // La durée est refusée : l'événement, daté après elle, n'est pas en cause.
      {{{3, "duree_s = 0.495"}}, "3 scenario.duree_s"},
      {{{8, "taille_m = [8, 8, 8]"}}, "8 monde.taille_m"},
      {{{8, "taille_m = [8,\n0]"}}, "9 monde.taille_m"},
  };
  // Dans une liste de deux nombres, un élément qui n'en est pas un.
  const auto add = [&](const std::string& position, const std::string& velocity) {
    return std::vector<Replacement>{{17, "type = \"ajouter_particule\""},
                                     {18, "position_m = " + position},
                                     {19, "energie_j = 1\nvitesse_m_s = " + velocity}};
  };
  test_case.push_back({add("[1, \"1\"]", "[0, 0]"), "18 evenements.position_m"});
  test_case.push_back({add("[1, 1]", "[true, 0]"), "20 evenements.vitesse_m_s"});
  // Plus loin que ne va un float.
  test_case.push_back({add("[1, 1e300]", "[0, 0]"), "18 evenements.position_m"});
  // Tous les noms que Windows se réserve.
  std::vector<std::string> reserved_names{"con", "prn", "aux", "nul"};
  for (int number = 1; number <= 9; ++number) {
    reserved_names.push_back("com" + std::to_string(number));
    reserved_names.push_back("lpt" + std::to_string(number));
  }
  for (const std::string& name : reserved_names) {
    test_case.push_back({{{2, "nom = \"" + name + "\""}}, "2 scenario.nom"});
  }
  return test_case;
}

}  // namespace

TEST_CASE("C2 T12 - refus de la table F avec leur ligne", "[scenario][lecture][C2]") {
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

TEST_CASE("C2 T12 - textes acceptes de la table F", "[scenario][lecture][C2]") {
  const std::vector<std::vector<Replacement>> accepted{
      {{2, "nom = \"" + std::string(64, 'a') + "\""}},
      {{2, "nom = \"com10\""}},
      {{3, "duree_s = 0.5"}},
      {{3, "duree_s = 1000000000"}},
      {{4, "graines = [0, 9223372036854775807]"}},
      {{8, "taille_m = [0.001, 1000000]"}},
      {{9, "energie_totale_j = 80"}},
      {{10, "periode_mouvement_s = 0.5"}},
      {{16, "date_s = 0"}},
      {{16, "date_s = 0.123456"}},
      {{16, "date_s = 1"}},
      {{25, "au_s = 1"}},
      {{10, "topologie = \"murs\""},
       {17, "type = \"ajouter_particule\""},
       {18, "position_m = [8, 1]"},
       {19, "energie_j = 1"}},
  };
  for (const std::vector<Replacement>& replacements : accepted) {
    INFO(describe_replacements(replacements));
    CHECK(errors_in(scenario_with(replacements)) == Lines{});
  }
  // Fins de ligne CRLF, et fichier précédé d'un BOM : le numéro de ligne reste juste.
  const std::string faulty = scenario_with({{21, "metrique = \"energie\""}});
  std::string with_crlf;
  for (const char byte : faulty) {
    with_crlf += byte == '\n' ? std::string{"\r\n"} : std::string{byte};
  }
  CHECK(errors_in(with_crlf) == Lines{"21 criteres.metrique"});
  CHECK(errors_in("\xEF\xBB\xBF" + faulty) == Lines{"21 criteres.metrique"});
}

namespace {

/// Clés obligatoires dans leur section, d'après les tables de « scenarios/README.md ».
const std::set<std::string> required_keys{"scenario.nom",
                                              "scenario.duree_s",
                                              "scenario.graines",
                                              "monde.type",
                                              "monde.taille_m",
                                              "monde.energie_totale_j",
                                              "evenements.date_s",
                                              "evenements.type",
                                              "evenements.particule",
                                              "evenements.position_m",
                                              "evenements.energie_j",
                                              "evenements.parametre",
                                              "evenements.valeur",
                                              "criteres.metrique",
                                              "criteres.condition",
                                              "criteres.valeur",
                                              "population_initiale.nombre",
                                              "population_initiale.energie_max_j"};

/// Ces deux clés décident de ce que sont les autres : sans elles, leur section n'est pas regardée.
const std::set<std::string> decisive_keys{"monde.type", "evenements.type"};

}  // namespace

TEST_CASE("C2 T12 - chaque cle du mode d emploi est controlee", "[scenario][lecture][C2]") {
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

constexpr const char* table_g = R"([monde]
type = "particules"
zeta = 1
taille_m = [8, 8]
alpha = 2
energie_totale_j = -5
agitation = nan

[scenario]
nom = "Essai"
duree_s = 1
graines = "absent"

[[criteres]]
metrique = "energie"
condition = "constant_a"

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = true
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

TEST_CASE("C3 T12 - table G dans l ordre du fichier", "[scenario][lecture][C3]") {
  CHECK(errors_in(table_g) == Lines{"3 monde.zeta", "5 monde.alpha", "6 monde.energie_totale_j",
                                     "7 monde.agitation", "10 scenario.nom", "12 scenario.graines",
                                     "14 criteres.valeur", "15 criteres.metrique",
                                     "21 criteres.valeur"});
  // Un fichier vide : trois fautes de ligne 0, dans un ordre libre.
  Lines sections = errors_in("");
  std::sort(sections.begin(), sections.end());
  CHECK(sections == Lines{"0 criteres", "0 monde", "0 scenario"});
  // Une section absente passe devant ; une faute de syntaxe est seule.
  CHECK(errors_in(scenario_with(
            {{8, "taille_m = 8"}, {20, ""}, {21, ""}, {22, ""}, {23, ""}, {24, ""}})) ==
        Lines{"0 criteres", "8 monde.taille_m"});
  CHECK(errors_in(scenario_with({{2, "nom = \"Essai\""}, {24, "tolerance_relative = 1,5"}})) ==
        Lines{"24 TOML mal formé"});
  // D'un événement de type inconnu, il reste sa date à juger, et rien d'autre.
  CHECK(errors_in(scenario_with(
            {{16, "date_s = -1"}, {17, "type = \"tuer\""}, {18, "x = 0"}, {25, "y = 0"}})) ==
        Lines{"16 evenements.date_s", "17 evenements.type", "25 criteres.y"});
}

TEST_CASE("C3 T12 - texte d une erreur et liste vide", "[scenario][lecture][C3]") {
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
  CHECK(thrown_by([] { return ScenarioRejected{std::vector<Error>{}}; }) == Thrown::InvalidArgument);
}
