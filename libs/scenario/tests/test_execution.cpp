// SPDX-License-Identifier: MIT
// Exécuter un scénario avec une graine (tranche T0.12, C7) : la table E, calculée à la main ; le
// même monde qu'une Simulation ordinaire ; critères à une date quand les fenêtres ont fusionné.

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commandes.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/lecture.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_scenario.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::command::AjouterParticule;
using alife::command::Entree;
using alife::command::ModifierParametre;
using alife::command::RetirerParticule;
using alife::command::Simulation;
using alife::metrics::Fenetre;
using alife::metrics::Registre;
using alife::metrics::Serie;
using alife::scenario::analyser_scenario;
using alife::scenario::Condition;
using alife::scenario::Constat;
using alife::scenario::Evenement;
using alife::scenario::executer_graine;
using alife::scenario::ResultatGraine;
using alife::scenario::Scenario;
using alife::world::Depart;
using alife::world::Parametre;
using alife::world::Refus;

/// « réussi ou échoué, pire valeur, date ».
std::string ecrire_constat(const Constat& constat) {
  return std::string{constat.reussi ? "reussi, " : "echoue, "} +
         (constat.pire
              ? ecrire(constat.pire->valeur) + ", " + ecrire(constat.pire->instant.microsecondes())
              : "aucune");
}

Lignes constats_de(const ResultatGraine& resultat) {
  Lignes lignes;
  for (const Constat& constat : resultat.constats) {
    lignes.push_back(ecrire_constat(constat));
  }
  return lignes;
}

/// Une simulation ordinaire de ce scénario, tous ses événements confiés d'avance, sans avancer.
std::unique_ptr<Simulation> simulation_ordinaire(const Scenario& scenario, std::uint64_t graine,
                                                 Registre* registre = nullptr) {
  Depart depart = scenario.depart;
  depart.graine = graine;
  auto simulation = std::make_unique<Simulation>(depart, 1, registre);
  for (const Evenement& evenement : scenario.evenements) {
    simulation->soumettre(evenement.date, evenement.commande);
  }
  return simulation;
}

// --- Table E ------------------------------------------------------------------------------------

constexpr const char* table_e = R"([scenario]
nom = "table_e"
duree_s = 0.00005
graines = [9]

[monde]
type = "particules"
taille_m = [8, 8]
energie_totale_j = 100
vitesse_max_m_s = 0
periode_mouvement_s = 0.00001
periode_echange_s = 0.00002

[[evenements]]
date_s = 0.00005
type = "retirer_particule"
particule = 2

[[evenements]]
date_s = 0
type = "ajouter_particule"
position_m = [1, 1]
energie_j = 8

[[evenements]]
date_s = 0
type = "ajouter_particule"
position_m = [1.5, 1]
energie_j = 4

[[evenements]]
date_s = 0.000005
type = "modifier_parametre"
parametre = "part_echangee"
valeur = 1

[[evenements]]
date_s = 0.00002
type = "ajouter_particule"
position_m = [4, 4]
energie_j = 80

[[evenements]]
date_s = 0.000025
type = "ajouter_particule"
position_m = [4, 4]
energie_j = 9

[[evenements]]
date_s = 0.00003
type = "retirer_particule"
particule = 1

[[evenements]]
date_s = 0.00003
type = "retirer_particule"
particule = 1

[[criteres]]
metrique = "energie_totale"
condition = "constant_a"
valeur = 100

[[criteres]]
metrique = "energie_reservoir"
condition = "constant_a"
valeur = 8
au_s = 0.00002

[[criteres]]
metrique = "energie_reservoir"
condition = "constant_a"
valeur = 14
au_s = 0.00003

[[criteres]]
metrique = "energie_reservoir"
condition = "constant_a"
valeur = 20
au_s = 0.00005

[[criteres]]
metrique = "particules"
condition = "au_plus"
valeur = 3

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = 2
au_s = 0.00004

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = 2

[[criteres]]
metrique = "energie_reservoir"
condition = "au_plus"
valeur = 87
)";

}  // namespace

