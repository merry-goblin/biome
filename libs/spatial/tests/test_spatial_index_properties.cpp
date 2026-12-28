// SPDX-License-Identifier: MIT
// Propriétés des quatre requêtes (tranche T0.8) sur des mondes tirés au hasard dans le domaine de
// la fiche, section 1, « Invariants » : réponse égale à la recherche exhaustive (C7 à C10), ordre
// des éléments sans effet (C11), translation (C12), symétrie (C13). Comparaisons exactes, distances
// comprises. RapidCheck, graine fixe du projet, cent mondes par propriété.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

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
using alife::spatial::Space;
using alife::spatial::SpatialIndex;
using alife::spatial::Topology;

constexpr std::uint32_t max_elements = 300;
constexpr std::uint64_t queries_per_world = 50;

/// C7 à C10 : cent mondes, cinquante requêtes de cette sorte dans chacun.
void check_against_exhaustive(Kind kind) {
  const std::uint64_t seed = draw_seed();
  const DrawnWorld drawn = draw_world(seed, draw_count(max_elements));
  const SpatialIndex spatial_index = build(drawn.world);
  for (std::uint64_t index = 0; index < queries_per_world; ++index) {
    const Query query = draw_query(seed, index, drawn);
    require_equal(run_query(kind, spatial_index, query), exhaustive(kind, drawn.world, query),
                  drawn.world, query);
  }
}

/// Mélange de Fisher-Yates.
template <class T>
void shuffle(std::vector<T>& list, Dice& dice) {
  for (std::size_t i = list.size(); i > 1; --i) {
    std::swap(list[i - 1], list[dice.uniform_int(static_cast<std::uint32_t>(i))]);
  }
}

// --- Mondes de C12 : tout est multiple d'un pas 2^-e --------------------------------------------

/// Tore dont les côtés comptent un nombre entier de pas, au plus 2^23.
struct GridWorld {
  float step{};
  std::uint32_t nx{};
  std::uint32_t ny{};
  DrawnWorld drawn{};
};

Vec2<float> to_meters(const GridWorld& m, std::uint32_t ix, std::uint32_t iy) {
  return {static_cast<float>(ix) * m.step, static_cast<float>(iy) * m.step};
}

/// Point du monde ; une fois sur trois, à exactement un demi-côté de `landmark`, en x, en y ou les
/// deux (côtés pairs).
Vec2<float> draw_grid_point(Dice& dice, const GridWorld& m, Vec2<float> landmark) {
  std::uint32_t ix = dice.uniform_int(m.nx);
  std::uint32_t iy = dice.uniform_int(m.ny);
  if (dice.one_in(3)) {
    const std::uint32_t axes = 1U + dice.uniform_int(3);
    if ((axes & 1U) != 0U) {
      ix = (static_cast<std::uint32_t>(landmark.x / m.step) + m.nx / 2U) % m.nx;
    }
    if ((axes & 2U) != 0U) {
      iy = (static_cast<std::uint32_t>(landmark.y / m.step) + m.ny / 2U) % m.ny;
    }
  }
  return to_meters(m, ix, iy);
}

GridWorld draw_grid_world(std::uint64_t seed, std::uint32_t count) {
  Dice dice = make_dice(seed, world_family, 0);
  GridWorld m;
  const std::uint32_t exponent = 2U + dice.uniform_int(20);  // pas de 1/4 m à 2^-21 m
  m.step = 1.0F / static_cast<float>(1U << exponent);
  const std::uint32_t min_n = 4U << exponent;  // côté de 4 m
  const std::uint32_t max_n = std::min(260U << std::min(exponent, 20U), 1U << 23U);
  const auto draw_side = [&] {
    const std::uint32_t n = dice.one_in(4) ? max_n : min_n + dice.uniform_int(max_n - min_n + 1U);
    return n - n % 2U;
  };
  m.nx = draw_side();
  m.ny = dice.one_in(2) ? m.nx : draw_side();

  auto& world = m.drawn.world;
  world.sides = to_meters(m, m.nx, m.ny);
  world.shape = Topology::Torus;
  const float smaller = std::min(world.sides.x, world.sides.y);
  world.settings.max_radius = dice.between(0.0F, smaller / 5.0F);
  world.settings.max_range =
      (smaller / 2.0F - world.settings.max_radius) * dice.between(0.0F, 0.9999F);
  world.settings.cell_size = dice.between(smaller / 40.0F, 2.0F * smaller);
  Vec2<float> previous{};
  for (std::uint32_t index = 0; index < count; ++index) {
    Dice dice_for_index = make_dice(seed, test_family, index);
    Element element = draw_element(seed, index, m.drawn);
    element.position = draw_grid_point(dice_for_index, m, previous);
    previous = element.position;
    world.elements.push_back(element);
  }
  return m;
}

}  // namespace

// --- C7 à C10 : égal à l'exhaustif --------------------------------------------------------------

TEST_CASE("C7 T08 - disque egale la recherche exhaustive", "[spatial][spatial_index][C7]") {
  rc::prop("C7 disk", [] { check_against_exhaustive(Kind::Disk); });
}

TEST_CASE("C8 T08 - k plus proches egale la recherche exhaustive", "[spatial][spatial_index][C8]") {
  rc::prop("C8 k_nearest", [] { check_against_exhaustive(Kind::KNearest); });
}

TEST_CASE("C9 T08 - cone egale la recherche exhaustive", "[spatial][spatial_index][C9]") {
  rc::prop("C9 cone", [] { check_against_exhaustive(Kind::Cone); });
}

TEST_CASE("C10 T08 - regard egale la recherche exhaustive", "[spatial][spatial_index][C10]") {
  rc::prop("C10 first_hit", [] { check_against_exhaustive(Kind::FirstHit); });
}

