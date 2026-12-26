// SPDX-License-Identifier: MIT
// Accepté, donc exécutable (tranche T0.12, C4) : la lecture et le monde ont les mêmes bornes,
// chaque clé a celles du mode d'emploi, et une date en secondes donne exactement sa microseconde.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/simulation.hpp"
#include "alife/core/aleatoire.hpp"
#include "alife/core/temps.hpp"
#include "alife/scenario/lecture.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_scenario.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::command::Entree;
using alife::command::Simulation;
using alife::scenario::analyser_scenario;
using alife::scenario::Erreur;
using alife::scenario::Evenement;
using alife::scenario::Scenario;
using alife::world::Depart;
using alife::world::MondeParticules;
using alife::world::Parametre;
using alife::world::Parametres;
using alife::world::Refus;

constexpr double infini = std::numeric_limits<double>::infinity();
constexpr double million = 1'000'000.0;
constexpr double geante = 1e100;

/// Négatif, et le plus près de 0 que toutes les bibliothèques lisent de la même façon : plus
/// petits, les nombres perdent des chiffres (« dénormalisés »).
constexpr double juste_sous_zero = -2.2250738585072014e-308;

double juste_apres(double nombre) {
  return std::nextafter(nombre, infini);
}

bool accepte(const std::vector<Remplacement>& remplacements) {
  return fautes_de(scenario_avec(remplacements)).empty();
}

/// Le monde du texte de départ, sans particule.
Depart monde_vide(Topologie topologie = Topologie::Tore) {
  return {.espace = Espace{{8.0F, 8.0F}, topologie}, .energie_totale = Energie{100.0}};
}

bool monde_construit(const Depart& depart) {
  return levee_par([&] { return MondeParticules{depart, 1}.hash(); }) == Levee::Rien;
}

struct Reglage {
  Parametre parametre{};
  double Parametres::*champ{};
  const char* cle{};
  double maximum{};
};

constexpr std::array<Reglage, 4> reglages{{
    {Parametre::VitesseMax, &Parametres::vitesse_max, "vitesse_max_m_s", million},
    {Parametre::Agitation, &Parametres::agitation, "agitation", 1.0},
    {Parametre::PorteeEchange, &Parametres::portee_echange, "portee_echange_m", million},
    {Parametre::PartEchangee, &Parametres::part_echangee, "part_echangee", 1.0},
}};

}  // namespace

