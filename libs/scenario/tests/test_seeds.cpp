// SPDX-License-Identifier: MIT
// Fichiers (tranche T0.12, C5) : où se cherche un jeu de graines, ses fautes, un scénario absent,
// et le jeu du dépôt, « scenarios/seeds/reference_20.toml ».

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <system_error>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "scenario_helpers.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::scenario::Error;
using alife::scenario::parse_scenario;
using alife::scenario::read_scenario;
using alife::scenario::Scenario;

std::string scenario_with_seeds(const std::string& seed_set) {
  return scenario_with({{4, "seeds = \"" + seed_set + "\""}});
}

/// Les graines que rend cette lecture, ou ses fautes.
template <class Read>
Lines seeds_of(const Read& read) {
  Lines lines;
  const std::vector<Error> errors = errors_from([&] {
    const Scenario parsed = read();
    for (const std::uint64_t seed : parsed.seeds) {
      lines.push_back(to_text(seed));
    }
    return 0;
  });
  for (const Error& item : errors) {
    lines.push_back("faute " + digest(item));
  }
  return lines;
}

/// Les fautes d'une lecture : « scenario » ou « jeu », selon le fichier cité, puis la faute.
Lines errors_by_file(const std::filesystem::path& scenario, const std::filesystem::path& seed_set) {
  Lines lines;
  for (const Error& item : errors_from([&] { return read_scenario(scenario); })) {
    std::error_code is_absent;
    std::string file = "un autre fichier";
    if (item.file == scenario) {
      file = "scenario";
    } else if (std::filesystem::equivalent(item.file, seed_set, is_absent) && !is_absent) {
      file = "jeu";
    }
    lines.push_back(file + " " + digest(item));
  }
  return lines;
}

/// La racine du dépôt, d'après l'endroit où ce fichier de test a été compilé.
std::filesystem::path repository_root() {
  return std::filesystem::path{__FILE__}.parent_path().parent_path().parent_path().parent_path();
}

}  // namespace

TEST_CASE("C5 T12 - le jeu de graines le plus proche", "[scenario][seeds][C5]") {
  const TemporaryDirectory temporary;
  const std::filesystem::path high = temporary.path() / u8"forêt claire";
  const std::filesystem::path scenario = high / "p0" / "essais" / "essai.toml";
  const std::string contents = scenario_with_seeds("jeu");
  write_file(scenario, contents);
  const auto parsed_values = [&] { return seeds_of([&] { return read_scenario(scenario); }); };

  // Dans un dossier parent, puis dans un dossier plus proche, puis à côté du scénario.
  write_file(high / "seeds" / "jeu.toml", "seeds = [7, 9223372036854775807]\n");
  CHECK(parsed_values() == Lines{"7", "9223372036854775807"});
  write_file(high / "p0" / "seeds" / "autre.toml", "seeds = [1]\n");
  CHECK(parsed_values() == Lines{"7", "9223372036854775807"});
  write_file(high / "p0" / "seeds" / "jeu.toml", "# un commentaire\nseeds = [5, 3, 4]\n");
  CHECK(parsed_values() == Lines{"5", "3", "4"});
  write_file(high / "p0" / "essais" / "seeds" / "jeu.toml", "seeds = [6]");
  CHECK(parsed_values() == Lines{"6"});

  // D'un texte, seul compte le chemin annoncé, dont le fichier n'est pas ouvert.
  const auto parsed_seeds = [&](const std::filesystem::path& path) {
    return seeds_of([&] { return parse_scenario(contents, path); });
  };
  CHECK(parsed_seeds(high / "p0" / "absent.toml") == Lines{"5", "3", "4"});
  // Un chemin relatif part du dossier courant, et la recherche remonte au-dessus de lui.
  {
    const WorkingDirectory here{high / "p0" / "essais"};
    CHECK(parsed_seeds("absent.toml") == Lines{"6"});
    CHECK(parsed_seeds(std::filesystem::path{".."} / "absent.toml") == Lines{"5", "3", "4"});
    CHECK(parsed_seeds(std::filesystem::path{".."} / ".." / "absent.toml") ==
          Lines{"7", "9223372036854775807"});
    // Le dossier courant n'est pas un parent de celui du scénario : son jeu ne compte pas.
    write_file(high / "p0" / "essais" / "seeds" / "ici.toml", "seeds = [1]\n");
    CHECK(errors_in(scenario_with_seeds("ici"), std::filesystem::path{".."} / "absent.toml") ==
          Lines{"4 scenario.seeds"});
    std::filesystem::remove(high / "p0" / "essais" / "seeds" / "jeu.toml");
    std::filesystem::remove(high / "p0" / "seeds" / "jeu.toml");
    CHECK(parsed_seeds("absent.toml") == Lines{"7", "9223372036854775807"});
  }
  // Le nom d'un jeu a la même forme que celui d'un scénario : ce n'est pas un chemin.
  CHECK(errors_in(scenario_with_seeds("../seeds/jeu"), scenario) == Lines{"4 scenario.seeds"});
}

