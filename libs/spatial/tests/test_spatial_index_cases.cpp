// SPDX-License-Identifier: MIT
// Réponses des quatre requêtes (tranche T0.8) sur les cas construits de la table G de la fiche,
// section 1 : C7 (disque), C8 (k_nearest), C9 (cone), C10 (first_hit). Chacun attrape un
// défaut que le hasard ne voit pas, ou presque jamais. Chaque réponse est comparée à la valeur
// écrite dans la table, et à la recherche exhaustive de spatial_helpers.hpp.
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
using alife::core::EntityId;
using alife::core::Vec2;
using alife::spatial::Element;
using alife::spatial::Filter;
using alife::spatial::Result;
using alife::spatial::Topology;

constexpr Topology torus = Topology::Torus;
constexpr Topology walls = Topology::Walls;

Element disk_at(std::uint64_t id, float x, float y, float radius = 0.0F) {
  return {EntityId{id}, {x, y}, radius, 1U};
}

/// Monde carré de côté L et de cellules s, max_radius 0, portée d'un dixième du côté.
World square_world(float side, float cell, Topology shape, std::vector<Element> elements) {
  return {{side, side}, shape, {side / 10.0F, 0.0F, cell}, std::move(elements)};
}

/// Monde des regards : L = 100, s = 5, max_range 40, max_radius 3.
World ray_world(Topology shape, std::vector<Element> elements) {
  return {{100.0F, 100.0F}, shape, {40.0F, 3.0F, 5.0F}, std::move(elements)};
}

struct Found {
  std::uint64_t id;
  float distance;
};

/// Le même monde, complété par des éléments que rien ne peut trouver : aucune catégorie. L'index
/// borne son nombre de cellules d'après le nombre d'éléments (T0.8) ; sans ce complément, un monde
/// de quelques éléments aurait des cellules bien plus grandes que celles de la table, et plusieurs
/// cas ne verraient plus leur défaut. Ajoutés après les autres, ils ne changent aucun indice.
World fill_in(World world) {
  const float cell = world.settings.cell_size;
  const auto cells = [&](float side) { return static_cast<std::size_t>(std::ceil(side / cell)); };
  const std::size_t count = cells(world.sides.x) * cells(world.sides.y) / 4 + 1;
  while (world.elements.size() < count) {
    world.elements.push_back({EntityId{1}, {0.0F, 0.0F}, 0.0F, 0U});
  }
  return world;
}

/// La réponse est celle de la table, et celle de l'exhaustif, indices compris.
void check_answer(const World& table_world, Kind kind, const Query& query,
                  const std::vector<Found>& expected_values) {
  const World world = fill_in(table_world);
  INFO(to_text(world) << to_text(query));
  const std::vector<Result> actual_values = run_query(kind, build(world), query);
  CHECK(actual_values == exhaustive(kind, world, query));
  CHECK(actual_values.size() == expected_values.size());
  for (std::size_t i = 0; i < actual_values.size() && i < expected_values.size(); ++i) {
    INFO("rang " << i);
    CHECK(actual_values[i].id == EntityId{expected_values[i].id});
    CHECK(actual_values[i].distance == expected_values[i].distance);
  }
}

Query disk_from(Vec2<float> from, float radius, Filter filter = {}) {
  return {.from = from, .radius = radius, .filter = filter};
}

Query nearest_to(Vec2<float> from, std::size_t k, Filter filter = {}) {
  return {.from = from, .k = k, .filter = filter};
}

Query ray(Vec2<float> from, Vec2<float> direction = {1.0F, 0.0F}, float range = 40.0F,
          Filter filter = {}) {
  return {.from = from, .direction = direction, .range = range, .filter = filter};
}

}  // namespace

// --- C7 : disque --------------------------------------------------------------------------------