TEST_CASE("C4 T12 - la lecture accepte ce que le monde accepte", "[scenario][bornes][C4]") {
  SECTION("les quatre reglages, au depart et par un evenement") {
    for (const Reglage& reglage : reglages) {
      for (const double valeur :
           {0.0, juste_sous_zero, reglage.maximum, juste_apres(reglage.maximum)}) {
        INFO(reglage.cle << " = " << ecrire(valeur));
        Depart depart = monde_vide();
        depart.parametres.*(reglage.champ) = valeur;
        const bool par_le_monde = monde_construit(depart);
        CHECK(par_le_monde == (valeur == 0.0 || valeur == reglage.maximum));
        CHECK(accepte({{10, std::string{reglage.cle} + " = " + ecrire(valeur)}}) == par_le_monde);

        MondeParticules monde{monde_vide(), 1};
        CHECK((monde.regler(reglage.parametre, valeur).refus == Refus::Aucun) == par_le_monde);
        CHECK(accepte({{17, "type = \"modifier_parametre\""},
                       {18, "parametre = \"" + std::string{reglage.cle} + "\""},
                       {19, "valeur = " + ecrire(valeur)}}) == par_le_monde);
      }
    }
  }
  SECTION("l energie des particules et celle du monde") {
    struct Partage {
      std::size_t nombre;
      double chacune;
      double totale;
    };
    // En machine, 3 fois 0,1 dépasse 0,3 : le monde refuse, la lecture aussi. Une division au lieu
    // d'une multiplication se tromperait sur 1,3 et sur 0,7.
    const std::vector<Partage> partages{
        {3, 0.1, 0.3},   {3, 0.1, 0.30000000000000004}, {3, 1.3, 3.9}, {3, 0.7, 2.0999999999999996},
        {20, 4.0, 80.0}, {20, 4.0, 79.99999999999999},  {0, 4.0, 0.0}};
    std::size_t refus = 0;
    for (const Partage& partage : partages) {
      INFO(partage.nombre << " particules de " << ecrire(partage.chacune) << " J au plus, "
                          << ecrire(partage.totale) << " J en tout");
      Depart depart = monde_vide();
      depart.nombre_particules = partage.nombre;
      depart.energie_max_initiale = Energie{partage.chacune};
      depart.energie_totale = Energie{partage.totale};
      const bool par_le_monde = monde_construit(depart);
      refus += par_le_monde ? 0U : 1U;
      CHECK(accepte({{9, "energie_totale_j = " + ecrire(partage.totale)},
                     {12, "nombre = " + ecrire(partage.nombre)},
                     {13, "energie_max_j = " + ecrire(partage.chacune)}}) == par_le_monde);
    }
    CHECK(refus == 3);  // les deux réponses ont bien été vues
  }
  SECTION("la position d une particule") {
    // Le monde arrondit, puis juge : 7,9999999999 et 8,0000000001 y valent tous deux 8.
    const std::vector<double> coordonnees{0.0, -1e-30,       7.9999995231628418, 7.9999999999,
                                          8.0, 8.0000000001, 8.0000009536743164};
    for (const Topologie topologie : {Topologie::Tore, Topologie::Murs}) {
      for (const double coordonnee : coordonnees) {
        for (const bool en_x : {true, false}) {
          const double x = en_x ? coordonnee : 1.0;
          const double y = en_x ? 1.0 : coordonnee;
          const bool tore = topologie == Topologie::Tore;
          INFO((tore ? "tore, " : "murs, ") << ecrire(x) << " ; " << ecrire(y));
          MondeParticules monde{monde_vide(topologie), 1};
          const bool par_le_monde =
              monde.ajouter({static_cast<float>(x), static_cast<float>(y)}, {}, Energie{1.0})
                  .refus == Refus::Aucun;
          CHECK(accepte({{10, tore ? "" : "topologie = \"murs\""},
                         {17, "type = \"ajouter_particule\""},
                         {18, "position_m = [" + ecrire(x) + ", " + ecrire(y) + "]"},
                         {19, "energie_j = 1"}}) == par_le_monde);
        }
      }
    }
  }
}

