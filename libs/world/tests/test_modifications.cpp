// SPDX-License-Identifier: MIT
// Modifications d'un monde (tranche T0.11) : refus et cas limites de la table R, identifiants et
// réservoir (C7) ; hash recalculé d'après son contrat (C8).

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/identifiant.hpp"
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
using alife::world::Parametre;
using alife::world::Parametres;
using alife::world::Particule;
using alife::world::Refus;
using alife::world::Reponse;

/// Monde de 8 m sur 6 m, sans particule, avec 10 J.
Depart monde_de_dix_joules(Topologie topologie) {
  return {.graine = 21, .espace = Espace{{8.0F, 6.0F}, topologie}, .energie_totale = Energie{10.0}};
}

// --- Table R ------------------------------------------------------------------------------------

struct Essai {
  std::string raison{};
  Refus attendu{};
  std::function<Reponse(MondeParticules&)> demander{};
};

/// Les refus de la table R, pour un monde où il reste 6 J au réservoir, et dont les particules 1 à
/// 3 ont été attribuées, la 2 étant déjà retirée.
std::vector<Essai> refus_de_la_table_r(Topologie topologie) {
  std::vector<Essai> essais;
  const auto ajout = [&](const std::string& raison, Refus attendu, Vec2<float> position,
                         Vec2<float> vitesse, double joules) {
    essais.push_back({raison, attendu, [=](MondeParticules& monde) {
                        return monde.ajouter(position, vitesse, Energie{joules});
                      }});
  };
  constexpr Vec2<float> ici{1.0F, 1.0F};
  constexpr Vec2<float> arret{};
  // En tore, le côté lui-même est hors du monde ; entre des murs, le premier nombre après lui.
  const bool tore = topologie == Topologie::Tore;
  const float trop_x = tore ? 8.0F : std::nextafter(8.0F, 9.0F);
  const float trop_y = tore ? 6.0F : std::nextafter(6.0F, 9.0F);
  for (const float x : {trop_x, -0.1F, pas_un_nombre_f, infini_f, -infini_f}) {
    ajout("position x " + ecrire(x), Refus::PositionHorsDuMonde, {x, 1.0F}, arret, 1.0);
  }
  for (const float y : {trop_y, -0.1F, pas_un_nombre_f, infini_f, -infini_f}) {
    ajout("position y " + ecrire(y), Refus::PositionHorsDuMonde, {1.0F, y}, arret, 1.0);
  }
  for (const float v : {pas_un_nombre_f, infini_f, -infini_f}) {
    ajout("vitesse x " + ecrire(v), Refus::VitesseInvalide, ici, {v, 0.0F}, 1.0);
    ajout("vitesse y " + ecrire(v), Refus::VitesseInvalide, ici, {0.0F, v}, 1.0);
  }
  for (const double joules : {-1.0, pas_un_nombre, infini, -infini}) {
    ajout("energie " + ecrire(joules), Refus::EnergieInvalide, ici, arret, joules);
  }
  ajout("energie au dessus du reservoir", Refus::ReservoirInsuffisant, ici, arret,
        std::nextafter(6.0, 7.0));
  // Plusieurs raisons à la fois : la première dans l'ordre de l'énumération.
  constexpr Vec2<float> dehors{-1.0F, 1.0F};
  constexpr Vec2<float> affolee{pas_un_nombre_f, 0.0F};
  ajout("tout est faux", Refus::PositionHorsDuMonde, dehors, affolee, -1.0);
  ajout("position et reservoir", Refus::PositionHorsDuMonde, dehors, arret, 100.0);
  ajout("vitesse et energie", Refus::VitesseInvalide, ici, affolee, pas_un_nombre);
  ajout("vitesse et reservoir", Refus::VitesseInvalide, ici, affolee, 100.0);

  for (const std::uint64_t id : {std::uint64_t{0}, std::uint64_t{2}, std::uint64_t{4},
                                 std::numeric_limits<std::uint64_t>::max()}) {
    essais.push_back({"retirer " + ecrire(id), Refus::ParticuleInconnue,
                      [id](MondeParticules& monde) { return monde.retirer(IdEntite{id}); }});
  }

  const auto reglage = [&](Parametre parametre, double valeur) {
    essais.push_back({"parametre " + ecrire(static_cast<int>(parametre)) + " a " + ecrire(valeur),
                      Refus::ValeurInvalide,
                      [=](MondeParticules& monde) { return monde.regler(parametre, valeur); }});
  };
  for (const Parametre parametre : {Parametre::VitesseMax, Parametre::PorteeEchange}) {
    for (const double valeur : {-0.1, 1'000'000.1, pas_un_nombre, infini, -infini}) {
      reglage(parametre, valeur);
    }
    reglage(parametre, std::nextafter(1'000'000.0, infini));
  }
  for (const Parametre parametre : {Parametre::Agitation, Parametre::PartEchangee}) {
    for (const double valeur : {-0.1, 1.0000001, pas_un_nombre, infini, -infini}) {
      reglage(parametre, valeur);
    }
    reglage(parametre, std::nextafter(1.0, infini));
  }
  return essais;
}

