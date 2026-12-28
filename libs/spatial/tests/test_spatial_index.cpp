// SPDX-License-Identifier: MIT
// SpatialIndex (tranche T0.8), hors réponses des requêtes : réglages et taille du monde (C5),
// reconstruction (C6), erreurs des requêtes (C14), tableau de sortie (C15). Refus : table E de la
// fiche, section 1.

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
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
using alife::spatial::Result;
using alife::spatial::Space;
using alife::spatial::SpatialIndex;
using alife::spatial::SpatialIndexSettings;
using alife::spatial::Topology;

Space torus_100() {
  return Space{{100.0F, 100.0F}, Topology::Torus};
}
Space walls_100() {
  return Space{{100.0F, 100.0F}, Topology::Walls};
}
constexpr SpatialIndexSettings usual_settings{10.0F, 1.0F, 5.0F};

/// Quarante éléments en ligne, de 1 en 1 mètre, d'identifiants 101 à 140 et de rayon 1.
std::vector<Element> forty_elements() {
  std::vector<Element> elements;
  for (std::uint64_t i = 0; i < 40; ++i) {
    elements.push_back({EntityId{101U + i}, {50.0F + static_cast<float>(i), 50.0F}, 1.0F, 1U});
  }
  return elements;
}

/// Une requête de chaque sorte qui trouve plusieurs des quarante éléments.
constexpr Query usual_query{.from = {45.5F, 50.0F},
                            .radius = 8.0F,
                            .k = 3,
                            .direction = {1.0F, 0.0F},
                            .half_angle = 0.5F,
                            .range = 10.0F};

/// Réponses aux quatre sortes de requêtes, à la suite.
std::vector<std::vector<Result>> four_answers(const SpatialIndex& spatial_index,
                                              const Query& query) {
  std::vector<std::vector<Result>> answers;
  for (const Kind kind : all_kinds) {
    answers.push_back(run_query(kind, spatial_index, query));
  }
  return answers;
}

std::vector<std::vector<Result>> four_expected(const World& world, const Query& query) {
  std::vector<std::vector<Result>> answers;
  for (const Kind kind : all_kinds) {
    answers.push_back(exhaustive(kind, world, query));
  }
  return answers;
}

/// Le message contient ce nombre, et pas seulement la fin d'un nombre plus long.
bool quoted_text(const std::string& message, const std::string& number) {
  for (std::size_t p = message.find(number); p != std::string::npos;
       p = message.find(number, p + 1)) {
    const char before = p == 0 ? ' ' : message[p - 1];
    if (std::isdigit(static_cast<unsigned char>(before)) == 0 && before != '.' && before != ',') {
      return true;
    }
  }
  return false;
}

/// Message de l'erreur std::invalid_argument levée par `action` ; vide si rien n'est levé.
template <class Action>
std::string rejection_message(Action action) {
  try {
    action();
  } catch (const std::invalid_argument& error) {
    return error.what();
  }
  return {};
}

}  // namespace

// --- C5 : réglages et taille du monde -----------------------------------------------------------

TEST_CASE("C5 T08 - reglages et mondes acceptes", "[spatial][spatial_index][C5]") {
  const auto is_accepted = [](Vec2<float> sides, Topology shape, SpatialIndexSettings settings) {
    INFO(to_text(sides) << ", portee " << settings.max_range << ", rayon " << settings.max_radius
                        << ", cellule " << settings.cell_size);
    CHECK_NOTHROW((SpatialIndex{Space{sides, shape}, settings}));
  };
  is_accepted({just_above(22.0F), 23.0F}, Topology::Torus, {10.0F, 1.0F, 5.0F});
  is_accepted({23.0F, just_above(22.0F)}, Topology::Torus, {10.0F, 1.0F, 5.0F});
  is_accepted({20.0F, 20.0F}, Topology::Walls, {10.0F, 1.0F, 5.0F});
  for (const Topology shape : {Topology::Torus, Topology::Walls}) {
    is_accepted({250.0F, 250.0F}, shape, {0.0F, 1.0F, 5.0F});
    is_accepted({250.0F, 250.0F}, shape, {10.0F, 0.0F, 5.0F});
    is_accepted({250.0F, 250.0F}, shape, {0.0F, 0.0F, 5.0F});
    is_accepted({250.0F, 250.0F}, shape, {10.0F, 1.0F, 1000.0F});
    is_accepted({250.0F, 250.0F}, shape, {10.0F, 1.0F, 1.0e-6F});
  }
}

