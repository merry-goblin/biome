// SPDX-License-Identifier: MIT
// Réponses des quatre requêtes (tranche T0.8) sur les cas construits de la table G de la fiche,
// section 1 : C7 (disque), C8 (k_plus_proches), C9 (cone), C10 (premier_impact). Chacun attrape un
// défaut que le hasard ne voit pas, ou presque jamais. Chaque réponse est comparée à la valeur
// écrite dans la table, et à la recherche exhaustive d'outils_spatial.hpp.
//
// Cas G20 à G24 et complément des mondes : tranche T0.9, C20.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/spatial/spatial_index.hpp"
#include "spatial_helpers.hpp"

namespace {

using namespace alife::spatial::tests;
using alife::core::IdEntite;
using alife::core::Vec2;
using alife::spatial::Element;
using alife::spatial::Filtre;
using alife::spatial::Resultat;
using alife::spatial::Topologie;

constexpr Topologie tore = Topologie::Tore;
constexpr Topologie murs = Topologie::Murs;

Element disque_en(std::uint64_t id, float x, float y, float rayon = 0.0F) {
  return {IdEntite{id}, {x, y}, rayon, 1U};
}

/// Monde carré de côté L et de cellules s, rayon_max 0, portée d'un dixième du côté.
Monde monde_carre(float cote, float cellule, Topologie forme, std::vector<Element> elements) {
  return {{cote, cote}, forme, {cote / 10.0F, 0.0F, cellule}, std::move(elements)};
}

/// Monde des regards : L = 100, s = 5, portee_max 40, rayon_max 3.
Monde monde_des_regards(Topologie forme, std::vector<Element> elements) {
  return {{100.0F, 100.0F}, forme, {40.0F, 3.0F, 5.0F}, std::move(elements)};
}

struct Trouve {
  std::uint64_t id;
  float distance;
};

/// Le même monde, complété par des éléments que rien ne peut trouver : aucune catégorie. L'index
/// borne son nombre de cellules d'après le nombre d'éléments (T0.8) ; sans ce complément, un monde
/// de quelques éléments aurait des cellules bien plus grandes que celles de la table, et plusieurs
/// cas ne verraient plus leur défaut. Ajoutés après les autres, ils ne changent aucun indice.
Monde completer(Monde monde) {
  const float cellule = monde.reglages.taille_cellule;
  const auto cellules = [&](float cote) {
    return static_cast<std::size_t>(std::ceil(cote / cellule));
  };
  const std::size_t nombre = cellules(monde.cotes.x) * cellules(monde.cotes.y) / 4 + 1;
  while (monde.elements.size() < nombre) {
    monde.elements.push_back({IdEntite{1}, {0.0F, 0.0F}, 0.0F, 0U});
  }
  return monde;
}

/// La réponse est celle de la table, et celle de l'exhaustif, indices compris.
void repond(const Monde& monde_de_la_table, Sorte sorte, const Requete& requete,
            const std::vector<Trouve>& attendus) {
  const Monde monde = completer(monde_de_la_table);
  INFO(texte(monde) << texte(requete));
  const std::vector<Resultat> obtenus = demander(sorte, construire(monde), requete);
  CHECK(obtenus == exhaustif(sorte, monde, requete));
  CHECK(obtenus.size() == attendus.size());
  for (std::size_t i = 0; i < obtenus.size() && i < attendus.size(); ++i) {
    INFO("rang " << i);
    CHECK(obtenus[i].id == IdEntite{attendus[i].id});
    CHECK(obtenus[i].distance == attendus[i].distance);
  }
}

Requete disque_depuis(Vec2<float> depart, float rayon, Filtre filtre = {}) {
  return {.depart = depart, .rayon = rayon, .filtre = filtre};
}

Requete proches_de(Vec2<float> depart, std::size_t k, Filtre filtre = {}) {
  return {.depart = depart, .k = k, .filtre = filtre};
}

Requete regard(Vec2<float> depart, Vec2<float> direction = {1.0F, 0.0F}, float portee = 40.0F,
               Filtre filtre = {}) {
  return {.depart = depart, .direction = direction, .portee = portee, .filtre = filtre};
}

}  // namespace

