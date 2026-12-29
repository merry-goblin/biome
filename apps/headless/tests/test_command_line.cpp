// SPDX-License-Identifier: MIT
// La commande run (tranche T0.12), appelée sans lancer de processus : arguments (C11, table A),
// fichiers produits et verdict (C12), mêmes octets quel que soit le nombre de threads (C13).

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/headless/command_line.hpp"
#include "alife/headless/outputs.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "headless_helpers.hpp"

namespace {

using namespace alife::headless::tests;
using alife::headless::code_failed;
using alife::headless::code_passed;
using alife::headless::code_rejected;

bool contains(const std::string& contents, const std::string& piece) {
  return contents.find(piece) != std::string::npos;
}

}  // namespace

// --- C11 : arguments ----------------------------------------------------------------------------

TEST_CASE("C11 T12 - table A demandes refusees", "[headless][command_line][C11]") {
  const TemporaryDirectory temporary;
  const std::filesystem::path& root = temporary.path();
  // Sans --output, le programme écrit dans le dossier courant : que ce soit celui de ce test.
  const WorkingDirectory here{root};
  write_file(root / "s.toml", test_scenario());
  write_file(root / "faux.toml",
             test_scenario({.seeds = "[1, 1]", .criterion = "value = 3\nx = 1"}));
  write_file(root / "occupe", "a garder");
  std::filesystem::create_directory(root / "dossier");
  const Contents before = contents_of(root);

  const std::vector<std::vector<std::string>> requests{
      {},
      {"launch", "s.toml"},
      {"s.toml"},
      {"run"},
      {"run", "s.toml", "s.toml"},
      {"--help", "run"},
      {"run", "s.toml", "--remplacer"},  // un nom d'avant T0.18 est inconnu, comme un autre
      {"run", "s.toml", "--threads=2"},
      {"run", "s.toml", "--output"},
      {"run", "s.toml", "--output", ""},
      {"run", "s.toml", "--output", "x", "--output", "x"},
      {"run", "s.toml", "--replace", "--replace"},
      {"run", "s.toml", "--threads"},
      {"run", "s.toml", "--threads", "0"},
      {"run", "s.toml", "--threads", "257"},
      {"run", "s.toml", "--threads", "-1"},
      {"run", "s.toml", "--threads", "1.5"},
      {"run", "s.toml", "--threads", "2x"},
      {"run", "s.toml", "--threads", ""},
      {"run", "s.toml", "--threads", "1", "--threads", "1"},
      {"run", "s.toml", "--threads-per-seed", "0"},
      {"run", "s.toml", "--threads-per-seed", "257"},
      {"run", "absent.toml"},
      {"run", "dossier"},
      {"run", "faux.toml"},
      {"run", "s.toml", "--threads", "1", "--output", "occupe"},
      {"run", "s.toml", "--threads", "1", "--output", "occupe/sous"},
  };
  for (const std::vector<std::string>& words : requests) {
    std::string command;
    for (const std::string& word : words) {
      command += "<" + word + "> ";
    }
    INFO(command);
    const Outcome outcome = run(words);
    CHECK(outcome.code == code_rejected);
    CHECK(outcome.output == "");
    CHECK(outcome.errors != "");
    CHECK(difference(contents_of(root), before) == "");
  }

  // Un scénario refusé : toutes ses fautes, une par ligne, avec leur fichier et leur ligne.
  Lines expected_values;
  try {
    static_cast<void>(alife::scenario::read_scenario("faux.toml"));
  } catch (const alife::scenario::ScenarioRejected& rejection) {
    for (const auto& error : rejection.errors()) {
      expected_values.push_back(alife::scenario::error_text(error));
    }
  }
  REQUIRE(expected_values.size() == 2);
  const Lines shown = lines_of(run({"run", "faux.toml"}).errors);
  for (const std::string& expected : expected_values) {
    INFO(expected);
    CHECK(expected.starts_with("faux.toml:"));
    CHECK(std::count(shown.begin(), shown.end(), expected) == 1);
  }
  CHECK(contains(run({"run", "absent.toml"}).errors, "absent.toml"));
  // Une valeur refusée : le message cite l'option telle qu'on l'écrit, et non son ancien nom.
  const std::string message = run({"run", "s.toml", "--threads-per-seed", "0"}).errors;
  INFO(message);
  CHECK(contains(message, "--threads-per-seed"));
  CHECK_FALSE(contains(message, "--threads-par-graine"));
}

TEST_CASE("C11 T12 - aide et ordre des options", "[headless][command_line][C11]") {
  const Outcome help = run({"--help"});
  CHECK(help.code == code_passed);
  CHECK(help.errors == "");
  for (const char* const word :
       {"run", "--output", "--replace", "--threads", "--threads-per-seed"}) {
    CHECK(contains(help.output, word));
  }

  const TemporaryDirectory temporary;
  const std::string scenario = (temporary.path() / "s.toml").string();
  write_file(temporary.path() / "s.toml", test_scenario({.seeds = "[1]"}));
  const auto directory = [&](const char* const name) { return (temporary.path() / name).string(); };
  // Avant, après, de part et d'autre ; et les plus grands nombres de threads permis.
  const std::vector<std::vector<std::string>> requests{
      {"run", "--output", directory("avant"), "--threads", "1", scenario},
      {"run", scenario, "--threads", "256", "--output", directory("apres"), "--replace"},
      {"run", "--threads-per-seed", "256", scenario, "--output", directory("autour"), "--threads",
       "1"},
  };
  for (const std::vector<std::string>& words : requests) {
    INFO(words[1]);
    const Outcome outcome = run(words);
    CHECK(outcome.errors == "");
    CHECK(outcome.code == code_passed);
  }
  const Contents reference = result_in(temporary.path() / "avant" / "essai");
  CHECK(reference.contains("verdict.toml"));
  CHECK(difference(result_in(temporary.path() / "apres" / "essai"), reference) == "");
  CHECK(difference(result_in(temporary.path() / "autour" / "essai"), reference) == "");
}

