// SPDX-License-Identifier: MIT
// Lecture d'un scénario (tranche T0.12) : un scénario juste (C1), une faute à la fois (C2, table
// F), plusieurs fautes ensemble et leurs textes (C3, table G). Le format, clé par clé, est dans
// « scenarios/README.md » ; les tables sont dans la fiche de tranche, section 1.

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commandes.hpp"
#include "alife/core/temps.hpp"
#include "alife/scenario/lecture.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_scenario.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::command::AjouterParticule;
using alife::command::ModifierParametre;
using alife::command::RetirerParticule;
using alife::scenario::Condition;
using alife::scenario::Erreur;
using alife::scenario::Scenario;
using alife::scenario::ScenarioRefuse;
using alife::world::Parametre;

// --- C1 : un scénario juste ---------------------------------------------------------------------

/// L'exemple de « scenarios/README.md », avec une liste de graines.
constexpr const char* exemple_du_mode_d_emploi = R"([scenario]
nom = "exemple"
duree_s = 5
graines = [1, 2, 3]             # ou une liste : [1, 2, 3]

[monde]
type = "particules"
taille_m = [30, 30]
energie_totale_j = 1000

[population_initiale]
nombre = 200
energie_max_j = 4

[[evenements]]                  # autant de blocs que d'événements
date_s = 2.5
type = "ajouter_particule"
position_m = [15, 15]
energie_j = 3

[[evenements]]
date_s = 4
type = "modifier_parametre"
parametre = "agitation"
valeur = 0.5

[[criteres]]                    # autant de blocs que de critères
metrique = "energie_totale"
condition = "constant_a"
valeur = 1000
tolerance_relative = 1e-12

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = 201
au_s = 3
proportion_graines_min = 0.95
)";

/// Chaque clé du mode d'emploi y est écrite, avec une valeur qui n'est pas celle par défaut. Les
/// événements ne sont pas dans l'ordre du temps.
const Lignes scenario_complet{
    "[scenario]",
    "nom = \"tout_2\"",
    "duree_s = 1.5",
    "graines = [9, 5000000000, 2]",
    "",
    "[monde]",
    "type = \"particules\"",
    "taille_m = [20, 11.5]",
    "topologie = \"murs\"",
    "energie_totale_j = 1e3",
    "vitesse_max_m_s = 2.5",
    "agitation = 0.25",
    "portee_echange_m = 0.75",
    "part_echangee = 1",
    "periode_mouvement_s = 0.02",
    "periode_echange_s = 0.03",
    "",
    "[population_initiale]",
    "nombre = 40",
    "energie_max_j = 2.5",
    "",
    "[[evenements]]",
    "date_s = 1.5",
    "type = \"ajouter_particule\"",
    "position_m = [19.5, 3.5]",
    "vitesse_m_s = [-1.5, 0.25]",
    "energie_j = 7.5",
    "",
    "[[evenements]]",
    "date_s = 0",
    "type = \"retirer_particule\"",
    "particule = 12",
    "",
    "[[evenements]]",
    "date_s = 0.000001",
    "type = \"modifier_parametre\"",
    "parametre = \"vitesse_max_m_s\"",
    "valeur = 3",
    "",
    "[[criteres]]",
    "metrique = \"energie_totale\"",
    "condition = \"constant_a\"",
    "valeur = 1000.0",
    "tolerance_relative = 0.001",
    "au_s = 0.5",
    "proportion_graines_min = 0.75",
    "",
    "[[criteres]]",
    "metrique = \"particules_hors_monde\"",
    "condition = \"au_plus\"",
    "valeur = 0",
    "",
    "[[criteres]]",
    "metrique = \"energie_reservoir\"",
    "condition = \"au_moins\"",
    "valeur = -12.5",
    "au_s = 0",
};

/// Le même, sections et clés dans un autre ordre ; l'ordre des événements entre eux, et des
/// critères entre eux, ne change pas.
constexpr const char* scenario_complet_en_desordre = R"([[criteres]]
proportion_graines_min = 0.75
au_s = 0.5
tolerance_relative = 0.001
valeur = 1000.0
condition = "constant_a"
metrique = "energie_totale"

[population_initiale]
energie_max_j = 2.5
nombre = 40

[[evenements]]
energie_j = 7.5
vitesse_m_s = [-1.5, 0.25]
position_m = [19.5, 3.5]
type = "ajouter_particule"
date_s = 1.5