TEST_CASE("C7 T12 - table E calculee a la main", "[scenario][execution][C7]") {
  const Scenario scenario = analyser_scenario(table_e, "table_e.toml");
  Registre registre;
  const ResultatGraine resultat = executer_graine(scenario, 9, 1, registre);
  CHECK(resultat.graine == 9);
  CHECK(constats_de(resultat) == Lignes{"reussi, 100, 0", "reussi, 8, 20", "reussi, 14, 30",
                                        "reussi, 20, 50", "reussi, 3, 20", "reussi, 2, 40",
                                        "echoue, 1, 50", "echoue, 88, 0"});
  Lignes refus;
  for (const Entree& entree : resultat.refus) {
    refus.push_back(ecrire(entree.instant.microsecondes()) + " : " + ecrire(entree.commande) +
                    ", refus " + ecrire(static_cast<int>(entree.reponse.refus)));
  }
  CHECK(refus ==
        Lignes{"25 : ajouter en (4 ; 4), vitesse (0 ; 0), 9 J, refus " +
                   ecrire(static_cast<int>(Refus::ReservoirInsuffisant)),
               "30 : retirer 1, refus " + ecrire(static_cast<int>(Refus::ParticuleInconnue))});
  const Serie* const reservoir = registre.serie("energie_reservoir");
  REQUIRE(reservoir != nullptr);
  CHECK(reservoir->fenetres().size() == 6);
  REQUIRE(reservoir->derniere().has_value());
  CHECK(reservoir->derniere()->instant == Instant{50});

  const auto ordinaire = simulation_ordinaire(scenario, 9);
  ordinaire->avancer_jusqua(Instant{50});
  CHECK(resultat.hash == ordinaire->monde().hash());
}

// --- Le même monde qu'une Simulation ordinaire --------------------------------------------------