// --- C11 : ordre des éléments -------------------------------------------------------------------

TEST_CASE("C11 T08 - ordre des elements sans effet", "[spatial][spatial_index][C11]") {
  rc::prop("C11 autre ordre, memes reponses, indice du bon element", [] {
    const std::uint64_t seed = draw_seed();
    DrawnWorld drawn = draw_world(seed, draw_count(max_elements));
    Dice dice = make_dice(seed, test_family, 0);

    // Identifiants tous différents, sans lien avec le rang.
    std::vector<std::uint32_t> indices(drawn.world.elements.size());
    for (std::uint32_t i = 0; i < indices.size(); ++i) {
      indices[i] = i;
    }
    shuffle(indices, dice);
    for (std::size_t i = 0; i < indices.size(); ++i) {
      drawn.world.elements[i].id = EntityId{indices[i] + 1U};
    }

    // Même monde, dans un autre ordre : l'élément de rang i y est celui de rang indices[i].
    shuffle(indices, dice);
    World other = drawn.world;
    for (std::size_t i = 0; i < indices.size(); ++i) {
      other.elements[i] = drawn.world.elements[indices[i]];
    }
    const SpatialIndex spatial_index = build(other);
    for (std::uint64_t index = 0; index < 8; ++index) {
      const Query query = draw_query(seed, index, drawn);
      for (const Kind kind : all_kinds) {
        std::vector<Result> actual = run_query(kind, spatial_index, query);
        for (Result& result : actual) {
          RC_ASSERT(result.index < indices.size());
          result.index = indices[result.index];
        }
        require_equal(actual, exhaustive(kind, drawn.world, query), drawn.world, query);
      }
    }
  });
}

// --- C12 : translation --------------------------------------------------------------------------

TEST_CASE("C12 T08 - translation sans effet sur un tore", "[spatial][spatial_index][C12]") {
  rc::prop("C12 positions multiples d un pas, tout le monde translate", [] {
    const std::uint64_t seed = draw_seed();
    const GridWorld m = draw_grid_world(seed, draw_count(100));
    const World& world = m.drawn.world;
    const Space space{world.sides, world.shape};
    Dice dice = make_dice(seed, test_family, max_elements);

    // Translation de moins d'un côté, dans un sens ou dans l'autre.
    Vec2<float> t = to_meters(m, dice.uniform_int(m.nx), dice.uniform_int(m.ny));
    if (dice.one_in(2)) {
      t = -t;
    }
    World translated = world;
    for (Element& element : translated.elements) {
      element.position = space.wrap(element.position + t);
    }
    const SpatialIndex before = build(world);
    const SpatialIndex after = build(translated);

    for (std::uint64_t index = 0; index < 8; ++index) {
      Query query = draw_query(seed, index, m.drawn);
      const Vec2<float> landmark =
          world.elements.empty()
              ? Vec2<float>{}
              : world.elements[dice.uniform_int(static_cast<std::uint32_t>(world.elements.size()))]
                    .position;
      query.from = dice.one_in(4) ? landmark : draw_grid_point(dice, m, landmark);
      Query translated_query = query;
      translated_query.from = query.from + t;  // replié par l'index

      const Vec2<float> displacement = space.displacement(query.from, landmark);
      const Vec2<float> translated_displacement =
          space.displacement(space.wrap(translated_query.from), space.wrap(landmark + t));
      RC_LOG() << "translation " << to_text(t) << ", ecart " << to_text(displacement)
               << ", translate " << to_text(translated_displacement) << '\n';
      RC_ASSERT(same_bits(displacement,
                          displacement_formula(query.from, landmark, world.sides, world.shape)));
      RC_ASSERT(same_bits(translated_displacement, displacement));
      for (const Kind kind : all_kinds) {
        const std::vector<Result> expected = exhaustive(kind, world, query);
        require_equal(run_query(kind, before, query), expected, world, query);
        require_equal(run_query(kind, after, translated_query), expected, translated,
                      translated_query);
      }
    }
  });
}

// --- C13 : symétrie -----------------------------------------------------------------------------

TEST_CASE("C13 T08 - disque symetrique entre deux elements", "[spatial][spatial_index][C13]") {
  rc::prop("C13 si i trouve j alors j trouve i a la meme distance", [] {
    const std::uint64_t seed = draw_seed();
    DrawnWorld drawn = draw_world(seed, draw_count(80));
    std::vector<Element>& elements = drawn.world.elements;
    for (Element& element : elements) {
      element.categories = 1U;
    }
    const SpatialIndex spatial_index = build(drawn.world);
    const float radius = draw_query(seed, 0, drawn).radius;

    // distances[i * n + j] : distance de j vue de i ; -1 si i ne trouve pas j.
    const std::size_t n = elements.size();
    std::vector<float> distances(n * n, -1.0F);
    std::vector<Result> neighbors;
    for (std::size_t i = 0; i < n; ++i) {
      spatial_index.disk(elements[i].position, radius, Filter{}, neighbors);
      for (const Result& neighbor : neighbors) {
        RC_ASSERT(neighbor.index < n);
        distances[i * n + neighbor.index] = neighbor.distance;
      }
    }
    RC_LOG() << to_text(drawn.world) << "rayon " << to_text(radius) << '\n';
    for (std::size_t i = 0; i < n; ++i) {
      // Chacun se trouve lui-même : le contrôle qui suit porte donc sur de vraies réponses.
      RC_ASSERT(distances[i * n + i] == 0.0F);
      for (std::size_t j = 0; j < i; ++j) {
        RC_ASSERT(distances[i * n + j] == distances[j * n + i]);
      }
    }
  });
}
