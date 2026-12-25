// SPDX-License-Identifier: MIT
// Petits trous des tests de T0.11, comblés en T0.12 (C16 ; remarque R4 de la revue, fiche T0.11,
// section 4) : grande graine, longue simulation, foule, monde vidé, valeurs extrêmes d'un ajout.

#include <cmath>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_world.hpp"
#include "reference_naive.hpp"

namespace {

using namespace alife::world::tests;
using alife::world::Depart;
using alife::world::MondeParticules;
using alife::world::Particule;
using alife::world::Refus;
using alife::world::Reponse;

}  // namespace

TEST_CASE("C16 T12 - grande graine et plus de 256 pas", "[world][reference][C16]") {
  // La graine a des chiffres dans ses 32 bits hauts, et le mouvement tire au sort à chaque pas : un
  // tirage qui perdrait ces chiffres, ou qui recommencerait au bout de 256 pas, se verrait.
  constexpr std::uint64_t graine = 0x1234'5678'9ABC'DEF0U;
  for (const Topologie topologie : deux_topologies) {
    const Depart depart{.graine = graine,
                        .espace = Espace{{9.0F, 7.0F}, topologie},
                        .parametres = {.vitesse_max = 3.0, .agitation = 0.4},
                        .nombre_particules = 20,
                        .energie_totale = Energie{100.0},
                        .energie_max_initiale = Energie{4.0}};
    MondeNaif reference{depart};
    MondeParticules monde{depart, 2};
    for (std::int64_t pas = 1; pas <= 600; ++pas) {
      const Instant instant{pas * depart.periode_mouvement.microsecondes()};
      reference.avancer_jusqua(instant);
      monde.avancer_jusqua(instant);
      CAPTURE(nom_de(topologie), pas);
      REQUIRE(ecart_des_hash(monde, reference) == "");
    }
  }
}

TEST_CASE("C16 T12 - plus de cent voisines", "[world][reference][C16]") {
  // Trois cents particules qui se touchent toutes : 299 voisines chacune, plus que n'en compte un
  // entier de 8 bits.
  for (const Topologie topologie : deux_topologies) {
    const Depart depart{.graine = 1602,
                        .espace = Espace{{2.0F, 2.0F}, topologie},
                        .parametres = {.portee_echange = 3.0, .part_echangee = 1.0},
                        .nombre_particules = 300,
                        .energie_totale = Energie{1200.0},
                        .energie_max_initiale = Energie{4.0},
                        .periode_echange = Pas{10'000}};
    MondeNaif reference{depart};
    MondeParticules monde{depart, 2};
    for (std::int64_t pas = 1; pas <= 3; ++pas) {
      const Instant instant{pas * depart.periode_mouvement.microsecondes()};
      reference.avancer_jusqua(instant);
      monde.avancer_jusqua(instant);
      CAPTURE(nom_de(topologie), pas);
      REQUIRE(ecart_des_hash(monde, reference) == "");
    }
  }
}

TEST_CASE("C16 T12 - un monde vide rend toute son energie", "[world][modifications][C16]") {
  for (const Topologie topologie : deux_topologies) {
    MondeParticules monde{{.graine = 1603,
                           .espace = Espace{{8.0F, 6.0F}, topologie},
                           .nombre_particules = 5,
                           .energie_totale = Energie{10.0},
                           .energie_max_initiale = Energie{1.7}},
                          1};
    monde.avancer_jusqua(Instant{100'000});
    const auto vues = monde.particules();
    const std::vector<Particule> presentes{vues.begin(), vues.end()};
    CHECK(monde.reservoir().valeur() < 9.0);
    for (const Particule& une : presentes) {
      CHECK(monde.retirer(une.id) == Reponse{Refus::Aucun, une.id});
    }
    CAPTURE(nom_de(topologie));
    CHECK(monde.particules().empty());
    CHECK(std::abs(monde.reservoir().valeur() - 10.0) <= 1e-12);
  }
}

TEST_CASE("C16 T12 - position nulle negative et grande vitesse", "[world][modifications][C16]") {
  for (const Topologie topologie : deux_topologies) {
    MondeParticules monde{{.graine = 1604,
                           .espace = Espace{{8.0F, 6.0F}, topologie},
                           .energie_totale = Energie{10.0}},
                          1};
    REQUIRE(monde.ajouter({-0.0F, 3.0F}, {2.5e6F, -3e30F}, Energie{1.0}).refus == Refus::Aucun);
    REQUIRE(monde.ajouter({3.0F, -0.0F}, {-1.5e7F, -0.0F}, Energie{1.0}).refus == Refus::Aucun);
    // Gardées au bit près, signe du zéro compris.
    Etat attendu = etat_de(monde);
    attendu.presentes = {{IdEntite{1}, {-0.0F, 3.0F, 0.0F}, {2.5e6F, -3e30F, 0.0F}, Energie{1.0}},
                         {IdEntite{2}, {3.0F, -0.0F, 0.0F}, {-1.5e7F, -0.0F, 0.0F}, Energie{1.0}}};
    CAPTURE(nom_de(topologie));
    CHECK(difference(etat_de(monde), attendu) == "");
  }
}