std::vector<std::uint64_t> identifiants_de(const MondeParticules& monde) {
  std::vector<std::uint64_t> identifiants;
  for (const Particule& une : monde.particules()) {
    identifiants.push_back(une.id.valeur);
  }
  return identifiants;
}

constexpr Reponse acceptee(std::uint64_t id) {
  return {Refus::Aucun, IdEntite{id}};
}

}  // namespace

TEST_CASE("C7 T11 - refus de la table R sans rien changer", "[world][modifications][C7]") {
  for (const Topologie topologie : deux_topologies) {
    MondeParticules monde{monde_de_dix_joules(topologie), 1};
    REQUIRE(monde.ajouter({2.0F, 2.0F}, {0.5F, 0.0F}, Energie{1.0}) == acceptee(1));
    REQUIRE(monde.ajouter({3.0F, 2.0F}, {0.0F, 0.5F}, Energie{2.0}) == acceptee(2));
    REQUIRE(monde.ajouter({4.0F, 2.0F}, {0.0F, 0.0F}, Energie{3.0}) == acceptee(3));
    REQUIRE(monde.retirer(IdEntite{2}) == acceptee(2));
    const Etat avant = etat_de(monde);
    const std::uint64_t hash_avant = monde.hash();
    REQUIRE(avant.reserve == Energie{6.0});
    for (const Essai& essai : refus_de_la_table_r(topologie)) {
      CAPTURE(nom_de(topologie), essai.raison);
      CHECK(essai.demander(monde) == Reponse{.refus = essai.attendu});
      CHECK(difference(etat_de(monde), avant) == "");
      CHECK(monde.hash() == hash_avant);
    }
    // Aucun refus n'a consommé d'identifiant.
    CHECK(monde.ajouter({1.0F, 1.0F}, {}, Energie{1.0}) == acceptee(4));
  }
}

TEST_CASE("C7 T11 - identifiants et reservoir", "[world][modifications][C7]") {
  MondeParticules monde{monde_de_dix_joules(Topologie::Murs), 1};
  const auto ajouter = [&](Vec2<float> position, double joules) {
    return monde.ajouter(position, {}, Energie{joules});
  };
  // 0,1 et 0,3 n'ont pas de valeur exacte : le réservoir perd et regagne ce nombre, arrondi
  // compris.
  double reservoir = 10.0;
  for (std::uint64_t id = 1; id <= 5; ++id) {
    const double joules = 0.1 + 0.3 * static_cast<double>(id);
    REQUIRE(ajouter({static_cast<float>(id), 1.0F}, joules) == acceptee(id));
    reservoir -= joules;
    CHECK(monde.reservoir().valeur() == reservoir);
  }
  CHECK(monde.retirer(IdEntite{2}) == acceptee(2));
  reservoir += 0.1 + 0.3 * 2.0;
  CHECK(monde.reservoir().valeur() == reservoir);
  CHECK(monde.retirer(IdEntite{2}) == Reponse{.refus = Refus::ParticuleInconnue});
  CHECK(ajouter({6.0F, 1.0F}, 0.0) == acceptee(6));  // une énergie nulle est permise
  CHECK(identifiants_de(monde) == std::vector<std::uint64_t>{1, 3, 4, 5, 6});
  for (const Particule& une : monde.particules()) {
    CHECK(une.position == Vec3<float>{static_cast<float>(une.id.valeur), 1.0F, 0.0F});
  }

  // L'identifiant de la dernière particule, retirée, ne ressert pas non plus ; ni celui d'un monde
  // vidé.
  CHECK(monde.retirer(IdEntite{6}) == acceptee(6));
  CHECK(ajouter({7.0F, 1.0F}, 1.0) == acceptee(7));
  for (const std::uint64_t id : identifiants_de(monde)) {
    CHECK(monde.retirer(IdEntite{id}) == acceptee(id));
  }
  CHECK(monde.particules().empty());

  // Toute l'énergie du réservoir, sur le mur, et plus vite que vitesse_max.
  const Energie toute = monde.reservoir();
  CHECK(monde.ajouter({8.0F, 6.0F}, {-50.0F, 3.0F}, toute) == acceptee(8));
  CHECK(monde.reservoir() == Energie{0.0});
  REQUIRE(monde.particules().size() == 1);
  CHECK(monde.particules().front() ==
        Particule{IdEntite{8}, {8.0F, 6.0F, 0.0F}, {-50.0F, 3.0F, 0.0F}, toute});
}