TEST_CASE("C5 T08 - reglage invalide refuse", "[spatial][spatial_index][C5]") {
  for (const Space& space : {torus_100(), walls_100()}) {
    for (const float wrong : {quiet_nan, infinity, -infinity, -1.0F}) {
      INFO((space.topology() == Topology::Torus ? "tore" : "murs") << ", reglage " << wrong);
      CHECK_THROWS_AS((SpatialIndex{space, {wrong, 1.0F, 5.0F}}), std::invalid_argument);
      CHECK_THROWS_AS((SpatialIndex{space, {10.0F, wrong, 5.0F}}), std::invalid_argument);
      CHECK_THROWS_AS((SpatialIndex{space, {10.0F, 1.0F, wrong}}), std::invalid_argument);
    }
    CHECK_THROWS_AS((SpatialIndex{space, {10.0F, 1.0F, 0.0F}}), std::invalid_argument);
  }
}

TEST_CASE("C5 T08 - monde trop petit refuse en tore avec son message",
          "[spatial][spatial_index][C5]") {
  const auto message = [](Vec2<float> sides) {
    return rejection_message([&] {
      const SpatialIndex spatial_index{Space{sides, Topology::Torus}, {10.0F, 1.0F, 5.0F}};
    });
  };
  // Vingt mètres suffiraient à la règle « deux fois la portée » : le rayon compte aussi (ADR-0046).
  for (const Vec2<float> sides :
       {Vec2<float>{20.0F, 20.0F}, Vec2<float>{250.0F, 20.0F}, Vec2<float>{20.0F, 250.0F}}) {
    const std::string rejection = message(sides);
    INFO(to_text(sides) << " : " << rejection);
    CHECK(rejection.find("trop petit") != std::string::npos);
    CHECK(quoted_text(rejection, "20 m"));
    CHECK(quoted_text(rejection, "22 m"));
    CHECK(quoted_text(rejection, "10 m"));
    CHECK(quoted_text(rejection, "1 m"));
  }
  // Exactement deux fois : refusé aussi.
  CHECK(message({22.0F, 22.0F}).find("trop petit") != std::string::npos);
  CHECK(message({250.0F, 22.0F}).find("trop petit") != std::string::npos);
}

TEST_CASE("C5 T08 - reglages extremes et reponses justes", "[spatial][spatial_index][C5]") {
  // Cellule de 1e-6 m dans 250 m : 250 millions de cellules par axe si l'index ne les bornait pas.
  constexpr std::uint64_t seed = 508;
  for (const Topology shape : {Topology::Torus, Topology::Walls}) {
    for (const SpatialIndexSettings settings :
         {SpatialIndexSettings{100.0F, 5.0F, 1.0e-6F}, SpatialIndexSettings{100.0F, 5.0F, 1000.0F},
          SpatialIndexSettings{0.0F, 5.0F, 5.0F}, SpatialIndexSettings{100.0F, 0.0F, 5.0F}}) {
      DrawnWorld drawn;
      drawn.world.sides = {250.0F, 250.0F};
      drawn.world.shape = shape;
      drawn.world.settings = settings;
      for (std::uint32_t index = 0; index < 60; ++index) {
        drawn.world.elements.push_back(draw_element(seed, index, drawn));
      }
      const SpatialIndex spatial_index = build(drawn.world);
      for (std::uint64_t index = 0; index < 20; ++index) {
        const Query query = draw_query(seed, index, drawn);
        INFO(to_text(drawn.world) << to_text(query));
        CHECK(four_answers(spatial_index, query) == four_expected(drawn.world, query));
      }
    }
  }
}

// --- C6 : reconstruire --------------------------------------------------------------------------

TEST_CASE("C6 T08 - avant toute reconstruction rien n est trouve", "[spatial][spatial_index][C6]") {
  SpatialIndex spatial_index{torus_100(), usual_settings};
  for (const Kind kind : all_kinds) {
    CHECK(run_query(kind, spatial_index, usual_query).empty());
  }
  // Le même index, une fois rempli, répond : l'absence de réponse venait bien du vide.
  const World world{torus_100().size(), Topology::Torus, usual_settings, forty_elements()};
  spatial_index.rebuild(world.elements);
  CHECK(four_answers(spatial_index, usual_query) == four_expected(world, usual_query));
}

