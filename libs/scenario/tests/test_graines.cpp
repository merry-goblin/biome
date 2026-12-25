// SPDX-License-Identifier: MIT
// Fichiers (tranche T0.12, C5) : où se cherche un jeu de graines, ses fautes, un scénario absent,
// et le jeu du dépôt, « scenarios/graines/reference_20.toml ».

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <system_error>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/scenario/lecture.hpp"
#include "alife/scenario/scenario.hpp"
#include "outils_scenario.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::scenario::analyser_scenario;
using alife::scenario::Erreur;
using alife::scenario::lire_scenario;
using alife::scenario::Scenario;

std::string scenario_de_graines(const std::string& jeu) {
  return scenario_avec({{4, "graines = \"" + jeu + "\""}});
}

/// Les graines que rend cette lecture, ou ses fautes.
template <class Lecture>
Lignes graines_de(const Lecture& lire) {
  Lignes lignes;
  const std::vector<Erreur> fautes = erreurs_de([&] {
    const Scenario lu = lire();
    for (const std::uint64_t graine : lu.graines) {
      lignes.push_back(ecrire(graine));
    }
    return 0;
  });
  for (const Erreur& une : fautes) {
    lignes.push_back("faute " + resume(une));
  }
  return lignes;
}

/// Les fautes d'une lecture : « scenario » ou « jeu », selon le fichier cité, puis la faute.
Lignes fautes_par_fichier(const std::filesystem::path& scenario, const std::filesystem::path& jeu) {
  Lignes lignes;
  for (const Erreur& une : erreurs_de([&] { return lire_scenario(scenario); })) {
    std::error_code absent;
    std::string fichier = "un autre fichier";
    if (une.fichier == scenario) {
      fichier = "scenario";
    } else if (std::filesystem::equivalent(une.fichier, jeu, absent) && !absent) {
      fichier = "jeu";
    }
    lignes.push_back(fichier + " " + resume(une));
  }
  return lignes;
}

/// La racine du dépôt, d'après l'endroit où ce fichier de test a été compilé.
std::filesystem::path racine_du_depot() {
  return std::filesystem::path{__FILE__}.parent_path().parent_path().parent_path().parent_path();
}

}  // namespace

TEST_CASE("C5 T12 - le jeu de graines le plus proche", "[scenario][graines][C5]") {
  const DossierTemporaire temporaire;
  const std::filesystem::path haut = temporaire.chemin() / u8"forêt claire";
  const std::filesystem::path scenario = haut / "p0" / "essais" / "essai.toml";
  const std::string contenu = scenario_de_graines("jeu");
  ecrire_fichier(scenario, contenu);
  const auto lues = [&] { return graines_de([&] { return lire_scenario(scenario); }); };

  // Dans un dossier parent, puis dans un dossier plus proche, puis à côté du scénario.
  ecrire_fichier(haut / "graines" / "jeu.toml", "graines = [7, 9223372036854775807]\n");
  CHECK(lues() == Lignes{"7", "9223372036854775807"});
  ecrire_fichier(haut / "p0" / "graines" / "autre.toml", "graines = [1]\n");
  CHECK(lues() == Lignes{"7", "9223372036854775807"});
  ecrire_fichier(haut / "p0" / "graines" / "jeu.toml", "# un commentaire\ngraines = [5, 3, 4]\n");
  CHECK(lues() == Lignes{"5", "3", "4"});
  ecrire_fichier(haut / "p0" / "essais" / "graines" / "jeu.toml", "graines = [6]");
  CHECK(lues() == Lignes{"6"});

  // D'un texte, seul compte le chemin annoncé, dont le fichier n'est pas ouvert.
  const auto analysees = [&](const std::filesystem::path& chemin) {
    return graines_de([&] { return analyser_scenario(contenu, chemin); });
  };
  CHECK(analysees(haut / "p0" / "absent.toml") == Lignes{"5", "3", "4"});
  // Un chemin relatif part du dossier courant, et la recherche remonte au-dessus de lui.
  {
    const DossierCourant ici{haut / "p0" / "essais"};
    CHECK(analysees("absent.toml") == Lignes{"6"});
    CHECK(analysees(std::filesystem::path{".."} / "absent.toml") == Lignes{"5", "3", "4"});
    CHECK(analysees(std::filesystem::path{".."} / ".." / "absent.toml") ==
          Lignes{"7", "9223372036854775807"});
    // Le dossier courant n'est pas un parent de celui du scénario : son jeu ne compte pas.
    ecrire_fichier(haut / "p0" / "essais" / "graines" / "ici.toml", "graines = [1]\n");
    CHECK(fautes_de(scenario_de_graines("ici"), std::filesystem::path{".."} / "absent.toml") ==
          Lignes{"4 scenario.graines"});
    std::filesystem::remove(haut / "p0" / "essais" / "graines" / "jeu.toml");
    std::filesystem::remove(haut / "p0" / "graines" / "jeu.toml");
    CHECK(analysees("absent.toml") == Lignes{"7", "9223372036854775807"});
  }
  // Le nom d'un jeu a la même forme que celui d'un scénario : ce n'est pas un chemin.
  CHECK(fautes_de(scenario_de_graines("../graines/jeu"), scenario) == Lignes{"4 scenario.graines"});
}