TEST_CASE("C7 T11 - reglages acceptes sans toucher au depart", "[world][modifications][C7]") {
  MondeParticules monde{monde_de_dix_joules(Topologie::Tore), 1};
  // Les deux bornes de chaque domaine, puis une valeur que float arrondirait ; les autres
  // paramètres ne changent pas.
  Parametres attendus{};
  REQUIRE(monde.parametres() == attendus);
  const auto regler = [&](Parametre parametre, double& champ, double valeur) {
    CAPTURE(static_cast<int>(parametre), valeur);
    champ = valeur;
    CHECK(monde.regler(parametre, valeur) == Reponse{});
    CHECK(monde.parametres() == attendus);
  };
  for (const double part : {0.0, 1.0, 0.3}) {
    regler(Parametre::Agitation, attendus.agitation, part);
    regler(Parametre::PartEchangee, attendus.part_echangee, part);
  }
  for (const double valeur : {0.0, 1'000'000.0, 3.3}) {
    regler(Parametre::VitesseMax, attendus.vitesse_max, valeur);
    regler(Parametre::PorteeEchange, attendus.portee_echange, valeur);
  }
  // Le départ, lui, reste celui de la construction : c'est lui qui sert au rejeu.
  const Depart& depart = monde.depart();
  CHECK(depart.parametres == Parametres{});
  CHECK(depart.graine == 21);
  CHECK(depart.espace.taille() == Vec2<float>{8.0F, 6.0F});
  CHECK(depart.espace.topologie() == Topologie::Tore);
  CHECK(depart.nombre_particules == 0);
  CHECK(depart.energie_totale == Energie{10.0});
  CHECK(depart.energie_max_initiale == Energie{0.0});
  CHECK(depart.periode_mouvement == Pas{10'000});
  CHECK(depart.periode_echange == Pas{20'000});
}

TEST_CASE("C8 T11 - hash recalcule d apres le contrat", "[world][modifications][C8]") {
  for (const Topologie topologie : deux_topologies) {
    MondeParticules monde{{.graine = 77,
                           .espace = Espace{{9.0F, 7.0F}, topologie},
                           .nombre_particules = 20,
                           .energie_totale = Energie{100.0},
                           .energie_max_initiale = Energie{4.0}},
                          1};
    std::uint64_t dernier = 20;
    std::vector<std::uint64_t> hash_vus;
    const auto controler = [&](const char* moment) {
      INFO(nom_de(topologie) << ", " << moment);
      CHECK(monde.hash() == hash_du_contrat(etat_de(monde), dernier));
      hash_vus.push_back(monde.hash());
    };
    controler("au depart");
    monde.avancer_jusqua(Instant{1});
    controler("apres un pas");
    monde.avancer_jusqua(Instant{2});
    controler("apres une microseconde sans aucun pas");
    monde.avancer_jusqua(Instant{70'000});
    controler("apres sept pas");
    monde.ajouter({8.5F, 0.25F}, {0.5F, -0.25F}, Energie{3.3});
    ++dernier;
    controler("apres un ajout");
    monde.regler(Parametre::VitesseMax, 2.1);
    controler("vitesse_max");
    monde.regler(Parametre::Agitation, 0.7);
    controler("agitation");
    monde.regler(Parametre::PorteeEchange, 1.9);
    controler("portee_echange");
    monde.regler(Parametre::PartEchangee, 0.3);
    controler("part_echangee");
    monde.retirer(IdEntite{21});
    controler("apres le retrait de la derniere");
    monde.retirer(IdEntite{1});
    controler("apres le retrait de la premiere");
    monde.avancer_jusqua(Instant{100'000});
    controler("apres d autres pas");
    // Chaque étape change le hash, le seul instant compris.
    for (std::size_t rang = 1; rang < hash_vus.size(); ++rang) {
      CAPTURE(rang);
      CHECK(hash_vus[rang] != hash_vus[rang - 1]);
    }
  }

  // Un monde sans aucune particule : seul l'instant change.
  MondeParticules vide{monde_de_dix_joules(Topologie::Tore), 1};
  Etat attendu = etat_de(vide);
  CHECK(vide.hash() == hash_du_contrat(attendu, 0));
  vide.avancer_jusqua(Instant{12'345});
  attendu.instant = Instant{12'345};
  CHECK(vide.hash() == hash_du_contrat(attendu, 0));
}