TEST_CASE("C7 T08 - disque cas construits G1 a G8", "[spatial][spatial_index][C7]") {
  SECTION("G1 voisin perdu par arrondi au bord d une cellule") {
    constexpr float x = 14.9999981F;
    constexpr float c = 47.4957657F;
    constexpr float r = 32.4957657F;
    for (const Topology shape : {torus, walls}) {
      check_answer(square_world(250.0F, 5.0F, shape, {disk_at(1, x, 100.0F)}), Kind::Disk,
                   disk_from({c, 100.0F}, r), {{1, r}});
      check_answer(square_world(250.0F, 5.0F, shape, {disk_at(1, 100.0F, x)}), Kind::Disk,
                   disk_from({100.0F, c}, r), {{1, r}});
    }
  }
  SECTION("G2 cellule visitee deux fois") {
    check_answer(
        square_world(20.0F, 5.0F, torus,
                     {disk_at(1, 1.0F, 1.0F), disk_at(2, 11.0F, 1.0F), disk_at(3, 6.0F, 6.0F)}),
        Kind::Disk, disk_from({11.0F, 1.0F}, 10.0F),
        {{2, 0.0F}, {3, std::sqrt(50.0F)}, {1, 10.0F}});
  }
  SECTION("G3 petits mondes et rayon plus grand que le monde") {
    for (const float cell : {3.0F, 5.0F, 10.0F}) {
      const World world =
          square_world(10.0F, cell, torus, {disk_at(1, 1.0F, 1.0F), disk_at(2, 9.0F, 9.0F)});
      check_answer(world, Kind::Disk, disk_from({5.0F, 5.0F}, 5.0F), {});
      check_answer(world, Kind::Disk, disk_from({5.0F, 5.0F}, 6.0F),
                   {{1, std::sqrt(32.0F)}, {2, std::sqrt(32.0F)}});
      check_answer(world, Kind::Disk, disk_from({9.0F, 9.0F}, 40.0F),
                   {{2, 0.0F}, {1, std::sqrt(8.0F)}});
    }
  }
  SECTION("G4 raccord sur les deux axes") {
    const std::vector<Element> elements{disk_at(1, 99.0F, 98.0F)};
    check_answer(square_world(100.0F, 5.0F, torus, elements), Kind::Disk,
                 disk_from({1.0F, 1.0F}, 4.0F), {{1, std::sqrt(13.0F)}});
    check_answer(square_world(100.0F, 5.0F, walls, elements), Kind::Disk,
                 disk_from({1.0F, 1.0F}, 4.0F), {});
  }
  SECTION("G5 element sur le mur et depart hors du monde") {
    const World world = square_world(100.0F, 5.0F, walls, {disk_at(1, 100.0F, 100.0F)});
    check_answer(world, Kind::Disk, disk_from({100.0F, 100.0F}, 0.0F), {{1, 0.0F}});
    check_answer(world, Kind::Disk, disk_from({101.0F, 100.0F}, 1.0F), {{1, 1.0F}});
    check_answer(world, Kind::Disk, disk_from({1.0e30F, 0.0F}, 5.0F), {});
  }
  SECTION("G6 egalites bord compris identifiant en double et exclusion") {
    const World world =
        square_world(100.0F, 5.0F, torus,
                     {disk_at(7, 55.0F, 50.0F), disk_at(3, 45.0F, 50.0F), disk_at(9, 50.0F, 55.0F),
                      disk_at(5, 50.0F, 45.0F), disk_at(5, 50.0F, 45.0F)});
    check_answer(world, Kind::Disk, disk_from({50.0F, 50.0F}, 5.0F),
                 {{3, 5.0F}, {5, 5.0F}, {5, 5.0F}, {7, 5.0F}, {9, 5.0F}});
    check_answer(world, Kind::Disk, disk_from({50.0F, 50.0F}, 5.0F, {.excluded = EntityId{5}}),
                 {{3, 5.0F}, {7, 5.0F}, {9, 5.0F}});
    const std::vector<Result> neighbors =
        run_query(Kind::Disk, build(world), disk_from({50.0F, 50.0F}, 5.0F));
    REQUIRE(neighbors.size() == 5);
    CHECK(neighbors[1].index == 3);
    CHECK(neighbors[2].index == 4);
  }
  SECTION("G7 comparaison sur la distance et non sur son carre") {
    check_answer(square_world(100.0F, 5.0F, torus, {disk_at(1, 0x1.4fff9cp+0F, 0x1.34c742p+2F)}),
                 Kind::Disk, disk_from({0.0F, 0.0F}, 5.0F), {{1, 5.0F}});
  }
  SECTION("G8 tri sur la distance et non sur son carre") {
    check_answer(
        square_world(
            100.0F, 5.0F, torus,
            {disk_at(1, 4.1240234375F, 0.3984375F), disk_at(2, 4.142578125F, 0.0732421875F)}),
        Kind::Disk, disk_from({0.0F, 0.0F}, 5.0F), {{1, 0x1.092a9cp+2F}, {2, 0x1.092a9cp+2F}});
  }
}

