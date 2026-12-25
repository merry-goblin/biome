// SPDX-License-Identifier: MIT
// Juger un critère (tranche T0.12, C6) : table J, puis séries au hasard, où les fenêtres doivent
// dire ce que dirait chaque mesure. Bilan de plusieurs graines (C8).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/command/commandes.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/world/particules.hpp"
#include "outils_scenario.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::command::Entree;
using alife::command::RetirerParticule;
using alife::metrics::Fenetre;
using alife::metrics::Mesure;
using alife::metrics::Serie;
using alife::scenario::Bilan;
using alife::scenario::Condition;
using alife::scenario::Constat;
using alife::scenario::Critere;
using alife::scenario::dresser_bilan;
using alife::scenario::juger;
using alife::scenario::ResultatGraine;
using alife::scenario::Scenario;
using alife::world::Refus;

constexpr double infini = std::numeric_limits<double>::infinity();
constexpr double pas_un_nombre = std::numeric_limits<double>::quiet_NaN();
constexpr double le_plus_petit = std::numeric_limits<double>::denorm_min();

// --- Table J ------------------------------------------------------------------------------------

/// Fenêtre de deux mesures, dans la notation de la table J : « début : minimum, maximum ».
Fenetre fenetre(std::int64_t debut, double minimum, double maximum) {
  return {Instant{debut}, Instant{debut + 10}, 2, minimum + maximum, minimum, maximum};
}

Critere au_moins(double valeur) {
  return {.condition = Condition::AuMoins, .valeur = valeur};
}

Critere au_plus(double valeur) {
  return {.condition = Condition::AuPlus, .valeur = valeur};
}

Critere constant_a(double valeur, double tolerance) {
  return {.condition = Condition::ConstantA, .valeur = valeur, .tolerance_relative = tolerance};
}

/// « réussi ou échoué, pire valeur, date », comme dans la table J.
std::string ecrire_constat(const Constat& constat) {
  return std::string{constat.reussi ? "reussi, " : "echoue, "} +
         (constat.pire
              ? ecrire(constat.pire->valeur) + ", " + ecrire(constat.pire->instant.microsecondes())
              : "aucune");
}

struct LigneJ {
  Critere critere{};
  std::vector<Fenetre> fenetres{};
  std::string attendu{};
};

std::vector<LigneJ> table_j() {
  return {
      {au_moins(3), {fenetre(0, 3, 9), fenetre(10, 4, 5)}, "reussi, 3, 0"},
      {au_moins(3), {fenetre(0, 4, 9), fenetre(10, 2, 5), fenetre(20, 2, 3)}, "echoue, 2, 10"},
      {au_plus(9), {fenetre(0, 3, 9), fenetre(10, 4, 5)}, "reussi, 9, 0"},
      {au_plus(8), {fenetre(0, 3, 7), fenetre(10, 4, 9)}, "echoue, 9, 10"},
      {constant_a(100, 0.25), {fenetre(0, 75, 125)}, "reussi, 75, 0"},
      {constant_a(100, 0.25), {fenetre(0, 100, 100), fenetre(10, 74, 125)}, "echoue, 74, 10"},
      {constant_a(100, 0.25), {fenetre(0, 90, 126)}, "echoue, 126, 0"},
      {constant_a(-100, 0.25), {fenetre(0, -125, -75)}, "reussi, -125, 0"},
      {constant_a(0, 1), {fenetre(0, 0, 0)}, "reussi, 0, 0"},
      {constant_a(0, 1), {fenetre(0, 0, le_plus_petit)}, "echoue, 5e-324, 0"},
      {au_moins(3),
       {fenetre(0, 1, 9), fenetre(10, pas_un_nombre, pas_un_nombre), fenetre(20, 0, 5)},
       "echoue, nan, 10"},
      {au_plus(3), {fenetre(0, pas_un_nombre, pas_un_nombre)}, "echoue, nan, 0"},
      {constant_a(3, 1), {fenetre(0, pas_un_nombre, pas_un_nombre)}, "echoue, nan, 0"},
      {au_moins(3), {fenetre(0, 5, infini)}, "reussi, 5, 0"},
      {au_plus(3), {fenetre(0, 3, infini)}, "echoue, inf, 0"},
      {constant_a(3, 1), {fenetre(0, 3, infini)}, "echoue, inf, 0"},
      {au_moins(3), {}, "echoue, aucune"},
      {au_plus(3), {}, "echoue, aucune"},
      {constant_a(3, 1), {}, "echoue, aucune"},
      // Hors de la fiche. Sans tolérance, le nombre voisin échoue ; la valeur, elle, réussit.
      {constant_a(0.1, 0), {fenetre(0, 0.1, 0.1)}, "reussi, 0.1, 0"},
      {constant_a(0.1, 0),
       {fenetre(0, 0.1, 0.10000000000000002)},
       "echoue, 0.10000000000000002, 0"},
      // Un NaN reste le pire, même suivi de l'infini ; de deux NaN, le premier.
      {au_plus(3),
       {fenetre(0, pas_un_nombre, pas_un_nombre), fenetre(10, 1, infini),
        fenetre(20, pas_un_nombre, pas_un_nombre)},
       "echoue, nan, 0"},
  };
}

}  // namespace

