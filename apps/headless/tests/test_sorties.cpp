// SPDX-License-Identifier: MIT
// Les deux textes qui résument une exécution (tranche T0.12) : verdict.toml, octet pour octet
// (C9, table V) ; rapport.md, dont la mise en page est libre (C10).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <toml++/toml.hpp>

#include "alife/command/commandes.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/headless/sorties.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_headless.hpp"

namespace {

using namespace alife::headless::tests;
using alife::command::Entree;
using alife::command::RetirerParticule;
using alife::core::IdEntite;
using alife::core::Instant;
using alife::headless::texte_rapport;
using alife::headless::texte_verdict;
using alife::metrics::Mesure;
using alife::scenario::Condition;
using alife::scenario::Constat;
using alife::scenario::Critere;
using alife::scenario::ResultatGraine;
using alife::scenario::Scenario;
using alife::spatial::Espace;
using alife::spatial::Topologie;
using alife::world::Refus;

constexpr double infini = std::numeric_limits<double>::infinity();
constexpr double pas_un_nombre = std::numeric_limits<double>::quiet_NaN();

// --- Table V ------------------------------------------------------------------------------------

Constat constat(bool reussi, double pire, std::int64_t date = 0) {
  return {reussi, Mesure{Instant{date}, pire}};
}

Entree refus_de_retrait(std::int64_t date, std::uint64_t particule,
                        Refus raison = Refus::ParticuleInconnue) {
  return {Instant{date}, RetirerParticule{IdEntite{particule}}, {.refus = raison}};
}

Scenario scenario_de_la_table_v() {
  return {.nom = "exemple",
          .fin = Instant{2'000'000},
          .graines = {7, 9'223'372'036'854'775'807U},
          .depart = {.espace = Espace{{8.0F, 8.0F}, Topologie::Tore}},
          .criteres = {
              {.metrique = "energie_totale",
               .condition = Condition::ConstantA,
               .valeur = 100.0,
               .tolerance_relative = 1e-12},
              {.metrique = "particules",
               .condition = Condition::AuMoins,
               .valeur = 2.5,
               .date = Instant{500'000},
               .proportion_graines_min = 0.5},
              {.metrique = "energie_reservoir", .condition = Condition::AuPlus, .valeur = 1e23}}};
}

std::vector<ResultatGraine> resultats_de_la_table_v() {
  return {{.graine = 7,
           .hash = 0x2A,
           .constats = {constat(true, 100.00000000000001), constat(true, 3.0, 500'000),
                        constat(true, 1e6)}},
          {.graine = 9'223'372'036'854'775'807U,
           .hash = 0xFEDCBA9876543210U,
           .constats = {constat(false, pas_un_nombre), {false, std::nullopt}, constat(true, -0.5)},
           .refus = {refus_de_retrait(30, 1)}}};
}

constexpr std::string_view table_v = R"(scenario = "exemple"
reussi = false
duree_us = 2000000

[[criteres]]
metrique = "energie_totale"
condition = "constant_a"
valeur = 100.0
tolerance_relative = 1e-12
proportion_graines_min = 1.0
graines_reussies = 1
reussi = false

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = 2.5
au_us = 500000
proportion_graines_min = 0.5
graines_reussies = 1
reussi = true

[[criteres]]
metrique = "energie_reservoir"
condition = "au_plus"
valeur = 1e+23
proportion_graines_min = 1.0
graines_reussies = 2
reussi = true

[[graines]]
graine = 7
hash = "0x000000000000002a"
refus = 0
reussis = [true, true, true]
valeurs = [100.00000000000001, 3.0, 1e+06]

[[graines]]
graine = 9223372036854775807
hash = "0xfedcba9876543210"
refus = 1
reussis = [false, false, true]
valeurs = [nan, nan, -0.5]
)";

/// Première ligne différente ; vide si les deux textes sont égaux octet pour octet.
std::string ecart(const std::string& obtenu, std::string_view attendu) {
  return difference({{"texte", obtenu}}, {{"texte", std::string{attendu}}});
}

}  // namespace

TEST_CASE("C9 T12 - table V octet par octet", "[headless][sorties][C9]") {
  const std::string obtenu = texte_verdict(scenario_de_la_table_v(), resultats_de_la_table_v());
  CHECK(ecart(obtenu, table_v) == "");
  CHECK(obtenu == table_v);

  // Une seule graine, sans refus : le scénario réussit, et le fichier le dit.
  std::vector<ResultatGraine> une_seule = resultats_de_la_table_v();
  une_seule.pop_back();
  const Lignes lignes = lignes_de(texte_verdict(scenario_de_la_table_v(), une_seule));
  REQUIRE(lignes.size() > 1);
  CHECK(lignes[1] == "reussi = true");

  CHECK(argument_invalide([] { return texte_verdict(scenario_de_la_table_v(), {}); }));
}

TEST_CASE("C9 T12 - un reel reste un reel une fois relu", "[headless][sorties][C9]") {
  struct Ligne {
    double valeur;
    const char* ecrit;
  };
  const std::vector<Ligne> table{
      {0.0, "0.0"},
      {1.0, "1.0"},
      {-3.0, "-3.0"},
      {0.1 + 0.2, "0.30000000000000004"},
      {0.00001, "1e-05"},
      {123456.0, "123456.0"},
      {1234567.0, "1.234567e+06"},
      {(std::numeric_limits<double>::max)(), "1.7976931348623157e+308"},
      {infini, "inf"},
      {-infini, "-inf"},
      {pas_un_nombre, "nan"},
      {-pas_un_nombre, "nan"},
  };
  Scenario scenario = scenario_de_la_table_v();
  scenario.criteres.assign(table.size(), Critere{.metrique = "particules", .valeur = 1.0});
  ResultatGraine resultat{.graine = 1};
  std::string attendu = "valeurs = [";
  for (const Ligne& ligne : table) {
    resultat.constats.push_back(constat(true, ligne.valeur));
    attendu += (attendu.ends_with("[") ? "" : ", ") + std::string{ligne.ecrit};
  }
  attendu += "]";
  const std::string verdict = texte_verdict(scenario, std::vector<ResultatGraine>{resultat});
  CHECK(derniere_ligne(verdict) == attendu);

  const toml::table relu = toml::parse(verdict);
  const toml::array* const valeurs = relu["graines"][0]["valeurs"].as_array();
  REQUIRE(valeurs != nullptr);
  REQUIRE(valeurs->size() == table.size());
  for (std::size_t rang = 0; rang < table.size(); ++rang) {
    INFO(table[rang].ecrit);
    const std::optional<double> lu = (*valeurs)[rang].value_exact<double>();
    REQUIRE(lu.has_value());
    CHECK((*lu == table[rang].valeur || (std::isnan(*lu) && std::isnan(table[rang].valeur))));
  }
  CHECK(relu["criteres"][0]["valeur"].value_exact<double>() == 1.0);
  CHECK(relu["criteres"][0]["proportion_graines_min"].value_exact<double>() == 1.0);
}

// --- C10 : le rapport ---------------------------------------------------------------------------

namespace {

bool contient(const std::string& contenu, std::string_view morceau) {
  return contenu.find(morceau) != std::string::npos;
}

std::size_t nombre_de_lignes(const std::string& contenu) {
  return lignes_de(contenu).size();
}

}  // namespace

TEST_CASE("C10 T12 - contenu du rapport", "[headless][sorties][C10]") {
  const Scenario scenario = scenario_de_la_table_v();
  std::vector<ResultatGraine> resultats = resultats_de_la_table_v();
  // Des valeurs qui s'écrivent de la même façon partout : la mise en page est libre.
  resultats[0].constats[1] = constat(true, 3.25, 500'000);
  resultats[0].constats[2] = constat(true, 1234.5);
  const std::string date = "2026-12-25 14:03:12 UTC";
  const std::string rapport = texte_rapport(scenario, resultats, date);

  CHECK(contient(rapport, "exemple"));
  for (const auto& critere : scenario.criteres) {
    CHECK(contient(rapport, critere.metrique));
  }
  for (const char* const morceau : {"9223372036854775807", "000000000000002a", "fedcba9876543210",
                                    "100.00000000000001", "3.25", "1234.5", "-0.5"}) {
    INFO(morceau);
    CHECK(contient(rapport, morceau));
  }
  CHECK((contient(rapport, "nan") || contient(rapport, "NaN")));
  CHECK_FALSE(contient(rapport, "\r"));
  CHECK(rapport.ends_with("\n"));

  // Mêmes arguments, même texte ; la date ne change que sa ligne, qui la porte telle quelle.
  CHECK(ecart(texte_rapport(scenario, resultats, date), rapport) == "");
  const Lignes lignes = lignes_de(rapport);
  CHECK(std::count(lignes.begin(), lignes.end(), "Date : " + date) == 1);
  const std::string plus_tard = texte_rapport(scenario, resultats, "un autre jour");
  CHECK(contient(plus_tard, "\nDate : un autre jour\n"));
  CHECK(ecart(sans_date(plus_tard), sans_date(rapport)) == "");
  CHECK(nombre_de_lignes(plus_tard) == nombre_de_lignes(rapport));

  // Le verdict d'un critère y est : le changer change le texte.
  std::vector<ResultatGraine> autres = resultats;
  autres[0].constats[0].reussi = false;
  CHECK(texte_rapport(scenario, autres, date) != rapport);

  CHECK(argument_invalide([&] { return texte_rapport(scenario, {}, date); }));
}

TEST_CASE("C10 T12 - une ligne par refus dans le rapport", "[headless][sorties][C10]") {
  const Scenario scenario = scenario_de_la_table_v();
  const auto rapport = [&](std::size_t rang, const std::vector<Entree>& refus) {
    std::vector<ResultatGraine> resultats = resultats_de_la_table_v();
    resultats[1].refus.clear();
    resultats[rang].refus = refus;
    return texte_rapport(scenario, resultats, "un jour");
  };
  const Entree premier = refus_de_retrait(30, 1);
  const Entree second = refus_de_retrait(1'234'567, 1);
  const std::string avec_un = rapport(0, {premier});
  CHECK(nombre_de_lignes(avec_un) > nombre_de_lignes(rapport(0, {})));
  CHECK(nombre_de_lignes(rapport(0, {premier, second})) == nombre_de_lignes(avec_un) + 1);
  CHECK(nombre_de_lignes(rapport(0, {premier, second, second})) == nombre_de_lignes(avec_un) + 2);
  // La ligne dit quand, et pourquoi.
  CHECK(rapport(0, {second}) != avec_un);
  CHECK(rapport(0, {refus_de_retrait(30, 1, Refus::ReservoirInsuffisant)}) != avec_un);
}
