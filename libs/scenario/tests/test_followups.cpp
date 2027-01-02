// SPDX-License-Identifier: MIT
// Tests de la tranche T0.13 : les scénarios du dépôt se lisent tous (C5) ; deux trous laissés par
// T0.12 (C7) : une tolérance écrite pour une autre condition que « equal_to », et un jeu de
// graines illisible, à la place duquel on en prendrait un autre. Tranche T1.3 : les scénarios longs
// (« p<n>/long/ ») sont lus eux aussi (C8).

#include <algorithm>
#include <filesystem>
#include <map>
#include <string>
#include <system_error>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "scenario_helpers.hpp"

namespace {

namespace fs = std::filesystem;
using namespace alife::scenario::tests;
using alife::scenario::Error;
using alife::scenario::error_text;
using alife::scenario::read_scenario;
using alife::scenario::Scenario;

/// La racine du dépôt, d'après l'endroit où ce fichier de test a été compilé.
fs::path repository_root() {
  return fs::path{__FILE__}.parent_path().parent_path().parent_path().parent_path();
}

/// « selfcheck », « speed », et « p0 », « p1 »… : les dossiers de scenarios/ qui en contiennent.
bool is_stage(const std::string& name) {
  return name.size() > 1 && name.front() == 'p' &&
         name.find_first_not_of("0123456789", 1) == std::string::npos;
}

bool is_scenario_directory(const std::string& name) {
  return is_stage(name) || name == "selfcheck" || name == "speed";
}

/// Tous les scénarios de ce dossier « scenarios », triés : ceux de chaque dossier ci-dessus, et
/// ceux du sous-dossier « long » d'un palier.
std::vector<fs::path> scenario_files(const fs::path& scenarios) {
  std::vector<fs::path> files;
  const auto add_files_of = [&](const fs::path& directory) {
    for (const auto& file : fs::directory_iterator{directory}) {
      if (file.path().extension() == ".toml") {
        files.push_back(file.path());
      }
    }
  };
  for (const auto& directory : fs::directory_iterator{scenarios}) {
    const std::string name = directory.path().filename().string();
    if (!directory.is_directory() || !is_scenario_directory(name)) {
      continue;
    }
    add_files_of(directory.path());
    if (is_stage(name) && fs::is_directory(directory.path() / "long")) {
      add_files_of(directory.path() / "long");
    }
  }
  std::sort(files.begin(), files.end());
  return files;
}

}  // namespace

TEST_CASE("C5 T13 - chaque scenario du depot se lit et a son nom", "[scenario][repository][C5]") {
  const std::vector<fs::path> files = scenario_files(repository_root() / "scenarios");
  std::map<std::string, Lines> by_name;
  for (const fs::path& file : files) {
    Lines errors;
    for (const Error& item : errors_from([&] {
           const Scenario parsed = read_scenario(file);
           by_name[parsed.name].push_back(file.parent_path().filename().string() + "/" +
                                          file.filename().string());
           return 0;
         })) {
      errors.push_back(error_text(item));
    }
    INFO(file.filename().string());
    CHECK(errors == Lines{});
  }
  // Deux scénarios de même nom écriraient dans le même dossier de résultats.
  for (const auto& [name, their_files] : by_name) {
    INFO(name);
    CHECK(their_files.size() == 1);
  }
  // Aucun dossier oublié.
  CHECK(by_name.contains("selfcheck_pass"));
  CHECK(by_name.contains("selfcheck_fail"));
  CHECK(by_name.contains("p0_particles"));
  CHECK(by_name.contains("p1_calendar"));
  CHECK(by_name.contains("speed_crowd"));
}

TEST_CASE("C8 T1.3 - les scenarios longs sont cherches aussi", "[scenario][repository][C8]") {
  // Le dépôt n'en a pas encore : la recherche est essayée sur un dossier à elle.
  const TemporaryDirectory temporary;
  for (const char* const file :
       {"p0/a.toml", "p1/long/b.toml", "p1/long/notes.md", "p12/c.toml", "p12/long/d.toml",
        "selfcheck/e.toml", "speed/f.toml", "speed/long/non.toml", "seeds/non.toml",
        "reference/non.toml", "p1/brouillon/non.toml", "palier/non.toml"}) {
    write_file(temporary.path() / file, "");
  }
  Lines found;
  for (const fs::path& file : scenario_files(temporary.path())) {
    found.push_back(file.lexically_relative(temporary.path()).generic_string());
  }
  std::sort(found.begin(), found.end());
  CHECK(found == Lines{"p0/a.toml", "p1/long/b.toml", "p12/c.toml", "p12/long/d.toml",
                       "selfcheck/e.toml", "speed/f.toml"});
}

TEST_CASE("C7 T13 - tolerance refusee avec au_plus", "[scenario][parsing][C7]") {
  // Table F de T0.12, ligne 22 : une seule faute, sur la ligne de la tolérance.
  CHECK(errors_in(scenario_with({{22, "condition = \"at_most\""}})) ==
        Lines{"24 criteria.relative_tolerance"});
  // Sans la tolérance, la condition est permise.
  CHECK(errors_in(scenario_with({{22, "condition = \"at_most\""}, {24, ""}})) == Lines{});
}

TEST_CASE("C7 T13 - un jeu de graines illisible n est pas saute", "[scenario][seeds][C7]") {
  // Le jeu voulu est au plus près, mais ne se lit pas ; un autre, du même nom, est plus haut. Le
  // prendre sans un mot simulerait d'autres graines que celles demandées.
  const TemporaryDirectory temporary;
  const fs::path scenario = temporary.path() / "p0" / "essai.toml";
  const fs::path nearby = temporary.path() / "p0" / "seeds" / "jeu.toml";
  write_file(scenario, scenario_with({{4, "seeds = \"jeu\""}}));
  write_file(temporary.path() / "seeds" / "jeu.toml", "seeds = [7, 9]\n");
  const auto read_lines = [&] {
    Lines lines;
    for (const Error& item : errors_from([&] {
           lines.push_back(to_text(read_scenario(scenario).seeds.size()) + " graines");
           return 0;
         })) {
      lines.push_back((item.file == scenario ? "scenario " : "un autre fichier ") + digest(item));
    }
    return lines;
  };
  const Lines rejected{"scenario 4 scenario.seeds"};

  // Témoin : rien au plus près, celui du dossier parent est le bon.
  fs::create_directories(nearby.parent_path());
  CHECK(read_lines() == Lines{"2 graines"});
  {
    INFO("un dossier du nom du jeu");
    fs::create_directory(nearby);
    CHECK(read_lines() == rejected);
    fs::remove(nearby);
  }
#if defined(__linux__)
  {
    INFO("un lien sans cible");
    fs::create_symlink("nulle-part.toml", nearby);
    CHECK(read_lines() == rejected);
    fs::remove(nearby);
  }
#endif
  CHECK(read_lines() == Lines{"2 graines"});
}