TEST_CASE("C5 T12 - les fautes du jeu apres celles du scenario", "[scenario][seeds][C5]") {
  const TemporaryDirectory temporary;
  const std::filesystem::path scenario = temporary.path() / "p0" / "essai.toml";
  const std::filesystem::path seed_set = temporary.path() / "seeds" / "jeu.toml";
  struct TestCase {
    std::string contents;
    Lines errors;
  };
  const std::vector<TestCase> test_case{
      {"zeta = 1\n\nseeds = [1,\n2,\n1]\nalpha = 2\n",
       {"jeu 1 zeta", "jeu 5 seeds", "jeu 6 alpha"}},
      {"\nseeds = [1, 2.0]\n", {"jeu 2 seeds"}},
      {"\nseeds = []\n", {"jeu 2 seeds"}},
      {"\nseeds = \"jeu\"\n", {"jeu 2 seeds"}},
      {"seeds = [1]\n\nseeds = [2]\n", {"jeu 3 TOML mal formé"}},
      // Sans la clé, c'est le fichier entier qui est en cause, vide ou non. Le second est un jeu
      // d'avant T0.18 : son ancienne clé est inconnue, comme n'importe quelle autre.
      {"", {"jeu 0 seeds"}},
      {"\ngraines = [1]\n", {"jeu 0 seeds", "jeu 2 graines"}},
  };
  for (const TestCase& item : test_case) {
    INFO(item.contents);
    write_file(seed_set, item.contents);
    // Seul fautif, le jeu fait refuser un scénario juste.
    write_file(scenario, scenario_with_seeds("jeu"));
    CHECK(errors_by_file(scenario, seed_set) == item.errors);
    // Une faute du scénario passe devant, même si sa ligne est plus loin.
    write_file(scenario, scenario_with({{4, "seeds = \"jeu\""}, {21, "metric = \"energy\""}}));
    Lines expected_values{"scenario 21 criteria.metric"};
    expected_values.insert(expected_values.end(), item.errors.begin(), item.errors.end());
    CHECK(errors_by_file(scenario, seed_set) == expected_values);
  }
}

TEST_CASE("C5 T12 - scenario absent ou dossier", "[scenario][seeds][C5]") {
  const TemporaryDirectory temporary;
  for (const std::filesystem::path& path : {temporary.path() / "absent.toml", temporary.path(),
                                            temporary.path() / "absent" / "essai.toml"}) {
    CHECK(errors_by_file(path, "") == Lines{"scenario 0 fichier"});
  }
  // Un fichier vide se lit : ce sont ses sections qui manquent.
  write_file(temporary.path() / "vide.toml", "");
  CHECK(errors_by_file(temporary.path() / "vide.toml", "").size() == 3);
}

TEST_CASE("C5 T12 - le jeu reference_20 du depot", "[scenario][seeds][C5]") {
  const std::filesystem::path scenarios = repository_root() / "scenarios";
  REQUIRE(std::filesystem::is_regular_file(scenarios / "seeds" / "reference_20.toml"));
  std::vector<std::uint64_t> seeds;
  const std::vector<Error> errors = errors_from([&] {
    seeds =
        parse_scenario(scenario_with_seeds("reference_20"), scenarios / "p0" / "essai.toml").seeds;
    return 0;
  });
  REQUIRE((errors.empty() ? "" : digest(errors.front())) == "");
  CHECK(seeds.size() == 20);
  CHECK(std::set<std::uint64_t>(seeds.begin(), seeds.end()).size() == 20);
  std::size_t large_count = 0;
  for (const std::uint64_t seed : seeds) {
    large_count += seed > (std::uint64_t{1} << 32U) ? 1U : 0U;
  }
  CHECK(large_count >= 4);
}