TEST_CASE("C6 T08 - element invalide refuse et contenu precedent garde",
          "[spatial][spatial_index][C6]") {
  struct Defect {
    const char* name;
    Element element;
  };
  const Element good{EntityId{900}, {50.0F, 60.0F}, 1.0F, 1U};
  const auto with = [&](auto change) {
    Element element = good;
    change(element);
    return element;
  };
  const std::vector<Defect> common{
      {"identifiant 0", with([](Element& e) { e.id = EntityId{}; })},
      {"x NaN", with([](Element& e) { e.position.x = quiet_nan; })},
      {"y infini", with([](Element& e) { e.position.y = infinity; })},
      {"x negatif", with([](Element& e) { e.position.x = -1.0F; })},
      {"y trop grand", with([](Element& e) { e.position.y = just_above(100.0F); })},
      {"rayon NaN", with([](Element& e) { e.radius = quiet_nan; })},
      {"rayon negatif", with([](Element& e) { e.radius = -1.0F; })},
      {"rayon trop grand", with([](Element& e) { e.radius = just_above(1.0F); })}};

  for (const Space& space : {torus_100(), walls_100()}) {
    std::vector<Defect> defects = common;
    if (space.topology() == Topology::Torus) {
      defects.push_back({"sur le cote en x", with([](Element& e) { e.position.x = 100.0F; })});
      defects.push_back({"sur le cote en y", with([](Element& e) { e.position.y = 100.0F; })});
    }
    const World world{space.size(), space.topology(), usual_settings, forty_elements()};
    SpatialIndex spatial_index = build(world);
    const auto expected_values = four_expected(world, usual_query);
    for (const Defect& defect : defects) {
      // Le défaut est à l'indice 23, au milieu d'une suite par ailleurs valable et différente.
      std::vector<Element> sequence(40, good);
      sequence[23] = defect.element;
      const std::string rejection = rejection_message([&] { spatial_index.rebuild(sequence); });
      INFO(defect.name << " : " << rejection);
      CHECK(quoted_text(rejection, "23"));
      CHECK(four_answers(spatial_index, usual_query) == expected_values);
    }
  }
}

TEST_CASE("C6 T08 - cas limites acceptes", "[spatial][spatial_index][C6]") {
  World world{walls_100().size(), Topology::Walls, usual_settings, forty_elements()};
  SpatialIndex spatial_index = build(world);
  const auto check = [&] {
    CHECK(four_answers(spatial_index, usual_query) == four_expected(world, usual_query));
  };

  // Rayon égal au maximum (celui des quarante éléments), identifiants en double, élément dans le
  // coin des murs, catégories 0.
  world.elements.push_back({EntityId{101}, {47.0F, 50.0F}, 1.0F, 1U});
  world.elements.push_back({EntityId{7}, {100.0F, 100.0F}, 1.0F, 1U});
  world.elements.push_back({EntityId{8}, {45.5F, 50.0F}, 0.0F, 0U});
  spatial_index.rebuild(world.elements);
  check();
  const std::vector<Result> neighbors = run_query(Kind::Disk, spatial_index, usual_query);
  REQUIRE(neighbors.size() == 5);
  CHECK(neighbors[0] == Result{EntityId{101}, 1.5F, 40});
  CHECK(neighbors[1] == Result{EntityId{101}, 4.5F, 0});

  // Une seconde reconstruction remplace la première ; les éléments sont copiés.
  {
    std::vector<Element> source{{EntityId{3}, {50.0F, 50.0F}, 1.0F, 1U}};
    spatial_index.rebuild(source);
    world.elements = source;
    source[0].position = {10.0F, 10.0F};
  }
  check();

  // Suite vide.
  spatial_index.rebuild({});
  world.elements.clear();
  check();
}

// --- C14 : erreurs des requêtes -----------------------------------------------------------------