namespace {

constexpr std::int64_t fin_us = 250'000;

/// Cent particules qui s'échangent de l'énergie pendant un quart de seconde ; des événements entre
/// deux pas, au début d'un pas, et trois à la date de la fin, écrits les premiers. À date égale,
/// l'ordre décide des numéros des deux particules ajoutées.
Scenario scenario_anime(Topologie topologie) {
  return {.nom = "anime",
          .fin = Instant{fin_us},
          .graines = {7},
          .depart = {.espace = Espace{{12.0F, 9.0F}, topologie},
                     .nombre_particules = 100,
                     .energie_totale = Energie{400.0},
                     .energie_max_initiale = Energie{2.5},
                     .periode_mouvement = Pas{10'000},
                     .periode_echange = Pas{15'000}},
          .evenements = {
              {Instant{fin_us}, AjouterParticule{{6.0F, 4.5F}, {0.5F, -1.25F}, Energie{3.0}}},
              {Instant{fin_us}, AjouterParticule{{2.0F, 1.0F}, {}, Energie{1.0}}},
              {Instant{fin_us}, RetirerParticule{IdEntite{7}}},
              {Instant{100'000}, ModifierParametre{Parametre::VitesseMax, 4.0}},
              {Instant{0}, AjouterParticule{{1.0F, 2.0F}, {0.75F, -0.5F}, Energie{20.0}}},
              {Instant{35'001}, RetirerParticule{IdEntite{5}}},
          }};
}

/// Les fenêtres de toutes les séries, en clair.
Lignes mesures_de(const Registre& registre) {
  Lignes lignes;
  for (const Serie& serie : registre.series()) {
    for (const Fenetre& une : serie.fenetres()) {
      lignes.push_back(serie.definition().nom + " " + ecrire(une.debut.microsecondes()) + " : " +
                       ecrire(une.minimum) + ", " + ecrire(une.maximum));
    }
  }
  return lignes;
}

}  // namespace

TEST_CASE("C7 T12 - meme hash qu une simulation ordinaire", "[scenario][execution][C7]") {
  // La seconde graine dépasse 32 bits ; réduite à ses 32 bits bas, elle serait la première.
  constexpr std::array<std::uint64_t, 2> graines{7, (std::uint64_t{1} << 40U) + 7U};
  const std::vector<std::optional<Instant>> dates{Instant{0}, Instant{120'000}, Instant{fin_us}};
  for (const Topologie topologie : {Topologie::Tore, Topologie::Murs}) {
    const Scenario sans_critere = scenario_anime(topologie);
    Scenario avec_criteres = sans_critere;
    avec_criteres.criteres.push_back({.metrique = "energie_totale"});
    for (const std::optional<Instant>& date : dates) {
      avec_criteres.criteres.push_back({.metrique = "particules", .date = date});
    }
    for (const std::uint64_t graine : graines) {
      INFO((topologie == Topologie::Tore ? "tore" : "murs") << ", graine " << graine);
      const auto ordinaire = simulation_ordinaire(sans_critere, graine);
      ordinaire->avancer_jusqua(Instant{fin_us});
      Registre registre_ordinaire;
      const auto mesuree = simulation_ordinaire(sans_critere, graine, &registre_ordinaire);
      mesuree->avancer_jusqua(Instant{fin_us + 1});

      for (const std::size_t nb_threads : {std::size_t{1}, std::size_t{4}}) {
        for (const Scenario* const scenario :
             std::array<const Scenario*, 2>{&sans_critere, &avec_criteres}) {
          INFO(nb_threads << " threads, " << scenario->criteres.size() << " criteres");
          Registre registre;
          const ResultatGraine resultat = executer_graine(*scenario, graine, nb_threads, registre);
          CHECK(resultat.graine == graine);
          CHECK(resultat.hash == ordinaire->monde().hash());
          CHECK(resultat.refus.empty());
          CHECK(mesures_de(registre) == mesures_de(registre_ordinaire));
          // La dernière mesure décrit l'état dont on a le hash, événements de la fin compris.
          const Serie* const reservoir = registre.serie("energie_reservoir");
          REQUIRE(reservoir != nullptr);
          REQUIRE(reservoir->derniere().has_value());
          CHECK(reservoir->derniere()->instant == Instant{fin_us});
          CHECK(reservoir->derniere()->valeur == ordinaire->monde().reservoir().valeur());
        }
      }
    }
  }
}

TEST_CASE("C7 T12 - une date se juge sur sa seule mesure", "[scenario][execution][C7]") {
  // Un registre de deux fenêtres mélange vite les mesures : à une date, seule la sienne compte. Un
  // événement à chaque pas donne au réservoir une valeur différente à chaque date.
  Scenario scenario{.nom = "dates",
                    .fin = Instant{90'000},
                    .graines = {1},
                    .depart = {.espace = Espace{{8.0F, 8.0F}, Topologie::Tore},
                               .energie_totale = Energie{100.0}}};
  Lignes attendus;
  for (std::int64_t rang = 9; rang >= 0; --rang) {
    const Instant date{rang * 10'000};
    scenario.evenements.push_back({date, AjouterParticule{{1.0F, 1.0F}, {}, Energie{1.0}}});
    const double reserve = 99.0 - static_cast<double>(rang);
    scenario.criteres.push_back({.metrique = "energie_reservoir",
                                 .condition = Condition::ConstantA,
                                 .valeur = reserve,
                                 .date = date});
    attendus.push_back("reussi, " + ecrire(reserve) + ", " + ecrire(date.microsecondes()));
  }
  for (const std::size_t fenetres_max : {std::size_t{2}, Registre::fenetres_max_par_defaut}) {
    INFO(fenetres_max << " fenetres au plus");
    Registre registre{fenetres_max};
    CHECK(constats_de(executer_graine(scenario, 1, 1, registre)) == attendus);
  }
}

TEST_CASE("C7 T12 - executions refusees", "[scenario][execution][C7]") {
  Scenario scenario = scenario_anime(Topologie::Tore);
  const auto executer = [&](std::size_t nb_threads) {
    return levee_par([&] {
      Registre registre;
      return executer_graine(scenario, 1, nb_threads, registre);
    });
  };
  CHECK(executer(0) == Levee::ArgumentInvalide);
  for (const std::optional<Instant>& date :
       std::array<std::optional<Instant>, 2>{std::nullopt, Instant{0}}) {
    scenario.criteres = {{.metrique = "biomasse", .date = date}};
    CHECK(executer(1) == Levee::ArgumentInvalide);
  }
}