TEST_CASE("C6 T12 - table J", "[scenario][jugement][C6]") {
  for (const LigneJ& ligne : table_j()) {
    std::string fenetres;
    for (const Fenetre& une : ligne.fenetres) {
      fenetres += ecrire(une.debut.microsecondes()) + " : " + ecrire(une.minimum) + ", " +
                  ecrire(une.maximum) + " ; ";
    }
    INFO(ecrire(ligne.critere) << " ; fenetres " << fenetres);
    CHECK(ecrire_constat(juger(ligne.critere, ligne.fenetres)) == ligne.attendu);
  }
}

// --- Séries au hasard ---------------------------------------------------------------------------

namespace {

/// À quel point une mesure est défavorable : plus ce nombre est grand, pire elle est ; un NaN l'est
/// plus que tout.
double gravite(const Critere& critere, double x) {
  if (std::isnan(x)) {
    return pas_un_nombre;
  }
  switch (critere.condition) {
    case Condition::AuMoins:
      return -x;
    case Condition::AuPlus:
      return x;
    case Condition::ConstantA:
      break;
  }
  return std::abs(x - critere.valeur);
}

/// La définition d'un critère, mesure par mesure (scenario.hpp, Condition).
bool remplie(const Critere& critere, double x) {
  switch (critere.condition) {
    case Condition::AuMoins:
      return x >= critere.valeur;
    case Condition::AuPlus:
      return x <= critere.valeur;
    case Condition::ConstantA:
      break;
  }
  return std::abs(x - critere.valeur) <= critere.tolerance_relative * std::abs(critere.valeur);
}

}  // namespace

TEST_CASE("C6 T12 - fenetres jugees comme chaque mesure", "[scenario][jugement][C6]") {
  rc::prop("même verdict et même pire valeur, quel que soit le nombre de fenêtres", [] {
    // Peu de valeurs différentes : les égalités, les bornes et les extrêmes reviennent souvent.
    const auto valeur = rc::gen::weightedOneOf<double>(
        {{8, rc::gen::element(-4.0, -3.0, -0.5, 0.0, 0.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0)},
         {1, rc::gen::element(infini, -infini, pas_un_nombre)}});
    const auto critere = *rc::gen::apply(
        [](Condition condition, double seuil, double tolerance) {
          return Critere{.condition = condition,
                         .valeur = seuil,
                         .tolerance_relative = condition == Condition::ConstantA ? tolerance : 0.0};
        },
        rc::gen::element(Condition::AuMoins, Condition::AuPlus, Condition::ConstantA),
        rc::gen::element(-3.0, 0.0, 1.0, 3.0, 4.0), rc::gen::element(0.0, 0.5, 1.0));
    const auto fenetres_max = *rc::gen::resize(100, rc::gen::inRange<std::size_t>(1, 9));
    const auto nombre = *rc::gen::resize(100, rc::gen::inRange<std::size_t>(1, 40));
    const auto mesures = *rc::gen::container<std::vector<double>>(nombre, valeur);

    Serie serie{{.nom = "essai", .unite = "1", .description = "essai", .periode = Pas{10}},
                fenetres_max};
    std::int64_t instant = 0;
    bool toutes = true;
    double pire = -infini;
    for (const double x : mesures) {
      serie.mesurer(Instant{instant}, x);
      instant += 10;
      toutes = toutes && remplie(critere, x);
      pire =
          std::isnan(pire) || std::isnan(x) ? pas_un_nombre : (std::max)(pire, gravite(critere, x));
    }
    const Constat constat = juger(critere, serie.fenetres());
    RC_LOG() << ecrire(critere) << ", " << fenetres_max << " fenetres au plus ; "
             << ecrire_constat(constat) << '\n';
    RC_ASSERT(constat.reussi == toutes);
    RC_ASSERT(constat.pire.has_value());
    RC_ASSERT(ecrire(gravite(critere, constat.pire->valeur)) == ecrire(pire));
    // Datée du début d'une fenêtre, dont elle est le minimum ou le maximum.
    const auto fenetres = serie.fenetres();
    RC_ASSERT(std::any_of(fenetres.begin(), fenetres.end(), [&](const Fenetre& une) {
      return une.debut == constat.pire->instant &&
             (ecrire(une.minimum) == ecrire(constat.pire->valeur) ||
              ecrire(une.maximum) == ecrire(constat.pire->valeur));
    }));
  });
}

