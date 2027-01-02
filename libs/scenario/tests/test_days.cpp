// SPDX-License-Identifier: MIT
// Le temps en jours dans un scénario, la date de départ et le profil (tranche T1.3) : valeurs
// exactes et refus (C3, table J), paires de clés (C4, table P), même scénario en jours et en
// secondes (C5). Le format, clé par clé : « scenarios/README.md », « Temps en jours ».
//
// Les textes partent de scenario_with (scenario_helpers.hpp). Ses lignes libres : 5 dans
// [scenario], 10 dans [world], 19 dans [[events]], 25 dans [[criteria]].

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/time.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "scenario_helpers.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::metrics::Registry;
using alife::scenario::Error;
using alife::scenario::Finding;
using alife::scenario::parse_scenario;
using alife::scenario::read_scenario;
using alife::scenario::run_seed;
using alife::scenario::Scenario;
using alife::scenario::SeedResult;

using Replacements = std::vector<Replacement>;

/// Une des dates lues, en microsecondes ; ou les fautes, si le texte est refusé.
Lines instant_in(const Replacements& replacements,
                 const std::function<std::optional<Instant>(const Scenario&)>& choose) {
  Lines lines;
  for (const Error& item : errors_from([&] {
         const std::optional<Instant> instant =
             choose(parse_scenario(scenario_with(replacements), "essai.toml"));
         lines.push_back(instant ? to_text(instant->microseconds()) : "aucune");
         return 0;
       })) {
    lines.push_back("faute " + digest(item));
  }
  return lines;
}

std::optional<Instant> end_of(const Scenario& scenario) {
  return scenario.end;
}
std::optional<Instant> start_of(const Scenario& scenario) {
  return scenario.start;
}
std::optional<Instant> event_time_of(const Scenario& scenario) {
  return scenario.events.at(0).time;
}
std::optional<Instant> criterion_time_of(const Scenario& scenario) {
  return scenario.criteria.at(0).time;
}

/// Le texte de la seule faute ; sinon, ce qu'il y a à la place.
std::string only_message(const Replacements& replacements) {
  const std::vector<Error> errors =
      errors_from([&] { return parse_scenario(scenario_with(replacements), "essai.toml"); });
  return errors.size() == 1 ? errors[0].message : std::to_string(errors.size()) + " fautes";
}

bool contains(const std::string& message, const std::string& piece) {
  return message.find(piece) != std::string::npos;
}

/// La durée, écrite en jours.
Replacement duration(const std::string& days) {
  return {3, "duration_days = " + days};
}

/// Valeurs qui ne sont ni un nombre fini, ni positives, ni entières en microsecondes.
const std::vector<std::string> never_a_date{"-1",   "-0.1",       "nan",   "inf",
                                            "-inf", "\"1\"",      "true",  "[1]",
                                            "1e-9", "0.00000001", "1e300", "0.33333333"};

}  // namespace

// --- C3 : table J --------------------------------------------------------------------------------

TEST_CASE("C3 T1.3 - table J durees en jours", "[scenario][days][C3]") {
  const Replacement fine_step{10, "movement_period_s = 0.000001"};
  CHECK(instant_in({duration("0.05")}, end_of) == Lines{"12000000"});
  CHECK(instant_in({duration("1")}, end_of) == Lines{"240000000"});
  CHECK(instant_in({duration("1.0")}, end_of) == Lines{"240000000"});
  CHECK(instant_in({duration("4000000")}, end_of) == Lines{"960000000000000"});
  // Un tiers de jour, à sept décimales : juste, mais pas un multiple de 10 ms.
  CHECK(instant_in({duration("0.3333333")}, end_of) == Lines{"faute 3 scenario.duration_days"});
  CHECK(instant_in({duration("0.3333333"), {10, "movement_period_s = 0.000024"}}, end_of) ==
        Lines{"79999992"});
  // 2 400 us : l'événement, daté après, n'est pas en cause.
  CHECK(instant_in({duration("0.00001")}, end_of) == Lines{"faute 3 scenario.duration_days"});
  CHECK(instant_in({duration("0.00001"), {16, "time_s = 0"}, fine_step}, end_of) == Lines{"2400"});
  // Avec des pas de 1 us, il ne reste que les fautes de la valeur elle-même.
  Lines rejected = never_a_date;
  rejected.insert(rejected.end(), {"0", "0.0", "4000000.1", "4000001"});
  for (const std::string& value : rejected) {
    INFO(value);
    CHECK(instant_in({duration(value), fine_step}, end_of) ==
          Lines{"faute 3 scenario.duration_days"});
  }
}

