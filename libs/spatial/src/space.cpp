// SPDX-License-Identifier: MIT
#include "alife/spatial/space.hpp"

#include <cmath>
#include <stdexcept>

// Contrat : alife/spatial/espace.hpp, et fiche T0.8, section 1. Les formules y sont fixées, ordre
// des opérations compris : les tests les comparent bit à bit.

namespace alife::spatial {

namespace {

bool is_valid_side(float side) {
  return std::isfinite(side) && side > 0.0F;
}

float wrap_on_axis(float x, float side) {
  float r = std::fmod(x, side);
  if (r < 0.0F) {
    r = r + side;
  }
  if (r >= side) {  // reste minuscule et négatif : r + cote s'est arrondi au côté lui-même
    r = 0.0F;
  }
  return r + 0.0F;  // -0 devient +0
}

// Image minimale : fiche de référence « Recherche de voisins dans le plan et tore », section 1.
float displacement_on_axis(float from, float to, float side) {
  const float d = to - from;
  if (d >= side / 2.0F) {
    return d - side;
  }
  if (d < -side / 2.0F) {
    return d + side;
  }
  return d;
}

}  // namespace

Space::Space(core::Vec2<float> sides, Topology shape) : size_{sides}, topology_{shape} {
  if (!is_valid_side(sides.x) || !is_valid_side(sides.y)) {
    throw std::invalid_argument(
        "alife::spatial, espace : chaque côté du monde doit être fini et strictement positif");
  }
}

core::Vec2<float> Space::size() const noexcept {
  return size_;
}

Topology Space::topology() const noexcept {
  return topology_;
}

bool Space::contains(core::Vec2<float> point) const noexcept {
  if (!(point.x >= 0.0F && point.y >= 0.0F)) {
    return false;
  }
  if (topology_ == Topology::Torus) {
    return point.x < size_.x && point.y < size_.y;
  }
  return point.x <= size_.x && point.y <= size_.y;
}

core::Vec2<float> Space::wrap(core::Vec2<float> point) const {
  if (!std::isfinite(point.x) || !std::isfinite(point.y)) {
    throw std::invalid_argument("alife::spatial, espace : coordonnée infinie ou indéfinie");
  }
  if (topology_ == Topology::Walls) {
    return point;
  }
  return {wrap_on_axis(point.x, size_.x), wrap_on_axis(point.y, size_.y)};
}

core::Vec2<float> Space::displacement(core::Vec2<float> from,
                                core::Vec2<float> to) const noexcept {
  if (topology_ == Topology::Walls) {
    return to - from;
  }
  return {displacement_on_axis(from.x, to.x, size_.x),
          displacement_on_axis(from.y, to.y, size_.y)};
}

}  // namespace alife::spatial