TEST_CASE("C5 T12 - les fautes du jeu apres celles du scenario", "[scenario][graines][C5]") {
  const DossierTemporaire temporaire;
  const std::filesystem::path scenario = temporaire.chemin() / "p0" / "essai.toml";
  const std::filesystem::path jeu = temporaire.chemin() / "graines" / "jeu.toml";
  struct Cas {
    std::string contenu;
    Lignes fautes;
  };
  const std::vector<Cas> cas{
      {"zeta = 1\n\ngraines = [1,\n2,\n1]\nalpha = 2\n",
       {"jeu 1 zeta", "jeu 5 graines", "jeu 6 alpha"}},
      {"\ngraines = [1, 2.0]\n", {"jeu 2 graines"}},
      {"\ngraines = []\n", {"jeu 2 graines"}},
      {"\ngraines = \"jeu\"\n", {"jeu 2 graines"}},
      {"graines = [1]\n\ngraines = [2]\n", {"jeu 3 TOML mal formé"}},
  };
  for (const Cas& un : cas) {
    INFO(un.contenu);
    ecrire_fichier(jeu, un.contenu);
    // Seul fautif, le jeu fait refuser un scénario juste.
    ecrire_fichier(scenario, scenario_de_graines("jeu"));
    CHECK(fautes_par_fichier(scenario, jeu) == un.fautes);
    // Une faute du scénario passe devant, même si sa ligne est plus loin.
    ecrire_fichier(scenario,
                   scenario_avec({{4, "graines = \"jeu\""}, {21, "metrique = \"energie\""}}));
    Lignes attendues{"scenario 21 criteres.metrique"};
    attendues.insert(attendues.end(), un.fautes.begin(), un.fautes.end());
    CHECK(fautes_par_fichier(scenario, jeu) == attendues);
  }
  // Un jeu vide n'a pas de graines : une faute, dans son fichier.
  ecrire_fichier(jeu, "");
  ecrire_fichier(scenario, scenario_de_graines("jeu"));
  const Lignes sans_graines = fautes_par_fichier(scenario, jeu);
  REQUIRE(sans_graines.size() == 1);
  CHECK(sans_graines.front().starts_with("jeu "));
  CHECK(sans_graines.front().ends_with(" graines"));
}

TEST_CASE("C5 T12 - scenario absent ou dossier", "[scenario][graines][C5]") {
  const DossierTemporaire temporaire;
  for (const std::filesystem::path& chemin :
       {temporaire.chemin() / "absent.toml", temporaire.chemin(),
        temporaire.chemin() / "absent" / "essai.toml"}) {
    CHECK(fautes_par_fichier(chemin, "") == Lignes{"scenario 0 fichier"});
  }
  // Un fichier vide se lit : ce sont ses sections qui manquent.
  ecrire_fichier(temporaire.chemin() / "vide.toml", "");
  CHECK(fautes_par_fichier(temporaire.chemin() / "vide.toml", "").size() == 3);
}

TEST_CASE("C5 T12 - le jeu reference_20 du depot", "[scenario][graines][C5]") {
  const std::filesystem::path scenarios = racine_du_depot() / "scenarios";
  REQUIRE(std::filesystem::is_regular_file(scenarios / "graines" / "reference_20.toml"));
  std::vector<std::uint64_t> graines;
  const std::vector<Erreur> fautes = erreurs_de([&] {
    graines =
        analyser_scenario(scenario_de_graines("reference_20"), scenarios / "p0" / "essai.toml")
            .graines;
    return 0;
  });
  REQUIRE((fautes.empty() ? "" : resume(fautes.front())) == "");
  CHECK(graines.size() == 20);
  CHECK(std::set<std::uint64_t>(graines.begin(), graines.end()).size() == 20);
  std::size_t grandes = 0;
  for (const std::uint64_t graine : graines) {
    grandes += graine > (std::uint64_t{1} << 32U) ? 1U : 0U;
  }
  CHECK(grandes >= 4);
}