// --- C7 : disque --------------------------------------------------------------------------------

TEST_CASE("C7 T08 - disque cas construits G1 a G8", "[spatial][index][C7]") {
  SECTION("G1 voisin perdu par arrondi au bord d une cellule") {
    constexpr float x = 14.9999981F;
    constexpr float c = 47.4957657F;
    constexpr float r = 32.4957657F;
    for (const Topologie forme : {tore, murs}) {
      repond(monde_carre(250.0F, 5.0F, forme, {disque_en(1, x, 100.0F)}), Sorte::Disque,
             disque_depuis({c, 100.0F}, r), {{1, r}});
      repond(monde_carre(250.0F, 5.0F, forme, {disque_en(1, 100.0F, x)}), Sorte::Disque,
             disque_depuis({100.0F, c}, r), {{1, r}});
    }
  }
  SECTION("G2 cellule visitee deux fois") {
    repond(monde_carre(
               20.0F, 5.0F, tore,
               {disque_en(1, 1.0F, 1.0F), disque_en(2, 11.0F, 1.0F), disque_en(3, 6.0F, 6.0F)}),
           Sorte::Disque, disque_depuis({11.0F, 1.0F}, 10.0F),
           {{2, 0.0F}, {3, std::sqrt(50.0F)}, {1, 10.0F}});
  }
  SECTION("G3 petits mondes et rayon plus grand que le monde") {
    for (const float cellule : {3.0F, 5.0F, 10.0F}) {
      const Monde monde =
          monde_carre(10.0F, cellule, tore, {disque_en(1, 1.0F, 1.0F), disque_en(2, 9.0F, 9.0F)});
      repond(monde, Sorte::Disque, disque_depuis({5.0F, 5.0F}, 5.0F), {});
      repond(monde, Sorte::Disque, disque_depuis({5.0F, 5.0F}, 6.0F),
             {{1, std::sqrt(32.0F)}, {2, std::sqrt(32.0F)}});
      repond(monde, Sorte::Disque, disque_depuis({9.0F, 9.0F}, 40.0F),
             {{2, 0.0F}, {1, std::sqrt(8.0F)}});
    }
  }
  SECTION("G4 raccord sur les deux axes") {
    const std::vector<Element> elements{disque_en(1, 99.0F, 98.0F)};
    repond(monde_carre(100.0F, 5.0F, tore, elements), Sorte::Disque,
           disque_depuis({1.0F, 1.0F}, 4.0F), {{1, std::sqrt(13.0F)}});
    repond(monde_carre(100.0F, 5.0F, murs, elements), Sorte::Disque,
           disque_depuis({1.0F, 1.0F}, 4.0F), {});
  }
  SECTION("G5 element sur le mur et depart hors du monde") {
    const Monde monde = monde_carre(100.0F, 5.0F, murs, {disque_en(1, 100.0F, 100.0F)});
    repond(monde, Sorte::Disque, disque_depuis({100.0F, 100.0F}, 0.0F), {{1, 0.0F}});
    repond(monde, Sorte::Disque, disque_depuis({101.0F, 100.0F}, 1.0F), {{1, 1.0F}});
    repond(monde, Sorte::Disque, disque_depuis({1.0e30F, 0.0F}, 5.0F), {});
  }
  SECTION("G6 egalites bord compris identifiant en double et exclusion") {
    const Monde monde = monde_carre(
        100.0F, 5.0F, tore,
        {disque_en(7, 55.0F, 50.0F), disque_en(3, 45.0F, 50.0F), disque_en(9, 50.0F, 55.0F),
         disque_en(5, 50.0F, 45.0F), disque_en(5, 50.0F, 45.0F)});
    repond(monde, Sorte::Disque, disque_depuis({50.0F, 50.0F}, 5.0F),
           {{3, 5.0F}, {5, 5.0F}, {5, 5.0F}, {7, 5.0F}, {9, 5.0F}});
    repond(monde, Sorte::Disque, disque_depuis({50.0F, 50.0F}, 5.0F, {.sauf = IdEntite{5}}),
           {{3, 5.0F}, {7, 5.0F}, {9, 5.0F}});
    const std::vector<Resultat> voisins =
        demander(Sorte::Disque, construire(monde), disque_depuis({50.0F, 50.0F}, 5.0F));
    REQUIRE(voisins.size() == 5);
    CHECK(voisins[1].indice == 3);
    CHECK(voisins[2].indice == 4);
  }
  SECTION("G7 comparaison sur la distance et non sur son carre") {
    repond(monde_carre(100.0F, 5.0F, tore, {disque_en(1, 0x1.4fff9cp+0F, 0x1.34c742p+2F)}),
           Sorte::Disque, disque_depuis({0.0F, 0.0F}, 5.0F), {{1, 5.0F}});
  }
  SECTION("G8 tri sur la distance et non sur son carre") {
    repond(monde_carre(100.0F, 5.0F, tore,
                       {disque_en(1, 4.1240234375F, 0.3984375F),
                        disque_en(2, 4.142578125F, 0.0732421875F)}),
           Sorte::Disque, disque_depuis({0.0F, 0.0F}, 5.0F),
           {{1, 0x1.092a9cp+2F}, {2, 0x1.092a9cp+2F}});
  }
}

