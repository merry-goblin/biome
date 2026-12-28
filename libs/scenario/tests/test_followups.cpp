// SPDX-License-Identifier: MIT
// Tests de la tranche T0.13 : les scénarios du dépôt se lisent tous (C5) ; deux trous laissés par
// T0.12 (C7) : une tolérance écrite pour une autre condition que « constant_a », et un jeu de
// graines illisible, à la place duquel on en prendrait un autre.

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

/// « temoins », « vitesse », et « p0 », « p1 »… : les dossiers de scenarios/ qui en contiennent.
bool is_scenario_directory(const std::string& name) {
  const bool is_stage = name.size() > 1 && name.front() == 'p' &&
                        name.find_first_not_of("0123456789", 1) == std::string::npos;
  return is_stage || name == "temoins" || name == "vitesse";
}

}  // namespace

TEST_CASE("C5 T13 - chaque scenario du depot se lit et a son nom", "[scenario][depot][C5]") {
  std::vector<fs::path> files;
  for (const auto& directory : fs::directory_iterator{repository_root() / "scenarios"}) {
    if (!directory.is_directory() || !is_scenario_directory(directory.path().filename().string())) {
      continue;
    }
    for (const auto& file : fs::directory_iterator{directory.path()}) {
      if (file.path().extension() == ".toml") {
        files.push_back(file.path());
      }
    }
  }
  std::sort(files.begin(), files.end());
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
  CHECK(by_name.contains("temoin_reussi"));
  CHECK(by_name.contains("temoin_echoue"));
  CHECK(by_name.contains("p0_particules"));
  CHECK(by_name.contains("vitesse_foule"));
}

TEST_CASE("C7 T13 - tolerance refusee avec au_plus", "[scenario][lecture][C7]") {
  // Table F de T0.12, ligne 22 : une seule faute, sur la ligne de la tolérance.
  CHECK(errors_in(scenario_with({{22, "condition = \"au_plus\""}})) ==
        Lines{"24 criteres.tolerance_relative"});
  // Sans la tolérance, la condition est permise.
  CHECK(errors_in(scenario_with({{22, "condition = \"au_plus\""}, {24, ""}})) == Lines{});
}

TEST_CASE("C7 T13 - un jeu de graines illisible n est pas saute", "[scenario][graines][C7]") {
  // Le jeu voulu est au plus près, mais ne se lit pas ; un autre, du même nom, est plus haut. Le
  // prendre sans un mot simulerait d'autres graines que celles demandées.
  const TemporaryDirectory temporary;
  const fs::path scenario = temporary.path() / "p0" / "essai.toml";
  const fs::path nearby = temporary.path() / "p0" / "graines" / "jeu.toml";
  write_file(scenario, scenario_with({{4, "graines = \"jeu\""}}));
  write_file(temporary.path() / "graines" / "jeu.toml", "graines = [7, 9]\n");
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
  const Lines rejected{"scenario 4 scenario.graines"};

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