// --- C8 : bilan ---------------------------------------------------------------------------------

namespace {

/// Un scénario réduit à ses critères, connus par leurs seules proportions.
Scenario scenario_de(const std::vector<double>& proportions) {
  Scenario scenario{.nom = "bilan", .depart = {.espace = Espace{{8.0F, 8.0F}, Topologie::Tore}}};
  for (const double proportion : proportions) {
    scenario.criteres.push_back({.proportion_graines_min = proportion});
  }
  return scenario;
}

/// Résultats de `total` graines, dont les premières remplissent chaque critère : `reussies[c]` pour
/// le critère c.
std::vector<ResultatGraine> resultats_de(std::size_t total,
                                         const std::vector<std::size_t>& reussies) {
  std::vector<ResultatGraine> resultats(total);
  for (std::size_t rang = 0; rang < total; ++rang) {
    resultats[rang].graine = rang;
    for (const std::size_t nombre : reussies) {
      resultats[rang].constats.push_back({rang < nombre, Mesure{Instant{0}, 1.0}});
    }
  }
  return resultats;
}

/// « reussi : 19 oui, 3 non » : le verdict, puis chaque critère.
std::string ecrire_bilan(const Bilan& bilan) {
  std::string clair = bilan.reussi ? "reussi :" : "echoue :";
  for (const auto& critere : bilan.criteres) {
    clair += " " + ecrire(critere.graines_reussies) + (critere.reussi ? " oui" : " non");
  }
  return clair;
}

}  // namespace

TEST_CASE("C8 T12 - proportion de graines", "[scenario][bilan][C8]") {
  const auto bilan = [](const std::vector<double>& proportions, std::size_t total,
                        const std::vector<std::size_t>& reussies) {
    return ecrire_bilan(dresser_bilan(scenario_de(proportions), resultats_de(total, reussies)));
  };
  CHECK(bilan({0.95}, 20, {19}) == "reussi : 19 oui");
  CHECK(bilan({0.95}, 20, {18}) == "echoue : 18 non");
  CHECK(bilan({0.07}, 100, {7}) == "reussi : 7 oui");
  CHECK(bilan({0.07}, 100, {6}) == "echoue : 6 non");
  CHECK(bilan({0.66}, 3, {2}) == "reussi : 2 oui");
  CHECK(bilan({0.67}, 3, {2}) == "echoue : 2 non");
  CHECK(bilan({1.0}, 3, {3}) == "reussi : 3 oui");
  CHECK(bilan({1.0}, 3, {2}) == "echoue : 2 non");
  // Plusieurs critères : un seul en échec suffit, où qu'il soit.
  CHECK(bilan({0.5, 1.0, 0.5}, 4, {2, 4, 3}) == "reussi : 2 oui 4 oui 3 oui");
  CHECK(bilan({0.5, 1.0, 0.5}, 4, {1, 4, 3}) == "echoue : 1 non 4 oui 3 oui");
  CHECK(bilan({0.5, 1.0, 0.5}, 4, {2, 4, 1}) == "echoue : 2 oui 4 oui 1 non");
}

TEST_CASE("C8 T12 - un refus fait echouer", "[scenario][bilan][C8]") {
  const Scenario scenario = scenario_de({0.5, 1.0});
  std::vector<ResultatGraine> resultats = resultats_de(5, {4, 5});
  REQUIRE(ecrire_bilan(dresser_bilan(scenario, resultats)) == "reussi : 4 oui 5 oui");
  // Une seule fois, dans une seule graine : tous les critères restent remplis.
  resultats[2].refus.push_back(
      Entree{Instant{30}, RetirerParticule{IdEntite{1}}, {.refus = Refus::ParticuleInconnue}});
  CHECK(ecrire_bilan(dresser_bilan(scenario, resultats)) == "echoue : 4 oui 5 oui");
}

TEST_CASE("C8 T12 - bilans impossibles", "[scenario][bilan][C8]") {
  const Scenario scenario = scenario_de({0.5, 1.0});
  const std::vector<ResultatGraine> aucun;
  CHECK(levee_par([&] { return dresser_bilan(scenario, aucun); }) == Levee::ArgumentInvalide);
  for (const std::size_t incomplete : {std::size_t{0}, std::size_t{2}}) {
    std::vector<ResultatGraine> resultats = resultats_de(3, {3, 3});
    resultats[incomplete].constats.pop_back();
    CHECK(levee_par([&] { return dresser_bilan(scenario, resultats); }) == Levee::ArgumentInvalide);
  }
  std::vector<ResultatGraine> en_trop = resultats_de(3, {3, 3});
  en_trop[1].constats.push_back({});
  CHECK(levee_par([&] { return dresser_bilan(scenario, en_trop); }) == Levee::ArgumentInvalide);
}