// --- C8 : k plus proches ------------------------------------------------------------------------

TEST_CASE("C8 T08 - k plus proches cas construits G9 a G11", "[spatial][index][C8]") {
  SECTION("G9 un anneau de cellules de plus ne suffit pas") {
    for (const Topologie forme : {tore, murs}) {
      repond(monde_carre(20.0F, 1.0F, forme,
                         {disque_en(1, 10.99F, 10.99F), disque_en(2, 8.9F, 10.01F)}),
             Sorte::KPlusProches, proches_de({10.01F, 10.01F}, 1), {{2, 10.01F - 8.9F}});
    }
  }
  SECTION("G10 egalite entre deux anneaux et k extremes") {
    for (const Topologie forme : {tore, murs}) {
      const Monde monde =
          monde_carre(20.0F, 1.0F, forme, {disque_en(9, 9.0F, 10.5F), disque_en(1, 12.0F, 10.5F)});
      const Vec2<float> depart{10.5F, 10.5F};
      repond(monde, Sorte::KPlusProches, proches_de(depart, 1), {{1, 1.5F}});
      repond(monde, Sorte::KPlusProches,
             proches_de(depart, (std::numeric_limits<std::size_t>::max)()), {{1, 1.5F}, {9, 1.5F}});
      repond(monde, Sorte::KPlusProches, proches_de(depart, 0), {});
      repond(monde, Sorte::KPlusProches, proches_de(depart, 3, {.categories = 2U}), {});
    }
  }
  SECTION("G11 petit tore entier et chaque element une fois") {
    for (const float cellule : {1.0F, 3.0F, 5.0F, 10.0F, 20.0F}) {
      repond(monde_carre(
                 10.0F, cellule, tore,
                 {disque_en(1, 1.0F, 1.0F), disque_en(2, 9.0F, 9.0F), disque_en(3, 5.0F, 5.0F)}),
             Sorte::KPlusProches, proches_de({0.0F, 0.0F}, 9),
             {{1, std::sqrt(2.0F)}, {2, std::sqrt(2.0F)}, {3, std::sqrt(50.0F)}});
    }
  }
}

// --- C9 : cône ----------------------------------------------------------------------------------

TEST_CASE("C9 T08 - cone cas construit G12", "[spatial][index][C9]") {
  const Monde monde = monde_carre(100.0F, 5.0F, tore,
                                  {disque_en(1, 49.0F, 46.0F), disque_en(2, 50.0F, 50.0F),
                                   disque_en(3, 53.0F, 50.0F), disque_en(4, 50.0F, 53.0F)});
  const auto cone = [](Vec2<float> direction, float demi_angle) {
    return Requete{.depart = {50.0F, 50.0F},
                   .direction = direction,
                   // Lu dans une variable volatile : le compilateur ne calcule pas le cosinus.
                   .demi_angle = inconnu_du_compilateur(demi_angle),
                   .portee = 10.0F};
  };
  const float d1 = std::sqrt(17.0F);
  repond(monde, Sorte::Cone, cone({1.0F, 4.0F}, pi), {{2, 0.0F}, {3, 3.0F}, {4, 3.0F}, {1, d1}});
  repond(monde, Sorte::Cone, cone({1.0F, 0.0F}, pi / 2.0F), {{2, 0.0F}, {3, 3.0F}, {4, 3.0F}});
  repond(monde, Sorte::Cone, cone({1.0F, 0.0F}, 0.0F), {{2, 0.0F}, {3, 3.0F}});
  repond(monde, Sorte::Cone, cone({0.0F, -7.0F}, 0.5F), {{2, 0.0F}, {1, d1}});
}