// --- C12 : fichiers produits --------------------------------------------------------------------

namespace {

/// Tout ce que doit contenir le dossier de sortie, refait sans l'application : chaque graine
/// simulée, puis exportée par metrics. Le rapport est donné sans sa date.
Contents expected_result(const std::filesystem::path& file, const std::filesystem::path& where) {
  const alife::scenario::Scenario scenario = alife::scenario::read_scenario(file);
  std::vector<alife::scenario::SeedResult> results;
  const std::filesystem::path directory = where / scenario.name;
  for (const std::uint64_t seed : scenario.seeds) {
    alife::metrics::Registry registry;
    results.push_back(alife::scenario::run_seed(scenario, seed, 1, registry));
    alife::metrics::export_csv(registry, directory / std::to_string(seed));
  }
  Contents contents = contents_of(where);
  contents[scenario.name + "/verdict.toml"] = alife::headless::verdict_text(scenario, results);
  contents[scenario.name + "/report.md"] =
      without_date(alife::headless::report_text(scenario, results, ""));
  return contents;
}

}  // namespace

TEST_CASE("C12 T12 - fichiers produits et verdict affiche", "[headless][command_line][C12]") {
  const TemporaryDirectory temporary;
  struct TestCase {
    const char* name;
    Trial trial;
    int code;
    const char* last;
  };
  const std::vector<TestCase> cases{
      // Des graines dans le désordre, dont une de 63 bits.
      {"reussi", {.seeds = "[11, 2, 9223372036854775807]"}, code_passed, "VERDICT reussi"},
      {"critere", {.criterion = "value = 29"}, code_failed, "VERDICT echoue"},
      // Tous les critères sont remplis, mais un événement est refusé.
      {"refus",
       {.event = "[[events]]\ntime_s = 0.05\ntype = \"remove_particle\"\n"
                 "particle = 999\n"},
       code_failed,
       "VERDICT echoue"},
  };
  for (const TestCase& item : cases) {
    INFO(item.name);
    const std::filesystem::path scenario = temporary.path() / (std::string{item.name} + ".toml");
    const std::filesystem::path output = temporary.path() / item.name / "sortie";  // à créer
    write_file(scenario, test_scenario(item.trial));
    const Outcome outcome =
        run({"run", scenario.string(), "--output", output.string(), "--threads", "2"});
    CHECK(outcome.code == item.code);
    CHECK(outcome.errors == "");
    // Une ligne par critère, le dossier écrit, puis le verdict.
    CHECK(last_line(outcome.output) == item.last);
    CHECK(contains(outcome.output, "total_energy"));
    CHECK(contains(outcome.output, "particles"));
    CHECK(contains(outcome.output, "sortie/essai"));

    // Exactement ces fichiers sous le dossier de sortie, et rien d'autre.
    Contents actual = contents_of(output);
    const std::string report = actual["essai/report.md"];
    CHECK(contains(report, "\nDate : "));
    actual["essai/report.md"] = without_date(report);
    CHECK(difference(actual, expected_result(scenario, temporary.path() / item.name / "refait")) ==
          "");
  }
}

// --- C13 : mêmes octets -------------------------------------------------------------------------

TEST_CASE("C13 T12 - memes octets avec 1 2 et 8 graines a la fois",
          "[headless][command_line][C13]") {
  const TemporaryDirectory temporary;
  const std::filesystem::path scenario = temporary.path() / "s.toml";
  // Neuf graines, plus que de threads, et des événements, dont un refusé : tout y est écrit.
  write_file(scenario,
             test_scenario({.seeds = "[11, 3, 1099511627781, 5, 8, 1, 21, 2, 4294967297]",
                            .event = "[[events]]\ntime_s = 0.2\ntype = \"add_particle\"\n"
                                     "position_m = [2, 3]\nenergy_j = 5\n\n"
                                     "[[events]]\ntime_s = 0.25\ntype = \"remove_particle\"\n"
                                     "particle = 40\n",
                            .duration = "0.5"}));
  const auto result = [&](const std::string& threads, const std::string& threads_per_seed) {
    const std::filesystem::path output = temporary.path() / (threads + "-" + threads_per_seed);
    CHECK(run({"run", scenario.string(), "--output", output.string(), "--threads", threads,
               "--threads-per-seed", threads_per_seed})
              .code == code_failed);
    return result_in(output / "essai");
  };
  const Contents reference = result("1", "1");
  REQUIRE(reference.size() == 9 * 8 + 2);  // neuf dossiers de sept fichiers, verdict et rapport
  CHECK(difference(result("2", "1"), reference) == "");
  CHECK(difference(result("8", "1"), reference) == "");
  CHECK(difference(result("2", "4"), reference) == "");
}