[[criteres]]
valeur = 0
condition = "au_plus"
metrique = "particules_hors_monde"

[monde]
periode_echange_s = 0.03
periode_mouvement_s = 0.02
part_echangee = 1
portee_echange_m = 0.75
agitation = 0.25
vitesse_max_m_s = 2.5
energie_totale_j = 1e3
topologie = "murs"
taille_m = [20, 11.5]
type = "particules"

[[evenements]]
particule = 12
type = "retirer_particule"
date_s = 0

[[criteres]]
au_s = 0
valeur = -12.5
condition = "au_moins"
metrique = "energie_reservoir"

[scenario]
graines = [9, 5000000000, 2]
duree_s = 1.5
nom = "tout_2"

[[evenements]]
valeur = 3
parametre = "vitesse_max_m_s"
type = "modifier_parametre"
date_s = 0.000001
)";

std::string assembler(const Lignes& lignes, const std::string& fin_de_ligne = "\n") {
  std::string contenu;
  for (const std::string& ligne : lignes) {
    contenu += ligne + fin_de_ligne;
  }
  return contenu;
}

}  // namespace

TEST_CASE("C1 T12 - exemple du mode d emploi", "[scenario][lecture][C1]") {
  // Ce que l'exemple n'écrit pas vaut ce que valent, sans rien écrire, Depart et Parametres.
  const Scenario attendu{
      .nom = "exemple",
      .fin = Instant{5'000'000},
      .graines = {1, 2, 3},
      .depart = {.espace = Espace{{30.0F, 30.0F}, Topologie::Tore},
                 .nombre_particules = 200,
                 .energie_totale = Energie{1000.0},
                 .energie_max_initiale = Energie{4.0}},
      .evenements = {{Instant{2'500'000}, AjouterParticule{{15.0F, 15.0F}, {}, Energie{3.0}}},
                     {Instant{4'000'000}, ModifierParametre{Parametre::Agitation, 0.5}}},
      .criteres = {{.metrique = "energie_totale",
                    .condition = Condition::ConstantA,
                    .valeur = 1000.0,
                    .tolerance_relative = 1e-12},
                   {.metrique = "particules",
                    .condition = Condition::AuMoins,
                    .valeur = 201.0,
                    .date = Instant{3'000'000},
                    .proportion_graines_min = 0.95}}};
  CHECK(contenu_lu(exemple_du_mode_d_emploi) == decrire(attendu));
}

