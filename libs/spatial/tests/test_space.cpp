// SPDX-License-Identifier: MIT
// Espace et Topologie (tranche T0.8), critères C1 à C4 : côtés et refus, point dans le monde,
// repli, plus court chemin. Valeurs : tables E et R de la fiche, section 1. Formules : contrats de
// l'en-tête, recopiés dans outils_spatial.hpp et comparés bit à bit.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "spatial_helpers.hpp"

namespace {

using namespace alife::spatial::tests;
using alife::core::Vec2;
using alife::spatial::Space;
using alife::spatial::Topology;

constexpr std::array<Topology, 2> both_topologies{Topology::Torus, Topology::Walls};

const char* name(Topology shape) {
  return shape == Topology::Torus ? "tore" : "murs";
}

/// Côté de 4 à 260 m, bornes comprises.
float draw_side() {
  return static_cast<float>(*rc::gen::resize(100, rc::gen::inRange(4000, 260001))) / 1000.0F;
}

/// Nombre fini de toute grandeur, de 1e-12 à 1e30 en valeur absolue, ou multiple du côté.
float draw_coordinate(float side) {
  const int choice = *rc::gen::resize(100, rc::gen::inRange(0, 8));
  const int mantissa = *rc::gen::resize(100, rc::gen::inRange(-9999, 10000));
  if (choice == 0) {
    return side * static_cast<float>(mantissa % 5);
  }
  const int exponent = *rc::gen::resize(100, rc::gen::inRange(-12, choice < 6 ? 1 : 27));
  return static_cast<float>(mantissa) * std::pow(10.0F, static_cast<float>(exponent));
}

/// Coordonnée dans [0, côté], ou [0, côté) en tore ; souvent près des bords et du milieu.
float draw_inside(float side, Topology shape) {
  const int choice = *rc::gen::resize(100, rc::gen::inRange(0, 12));
  const int fraction = *rc::gen::resize(100, rc::gen::inRange(0, 1000001));
  const std::array<float, 5> edges{0.0F, just_below(side), side / 2.0F, just_below(side / 2.0F),
                                   shape == Topology::Walls ? side : 0.0F};
  if (choice < 5) {
    return edges[static_cast<std::size_t>(choice)];
  }
  return std::min(just_below(side), side * (static_cast<float>(fraction) / 1.0e6F));
}

}  // namespace

// --- C1 : construction --------------------------------------------------------------------------

TEST_CASE("C1 T08 - cotes et topologie rendus tels quels", "[spatial][espace][C1]") {
  for (const Topology shape : both_topologies) {
    const Space space{{250.0F, 0.1F}, shape};
    INFO(name(shape));
    CHECK(space.size() == Vec2<float>{250.0F, 0.1F});
    CHECK(space.topology() == shape);
  }
}

TEST_CASE("C1 T08 - cote invalide refuse sur chaque axe", "[spatial][espace][C1]") {
  for (const Topology shape : both_topologies) {
    for (const float side : {quiet_nan, infinity, -infinity, 0.0F, -0.0F, -10.0F}) {
      INFO(name(shape) << ", cote " << side);
      CHECK_THROWS_AS((Space{{side, 10.0F}, shape}), std::invalid_argument);
      CHECK_THROWS_AS((Space{{10.0F, side}, shape}), std::invalid_argument);
    }
  }
}

// --- C2 : point dans le monde -------------------------------------------------------------------

TEST_CASE("C2 T08 - point dans le monde ou dehors", "[spatial][espace][C2]") {
  constexpr float lx = 250.0F;
  constexpr float ly = 40.0F;
  const Space torus{{lx, ly}, Topology::Torus};
  const Space walls{{lx, ly}, Topology::Walls};

  for (const Space& space : {torus, walls}) {
    INFO(name(space.topology()));
    CHECK(space.contains({0.0F, 0.0F}));
    CHECK(space.contains({12.5F, 39.0F}));
    CHECK(space.contains({just_below(lx), just_below(ly)}));
    for (const float outside : {just_below(0.0F), -1.0F, 251.0F, quiet_nan, infinity, -infinity}) {
      INFO("coordonnee " << outside);
      CHECK_FALSE(space.contains({outside, 1.0F}));
      CHECK_FALSE(space.contains({1.0F, outside}));
      CHECK_FALSE(space.contains({outside, outside}));
    }
    CHECK_FALSE(space.contains({just_above(lx), 1.0F}));
    CHECK_FALSE(space.contains({1.0F, just_above(ly)}));
  }

  // Le côté lui-même : dehors en tore (c'est 0), dedans avec des murs (c'est le mur).
  CHECK_FALSE(torus.contains({lx, 1.0F}));
  CHECK_FALSE(torus.contains({1.0F, ly}));
  CHECK(walls.contains({lx, 1.0F}));
  CHECK(walls.contains({1.0F, ly}));
  CHECK(walls.contains({lx, ly}));
}

// --- C3 : replier -------------------------------------------------------------------------------

