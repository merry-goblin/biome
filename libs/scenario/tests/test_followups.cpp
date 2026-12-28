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
using alife::scenario::Erreur;
using alife::scenario::lire_scenario;
using alife::scenario::Scenario;
using alife::scenario::texte;

/// La racine du dépôt, d'après l'endroit où ce fichier de test a été compilé.
fs::path racine_du_depot() {
  return fs::path{__FILE__}.parent_path().parent_path().parent_path().parent_path();
}

/// « temoins », « vitesse », et « p0 », « p1 »… : les dossiers de scenarios/ qui en contiennent.
bool dossier_de_scenarios(const std::string& nom) {
  const bool palier = nom.size() > 1 && nom.front() == 'p' &&
                      nom.find_first_not_of("0123456789", 1) == std::string::npos;
  return palier || nom == "temoins" || nom == "vitesse";
}

}  // namespace

TEST_CASE("C5 T13 - chaque scenario du depot se lit et a son nom", "[scenario][depot][C5]") {
  std::vector<fs::path> fichiers;
  for (const auto& dossier : fs::directory_iterator{racine_du_depot() / "scenarios"}) {
    if (!dossier.is_directory() || !dossier_de_scenarios(dossier.path().filename().string())) {
      continue;
    }
    for (const auto& fichier : fs::directory_iterator{dossier.path()}) {
      if (fichier.path().extension() == ".toml") {
        fichiers.push_back(fichier.path());
      }
    }
  }
  std::sort(fichiers.begin(), fichiers.end());
  std::map<std::string, Lignes> par_nom;
  for (const fs::path& fichier : fichiers) {
    Lignes fautes;
    for (const Erreur& une : erreurs_de([&] {
           const Scenario lu = lire_scenario(fichier);
           par_nom[lu.nom].push_back(fichier.parent_path().filename().string() + "/" +
                                     fichier.filename().string());
           return 0;
         })) {
      fautes.push_back(texte(une));
    }
    INFO(fichier.filename().string());
    CHECK(fautes == Lignes{});
  }
  // Deux scénarios de même nom écriraient dans le même dossier de résultats.
  for (const auto& [nom, leurs_fichiers] : par_nom) {
    INFO(nom);
    CHECK(leurs_fichiers.size() == 1);
  }
  // Aucun dossier oublié.
  CHECK(par_nom.contains("temoin_reussi"));
  CHECK(par_nom.contains("temoin_echoue"));
  CHECK(par_nom.contains("p0_particules"));
  CHECK(par_nom.contains("vitesse_foule"));
}

TEST_CASE("C7 T13 - tolerance refusee avec au_plus", "[scenario][lecture][C7]") {
  // Table F de T0.12, ligne 22 : une seule faute, sur la ligne de la tolérance.
  CHECK(fautes_de(scenario_avec({{22, "condition = \"au_plus\""}})) ==
        Lignes{"24 criteres.tolerance_relative"});
  // Sans la tolérance, la condition est permise.
  CHECK(fautes_de(scenario_avec({{22, "condition = \"au_plus\""}, {24, ""}})) == Lignes{});
}

TEST_CASE("C7 T13 - un jeu de graines illisible n est pas saute", "[scenario][graines][C7]") {
  // Le jeu voulu est au plus près, mais ne se lit pas ; un autre, du même nom, est plus haut. Le
  // prendre sans un mot simulerait d'autres graines que celles demandées.
  const DossierTemporaire temporaire;
  const fs::path scenario = temporaire.chemin() / "p0" / "essai.toml";
  const fs::path pres = temporaire.chemin() / "p0" / "graines" / "jeu.toml";
  ecrire_fichier(scenario, scenario_avec({{4, "graines = \"jeu\""}}));
  ecrire_fichier(temporaire.chemin() / "graines" / "jeu.toml", "graines = [7, 9]\n");
  const auto lecture = [&] {
    Lignes lignes;
    for (const Erreur& une : erreurs_de([&] {
           lignes.push_back(ecrire(lire_scenario(scenario).graines.size()) + " graines");
           return 0;
         })) {
      lignes.push_back((une.fichier == scenario ? "scenario " : "un autre fichier ") + resume(une));
    }
    return lignes;
  };
  const Lignes refuse{"scenario 4 scenario.graines"};

  // Témoin : rien au plus près, celui du dossier parent est le bon.
  fs::create_directories(pres.parent_path());
  CHECK(lecture() == Lignes{"2 graines"});
  {
    INFO("un dossier du nom du jeu");
    fs::create_directory(pres);
    CHECK(lecture() == refuse);
    fs::remove(pres);
  }
#if defined(__linux__)
  {
    INFO("un lien sans cible");
    fs::create_symlink("nulle-part.toml", pres);
    CHECK(lecture() == refuse);
    fs::remove(pres);
  }
#endif
  CHECK(lecture() == Lignes{"2 graines"});
}
