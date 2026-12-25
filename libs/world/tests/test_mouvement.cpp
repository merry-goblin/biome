// SPDX-License-Identifier: MIT
// Mouvement (tranche T0.11) : table M, calculée à la main (C2), et aucune particule hors du monde
// (C3, critère du palier).

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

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
using alife::world::Reponse;

/// Une ligne de la table M : côté 8 m, un pas de 0,5 s, sans hasard.
struct LigneM {
  Topologie topologie;
  float x;
  float v;
  double vitesse_max;
  float x_apres;
  float v_apres;
};

constexpr std::array<LigneM, 19> table_m{{
    {Topologie::Tore, 1.0F, 2.0F, 1000.0, 2.0F, 2.0F},
    {Topologie::Tore, 7.5F, 2.0F, 1000.0, 0.5F, 2.0F},
    {Topologie::Tore, 0.5F, -2.0F, 1000.0, 7.5F, -2.0F},
    {Topologie::Tore, 7.0F, 2.0F, 1000.0, 0.0F, 2.0F},
    {Topologie::Tore, 1.0F, 80.0F, 1000.0, 1.0F, 80.0F},
    {Topologie::Tore, 1.0F, -80.0F, 1000.0, 1.0F, -80.0F},
    {Topologie::Tore, 1.0F, 4.0F, 1.0, 1.5F, 1.0F},
    {Topologie::Tore, 1.0F, -4.0F, 1.0, 0.5F, -1.0F},
    {Topologie::Tore, 1.0F, 4.0F, 0.0, 1.0F, 0.0F},
    {Topologie::Murs, 1.0F, 2.0F, 1000.0, 2.0F, 2.0F},
    {Topologie::Murs, 7.5F, 2.0F, 1000.0, 7.5F, -2.0F},
    {Topologie::Murs, 0.5F, -2.0F, 1000.0, 0.5F, 2.0F},
    {Topologie::Murs, 7.0F, 2.0F, 1000.0, 8.0F, 2.0F},
    {Topologie::Murs, 8.0F, 2.0F, 1000.0, 7.0F, -2.0F},
    {Topologie::Murs, 1.0F, 80.0F, 1000.0, 7.0F, -80.0F},
    {Topologie::Murs, 1.0F, -80.0F, 1000.0, 7.0F, 80.0F},
    {Topologie::Murs, 1.0F, 30.0F, 1000.0, 0.0F, 30.0F},
    {Topologie::Murs, 1.0F, 36.0F, 1000.0, 3.0F, 36.0F},
    {Topologie::Murs, 4.0F, -40.0F, 1000.0, 0.0F, -40.0F},
}};

/// Particule après un pas. L'axe essayé mesure 8 m, l'autre 32 m, où elle reste à 5 m.
Particule apres_un_pas(const LigneM& ligne, bool sur_x) {
  const Vec2<float> cotes = sur_x ? Vec2<float>{8.0F, 32.0F} : Vec2<float>{32.0F, 8.0F};
  const Vec2<float> position = sur_x ? Vec2<float>{ligne.x, 5.0F} : Vec2<float>{5.0F, ligne.x};
  const Vec2<float> vitesse = sur_x ? Vec2<float>{ligne.v, 0.0F} : Vec2<float>{0.0F, ligne.v};
  MondeParticules monde{{.graine = 3,
                         .espace = Espace{cotes, ligne.topologie},
                         .parametres = {.vitesse_max = ligne.vitesse_max, .agitation = 0.0},
                         .energie_totale = Energie{1.0},
                         .periode_mouvement = Pas{500'000}},
                        1};
  REQUIRE(monde.ajouter(position, vitesse, Energie{1.0}) == Reponse{.entite = IdEntite{1}});
  monde.avancer_jusqua(Instant{1});
  REQUIRE(monde.particules().size() == 1);
  return monde.particules().front();
}

}  // namespace

TEST_CASE("C2 T11 - table M sur chaque axe", "[world][mouvement][C2]") {
  for (const LigneM& ligne : table_m) {
    for (const bool sur_x : {true, false}) {
      CAPTURE(nom_de(ligne.topologie), ligne.x, ligne.v, ligne.vitesse_max, sur_x);
      const Particule une = apres_un_pas(ligne, sur_x);
      CHECK((sur_x ? une.position.x : une.position.y) == ligne.x_apres);
      CHECK((sur_x ? une.vitesse.x : une.vitesse.y) == ligne.v_apres);
      CHECK((sur_x ? une.position.y : une.position.x) == 5.0F);
      CHECK((sur_x ? une.vitesse.y : une.vitesse.x) == 0.0F);
      CHECK(une.position.z == 0.0F);
      CHECK(une.vitesse.z == 0.0F);
      CHECK_FALSE(std::signbit(une.position.x));  // jamais -0, que == ne distingue pas de 0
      CHECK_FALSE(std::signbit(une.position.y));
    }
  }
}

TEST_CASE("C3 T11 - aucune particule hors du monde", "[world][mouvement][C3]") {
  // Petit monde aux côtés sans valeur exacte : les bords sont franchis à tout instant. L'échange
  // n'a lieu qu'une fois : il n'est pas en cause ici.
  constexpr std::int64_t nombre_de_pas = 100;
  constexpr std::int64_t pas = 10'000;
  for (const Topologie topologie : deux_topologies) {
    const Espace espace{{0.7F, 2.3F}, topologie};
    for (const double vitesse_max : {5.0, 1'000'000.0}) {
      const float limite = static_cast<float>(vitesse_max);
      for (std::uint64_t graine = 1; graine <= 20; ++graine) {
        MondeParticules monde{{.graine = graine,
                               .espace = espace,
                               .parametres = {.vitesse_max = vitesse_max},
                               .nombre_particules = 40,
                               .energie_totale = Energie{40.0},
                               .energie_max_initiale = Energie{1.0},
                               .periode_mouvement = Pas{pas},
                               .periode_echange = Pas{nombre_de_pas * pas}},
                              1};
        for (std::int64_t numero = 0; numero <= nombre_de_pas; ++numero) {
          monde.avancer_jusqua(Instant{numero * pas});
          std::size_t bonnes = 0;
          for (const Particule& une : monde.particules()) {
            const bool dedans = espace.contient(alife::core::horizontal(une.position));
            const bool permise =
                std::abs(une.vitesse.x) <= limite && std::abs(une.vitesse.y) <= limite;
            const bool a_plat = une.position.z == 0.0F && une.vitesse.z == 0.0F;
            bonnes += dedans && permise && a_plat ? 1U : 0U;
          }
          CAPTURE(nom_de(topologie), vitesse_max, graine, numero);
          REQUIRE(bonnes == 40);
        }
      }
    }
  }
}