TEST_CASE("C3 T08 - replier table R", "[spatial][espace][C3]") {
  struct Row {
    float x;
    float expected;
  };
  constexpr std::array<Row, 12> table{{{-1.0e-9F, 0.0F},
                                         {-0.0F, 0.0F},
                                         {250.0F, 0.0F},
                                         {-250.0F, 0.0F},
                                         {0x1.f3fffep+7F, 0x1.f3fffep+7F},
                                         {-0.25F, 249.75F},
                                         {-7.6e-6F, 0.0F},
                                         {-7.7e-6F, 0x1.f3fffep+7F},
                                         {1.0e6F, 0.0F},
                                         {1.0e30F, 40.0F},
                                         {-1.0e30F, 210.0F},
                                         {12.5F, 12.5F}}};
  const Space torus_x{{250.0F, 40.0F}, Topology::Torus};
  const Space torus_y{{40.0F, 250.0F}, Topology::Torus};
  const Space walls{{250.0F, 40.0F}, Topology::Walls};
  for (const auto& [x, expected] : table) {
    INFO("x = " << to_text(x) << ", attendu " << to_text(expected));
    const Vec2<float> on_x = torus_x.wrap({x, 3.0F});
    const Vec2<float> on_y = torus_y.wrap({3.0F, x});
    CAPTURE(on_x, on_y);
    CHECK(same_bits(on_x, {expected, 3.0F}));
    CHECK(same_bits(on_y, {3.0F, expected}));
    CHECK(same_bits(walls.wrap({x, x}), {x, x}));
  }
}

TEST_CASE("C3 T08 - replier refuse une coordonnee non finie", "[spatial][espace][C3]") {
  for (const Topology shape : both_topologies) {
    const Space space{{250.0F, 40.0F}, shape};
    for (const float x : {quiet_nan, infinity, -infinity}) {
      INFO(name(shape) << ", coordonnee " << x);
      CHECK_THROWS_AS(space.wrap({x, 1.0F}), std::invalid_argument);
      CHECK_THROWS_AS(space.wrap({1.0F, x}), std::invalid_argument);
    }
  }
}

TEST_CASE("C3 T08 - replier en tore egale sa formule", "[spatial][espace][C3]") {
  rc::prop("C3 dans le monde, egal a la formule, sans effet la seconde fois", [] {
    const Vec2<float> sides{draw_side(), draw_side()};
    const Space space{sides, Topology::Torus};
    const Vec2<float> point{draw_coordinate(sides.x), draw_coordinate(sides.y)};
    const Vec2<float> inside{draw_inside(sides.x, Topology::Torus),
                             draw_inside(sides.y, Topology::Torus)};
    const Vec2<float> wrapped = space.wrap(point);
    RC_LOG() << "cotes " << to_text(sides) << ", point " << to_text(point) << ", replie "
             << to_text(wrapped) << ", point du monde " << to_text(inside) << '\n';
    RC_ASSERT(wrapped.x >= 0.0F && wrapped.x < sides.x);
    RC_ASSERT(wrapped.y >= 0.0F && wrapped.y < sides.y);
    RC_ASSERT(same_bits(wrapped, wrap_formula(point, sides, Topology::Torus)));
    RC_ASSERT(same_bits(space.wrap(wrapped), wrapped));
    RC_ASSERT(same_bits(space.wrap(inside), inside));
  });
}

// --- C4 : plus court chemin ---------------------------------------------------------------------

TEST_CASE("C4 T08 - ecart table R", "[spatial][espace][C4]") {
  struct Row {
    Vec2<float> from;
    Vec2<float> to;
    Vec2<float> forward;
    Vec2<float> backward;
  };
  constexpr std::array<Row, 4> table{{
      {{10.0F, 10.0F}, {90.0F, 35.0F}, {-20.0F, -15.0F}, {20.0F, 15.0F}},
      {{0.0F, 0.0F}, {50.0F, 20.0F}, {-50.0F, -20.0F}, {-50.0F, -20.0F}},
      {{25.0F, 5.0F}, {75.0F, 25.0F}, {-50.0F, -20.0F}, {-50.0F, -20.0F}},
      {{0.0F, 0.0F}, {49.75F, 20.25F}, {49.75F, -19.75F}, {-49.75F, 19.75F}},
  }};
  const Space torus{{100.0F, 40.0F}, Topology::Torus};
  const Space walls{{100.0F, 40.0F}, Topology::Walls};
  for (const Row& row : table) {
    INFO(to_text(row.from) << " vers " << to_text(row.to));
    CHECK(torus.displacement(row.from, row.to) == row.forward);
    CHECK(torus.displacement(row.to, row.from) == row.backward);
    CHECK(walls.displacement(row.from, row.to) == row.to - row.from);
  }
}

TEST_CASE("C4 T08 - ecart egale sa formule", "[spatial][espace][C4]") {
  rc::prop("C4 formule, bornes, meme distance dans les deux sens", [] {
    const Topology shape = *rc::gen::element(Topology::Torus, Topology::Walls);
    const Vec2<float> sides{draw_side(), draw_side()};
    const Vec2<float> a{draw_inside(sides.x, shape), draw_inside(sides.y, shape)};
    const Vec2<float> b{draw_inside(sides.x, shape), draw_inside(sides.y, shape)};
    const Space space{sides, shape};
    const Vec2<float> forward = space.displacement(a, b);
    const Vec2<float> backward = space.displacement(b, a);
    RC_LOG() << name(shape) << ", cotes " << to_text(sides) << ", de " << to_text(a) << " a " << to_text(b)
             << " : " << to_text(forward) << ", retour " << to_text(backward) << '\n';
    RC_ASSERT(same_bits(forward, displacement_formula(a, b, sides, shape)));
    RC_ASSERT(same_bits(alife::core::norm(forward), alife::core::norm(backward)));
    if (shape == Topology::Torus) {
      RC_ASSERT(forward.x >= -sides.x / 2.0F && forward.x < sides.x / 2.0F);
      RC_ASSERT(forward.y >= -sides.y / 2.0F && forward.y < sides.y / 2.0F);
    }
  });
}