TEST_CASE("C1 T12 - chaque cle ecrite et dans un autre ordre", "[scenario][lecture][C1]") {
  const Scenario attendu{
      .nom = "tout_2",
      .fin = Instant{1'500'000},
      .graines = {9, 5'000'000'000, 2},
      .depart = {.espace = Espace{{20.0F, 11.5F}, Topologie::Murs},
                 .parametres = {.vitesse_max = 2.5,
                                .agitation = 0.25,
                                .portee_echange = 0.75,
                                .part_echangee = 1.0},
                 .nombre_particules = 40,
                 .energie_totale = Energie{1000.0},
                 .energie_max_initiale = Energie{2.5},
                 .periode_mouvement = Pas{20'000},
                 .periode_echange = Pas{30'000}},
      .evenements = {{Instant{1'500'000},
                      AjouterParticule{{19.5F, 3.5F}, {-1.5F, 0.25F}, Energie{7.5}}},
                     {Instant{0}, RetirerParticule{IdEntite{12}}},
                     {Instant{1}, ModifierParametre{Parametre::VitesseMax, 3.0}}},
      .criteres = {
          {.metrique = "energie_totale",
           .condition = Condition::ConstantA,
           .valeur = 1000.0,
           .tolerance_relative = 0.001,
           .date = Instant{500'000},
           .proportion_graines_min = 0.75},
          {.metrique = "particules_hors_monde", .condition = Condition::AuPlus, .valeur = 0.0},
          {.metrique = "energie_reservoir",
           .condition = Condition::AuMoins,
           .valeur = -12.5,
           .date = Instant{0}}}};
  const Lignes description = decrire(attendu);
  CHECK(contenu_lu(assembler(scenario_complet)) == description);
  CHECK(contenu_lu(scenario_complet_en_desordre) == description);
  CHECK(contenu_lu(assembler(scenario_complet, "\r\n")) == description);
  CHECK(contenu_lu("\xEF\xBB\xBF" + assembler(scenario_complet)) == description);
}

// --- C2 : une faute à la fois -------------------------------------------------------------------

namespace {

struct Cas {
  std::vector<Remplacement> remplacements{};
  std::string faute{};  ///< « ligne clé »
};

/// Les refus de la table F, dans son ordre.
std::vector<Cas> refus_de_la_table_f() {
  const std::string syntaxe = "TOML mal formé";
  std::vector<Cas> cas{
      {{{3, "duree_s = 1,5"}}, "3 " + syntaxe},
      {{{3, "nom = \"autre\""}}, "3 " + syntaxe},
      {{{2, "nom = essai"}}, "2 " + syntaxe},
      {{{2, "nom = \"essai"}}, "2 " + syntaxe},
      {{{4, "graines = [9223372036854775808]"}}, "4 " + syntaxe},
      {{{7, "type ="}}, "7 " + syntaxe},
      {{{11, "[monde]"}}, "11 " + syntaxe},
      {{{20, "[[criteres]"}}, "20 " + syntaxe},
      {{{20, "[criteres]"}}, "20 criteres"},
      {{{15, "[evenements]"}}, "15 evenements"},
      {{{11, "[population_initial]"}}, "11 population_initial"},
      {{{1, ""}, {2, ""}, {3, ""}, {4, ""}}, "0 scenario"},
      {{{6, ""}, {7, ""}, {8, ""}, {9, ""}}, "0 monde"},
      {{{20, ""}, {21, ""}, {22, ""}, {23, ""}, {24, ""}}, "0 criteres"},
      {{{2, ""}}, "1 scenario.nom"},
      {{{3, "duree_s = 0.49"}}, "16 evenements.date_s"},
      {{{4, "graines = [1,\n2,\n1]"}}, "6 scenario.graines"},
      {{{7, "type = \"biome\""}}, "7 monde.type"},
      {{{7, "type = \"biome\""}, {18, "x = 3"}, {21, "metrique = \"biomasse\""}}, "7 monde.type"},
      {{{9, "energie_totale_j = -1"}}, "9 monde.energie_totale_j"},
      {{{9, "energie_totale_j = 79.9"}}, "13 population_initiale.energie_max_j"},
      {{{10, "topologie = \"sphere\""}}, "10 monde.topologie"},
      {{{10, "agitation = 1.5"}}, "10 monde.agitation"},
      {{{10, "agitation = nan"}}, "10 monde.agitation"},
      {{{10, "agitatoin = 0.1"}}, "10 monde.agitatoin"},
      {{{10, "date_depart = \"ete\""}}, "10 monde.date_depart"},
      {{{10, "periode_mouvement_s = 0"}}, "10 monde.periode_mouvement_s"},
      {{{10, "periode_mouvement_s = 0.3"}}, "3 scenario.duree_s"},
      {{{12, "nombre = 20.0"}}, "12 population_initiale.nombre"},
      {{{12, "nombre = -1"}}, "12 population_initiale.nombre"},
      {{{12, ""}}, "11 population_initiale.nombre"},
      {{{16, ""}}, "15 evenements.date_s"},
      {{{16, "date_s = -0.5"}}, "16 evenements.date_s"},
      {{{16, "date_s = 1.000001"}}, "16 evenements.date_s"},
      {{{17, "type = \"tuer\""}}, "17 evenements.type"},
      {{{18, "particule = 0"}}, "18 evenements.particule"},
      {{{19, "energie_j = 1"}}, "19 evenements.energie_j"},
      {{{17, "type = \"ajouter_particule\""}, {18, "position_m = [8, 1]"}, {19, "energie_j = 1"}},
       "18 evenements.position_m"},
      {{{17, "type = \"ajouter_particule\""}, {18, "position_m = [1, 1]"}, {19, "energie_j = -1"}},
       "19 evenements.energie_j"},
      {{{17, "type = \"ajouter_particule\""}, {18, "position_m = [1, 1]"}, {19, ""}},
       "15 evenements.energie_j"},
      {{{17, "type = \"modifier_parametre\""}, {18, "parametre = \"vitesse\""}, {19, "valeur = 1"}},
       "18 evenements.parametre"},
      {{{17, "type = \"modifier_parametre\""},
        {18, "parametre = \"agitation\""},
        {19, "valeur = 2"}},
       "19 evenements.valeur"},
      {{{21, "metrique = \"energie\""}}, "21 criteres.metrique"},
      {{{22, "condition = \"superieur_a\""}}, "22 criteres.condition"},
      {{{22, "condition = \"au_moins\""}}, "24 criteres.tolerance_relative"},
      {{{23, ""}}, "20 criteres.valeur"},
      {{{23, "valeur = inf"}}, "23 criteres.valeur"},
      {{{24, "tolerance_relative = -1"}}, "24 criteres.tolerance_relative"},
      {{{24, "tolerance_relative = 1.5"}}, "24 criteres.tolerance_relative"},
      {{{25, "au_s = 1.01"}}, "25 criteres.au_s"},
      {{{25, "au_s = 0.015"}}, "25 criteres.au_s"},
      {{{25, "proportion_graines_min = 0"}}, "25 criteres.proportion_graines_min"},
      {{{25, "proportion_graines_min = 1.1"}}, "25 criteres.proportion_graines_min"},
      {{{25, "proportion_graine_min = 0.9"}}, "25 criteres.proportion_graine_min"},
  };
  for (const std::string& nom :
       {std::string{"\"\""}, std::string{"\"Essai\""}, std::string{"\"été\""},
        std::string{"\"mon essai\""}, std::string{"\"2x\""}, "\"" + std::string(65, 'a') + "\"",
        std::string{"12"}}) {
    cas.push_back({{{2, "nom = " + nom}}, "2 scenario.nom"});
  }
  for (const char* const duree :
       {"0", "-1", "1000000000.01", "1.0000001", "0.505", "\"1\"", "true", "nan", "inf"}) {
    cas.push_back({{{3, std::string{"duree_s = "} + duree}}, "3 scenario.duree_s"});
  }
  for (const char* const graines :
       {"[]", "[1, 2, 1]", "[-1]", "[1.0]", "5", "\"absent_partout\"", "\"../x\""}) {
    cas.push_back({{{4, std::string{"graines = "} + graines}}, "4 scenario.graines"});
  }
  for (const char* const taille : {"8", "[8]", "[8, 0]", "[8, \"8\"]"}) {
    cas.push_back({{{8, std::string{"taille_m = "} + taille}}, "8 monde.taille_m"});
  }
  return cas;
}

/// Hors de la fiche : ce que la table F ne montre pas.
std::vector<Cas> autres_refus() {
  std::vector<Cas> cas{
      // Une clé hors de toute section, et une faute dans ce que décide un `monde.type` inconnu.
      {{{1, "x = 1\n[scenario]"}}, "1 x"},
      {{{7, "type = \"biome\""}, {12, "nombre = -1"}, {16, "date_s = -1"}}, "7 monde.type"},
      // La durée est refusée : l'événement, daté après elle, n'est pas en cause.
      {{{3, "duree_s = 0.495"}}, "3 scenario.duree_s"},
      {{{8, "taille_m = [8, 8, 8]"}}, "8 monde.taille_m"},
      {{{8, "taille_m = [8,\n0]"}}, "9 monde.taille_m"},
  };
  // Dans une liste de deux nombres, un élément qui n'en est pas un.
  const auto ajouter = [&](const std::string& position, const std::string& vitesse) {
    return std::vector<Remplacement>{{17, "type = \"ajouter_particule\""},
                                     {18, "position_m = " + position},
                                     {19, "energie_j = 1\nvitesse_m_s = " + vitesse}};
  };
  cas.push_back({ajouter("[1, \"1\"]", "[0, 0]"), "18 evenements.position_m"});
  cas.push_back({ajouter("[1, 1]", "[true, 0]"), "20 evenements.vitesse_m_s"});
  // Plus loin que ne va un float.
  cas.push_back({ajouter("[1, 1e300]", "[0, 0]"), "18 evenements.position_m"});
  // Tous les noms que Windows se réserve.
  std::vector<std::string> reserves{"con", "prn", "aux", "nul"};
  for (int numero = 1; numero <= 9; ++numero) {
    reserves.push_back("com" + std::to_string(numero));
    reserves.push_back("lpt" + std::to_string(numero));
  }
  for (const std::string& nom : reserves) {
    cas.push_back({{{2, "nom = \"" + nom + "\""}}, "2 scenario.nom"});
  }
  return cas;
}

}  // namespace

TEST_CASE("C2 T12 - refus de la table F avec leur ligne", "[scenario][lecture][C2]") {
  // Le texte de départ est juste : chaque refus vient donc de ce qu'on y change.
  REQUIRE(fautes_de(scenario_avec({})) == Lignes{});
  std::vector<Cas> tous = refus_de_la_table_f();
  const std::vector<Cas> autres = autres_refus();
  tous.insert(tous.end(), autres.begin(), autres.end());
  for (const Cas& cas : tous) {
    INFO(en_clair(cas.remplacements));
    CHECK(fautes_de(scenario_avec(cas.remplacements)) == Lignes{cas.faute});
  }
}

TEST_CASE("C2 T12 - textes acceptes de la table F", "[scenario][lecture][C2]") {
  const std::vector<std::vector<Remplacement>> acceptes{
      {{2, "nom = \"" + std::string(64, 'a') + "\""}},
      {{2, "nom = \"com10\""}},
      {{3, "duree_s = 0.5"}},
      {{3, "duree_s = 1000000000"}},
      {{4, "graines = [0, 9223372036854775807]"}},
      {{8, "taille_m = [0.001, 1000000]"}},
      {{9, "energie_totale_j = 80"}},
      {{10, "periode_mouvement_s = 0.5"}},
      {{16, "date_s = 0"}},
      {{16, "date_s = 0.123456"}},
      {{16, "date_s = 1"}},
      {{25, "au_s = 1"}},
      {{10, "topologie = \"murs\""},
       {17, "type = \"ajouter_particule\""},
       {18, "position_m = [8, 1]"},
       {19, "energie_j = 1"}},
  };
  for (const std::vector<Remplacement>& remplacements : acceptes) {
    INFO(en_clair(remplacements));
    CHECK(fautes_de(scenario_avec(remplacements)) == Lignes{});
  }
  // Fins de ligne CRLF, et fichier précédé d'un BOM : le numéro de ligne reste juste.
  const std::string fautif = scenario_avec({{21, "metrique = \"energie\""}});
  std::string avec_crlf;
  for (const char octet : fautif) {
    avec_crlf += octet == '\n' ? std::string{"\r\n"} : std::string{octet};
  }
  CHECK(fautes_de(avec_crlf) == Lignes{"21 criteres.metrique"});
  CHECK(fautes_de("\xEF\xBB\xBF" + fautif) == Lignes{"21 criteres.metrique"});
}

namespace {

/// Clés obligatoires dans leur section, d'après les tables de « scenarios/README.md ».
const std::set<std::string> cles_obligatoires{"scenario.nom",
                                              "scenario.duree_s",
                                              "scenario.graines",
                                              "monde.type",
                                              "monde.taille_m",
                                              "monde.energie_totale_j",
                                              "evenements.date_s",
                                              "evenements.type",
                                              "evenements.particule",
                                              "evenements.position_m",
                                              "evenements.energie_j",
                                              "evenements.parametre",
                                              "evenements.valeur",
                                              "criteres.metrique",
                                              "criteres.condition",
                                              "criteres.valeur",
                                              "population_initiale.nombre",
                                              "population_initiale.energie_max_j"};

/// Ces deux clés décident de ce que sont les autres : sans elles, leur section n'est pas regardée.
const std::set<std::string> cles_decisives{"monde.type", "evenements.type"};

}  // namespace

TEST_CASE("C2 T12 - chaque cle du mode d emploi est controlee", "[scenario][lecture][C2]") {
  REQUIRE(fautes_de(assembler(scenario_complet)) == Lignes{});
  std::string section;
  std::size_t ligne_de_l_en_tete = 0;
  std::size_t nombre_de_cles = 0;
  for (std::size_t rang = 0; rang < scenario_complet.size(); ++rang) {
    const std::string& ligne = scenario_complet[rang];
    const std::string numero = std::to_string(rang + 1);
    if (ligne.starts_with("[")) {
      section = ligne.substr(ligne.find_last_of('[') + 1);
      section.erase(section.find(']'));
      ligne_de_l_en_tete = rang + 1;
      continue;
    }
    const std::size_t egal = ligne.find(" = ");
    if (egal == std::string::npos) {
      continue;
    }
    ++nombre_de_cles;
    const std::string cle = section + "." + ligne.substr(0, egal);
    INFO("ligne " << numero << ", " << cle);

    // Une valeur du mauvais type : jamais convertie, et une seule faute.
    Lignes modifiees = scenario_complet;
    modifiees[rang] = ligne.substr(0, egal) + " = true";
    CHECK(fautes_de(assembler(modifiees)) == Lignes{numero + " " + cle});

    // Une lettre de trop dans le nom de la clé : elle est inconnue, et la vraie manque si elle est
    // obligatoire.
    modifiees[rang] = ligne.substr(0, egal) + "x" + ligne.substr(egal);
    Lignes attendues;
    if (cles_obligatoires.contains(cle)) {
      attendues.push_back(std::to_string(ligne_de_l_en_tete) + " " + cle);
    }
    if (!cles_decisives.contains(cle)) {
      attendues.push_back(numero + " " + cle + "x");
    }
    CHECK(fautes_de(assembler(modifiees)) == attendues);
  }
  CHECK(nombre_de_cles == 40);  // toutes ont bien été essayées
}

// --- C3 : plusieurs fautes ----------------------------------------------------------------------

namespace {

constexpr const char* table_g = R"([monde]
type = "particules"
zeta = 1
taille_m = [8, 8]
alpha = 2
energie_totale_j = -5
agitation = nan

[scenario]
nom = "Essai"
duree_s = 1
graines = "absent"

[[criteres]]
metrique = "energie"
condition = "constant_a"

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = true
)";

Lignes lignes_de(const std::string& contenu) {
  Lignes lignes;
  std::istringstream flux{contenu};
  for (std::string ligne; std::getline(flux, ligne);) {
    lignes.push_back(ligne);
  }
  return lignes;
}

}  // namespace

TEST_CASE("C3 T12 - table G dans l ordre du fichier", "[scenario][lecture][C3]") {
  CHECK(fautes_de(table_g) == Lignes{"3 monde.zeta", "5 monde.alpha", "6 monde.energie_totale_j",
                                     "7 monde.agitation", "10 scenario.nom", "12 scenario.graines",
                                     "14 criteres.valeur", "15 criteres.metrique",
                                     "21 criteres.valeur"});
  // Un fichier vide : trois fautes de ligne 0, dans un ordre libre.
  Lignes sections = fautes_de("");
  std::sort(sections.begin(), sections.end());
  CHECK(sections == Lignes{"0 criteres", "0 monde", "0 scenario"});
  // Une section absente passe devant ; une faute de syntaxe est seule.
  CHECK(fautes_de(scenario_avec(
            {{8, "taille_m = 8"}, {20, ""}, {21, ""}, {22, ""}, {23, ""}, {24, ""}})) ==
        Lignes{"0 criteres", "8 monde.taille_m"});
  CHECK(fautes_de(scenario_avec({{2, "nom = \"Essai\""}, {24, "tolerance_relative = 1,5"}})) ==
        Lignes{"24 TOML mal formé"});
  // D'un événement de type inconnu, il reste sa date à juger, et rien d'autre.
  CHECK(fautes_de(scenario_avec(
            {{16, "date_s = -1"}, {17, "type = \"tuer\""}, {18, "x = 0"}, {25, "y = 0"}})) ==
        Lignes{"16 evenements.date_s", "17 evenements.type", "25 criteres.y"});
}

TEST_CASE("C3 T12 - texte d une erreur et liste vide", "[scenario][lecture][C3]") {
  using alife::scenario::texte;
  const std::filesystem::path chemin = std::filesystem::path{"a"} / "b.toml";
  const Erreur avec_ligne{chemin, 3, "message"};
  const Erreur sans_ligne{std::filesystem::path{u8"forêt/c.toml"}, 0, "scenario : manque"};
  CHECK(texte(avec_ligne) == "a/b.toml:3: message");
  CHECK(texte(sans_ligne) == "forêt/c.toml: scenario : manque");

  const ScenarioRefuse refus{std::vector<Erreur>{sans_ligne, avec_ligne}};
  CHECK(lignes_de(refus.what()) ==
        Lignes{"forêt/c.toml: scenario : manque", "a/b.toml:3: message"});
  REQUIRE(refus.erreurs().size() == 2);
  CHECK(refus.erreurs()[1].message == "message");
  CHECK(levee_par([] { return ScenarioRefuse{std::vector<Erreur>{}}; }) == Levee::ArgumentInvalide);
}