TEST_CASE("C3 T1.3 - table J dates d evenement en jours", "[scenario][days][C3]") {
  const auto event_at = [](const std::string& days) {
    return instant_in({duration("0.05"), {16, "time_days = " + days}}, event_time_of);
  };
  CHECK(event_at("0") == Lines{"0"});
  CHECK(event_at("0.05") == Lines{"12000000"});
  CHECK(event_at("0.025") == Lines{"6000000"});
  CHECK(event_at("0.00000005") == Lines{"12"});
  Lines rejected = never_a_date;
  rejected.insert(rejected.end(), {"0.0500001", "1", "4000000.1"});
  for (const std::string& value : rejected) {
    INFO(value);
    CHECK(event_at(value) == Lines{"faute 16 events.time_days"});
  }
  // D'un bloc à l'autre, les unités se mélangent : 0,0025 jour fait 0,6 s, et 0,005 jour 1,2 s.
  CHECK(instant_in({{16, "time_days = 0.0025"}}, event_time_of) == Lines{"600000"});
  CHECK(instant_in({{16, "time_days = 0.005"}}, event_time_of) ==
        Lines{"faute 16 events.time_days"});
  CHECK(instant_in({duration("0.05"), {16, "time_s = 12"}}, event_time_of) == Lines{"12000000"});
  CHECK(instant_in({duration("0.05"), {16, "time_s = 12.01"}}, event_time_of) ==
        Lines{"faute 16 events.time_s"});
}

TEST_CASE("C3 T1.3 - table J dates de critere en jours", "[scenario][days][C3]") {
  const auto criterion_at = [](const std::string& days) {
    return instant_in({duration("0.05"), {25, "at_days = " + days}}, criterion_time_of);
  };
  CHECK(criterion_at("0") == Lines{"0"});
  CHECK(criterion_at("0.025") == Lines{"6000000"});
  CHECK(criterion_at("0.05") == Lines{"12000000"});
  Lines rejected = never_a_date;
  // 2,4 ms : pas la date d'une mesure. 0,06 jour : après la fin.
  rejected.insert(rejected.end(), {"0.00001", "0.06"});
  for (const std::string& value : rejected) {
    INFO(value);
    CHECK(criterion_at(value) == Lines{"faute 25 criteria.at_days"});
  }
  CHECK(instant_in({duration("0.05"), {25, "at_s = 6"}}, criterion_time_of) == Lines{"6000000"});
}

TEST_CASE("C3 T1.3 - table J date de depart", "[scenario][days][C3]") {
  const auto starting = [](const std::string& days) {
    return instant_in({{5, "start_day = " + days}}, start_of);
  };
  CHECK(instant_in({}, start_of) == Lines{"0"});
  CHECK(starting("0") == Lines{"0"});
  CHECK(starting("0.25") == Lines{"60000000"});
  CHECK(starting("6") == Lines{"1440000000"});
  CHECK(starting("23.9999999") == Lines{"5759999976"});
  Lines rejected = never_a_date;
  rejected.insert(rejected.end(), {"24", "24.0", "25", "23.99999999", "\"0\""});
  for (const std::string& value : rejected) {
    INFO(value);
    CHECK(starting(value) == Lines{"faute 5 scenario.start_day"});
  }
  // Une date se compte depuis le début de la simulation, quel que soit le départ.
  CHECK(instant_in({{5, "start_day = 23.5"}, {16, "time_days = 0.0025"}}, event_time_of) ==
        Lines{"600000"});
}

