// SPDX-License-Identifier: MIT
// Échange d'énergie (tranche T0.11) : table Q, calculée à la main (C4), et conservation de
// l'énergie (C6, critère du palier).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_world.hpp"

namespace {

using namespace alife::world::tests;
using alife::world::MondeParticules;
using alife::world::Particule;
using alife::world::Refus;

// --- Table Q ------------------------------------------------------------------------------------

/// Une ligne de la table Q. Énergies en joules ; une liste vide : topologie sans objet.
struct LigneQ {
  int numero{};
  std::vector<Vec2<float>> positions{};
  double part{1.0};
  double portee{1.0};
  std::vector<double> avant{};
  std::vector<double> apres_tore{};
  std::vector<double> apres_murs{};
};

std::vector<LigneQ> table_q() {
  const std::vector<Vec2<float>> deux{{1.0F, 1.0F}, {1.5F, 1.0F}};
  const std::vector<Vec2<float>> croix{
      {4.0F, 4.0F}, {3.0F, 4.0F}, {5.0F, 4.0F}, {4.0F, 3.0F}, {4.0F, 5.0F}};
  const Vec2<float> centre{4.0F, 4.0F};
  return {
      {1, deux, 1.0, 1.0, {8, 4}, {6, 6}, {6, 6}},
      {2, deux, 0.5, 1.0, {8, 4}, {7, 5}, {7, 5}},
      {3, deux, 0.0, 1.0, {8, 4}, {8, 4}, {8, 4}},
      {4, {{1.0F, 1.0F}, {2.0F, 1.0F}, {3.0F, 1.0F}}, 1.0, 1.0, {9, 3, 0}, {7, 4, 1}, {7, 4, 1}},
      {5, croix, 1.0, 1.0, {10, 0, 0, 0, 0}, {2, 2, 2, 2, 2}, {2, 2, 2, 2, 2}},
      {6, croix, 1.0, 1.0, {0, 10, 10, 10, 10}, {8, 8, 8, 8, 8}, {8, 8, 8, 8, 8}},
      {7, {centre, centre, centre, centre}, 1.0, 1.0, {8, 4, 0, 0}, {3, 3, 3, 3}, {3, 3, 3, 3}},
      {8, {centre, centre, {4.25F, 4.0F}}, 1.0, 0.0, {8, 4, 1}, {6, 6, 1}, {6, 6, 1}},
      {9, {{1.0F, 1.0F}, {2.25F, 1.0F}}, 1.0, 1.0, {8, 4}, {8, 4}, {8, 4}},
      {10, {{1.0F, 1.0F}, {5.0F, 5.0F}}, 1.0, 1'000'000.0, {8, 2}, {5, 5}, {5, 5}},
      {11, {{0.25F, 4.0F}, {7.75F, 4.0F}}, 1.0, 1.0, {8, 4}, {6, 6}, {8, 4}},
      {12, {{0.25F, 0.25F}, {7.75F, 7.75F}}, 1.0, 1.0, {8, 4}, {6, 6}, {}},
      // Hors de la fiche : 0,1 arrondi en float est plus grand que 0,1 ; la portée se juge en
      // float.
      {13, {{0.0F, 1.0F}, {0.1F, 1.0F}}, 1.0, 0.1, {8, 4}, {6, 6}, {6, 6}},
  };
}

/// Énergies après un pas, puis, en dernier, celle du réservoir, qui part de 100 J.
std::vector<double> energies_apres(const LigneQ& ligne, Topologie topologie) {
  MondeParticules monde{{.graine = 5,
                         .espace = Espace{{8.0F, 8.0F}, topologie},
                         .parametres = {.vitesse_max = 0.0,
                                        .portee_echange = ligne.portee,
                                        .part_echangee = ligne.part},
                         .energie_totale = Energie{100.0},
                         .periode_mouvement = Pas{10},
                         .periode_echange = Pas{10}},
                        1};
  for (std::size_t rang = 0; rang < ligne.positions.size(); ++rang) {
    REQUIRE(monde.ajouter(ligne.positions[rang], {}, Energie{ligne.avant[rang]}).refus ==
            Refus::Aucun);
  }
  monde.avancer_jusqua(Instant{1});
  std::vector<double> energies;
  for (const Particule& une : monde.particules()) {
    energies.push_back(une.energie.valeur());
  }
  energies.push_back(monde.reservoir().valeur());
  return energies;
}

// --- Conservation -------------------------------------------------------------------------------

struct Bilan {
  double ecart{};    ///< |réservoir + particules - énergie totale|, en relatif
  double minimum{};  ///< plus petite énergie, réservoir compris
  double maximum{};  ///< plus grande énergie d'une particule
};

Bilan bilan_de(const MondeParticules& monde) {
  Bilan bilan;
  double somme = monde.reservoir().valeur();
  bilan.minimum = somme;
  for (const Particule& une : monde.particules()) {
    const double energie = une.energie.valeur();
    somme += energie;
    bilan.minimum = std::min(bilan.minimum, energie);
    bilan.maximum = std::max(bilan.maximum, energie);
  }
  const double totale = monde.depart().energie_totale.valeur();
  bilan.ecart = std::abs(somme - totale) / totale;
  return bilan;
}

constexpr double tolerance = 1e-12;
constexpr std::uint64_t nombre_de_graines = 20;

}  // namespace