namespace {

/// Une valeur à la borne d'une clé, ou la première au-delà.
struct Borne {
  std::vector<Remplacement> remplacements{};
  std::string faute{};  ///< vide : acceptée
};

std::vector<Borne> bornes_du_mode_d_emploi() {
  const std::string trop_petit = ecrire(std::nextafter(0.001, 0.0));
  const std::string un_million_et_plus = ecrire(juste_apres(million));
  std::vector<Borne> bornes{
      {{{3, "duree_s = 0.000001"}, {10, "periode_mouvement_s = 0.000001"}, {16, "date_s = 0"}}, ""},
      {{{8, "taille_m = [8, 0.001]"}}, ""},
      {{{8, "taille_m = [1000000, 8]"}}, ""},
      {{{8, "taille_m = [" + trop_petit + ", 8]"}}, "8 monde.taille_m"},
      {{{8, "taille_m = [8, " + trop_petit + "]"}}, "8 monde.taille_m"},
      {{{8, "taille_m = [" + un_million_et_plus + ", 8]"}}, "8 monde.taille_m"},
      {{{8, "taille_m = [8, " + un_million_et_plus + "]"}}, "8 monde.taille_m"},
      {{{12, "nombre = 1000000"}, {13, "energie_max_j = 0"}}, ""},
      {{{12, "nombre = 1000001"}, {13, "energie_max_j = 0"}}, "12 population_initiale.nombre"},
      {{{18, "particule = 1"}}, ""},
      {{{18, "particule = 9223372036854775807"}}, ""},
      {{{18, "particule = -1"}}, "18 evenements.particule"},
      {{{25, "au_s = 0"}}, ""},
      {{{25, "au_s = -0.01"}}, "25 criteres.au_s"},
      {{{23, "valeur = 1.7976931348623157e308"}}, ""},
      {{{23, "valeur = -1.7976931348623157e308"}}, ""},
      {{{24, "tolerance_relative = 0"}}, ""},
      {{{24, "tolerance_relative = 1"}}, ""},
      {{{24, "tolerance_relative = " + ecrire(juste_sous_zero)}}, "24 criteres.tolerance_relative"},
      {{{24, "tolerance_relative = " + ecrire(juste_apres(1.0))}},
       "24 criteres.tolerance_relative"},
      {{{25, "proportion_graines_min = " + ecrire(-juste_sous_zero)}}, ""},
      {{{25, "proportion_graines_min = 1"}}, ""},
      {{{25, "proportion_graines_min = " + ecrire(juste_apres(1.0))}},
       "25 criteres.proportion_graines_min"},
  };
  for (const char* const cle : {"periode_mouvement_s", "periode_echange_s"}) {
    const std::string debut = std::string{cle} + " = ";
    const std::string faute = std::string{"10 monde."} + cle;
    const Remplacement un_milliard{3, "duree_s = 1000000000"};
    bornes.push_back({{{10, debut + "0.000001"}}, ""});
    bornes.push_back({{un_milliard, {10, debut + "1000000000"}}, ""});
    bornes.push_back({{{10, debut + "0"}}, faute});
    bornes.push_back({{{10, debut + "0.0000005"}}, faute});
    bornes.push_back({{un_milliard, {10, debut + "1000000000.0000001"}}, faute});
  }
  // Énergies : de 0 à 10^100 J. Sans particule au départ, leur partage n'est jamais en cause.
  const std::string trop = ecrire(juste_apres(geante));
  const std::string negative = ecrire(juste_sous_zero);
  const Remplacement personne{12, "nombre = 0"};
  const Remplacement ajout{17, "type = \"ajouter_particule\""};
  const Remplacement ici{18, "position_m = [1, 1]"};
  for (const char* const permise : {"0", "1e100"}) {
    bornes.push_back({{personne, {9, std::string{"energie_totale_j = "} + permise}}, ""});
    bornes.push_back({{personne, {13, std::string{"energie_max_j = "} + permise}}, ""});
    // Plus que n'en a le réservoir : seul le monde peut le dire, à la date de l'événement.
    bornes.push_back({{ajout, ici, {19, std::string{"energie_j = "} + permise}}, ""});
  }
  for (const std::string& refusee : {negative, trop}) {
    bornes.push_back(
        {{personne, {9, "energie_totale_j = " + refusee}}, "9 monde.energie_totale_j"});
    bornes.push_back(
        {{personne, {13, "energie_max_j = " + refusee}}, "13 population_initiale.energie_max_j"});
    bornes.push_back({{ajout, ici, {19, "energie_j = " + refusee}}, "19 evenements.energie_j"});
  }
  const auto lancer_a = [&](const std::string& vitesse, const std::string& faute) {
    bornes.push_back({{ajout, ici, {19, "energie_j = 1\nvitesse_m_s = " + vitesse}}, faute});
  };
  lancer_a("[-1000000, 1000000]", "");
  lancer_a("[1000000, -1000000]", "");
  lancer_a("[" + un_million_et_plus + ", 0]", "20 evenements.vitesse_m_s");
  lancer_a("[0, -" + un_million_et_plus + "]", "20 evenements.vitesse_m_s");
  return bornes;
}

/// Fait exécuter ce scénario par une vraie Simulation : elle n'en refuse pas le départ, et le monde
/// n'en refuse aucun événement, sauf pour une raison qui dépend de son état. Vide si tout va bien.
std::string refus_a_l_execution(const Scenario& scenario) {
  Simulation simulation{scenario.depart, 1};
  for (const Evenement& evenement : scenario.evenements) {
    simulation.soumettre(Instant{0}, evenement.commande);
  }
  for (const Entree& entree : simulation.journal()) {
    const Refus refus = entree.reponse.refus;
    if (refus != Refus::Aucun && refus != Refus::ReservoirInsuffisant &&
        refus != Refus::ParticuleInconnue) {
      return ecrire(entree.commande) + " refusee par le monde";
    }
  }
  return {};
}

}  // namespace