// --- C10 : premier disque rencontré par un regard -----------------------------------------------

TEST_CASE("C10 T08 - regard cas construits G13 a G19", "[spatial][index][C10]") {
  constexpr Vec2<float> est{1.0F, 0.0F};
  constexpr Vec2<float> ouest{-1.0F, 0.0F};
  constexpr Sorte impact = Sorte::PremierImpact;

  SECTION("G13 portee juste tangente depart dans le disque objet derriere et raccord") {
    for (const Topologie forme : {tore, murs}) {
      const Monde monde = monde_des_regards(forme, {disque_en(1, 20.0F, 10.0F, 2.0F)});
      const Vec2<float> oeil{10.0F, 10.0F};
      repond(monde, impact, regard(oeil), {{1, 8.0F}});
      repond(monde, impact, regard(oeil, est, 8.0F), {{1, 8.0F}});
      repond(monde, impact, regard(oeil, {3.0F, 0.0F}), {{1, 8.0F}});
      repond(monde, impact, regard(oeil, est, 7.999F), {});
      repond(monde, impact, regard(oeil, est, 40.0F, {.sauf = IdEntite{1}}), {});
      repond(monde, impact, regard({10.0F, 8.0F}), {{1, 10.0F}});
      repond(monde, impact, regard({10.0F, 7.999F}), {});
      repond(monde, impact, regard({21.0F, 10.0F}), {});
      repond(monde, impact, regard({18.0F, 10.0F}), {});
      repond(monde, impact, regard({30.0F, 10.0F}), {});
      repond(monde, impact, regard({45.0F, 10.0F}, ouest), {{1, 23.0F}});
    }
    const std::vector<Element> elements{disque_en(1, 20.0F, 10.0F, 2.0F)};
    repond(monde_des_regards(tore, elements), impact, regard({95.0F, 10.0F}), {{1, 23.0F}});
    repond(monde_des_regards(murs, elements), impact, regard({95.0F, 10.0F}), {});
  }
  SECTION("G14 le premier touche n est pas le premier trouve") {
    repond(monde_des_regards(tore,
                             {disque_en(1, 19.0F, 12.0F, 2.0F), disque_en(2, 21.0F, 10.0F, 3.0F)}),
           impact, regard({10.0F, 10.0F}), {{2, 8.0F}});
  }
  SECTION("G15 egalite departagee par l identifiant") {
    for (const auto& [haut, bas] : {std::pair{8U, 4U}, std::pair{4U, 8U}}) {
      repond(monde_des_regards(
                 tore, {disque_en(haut, 20.0F, 12.0F, 2.0F), disque_en(bas, 20.0F, 8.0F, 2.0F)}),
             impact, regard({10.0F, 10.0F}), {{4, 10.0F}});
    }
  }
  SECTION("G16 regard parallele a un axe depuis une frontiere de cellule") {
    const Monde monde = monde_des_regards(
        tore, {disque_en(1, 20.0F, 20.0F, 1.0F), disque_en(2, 20.0F, 0.0F, 1.0F),
               disque_en(3, 30.0F, 10.0F, 1.0F), disque_en(4, 10.0F, 10.0F, 1.0F)});
    const Vec2<float> oeil{20.0F, 10.0F};
    repond(monde, impact, regard(oeil, {0.0F, 1.0F}), {{1, 9.0F}});
    repond(monde, impact, regard(oeil, {0.0F, -1.0F}), {{2, 9.0F}});
    repond(monde, impact, regard(oeil, est), {{3, 9.0F}});
    repond(monde, impact, regard(oeil, ouest), {{4, 9.0F}});
  }
  SECTION("G17 centre au dela de la portee") {
    repond(monde_des_regards(tore, {disque_en(1, 52.0F, 50.0F, 3.0F)}), impact,
           regard({10.0F, 50.0F}, est, 39.5F), {{1, 39.0F}});
  }
  SECTION("G18 regard par le coin du tore") {
    const Monde monde = completer(monde_des_regards(
        tore, {disque_en(1, 2.0F, 2.0F, 1.0F), disque_en(2, 98.0F, 98.0F, 1.0F)}));
    // La table ne donne que l'identifiant : la distance (centre moins 1 m, à l'arrondi près) est
    // celle de l'exhaustif.
    for (const auto& [depart, id] : {std::pair{95.0F, 2U}, std::pair{99.5F, 1U}}) {
      const Requete requete = regard({depart, depart}, {1.0F, 1.0F});
      const std::vector<Resultat> obtenus = demander(impact, construire(monde), requete);
      INFO(texte(requete));
      CHECK(obtenus == exhaustif(impact, monde, requete));
      REQUIRE(obtenus.size() == 1);
      CHECK(obtenus[0].id == IdEntite{id});
    }
  }
  SECTION("G19 disque qui deborde d une cellule non traversee") {
    repond(monde_des_regards(tore,
                             {disque_en(1, 17.0F, 10.0F, 0.5F), disque_en(2, 16.0F, 12.5F, 2.75F)}),
           impact, regard({7.0F, 10.0F}), {{2, 9.0F - std::sqrt(1.3125F)}});
  }
  SECTION("depart au ras du bord et distance jamais negative") {
    // Hors table G : ici, b - sqrt(R * R - h * h) vaut -2^-25 en float ; le contrat rend 0.
    const float rayon = juste_sous(alife::core::norme(Vec2<float>{0.125F, 0.375F}));
    repond(monde_des_regards(tore, {disque_en(1, 10.125F, 10.375F, rayon)}), impact,
           regard({10.0F, 10.0F}, {2.0F, 1.0F}), {{1, 0.0F}});
  }
}