TEST_CASE("C3 T1.3 - sept decimales de jour sont exactes", "[scenario][days][C3][property]") {
  // Le même nombre comme durée, comme date d'événement et comme date de critère.
  const auto check = [](std::int64_t count) {
    std::string decimals = std::to_string(count % 10'000'000);
    decimals.insert(0, 7 - decimals.size(), '0');
    const std::string days = std::to_string(count / 10'000'000) + "." + decimals;
    const std::int64_t expected = 24 * count;
    const Replacements replacements{{3, "duration_days = " + days},
                                    {10, "movement_period_s = 0.000001"},
                                    {16, "time_days = " + days},
                                    {25, "at_days = " + days}};
    for (const auto& choose : {end_of, event_time_of, criterion_time_of}) {
      if (instant_in(replacements, choose) != Lines{to_text(expected)}) {
        return false;
      }
    }
    // Comme date de départ : la même règle, dans l'année.
    const std::string in_year = std::to_string(count / 10'000'000 % 24) + "." + decimals;
    return instant_in({{5, "start_day = " + in_year}}, start_of) ==
           Lines{to_text(expected % 5'760'000'000)};
  };
  constexpr std::int64_t last = 40'000'000'000'000;
  for (const std::int64_t count : {std::int64_t{1}, std::int64_t{9'999'999}, last - 1, last}) {
    INFO(count);
    CHECK(check(count));
  }
  rc::prop("k dix-millionièmes de jour font 24 k microsecondes", [&] {
    // À taille fixe : sans elle, RapidCheck commence par les petits nombres.
    const auto count = *rc::gen::resize(rc::kNominalSize, rc::gen::inRange(std::int64_t{1}, last));
    RC_ASSERT(check(count));
  });
}

// --- C4 : table P --------------------------------------------------------------------------------

TEST_CASE("C4 T1.3 - deux cles de la meme paire", "[scenario][days][C4]") {
  const auto errors_with = [](const Replacements& replacements) {
    return errors_in(scenario_with(replacements));
  };
  // Justes ou non, leurs valeurs ne sont pas regardées.
  const std::vector<std::pair<std::string, std::string>> values{
      {"1", "0.05"}, {"-1", "0.05"}, {"1", "-1"}, {"true", "\"x\""}, {"nan", "0.33333333"}};
  for (const auto& [seconds, days] : values) {
    INFO(seconds << " et " << days);
    // Aucune date n'est comparée à la fin.
    CHECK(errors_with({{3, "duration_s = " + seconds},
                       {5, "duration_days = " + days},
                       {16, "time_s = 100000"},
                       {25, "at_s = 100000"}}) == Lines{"5 scenario.duration_days"});
    // Dans l'autre ordre, la clé en jours est toujours celle qu'on cite.
    CHECK(errors_with({{3, "duration_days = " + days}, {5, "duration_s = " + seconds}}) ==
          Lines{"3 scenario.duration_days"});
    CHECK(errors_with({{16, "time_s = " + seconds}, {19, "time_days = " + days}}) ==
          Lines{"19 events.time_days"});
    CHECK(errors_with({{16, "time_days = " + days}, {19, "time_s = " + seconds}}) ==
          Lines{"16 events.time_days"});
    CHECK(errors_with({{24, "at_s = " + seconds}, {25, "at_days = " + days}}) ==
          Lines{"25 criteria.at_days"});
    CHECK(errors_with({{24, "at_days = " + days}, {25, "at_s = " + seconds}}) ==
          Lines{"24 criteria.at_days"});
  }
  // Une taille et un profil : aucune position n'est contrôlée.
  const Replacements far_away{
      {17, "type = \"add_particle\""}, {18, "position_m = [500000, 1]"}, {19, "energy_j = 1"}};
  for (const auto& [size, profile] : std::vector<std::pair<std::string, std::string>>{
           {"[8, 8]", "\"mini\""}, {"8", "\"mini\""}, {"[8, 8]", "\"grand\""}, {"true", "1"}}) {
    INFO(size << " et " << profile);
    Replacements both = far_away;
    both.push_back({8, "size_m = " + size});
    both.push_back({10, "profile = " + profile});
    CHECK(errors_with(both) == Lines{"10 world.profile"});
  }
  CHECK(errors_with({{8, "profile = \"mini\""}, {10, "size_m = [8, 8]"}}) ==
        Lines{"8 world.profile"});
  // D'un monde inconnu, rien n'est regardé ; d'un événement inconnu, sa date l'est encore.
  CHECK(errors_with({{7, "type = \"biome\""}, {10, "profile = \"mini\""}}) ==
        Lines{"7 world.type"});
  CHECK(errors_with({{17, "type = \"kill\""}, {18, ""}, {19, "time_days = 0"}}) ==
        Lines{"17 events.type", "19 events.time_days"});
}

TEST_CASE("C4 T1.3 - aucune des deux cles", "[scenario][days][C4]") {
  const auto errors_with = [](const Replacements& replacements) {
    return errors_in(scenario_with(replacements));
  };
  // Sans durée, aucune date n'est comparée à la fin.
  CHECK(errors_with({{3, ""}, {16, "time_days = 3"}, {25, "at_days = 3"}}) ==
        Lines{"1 scenario.duration_s"});
  CHECK(errors_with({{16, ""}}) == Lines{"15 events.time_s"});
  CHECK(errors_with({{8, ""},
                     {17, "type = \"add_particle\""},
                     {18, "position_m = [500000, 1]"},
                     {19, "energy_j = 1"}}) == Lines{"6 world.size_m"});
  // Un critère sans date est juste : il vaut à tout instant.
  CHECK(instant_in({duration("0.05")}, criterion_time_of) == Lines{"aucune"});
}

TEST_CASE("C4 T1.3 - profil inconnu", "[scenario][days][C4]") {
  for (const char* const profile :
       {"\"grand\"", "\"Mini\"", "1", "\"\"", "true", "\"mini \"", "[30, 30]"}) {
    INFO(profile);
    // Sans profil juste, aucune position n'est contrôlée.
    CHECK(errors_in(scenario_with({{8, std::string{"profile = "} + profile},
                                   {17, "type = \"add_particle\""},
                                   {18, "position_m = [500000, 1]"},
                                   {19, "energy_j = 1"}})) == Lines{"8 world.profile"});
  }
}

TEST_CASE("C4 T1.3 - les messages nomment les cles", "[scenario][days][C4]") {
  SECTION("les deux cles de la paire, si elles manquent ou sont en double") {
    struct Pair {
      Replacements replacements{};
      const char* first{};
      const char* second{};
    };
    const std::vector<Pair> pairs{
        {{{5, "duration_days = 0.05"}}, "duration_s", "duration_days"},
        {{{3, ""}}, "duration_s", "duration_days"},
        {{{19, "time_days = 0"}}, "time_s", "time_days"},
        {{{16, ""}}, "time_s", "time_days"},
        {{{24, "at_s = 0"}, {25, "at_days = 0"}}, "at_s", "at_days"},
        {{{10, "profile = \"mini\""}}, "size_m", "profile"},
        {{{8, ""}}, "size_m", "profile"},
    };
    for (const Pair& pair : pairs) {
      const std::string message = only_message(pair.replacements);
      INFO(message);
      CHECK(contains(message, pair.first));
      CHECK(contains(message, pair.second));
    }
  }
  SECTION("la cle de duree ecrite, pour une date apres la fin") {
    // 0,05 jour fait 12 s ; 13 s et 1 jour viennent après.
    for (const auto& [line, late] : std::vector<std::pair<std::size_t, std::string>>{
             {16, "time_s = 13"}, {16, "time_days = 1"}, {25, "at_s = 13"}, {25, "at_days = 1"}}) {
      const std::string in_days = only_message({duration("0.05"), {line, late}});
      INFO(in_days);
      CHECK(contains(in_days, "duration_days"));
      CHECK_FALSE(contains(in_days, "duration_s"));
      const std::string in_seconds = only_message({{3, "duration_s = 12"}, {line, late}});
      INFO(in_seconds);
      CHECK(contains(in_seconds, "duration_s"));
      CHECK_FALSE(contains(in_seconds, "duration_days"));
    }
  }
  SECTION("la cle de duree ecrite, pour un multiple de la periode") {
    const std::string message = only_message({duration("0.00001")});
    INFO(message);
    CHECK(message.starts_with("scenario.duration_days : "));
    CHECK_FALSE(contains(message, "duration_s"));
  }
}

// --- C5 : le même scénario, en jours et en secondes ----------------------------------------------

namespace {

/// Douze secondes de quarante particules. `start` : une ligne de [scenario], ou rien.
std::string calendar_text(bool in_days, const std::string& start) {
  const auto time = [&](const char* key, const char* days, const char* seconds) {
    return std::string{key} + (in_days ? "_days = " : "_s = ") + (in_days ? days : seconds) + "\n";
  };
  return "[scenario]\nname = \"calendrier\"\nseeds = [4, 5]\n" + start + "\n" +
         time("duration", "0.05", "12") + "[world]\ntype = \"particles\"\ntotal_energy_j = 300\n" +
         (in_days ? "profile = \"mini\"" : "size_m = [30, 30]") +
         "\n[initial_population]\ncount = 40\nmax_energy_j = 4\n" +
         "[[events]]\ntype = \"set_parameter\"\nparameter = \"exchange_range_m\"\nvalue = 6\n" +
         time("time", "0.0125", "3") +
         "[[events]]\ntype = \"add_particle\"\nposition_m = [15, 15]\nenergy_j = 30\n" +
         time("time", "0.02500005", "6.000012") +
         "[[criteria]]\nmetric = \"particles\"\ncondition = \"equal_to\"\nvalue = 41\n" +
         time("at", "0.05", "12") +
         "[[criteria]]\nmetric = \"reservoir_energy\"\ncondition = \"at_most\"\nvalue = 1\n" +
         time("at", "0.025", "6");
}

/// Ce que donne une graine : hash, constats et refus, en clair.
Lines outcome_of(const std::string& text) {
  const Scenario scenario = parse_scenario(text, "essai.toml");
  Registry registry;
  const SeedResult result = run_seed(scenario, scenario.seeds.front(), 1, registry);
  Lines lines{"graine " + to_text(result.seed), "hash " + to_text(result.hash),
              to_text(result.rejections.size()) + " refus"};
  for (const Finding& finding : result.findings) {
    lines.push_back(std::string{finding.passed ? "reussi " : "echoue "} +
                    (finding.worst ? to_text(finding.worst->value) + " a " +
                                         to_text(finding.worst->instant.microseconds())
                                   : "sans mesure"));
  }
  return lines;
}

}  // namespace

TEST_CASE("C5 T1.3 - en jours ou en secondes le meme scenario", "[scenario][days][C5]") {
  const std::string in_days = calendar_text(true, "");
  const std::string in_seconds = calendar_text(false, "");
  const Lines description = parsed_lines(in_seconds);
  REQUIRE(description.size() > 15);  // accepté : pas une liste de fautes
  CHECK(parsed_lines(in_days) == description);
  CHECK(outcome_of(in_days) == outcome_of(in_seconds));
}

TEST_CASE("C5 T1.3 - la date de depart ne change aucun resultat", "[scenario][days][C5]") {
  const Lines without = outcome_of(calendar_text(false, ""));
  for (const char* const start : {"0", "0.25", "23.5"}) {
    INFO(start);
    CHECK(outcome_of(calendar_text(false, std::string{"start_day = "} + start)) == without);
  }
}

TEST_CASE("C5 T1.3 - chaque profil vaut sa taille", "[scenario][days][C5]") {
  for (const auto& [profile, size] : std::vector<std::pair<std::string, std::string>>{
           {"mini", "30"}, {"standard", "100"}, {"large", "250"}}) {
    for (const char* const topology : {"torus", "walls"}) {
      INFO(profile << ", " << topology);
      const Replacement shape{10, std::string{"topology = \""} + topology + "\""};
      const Lines by_size =
          parsed_lines(scenario_with({{8, "size_m = [" + size + ", " + size + "]"}, shape}));
      REQUIRE(by_size.size() > 15);
      CHECK(parsed_lines(scenario_with({{8, "profile = \"" + profile + "\""}, shape})) == by_size);
    }
    // Les positions sont contrôlées avec cette taille : en tore, le côté est dehors.
    const auto position = [&](const std::string& x) {
      return errors_in(scenario_with({{8, "profile = \"" + profile + "\""},
                                      {17, "type = \"add_particle\""},
                                      {18, "position_m = [" + x + ", 1]"},
                                      {19, "energy_j = 1"}}));
    };
    CHECK(position(std::to_string(std::stoi(size) - 1)) == Lines{});
    CHECK(position(size) == Lines{"18 events.position_m"});
  }
}

TEST_CASE("C5 T1.3 - p1 calendar est celui de son en tete", "[scenario][days][C5]") {
  // Le fichier du dépôt dit, en commentaire, ce qu'il vaut en secondes.
  const std::filesystem::path root =
      std::filesystem::path{__FILE__}.parent_path().parent_path().parent_path().parent_path();
  const Scenario scenario = read_scenario(root / "scenarios" / "p1" / "calendar.toml");
  CHECK(scenario.start == Instant{60'000'000});
  const Lines lines = describe(scenario);
  for (const char* const expected :
       {"nom p1_calendar", "fin 12000000 us", "espace 30 x 30 en tore",
        "a 3005000 us, ajouter en (15 ; 15), vitesse (0.5 ; -0.25), 300 J",
        "a 6000000 us, Agitation = 0.5",
        "critere particles equal_to 401, tolerance 0, a 6000000 us, proportion 1",
        "critere particles equal_to 401, tolerance 0, a 12000000 us, proportion 1"}) {
    INFO(expected);
    CHECK(std::find(lines.begin(), lines.end(), expected) != lines.end());
  }
}