// --- C8 : k plus proches ------------------------------------------------------------------------

TEST_CASE("C8 T08 - k plus proches cas construits G9 a G11", "[spatial][spatial_index][C8]") {
  SECTION("G9 un anneau de cellules de plus ne suffit pas") {
    for (const Topology shape : {torus, walls}) {
      check_answer(
          square_world(20.0F, 1.0F, shape, {disk_at(1, 10.99F, 10.99F), disk_at(2, 8.9F, 10.01F)}),
          Kind::KNearest, nearest_to({10.01F, 10.01F}, 1), {{2, 10.01F - 8.9F}});
    }
  }
  SECTION("G10 egalite entre deux anneaux et k extremes") {
    for (const Topology shape : {torus, walls}) {
      const World world =
          square_world(20.0F, 1.0F, shape, {disk_at(9, 9.0F, 10.5F), disk_at(1, 12.0F, 10.5F)});
      const Vec2<float> from{10.5F, 10.5F};
      check_answer(world, Kind::KNearest, nearest_to(from, 1), {{1, 1.5F}});
      check_answer(world, Kind::KNearest,
                   nearest_to(from, (std::numeric_limits<std::size_t>::max)()),
                   {{1, 1.5F}, {9, 1.5F}});
      check_answer(world, Kind::KNearest, nearest_to(from, 0), {});
      check_answer(world, Kind::KNearest, nearest_to(from, 3, {.categories = 2U}), {});
    }
  }
  SECTION("G11 petit tore entier et chaque element une fois") {
    for (const float cell : {1.0F, 3.0F, 5.0F, 10.0F, 20.0F}) {
      check_answer(
          square_world(10.0F, cell, torus,
                       {disk_at(1, 1.0F, 1.0F), disk_at(2, 9.0F, 9.0F), disk_at(3, 5.0F, 5.0F)}),
          Kind::KNearest, nearest_to({0.0F, 0.0F}, 9),
          {{1, std::sqrt(2.0F)}, {2, std::sqrt(2.0F)}, {3, std::sqrt(50.0F)}});
    }
  }
}

// --- C9 : cône ----------------------------------------------------------------------------------

TEST_CASE("C9 T08 - cone cas construit G12", "[spatial][spatial_index][C9]") {
  const World world = square_world(100.0F, 5.0F, torus,
                                   {disk_at(1, 49.0F, 46.0F), disk_at(2, 50.0F, 50.0F),
                                    disk_at(3, 53.0F, 50.0F), disk_at(4, 50.0F, 53.0F)});
  const auto cone = [](Vec2<float> direction, float half_angle) {
    return Query{.from = {50.0F, 50.0F},
                 .direction = direction,
                 // Lu dans une variable volatile : le compilateur ne calcule pas le cosinus.
                 .half_angle = hide_from_compiler(half_angle),
                 .range = 10.0F};
  };
  const float d1 = std::sqrt(17.0F);
  check_answer(world, Kind::Cone, cone({1.0F, 4.0F}, pi),
               {{2, 0.0F}, {3, 3.0F}, {4, 3.0F}, {1, d1}});
  check_answer(world, Kind::Cone, cone({1.0F, 0.0F}, pi / 2.0F), {{2, 0.0F}, {3, 3.0F}, {4, 3.0F}});
  check_answer(world, Kind::Cone, cone({1.0F, 0.0F}, 0.0F), {{2, 0.0F}, {3, 3.0F}});
  check_answer(world, Kind::Cone, cone({0.0F, -7.0F}, 0.5F), {{2, 0.0F}, {1, d1}});
}