TEST_CASE("C4 T11 - table Q en tore et entre des murs", "[world][echange][C4]") {
  for (const LigneQ& ligne : table_q()) {
    for (const Topologie topologie : deux_topologies) {
      std::vector<double> attendues =
          topologie == Topologie::Tore ? ligne.apres_tore : ligne.apres_murs;
      if (attendues.empty()) {
        continue;
      }
      double reservoir = 100.0;
      for (const double energie : ligne.avant) {
        reservoir -= energie;
      }
      attendues.push_back(reservoir);
      CAPTURE(ligne.numero, nom_de(topologie));
      CHECK(energies_apres(ligne, topologie) == attendues);
    }
  }
}

TEST_CASE("C6 T11 - energie conservee avec une commande a chaque pas", "[world][echange][C6]") {
  constexpr std::size_t nombre = 60;
  constexpr std::int64_t nombre_de_pas = 200;
  for (const Topologie topologie : deux_topologies) {
    for (std::uint64_t graine = 1; graine <= nombre_de_graines; ++graine) {
      const Espace espace{{8.0F, 9.0F}, topologie};
      MondeParticules monde{{.graine = graine,
                             .espace = espace,
                             .nombre_particules = nombre,
                             .energie_totale = Energie{4.0 * static_cast<double>(nombre)},
                             .energie_max_initiale = Energie{4.0}},
                            1};
      Tirages tirages{graine};
      std::uint64_t dernier = nombre;
      const auto controler = [&](std::int64_t numero) {
        const Bilan bilan = bilan_de(monde);
        CAPTURE(nom_de(topologie), graine, numero);
        REQUIRE(bilan.ecart <= tolerance);
        REQUIRE(bilan.minimum >= 0.0);
      };
      for (std::int64_t numero = 0; numero < nombre_de_pas; ++numero) {
        if (tirages.rang(2) == 0) {
          const Vec2<float> position = tirages.point(espace);
          const Vec2<float> vitesse = tirages.vitesse(1.0F);
          const auto reponse = monde.ajouter(position, vitesse, tirages.energie(4.0));
          dernier += reponse.refus == Refus::Aucun ? 1U : 0U;
        } else {
          monde.retirer(IdEntite{tirages.rang(dernier) + 1});
        }
        controler(numero);
        monde.avancer_jusqua(Instant{(numero + 1) * 10'000});
        controler(numero);
      }
      CHECK(dernier > nombre);
    }
  }
}

TEST_CASE("C6 T11 - energie conservee dans une foule", "[world][echange][C6]") {
  // Chacune a une soixantaine de voisines, et la part échangée est la plus forte. Deux échanges
  // suffisent : ensuite, toutes les énergies se ressemblent.
  for (const Topologie topologie : deux_topologies) {
    for (std::uint64_t graine = 1; graine <= nombre_de_graines; ++graine) {
      MondeParticules monde{{.graine = graine,
                             .espace = Espace{{30.0F, 30.0F}, topologie},
                             .parametres = {.portee_echange = 8.0, .part_echangee = 1.0},
                             .nombre_particules = 300,
                             .energie_totale = Energie{1200.0},
                             .energie_max_initiale = Energie{4.0},
                             .periode_echange = Pas{10'000}},
                            1};
      const double plus_grande = bilan_de(monde).maximum;
      for (std::int64_t numero = 0; numero < 2; ++numero) {
        monde.avancer_jusqua(Instant{(numero + 1) * 10'000});
        const Bilan bilan = bilan_de(monde);
        CAPTURE(nom_de(topologie), graine, numero);
        REQUIRE(bilan.ecart <= tolerance);
        REQUIRE(bilan.minimum >= 0.0);
        REQUIRE(bilan.maximum <= plus_grande * (1.0 + tolerance));
      }
    }
  }
}