TEST_CASE("C4 T12 - bornes de chaque cle", "[scenario][bornes][C4]") {
  for (const Borne& borne : bornes_du_mode_d_emploi()) {
    INFO(en_clair(borne.remplacements));
    const std::string contenu = scenario_avec(borne.remplacements);
    CHECK(fautes_de(contenu) == (borne.faute.empty() ? Lignes{} : Lignes{borne.faute}));
    if (borne.faute.empty()) {
      std::string refus;
      CHECK(erreurs_de([&] {
              const Scenario lu = analyser_scenario(contenu, "essai.toml");
              // Un million de particules se crée, mais lentement.
              if (lu.depart.nombre_particules <= 1000) {
                refus = refus_a_l_execution(lu);
              }
              return 0;
            }).empty());
      CHECK(refus == "");
    }
  }
  // Là où un réel est attendu, un nombre écrit sans point est le même que suivi de « .0 », même
  // s'il a trop de chiffres pour un double.
  for (const std::string& entier :
       {std::string{"-7"}, std::string{"9007199254740993"}, std::string{"-9007199254740995"},
        std::string{"9223372036854775807"}}) {
    INFO(entier);
    const auto lu = [&](const std::string& nombre) {
      return contenu_lu(scenario_avec({{23, "valeur = " + nombre}}));
    };
    CHECK(fautes_de(scenario_avec({{23, "valeur = " + entier}})) == Lignes{});
    CHECK(lu(entier) == lu(entier + ".0"));
  }
}

TEST_CASE("C4 T12 - microsecondes exactes", "[scenario][bornes][C4]") {
  // Tous les nombres de microsecondes de 1 à 3 000, les plus grands permis, des puissances de deux
  // et mille autres au hasard ; un événement pour chacun, dans un seul scénario.
  constexpr std::int64_t un_milliard_de_secondes = 1'000'000'000'000'000;
  std::vector<std::int64_t> dates;
  for (std::int64_t n = 1; n <= 3000; ++n) {
    dates.push_back(n);
    dates.push_back(un_milliard_de_secondes + 1 - n);
  }
  for (std::int64_t n = 4096; n < un_milliard_de_secondes; n *= 2) {
    dates.push_back(n - 1);
    dates.push_back(n + 1);
  }
  alife::core::FluxAleatoire flux =
      alife::core::Aleatoire{12}.flux_monde(alife::core::Usage::Essai, alife::core::NumeroPas{0});
  for (int fois = 0; fois < 1000; ++fois) {
    dates.push_back(static_cast<std::int64_t>(flux.uniforme() * 1e15));
  }
  std::string contenu = scenario_avec({{3, "duree_s = 1000000000"}});
  for (const std::int64_t date : dates) {
    const std::string decimales = std::to_string(date % 1'000'000);
    contenu += "[[evenements]]\ndate_s = " + std::to_string(date / 1'000'000) + "." +
               std::string(6 - decimales.size(), '0') + decimales +
               "\ntype = \"retirer_particule\"\nparticule = 1\n";
  }
  std::vector<std::int64_t> lues;
  const std::vector<Erreur> fautes = erreurs_de([&] {
    const Scenario lu = analyser_scenario(contenu, "essai.toml");
    std::transform(lu.evenements.begin(), lu.evenements.end(), std::back_inserter(lues),
                   [](const Evenement& evenement) { return evenement.date.microsecondes(); });
    return 0;
  });
  REQUIRE((fautes.empty() ? "" : resume(fautes.front())) == "");
  REQUIRE(lues.size() == dates.size() + 1);  // le premier est celui du texte de départ
  std::size_t fausses = 0;
  for (std::size_t rang = 0; rang < dates.size(); ++rang) {
    if (lues[rang + 1] != dates[rang]) {
      if (++fausses <= 5) {
        UNSCOPED_INFO(dates[rang] << " us lues comme " << lues[rang + 1]);
      }
    }
  }
  CHECK(fausses == 0);
}
