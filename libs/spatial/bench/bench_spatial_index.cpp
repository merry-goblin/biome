// SPDX-License-Identifier: MIT
// Coût de l'index spatial (tranche T0.8, interface B, C17), en nombre d'instructions. Monde commun
// aux trois cas : profil « grand », tore de 250 m, 50 000 éléments de rayon 0,25 m. Nombre fixe
// d'itérations, aucune horloge, préparation hors de la zone mesurée ; après la zone, les réponses
// sont comparées à une recherche exhaustive.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/random.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/spatial/spatial_index.hpp"
#include "measured_region.hpp"

namespace {

using alife::core::EntityId;
using alife::core::Random;
using alife::core::RandomStream;
using alife::core::StepNumber;
using alife::core::Usage;
using alife::core::Vec2;
using alife::spatial::Element;
using alife::spatial::Filter;
using alife::spatial::Result;
using alife::spatial::Space;
using alife::spatial::SpatialIndex;
using alife::spatial::Topology;

constexpr std::uint64_t seed = 20261209;
constexpr float side = 250.0F;
constexpr float element_radius = 0.25F;
constexpr std::uint64_t element_count = 50000;

std::vector<Element> fifty_thousand_elements() {
  RandomStream stream = Random{seed}.world_stream(Usage::Test, StepNumber{0});
  std::vector<Element> elements;
  elements.reserve(static_cast<std::size_t>(element_count));
  for (std::uint64_t id = 1; id <= element_count; ++id) {
    const float x = side * stream.uniformf();
    const float y = side * stream.uniformf();
    elements.push_back({EntityId{id}, {x, y}, element_radius, 1U});
  }
  return elements;
}

SpatialIndex empty_index() {
  return SpatialIndex{Space{{side, side}, Topology::Torus},
                      {.max_range = 20.0F, .max_radius = element_radius, .cell_size = 2.5F}};
}

/// Écart sur un axe du tore : contrat de Space::displacement.
float displacement_formula(float from, float to) {
  const float d = to - from;
  if (d >= side / 2.0F) {
    return d - side;
  }
  return d < -side / 2.0F ? d + side : d;
}

Vec2<float> displacement_formula(Vec2<float> from, Vec2<float> to) {
  return {displacement_formula(from.x, to.x), displacement_formula(from.y, to.y)};
}

/// Nombre d'éléments à `radius` ou moins du point, en les examinant tous.
std::size_t count_in_disk(const std::vector<Element>& elements, Vec2<float> center, float radius) {
  return static_cast<std::size_t>(
      std::count_if(elements.begin(), elements.end(), [&](const Element& element) {
        return alife::core::norm(displacement_formula(center, element.position)) <= radius;
      }));
}

/// Distance du premier disque touché par ce regard, en les examinant tous : contrat de
/// SpatialIndex::first_hit.
std::optional<float> find_hit(const std::vector<Element>& elements, const Element& eye,
                              Vec2<float> direction, float range) {
  const Vec2<float> u = alife::core::normalized(direction);
  std::optional<float> nearest;
  for (const Element& element : elements) {
    const Vec2<float> e = displacement_formula(eye.position, element.position);
    const float b = alife::core::dot(e, u);
    const float h = alife::core::cross(u, e);
    const float r = element.radius;
    if (element.id != eye.id && alife::core::norm(e) > r && b > 0.0F && std::abs(h) <= r) {
      const float t = std::max(0.0F, b - std::sqrt(r * r - h * h));
      if (t <= range && (!nearest || t < *nearest)) {
        nearest = t;
      }
    }
  }
  return nearest;
}

}  // namespace

TEST_CASE("1000 disques de 5 m", "[spatial][spatial_index][C17]") {
  constexpr std::size_t disk_count = 1000;
  const std::vector<Element> elements = fifty_thousand_elements();
  SpatialIndex spatial_index = empty_index();
  spatial_index.rebuild(elements);
  std::vector<Result> neighbors;
  neighbors.reserve(1000);
  std::size_t found_count = 0;

  CACHEGRIND_START_INSTRUMENTATION;
  for (std::size_t i = 0; i < disk_count; ++i) {
    spatial_index.disk(elements[i].position, 5.0F, Filter{}, neighbors);
    found_count += neighbors.size();
  }
  CACHEGRIND_STOP_INSTRUMENTATION;

  std::size_t expected_values = 0;
  for (std::size_t i = 0; i < disk_count; ++i) {
    expected_values += count_in_disk(elements, elements[i].position, 5.0F);
  }
  CHECK(found_count == expected_values);
}

TEST_CASE("10 reconstructions", "[spatial][spatial_index][C17]") {
  const std::vector<Element> elements = fifty_thousand_elements();
  SpatialIndex spatial_index = empty_index();

  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < 10; ++i) {
    spatial_index.rebuild(elements);
  }
  CACHEGRIND_STOP_INSTRUMENTATION;

  std::vector<Result> neighbors;
  for (const Vec2<float> center : {Vec2<float>{0.0F, 0.0F}, Vec2<float>{125.0F, 60.0F}}) {
    spatial_index.disk(center, 20.0F, Filter{}, neighbors);
    CHECK(neighbors.size() == count_in_disk(elements, center, 20.0F));
  }
}

TEST_CASE("10000 rayons de 20 m", "[spatial][spatial_index][C17]") {
  constexpr std::size_t ray_count = 10000;
  constexpr std::size_t sample_size = 500;  // la recherche exhaustive est trop longue pour tous
  const std::vector<Element> elements = fifty_thousand_elements();
  SpatialIndex spatial_index = empty_index();
  spatial_index.rebuild(elements);
  RandomStream stream = Random{seed}.world_stream(Usage::Test, StepNumber{1});
  std::vector<Vec2<float>> directions;
  directions.reserve(ray_count);
  while (directions.size() < ray_count) {
    const float x = 2.0F * stream.uniformf() - 1.0F;
    const float y = 2.0F * stream.uniformf() - 1.0F;
    directions.push_back({x, y});
  }
  std::vector<std::optional<Result>> hits(ray_count);

  CACHEGRIND_START_INSTRUMENTATION;
  for (std::size_t i = 0; i < ray_count; ++i) {
    hits[i] = spatial_index.first_hit(elements[i].position, directions[i], 20.0F,
                                      {.excluded = elements[i].id});
  }
  CACHEGRIND_STOP_INSTRUMENTATION;

  std::size_t differences = 0;
  std::size_t hit_count = 0;
  for (std::size_t i = 0; i < sample_size; ++i) {
    const auto expected = find_hit(elements, elements[i], directions[i], 20.0F);
    const auto actual = hits[i] ? std::optional<float>{hits[i]->distance} : std::optional<float>{};
    differences += actual == expected ? 0U : 1U;
    hit_count += expected ? 1U : 0U;
  }
  CHECK(differences == 0);
  CHECK(hit_count > 0);
}