TEST_CASE("C14 T08 - parametre invalide refuse et sortie intacte",
          "[spatial][spatial_index][C14]") {
  const std::vector<Result> before{{EntityId{42}, 1.0F, 7}, {EntityId{43}, 2.0F, 8}};
  const auto is_rejected = [&](Kind kind, const SpatialIndex& spatial_index, const Query& r) {
    INFO("sorte " << static_cast<int>(kind) << ", " << to_text(r));
    std::vector<Result> output = before;
    switch (kind) {
      case Kind::Disk:
        CHECK_THROWS_AS(spatial_index.disk(r.from, r.radius, r.filter, output),
                        std::invalid_argument);
        break;
      case Kind::KNearest:
        CHECK_THROWS_AS(spatial_index.k_nearest(r.from, r.k, r.filter, output),
                        std::invalid_argument);
        break;
      case Kind::Cone:
        CHECK_THROWS_AS(
            spatial_index.cone(r.from, r.direction, r.half_angle, r.range, r.filter, output),
            std::invalid_argument);
        break;
      case Kind::FirstHit:
        CHECK_THROWS_AS(spatial_index.first_hit(r.from, r.direction, r.range, r.filter),
                        std::invalid_argument);
        break;
    }
    CHECK(output == before);
  };
  const auto with = [](auto change) {
    Query r = usual_query;
    change(r);
    return r;
  };

  for (const Space& space : {torus_100(), walls_100()}) {
    const SpatialIndex empty{space, usual_settings};
    SpatialIndex populated{space, usual_settings};
    populated.rebuild(forty_elements());
    for (const SpatialIndex* spatial_index :
         {static_cast<const SpatialIndex*>(&empty), static_cast<const SpatialIndex*>(&populated)}) {
      for (const float wrong : {quiet_nan, infinity, -infinity}) {
        for (const Kind kind : all_kinds) {
          is_rejected(kind, *spatial_index, with([&](Query& r) { r.from.x = wrong; }));
          is_rejected(kind, *spatial_index, with([&](Query& r) { r.from.y = wrong; }));
        }
        is_rejected(Kind::KNearest, *spatial_index, with([&](Query& r) {
                      r.from.x = wrong;
                      r.k = 0;
                    }));
        is_rejected(Kind::Disk, *spatial_index, with([&](Query& r) { r.radius = wrong; }));
        is_rejected(Kind::Cone, *spatial_index, with([&](Query& r) { r.half_angle = wrong; }));
      }
      is_rejected(Kind::Disk, *spatial_index, with([](Query& r) { r.radius = -1.0F; }));
      is_rejected(Kind::Cone, *spatial_index, with([](Query& r) { r.half_angle = -0.1F; }));
      is_rejected(Kind::Cone, *spatial_index,
                  with([](Query& r) { r.half_angle = just_above(pi); }));
      for (const Kind kind : {Kind::Cone, Kind::FirstHit}) {
        for (const float wrong : {quiet_nan, infinity, -1.0F, just_above(10.0F)}) {
          is_rejected(kind, *spatial_index, with([&](Query& r) { r.range = wrong; }));
        }
        for (const Vec2<float> wrong :
             {Vec2<float>{0.0F, 0.0F}, Vec2<float>{1.0e-30F, 0.0F}, Vec2<float>{1.0e30F, 0.0F},
              Vec2<float>{quiet_nan, 1.0F}, Vec2<float>{1.0F, infinity}}) {
          is_rejected(kind, *spatial_index, with([&](Query& r) { r.direction = wrong; }));
        }
      }
    }
  }
}

// --- C15 : tableau de sortie --------------------------------------------------------------------

TEST_CASE("C15 T08 - sortie remplacee et reemployee sans allocation",
          "[spatial][spatial_index][C15]") {
  const World world{torus_100().size(), Topology::Torus, usual_settings, forty_elements()};
  const SpatialIndex spatial_index = build(world);
  const Result old{EntityId{42}, 1.0F, 7};
  const auto query_into = [&](Kind kind, const Query& r, std::vector<Result>& output) {
    if (kind == Kind::Disk) {
      spatial_index.disk(r.from, r.radius, r.filter, output);
    } else if (kind == Kind::KNearest) {
      spatial_index.k_nearest(r.from, r.k, r.filter, output);
    } else {
      spatial_index.cone(r.from, r.direction, r.half_angle, r.range, r.filter, output);
    }
  };
  for (const Kind kind : {Kind::Disk, Kind::KNearest, Kind::Cone}) {
    INFO("sorte " << static_cast<int>(kind));
    const std::vector<Result> expected = exhaustive(kind, world, usual_query);
    REQUIRE(expected.size() >= 3);

    // Capacité tout juste suffisante, et déjà remplie d'anciens résultats.
    std::vector<Result> output(expected.size(), old);
    output.shrink_to_fit();
    const Result* const address = output.data();
    const std::size_t capacity = output.capacity();
    query_into(kind, usual_query, output);
    CHECK(output == expected);
    CHECK(output.data() == address);
    CHECK(output.capacity() == capacity);

    // Remplacé par rien : aucun élément n'est de la catégorie 2.
    Query without_answer = usual_query;
    without_answer.filter.categories = 2U;
    query_into(kind, without_answer, output);
    CHECK(output.empty());
    CHECK(output.data() == address);
    CHECK(output.capacity() == capacity);

    // Tableau trop petit : agrandi, l'ancien contenu disparaît.
    std::vector<Result> too_small(1, old);
    query_into(kind, usual_query, too_small);
    CHECK(too_small == expected);
  }
}