// --- C10 : premier disque rencontré par un regard -----------------------------------------------

TEST_CASE("C10 T08 - regard cas construits G13 a G19", "[spatial][spatial_index][C10]") {
  constexpr Vec2<float> east{1.0F, 0.0F};
  constexpr Vec2<float> west{-1.0F, 0.0F};
  constexpr Kind hit = Kind::FirstHit;

  SECTION("G13 portee juste tangente depart dans le disque objet derriere et raccord") {
    for (const Topology shape : {torus, walls}) {
      const World world = ray_world(shape, {disk_at(1, 20.0F, 10.0F, 2.0F)});
      const Vec2<float> eye{10.0F, 10.0F};
      check_answer(world, hit, ray(eye), {{1, 8.0F}});
      check_answer(world, hit, ray(eye, east, 8.0F), {{1, 8.0F}});
      check_answer(world, hit, ray(eye, {3.0F, 0.0F}), {{1, 8.0F}});
      check_answer(world, hit, ray(eye, east, 7.999F), {});
      check_answer(world, hit, ray(eye, east, 40.0F, {.excluded = EntityId{1}}), {});
      check_answer(world, hit, ray({10.0F, 8.0F}), {{1, 10.0F}});
      check_answer(world, hit, ray({10.0F, 7.999F}), {});
      check_answer(world, hit, ray({21.0F, 10.0F}), {});
      check_answer(world, hit, ray({18.0F, 10.0F}), {});
      check_answer(world, hit, ray({30.0F, 10.0F}), {});
      check_answer(world, hit, ray({45.0F, 10.0F}, west), {{1, 23.0F}});
    }
    const std::vector<Element> elements{disk_at(1, 20.0F, 10.0F, 2.0F)};
    check_answer(ray_world(torus, elements), hit, ray({95.0F, 10.0F}), {{1, 23.0F}});
    check_answer(ray_world(walls, elements), hit, ray({95.0F, 10.0F}), {});
  }
  SECTION("G14 le premier touche n est pas le premier trouve") {
    check_answer(ray_world(torus, {disk_at(1, 19.0F, 12.0F, 2.0F), disk_at(2, 21.0F, 10.0F, 3.0F)}),
                 hit, ray({10.0F, 10.0F}), {{2, 8.0F}});
  }
  SECTION("G15 egalite departagee par l identifiant") {
    for (const auto& [high, low] : {std::pair{8U, 4U}, std::pair{4U, 8U}}) {
      check_answer(
          ray_world(torus, {disk_at(high, 20.0F, 12.0F, 2.0F), disk_at(low, 20.0F, 8.0F, 2.0F)}),
          hit, ray({10.0F, 10.0F}), {{4, 10.0F}});
    }
  }
  SECTION("G16 regard parallele a un axe depuis une frontiere de cellule") {
    const World world =
        ray_world(torus, {disk_at(1, 20.0F, 20.0F, 1.0F), disk_at(2, 20.0F, 0.0F, 1.0F),
                          disk_at(3, 30.0F, 10.0F, 1.0F), disk_at(4, 10.0F, 10.0F, 1.0F)});
    const Vec2<float> eye{20.0F, 10.0F};
    check_answer(world, hit, ray(eye, {0.0F, 1.0F}), {{1, 9.0F}});
    check_answer(world, hit, ray(eye, {0.0F, -1.0F}), {{2, 9.0F}});
    check_answer(world, hit, ray(eye, east), {{3, 9.0F}});
    check_answer(world, hit, ray(eye, west), {{4, 9.0F}});
  }
  SECTION("G17 centre au dela de la portee") {
    check_answer(ray_world(torus, {disk_at(1, 52.0F, 50.0F, 3.0F)}), hit,
                 ray({10.0F, 50.0F}, east, 39.5F), {{1, 39.0F}});
  }
  SECTION("G18 regard par le coin du tore") {
    const World world =
        fill_in(ray_world(torus, {disk_at(1, 2.0F, 2.0F, 1.0F), disk_at(2, 98.0F, 98.0F, 1.0F)}));
    // La table ne donne que l'identifiant : la distance (centre moins 1 m, à l'arrondi près) est
    // celle de l'exhaustif.
    for (const auto& [from, id] : {std::pair{95.0F, 2U}, std::pair{99.5F, 1U}}) {
      const Query query = ray({from, from}, {1.0F, 1.0F});
      const std::vector<Result> actual_values = run_query(hit, build(world), query);
      INFO(to_text(query));
      CHECK(actual_values == exhaustive(hit, world, query));
      REQUIRE(actual_values.size() == 1);
      CHECK(actual_values[0].id == EntityId{id});
    }
  }
  SECTION("G19 disque qui deborde d une cellule non traversee") {
    check_answer(
        ray_world(torus, {disk_at(1, 17.0F, 10.0F, 0.5F), disk_at(2, 16.0F, 12.5F, 2.75F)}), hit,
        ray({7.0F, 10.0F}), {{2, 9.0F - std::sqrt(1.3125F)}});
  }
  SECTION("depart au ras du bord et distance jamais negative") {
    // Hors table G : ici, b - sqrt(R * R - h * h) vaut -2^-25 en float ; le contrat rend 0.
    const float radius = just_below(alife::core::norm(Vec2<float>{0.125F, 0.375F}));
    check_answer(ray_world(torus, {disk_at(1, 10.125F, 10.375F, radius)}), hit,
                 ray({10.0F, 10.0F}, {2.0F, 1.0F}), {{1, 0.0F}});
  }
}