// --- Tranche T0.9, C20 : cas G20 à G24 ----------------------------------------------------------

TEST_CASE("C20 T09 - regard cas construits G20 a G22 et G24", "[spatial][index][C20]") {
  constexpr Sorte impact = Sorte::PremierImpact;

  SECTION("G20 bande visitee trop etroite en biais") {
    repond(monde_des_regards(tore, {disque_en(1, 14.9F, 20.4F, 3.0F)}), impact,
           regard({10.0F, 11.5F}, {1.0F, 1.0F}), {{1, 8.75807285F}});
  }
  SECTION("G21 centre en arriere du depart") {
    repond(monde_des_regards(tore, {disque_en(1, 9.25F, 13.25F, 3.0F)}), impact,
           regard({10.5F, 10.5F}, {1.0F, 1.0F}), {{1, 0.0606598854F}});
  }
  SECTION("G22 marge d arrondi du trajet") {
    Monde monde = monde_des_regards(tore, {disque_en(1, 20.0F, 2.5F, 0x1.199998p+1F)});
    monde.reglages.taille_cellule = 2.5F;
    repond(monde, impact, regard({10.0F, 0x1.333338p-2F}), {{1, 10.0F}});
  }
  SECTION("G24 direction minuscule") {
    repond(monde_des_regards(tore, {disque_en(1, 55.0F, 11.5F, 3.0F)}), impact,
           regard({10.0F, 11.5F}, {2.7e-23F, 0.0F}), {{1, 29.4571953F}});
  }
}

TEST_CASE("C20 T09 - k plus proches cas construit G23", "[spatial][index][C20]") {
  // Marge d'arrêt des anneaux : les deux éléments sont à la même distance, et l'identifiant les
  // départage ; s'arrêter dès que l'élément 2 est trouvé donnerait une réponse fausse.
  constexpr float x = 0x1.4ccccep+1F;
  constexpr float ecart = 0x1.d99998p+2F;
  repond(
      monde_carre(100.0F, 5.0F, tore, {disque_en(2, x, 2.5F + ecart), disque_en(1, 10.0F, 2.5F)}),
      Sorte::KPlusProches, proches_de({x, 2.5F}, 1), {{1, ecart}});
}