// --- Tranche T0.9, C20 : cas G20 à G24 ----------------------------------------------------------

TEST_CASE("C20 T09 - regard cas construits G20 a G22 et G24", "[spatial][spatial_index][C20]") {
  constexpr Kind hit = Kind::FirstHit;

  SECTION("G20 bande visitee trop etroite en biais") {
    check_answer(ray_world(torus, {disk_at(1, 14.9F, 20.4F, 3.0F)}), hit,
                 ray({10.0F, 11.5F}, {1.0F, 1.0F}), {{1, 8.75807285F}});
  }
  SECTION("G21 centre en arriere du depart") {
    check_answer(ray_world(torus, {disk_at(1, 9.25F, 13.25F, 3.0F)}), hit,
                 ray({10.5F, 10.5F}, {1.0F, 1.0F}), {{1, 0.0606598854F}});
  }
  SECTION("G22 marge d arrondi du trajet") {
    World world = ray_world(torus, {disk_at(1, 20.0F, 2.5F, 0x1.199998p+1F)});
    world.settings.cell_size = 2.5F;
    check_answer(world, hit, ray({10.0F, 0x1.333338p-2F}), {{1, 10.0F}});
  }
  SECTION("G24 direction minuscule") {
    check_answer(ray_world(torus, {disk_at(1, 55.0F, 11.5F, 3.0F)}), hit,
                 ray({10.0F, 11.5F}, {2.7e-23F, 0.0F}), {{1, 29.4571953F}});
  }
}

TEST_CASE("C20 T09 - k plus proches cas construit G23", "[spatial][spatial_index][C20]") {
  // Marge d'arrêt des anneaux : les deux éléments sont à la même distance, et l'identifiant les
  // départage ; s'arrêter dès que l'élément 2 est trouvé donnerait une réponse fausse.
  constexpr float x = 0x1.4ccccep+1F;
  constexpr float gap = 0x1.d99998p+2F;
  check_answer(
      square_world(100.0F, 5.0F, torus, {disk_at(2, x, 2.5F + gap), disk_at(1, 10.0F, 2.5F)}),
      Kind::KNearest, nearest_to({x, 2.5F}, 1), {{1, gap}});
}
