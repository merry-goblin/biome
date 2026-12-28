// SPDX-License-Identifier: MIT
// Vecteurs (tranche T0.4, interface V) : valeurs exactes (C1), rotation et convention d'axes (C2),
// vecteur nul (C3), constantes de compilation (C15). Propriétés C4 à C9 :
// test_vecteur_proprietes.cpp.

#include <cmath>
#include <limits>
#include <numbers>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/vector.hpp"
#include "test_helpers.hpp"

namespace {

using alife::core::Vec2;
using alife::core::Vec3;
using alife::core::tests::epsilon;
using alife::core::tests::hide_from_compiler;

/// Chaque composante de `obtenu` est à `tolerance` près de celle de `attendu`.
template <class T>
void check_close(Vec2<T> actual, Vec2<T> expected, T tolerance) {
  INFO("obtenu " << alife::core::tests::to_text(actual) << ", attendu "
                 << alife::core::tests::to_text(expected));
  CHECK(std::abs(actual.x - expected.x) <= tolerance);
  CHECK(std::abs(actual.y - expected.y) <= tolerance);
}

template <class T>
void check_close(Vec3<T> actual, Vec3<T> expected, T tolerance) {
  INFO("obtenu " << alife::core::tests::to_text(actual) << ", attendu "
                 << alife::core::tests::to_text(expected));
  CHECK(std::abs(actual.x - expected.x) <= tolerance);
  CHECK(std::abs(actual.y - expected.y) <= tolerance);
  CHECK(actual.z == expected.z);  // z inchangé exactement
}

}  // namespace

// --- C1 : valeurs exactes -----------------------------------------------------------------------

// Passe dès la porte : ne dépend que des déclarations (initialiseurs des membres).
TEMPLATE_TEST_CASE("C1 vecteurs - vecteur par defaut nul", "[core][vecteur][C1]", float, double) {
  using T = TestType;
  const Vec2<T> v2;
  const Vec3<T> v3;
  CHECK(v2.x == T{0});
  CHECK(v2.y == T{0});
  CHECK(v3.x == T{0});
  CHECK(v3.y == T{0});
  CHECK(v3.z == T{0});
  CHECK(Vec2<T>{} == Vec2<T>{0, 0});
  CHECK(Vec3<T>{} == Vec3<T>{0, 0, 0});
}

TEMPLATE_TEST_CASE("C1 vecteurs - valeurs exactes des operations", "[core][vecteur][C1]", float,
                   double) {
  using T = TestType;

  SECTION("C1 Vec2 : somme, différence, opposé, produit et division par un nombre") {
    const Vec2<T> a{1, 2};
    const Vec2<T> b{3, 5};
    CHECK(a + b == Vec2<T>{4, 7});
    CHECK(b - a == Vec2<T>{2, 3});
    CHECK(-Vec2<T>{1, -2} == Vec2<T>{-1, 2});
    CHECK(a * T{2} == Vec2<T>{2, 4});
    CHECK(T{2} * a == Vec2<T>{2, 4});
    CHECK(Vec2<T>{3, 6} / T{3} == Vec2<T>{1, 2});
    // Une division par composante (table F), pas une multiplication par 1 / s.
    CHECK(Vec2<T>{3, 7} / T{10} == Vec2<T>{T{3} / T{10}, T{7} / T{10}});
  }

  SECTION("C1 Vec3 : somme, différence, opposé, produit et division par un nombre") {
    const Vec3<T> a{1, 2, 3};
    const Vec3<T> b{4, 6, 3};
    CHECK(a + b == Vec3<T>{5, 8, 6});
    CHECK(b - a == Vec3<T>{3, 4, 0});
    CHECK(-Vec3<T>{1, -2, 3} == Vec3<T>{-1, 2, -3});
    CHECK(a * T{2} == Vec3<T>{2, 4, 6});
    CHECK(T{2} * a == Vec3<T>{2, 4, 6});
    CHECK(Vec3<T>{3, 6, 9} / T{3} == Vec3<T>{1, 2, 3});
    CHECK(Vec3<T>{3, 7, 9} / T{10} == Vec3<T>{T{3} / T{10}, T{7} / T{10}, T{9} / T{10}});
  }

  SECTION("C1 Vec2 : opérations composées") {
    Vec2<T> v{1, 2};
    const Vec2<T>& r1 = (v += Vec2<T>{3, 5});
    CHECK(&r1 == &v);
    CHECK(v == Vec2<T>{4, 7});
    const Vec2<T>& r2 = (v -= Vec2<T>{1, 1});
    CHECK(&r2 == &v);
    CHECK(v == Vec2<T>{3, 6});
    const Vec2<T>& r3 = (v *= T{2});
    CHECK(&r3 == &v);
    CHECK(v == Vec2<T>{6, 12});
    const Vec2<T>& r4 = (v /= T{3});
    CHECK(&r4 == &v);
    CHECK(v == Vec2<T>{2, 4});
  }

  SECTION("C1 Vec3 : opérations composées") {
    Vec3<T> v{1, 2, 3};
    const Vec3<T>& r1 = (v += Vec3<T>{3, 5, 7});
    CHECK(&r1 == &v);
    CHECK(v == Vec3<T>{4, 7, 10});
    const Vec3<T>& r2 = (v -= Vec3<T>{1, 1, 1});
    CHECK(&r2 == &v);
    CHECK(v == Vec3<T>{3, 6, 9});
    const Vec3<T>& r3 = (v *= T{2});
    CHECK(&r3 == &v);
    CHECK(v == Vec3<T>{6, 12, 18});
    const Vec3<T>& r4 = (v /= T{3});
    CHECK(&r4 == &v);
    CHECK(v == Vec3<T>{2, 4, 6});
  }

  SECTION("C1 produit scalaire") {
    CHECK(dot(Vec3<T>{1, 2, 3}, Vec3<T>{4, 5, 6}) == T{32});
    CHECK(dot(Vec2<T>{1, 2}, Vec2<T>{3, 4}) == T{11});
  }

  SECTION("C1 produit vectoriel : repère direct") {
    const Vec3<T> x{1, 0, 0};
    const Vec3<T> y{0, 1, 0};
    const Vec3<T> z{0, 0, 1};
    CHECK(cross(x, y) == z);
    CHECK(cross(y, z) == x);
    CHECK(cross(z, x) == y);
    CHECK(cross(Vec2<T>{1, 0}, Vec2<T>{0, 1}) == T{1});
    // Valeurs quelconques, exactes : formule de la table F.
    CHECK(cross(Vec3<T>{1, 2, 3}, Vec3<T>{4, 5, 6}) == Vec3<T>{-3, 6, -3});
    CHECK(cross(Vec2<T>{1, 2}, Vec2<T>{3, 4}) == T{-2});
  }

  SECTION("C1 norme et norme au carré") {
    CHECK(norm(Vec3<T>{3, 4, 0}) == T{5});
    CHECK(squared_norm(Vec3<T>{3, 4, 0}) == T{25});
    CHECK(norm(Vec2<T>{3, 4}) == T{5});
    CHECK(squared_norm(Vec2<T>{3, 4}) == T{25});
  }

  SECTION("C1 distance et distance au carré") {
    CHECK(distance(Vec3<T>{1, 2, 3}, Vec3<T>{4, 6, 3}) == T{5});
    CHECK(squared_distance(Vec3<T>{1, 2, 3}, Vec3<T>{4, 6, 3}) == T{25});
    CHECK(distance(Vec2<T>{1, 2}, Vec2<T>{4, 6}) == T{5});
    CHECK(squared_distance(Vec2<T>{1, 2}, Vec2<T>{4, 6}) == T{25});
  }

  SECTION("C1 normalisation") {
    CHECK(normalized(Vec3<T>{3, 4, 0}) == Vec3<T>{T{3} / T{5}, T{4} / T{5}, T{0}});
    CHECK(normalized(Vec3<T>{0, 0, 2}) == Vec3<T>{0, 0, 1});
    CHECK(normalized(Vec2<T>{3, 4}) == Vec2<T>{T{3} / T{5}, T{4} / T{5}});
    CHECK(normalized(Vec2<T>{0, -2}) == Vec2<T>{0, -1});
  }

  SECTION("C1 passage du plan à l'espace et retour") {
    CHECK(to_3d(Vec2<T>{1, 2}) == Vec3<T>{1, 2, 0});
    CHECK(to_3d(Vec2<T>{1, 2}, T{3}) == Vec3<T>{1, 2, 3});
    CHECK(horizontal(Vec3<T>{1, 2, 3}) == Vec2<T>{1, 2});
  }
}

// --- C2 : rotation et convention d'axes ---------------------------------------------------------

TEMPLATE_TEST_CASE("C2 rotation - angle nul : identite exacte", "[core][vecteur][C2]", float,
                   double) {
  using T = TestType;
  // Angle inconnu du compilateur (note sur C2) : sin et cos sont calculés à l'exécution.
  const T zero = hide_from_compiler(T{0});

  SECTION("C2 vecteurs choisis, composantes nulles de signe quelconque") {
    const Vec2<T> vectors2[] = {{1, 2}, {-3, 5}, {0, -7}, {-T{0}, -2}, {5, -T{0}}, {0, 0}};
    for (const Vec2<T>& v : vectors2) {
      CHECK(rotation_z(v, zero) == v);
    }
    const Vec3<T> vectors3[] = {{1, 2, 3}, {-3, 5, -1}, {0, -7, 2}, {-T{0}, -2, 0}, {5, -T{0}, 4}};
    for (const Vec3<T>& v : vectors3) {
      CHECK(rotation_z(v, zero) == v);
    }
  }

  SECTION("C2 vecteurs générés dans le domaine D") {
    rc::prop("C2 Vec2 : rotation d'angle nul = identité", [] {
      const Vec2<T> v = alife::core::tests::vec2(*alife::core::tests::gen_components<T, 2>());
      const Vec2<T> r = rotation_z(v, hide_from_compiler(T{0}));
      RC_LOG() << "obtenu " << alife::core::tests::to_text(r) << '\n';
      RC_ASSERT(r.x == v.x);
      RC_ASSERT(r.y == v.y);
    });
    rc::prop("C2 Vec3 : rotation d'angle nul = identité", [] {
      const Vec3<T> v = alife::core::tests::vec3(*alife::core::tests::gen_components<T, 3>());
      const Vec3<T> r = rotation_z(v, hide_from_compiler(T{0}));
      RC_LOG() << "obtenu " << alife::core::tests::to_text(r) << '\n';
      RC_ASSERT(r.x == v.x);
      RC_ASSERT(r.y == v.y);
      RC_ASSERT(r.z == v.z);
    });
  }
}

TEMPLATE_TEST_CASE("C2 rotation - quarts de tour et demi-tour", "[core][vecteur][C2]", float,
                   double) {
  using T = TestType;
  const T pi = std::numbers::pi_v<T>;
  const T tolerance = T{4} * epsilon<T>;

  SECTION("C2 Vec3 : un angle positif tourne de X vers Y, z inchangé") {
    check_close(rotation_z(Vec3<T>{1, 0, 0}, pi / T{2}), Vec3<T>{0, 1, 0}, tolerance);
    check_close(rotation_z(Vec3<T>{0, 1, 0}, pi / T{2}), Vec3<T>{-1, 0, 0}, tolerance);
    check_close(rotation_z(Vec3<T>{1, 0, 0}, -pi / T{2}), Vec3<T>{0, -1, 0}, tolerance);
    check_close(rotation_z(Vec3<T>{1, 0, 0}, pi), Vec3<T>{-1, 0, 0}, tolerance);
    // z non nul : inchangé exactement.
    check_close(rotation_z(Vec3<T>{1, 0, 7}, pi / T{2}), Vec3<T>{0, 1, 7}, tolerance);
    check_close(rotation_z(Vec3<T>{0, 1, -T{3} / T{4}}, pi), Vec3<T>{0, -1, -T{3} / T{4}},
                    tolerance);
  }

  SECTION("C2 Vec2 : un angle positif tourne de X vers Y") {
    check_close(rotation_z(Vec2<T>{1, 0}, pi / T{2}), Vec2<T>{0, 1}, tolerance);
    check_close(rotation_z(Vec2<T>{0, 1}, pi / T{2}), Vec2<T>{-1, 0}, tolerance);
    check_close(rotation_z(Vec2<T>{1, 0}, -pi / T{2}), Vec2<T>{0, -1}, tolerance);
    check_close(rotation_z(Vec2<T>{1, 0}, pi), Vec2<T>{-1, 0}, tolerance);
  }
}

TEMPLATE_TEST_CASE("C2 rotation - le plan et l espace concordent", "[core][vecteur][C2]", float,
                   double) {
  using T = TestType;
  rc::prop("C2 horizontal(rotation_z(en_3d(v, z), θ)) == rotation_z(v, θ)", [] {
    const Vec2<T> v = alife::core::tests::vec2(*alife::core::tests::gen_components<T, 2>());
    const T z = *alife::core::tests::gen_coordinate<T>();
    const T angle = *alife::core::tests::gen_angle<T>();
    const Vec2<T> through_space = horizontal(rotation_z(to_3d(v, z), angle));
    const Vec2<T> in_plane = rotation_z(v, angle);
    RC_LOG() << "par l'espace " << alife::core::tests::to_text(through_space) << ", dans le plan "
             << alife::core::tests::to_text(in_plane) << '\n';
    RC_ASSERT(through_space.x == in_plane.x);
    RC_ASSERT(through_space.y == in_plane.y);
  });
}

// --- C3 : vecteur nul ---------------------------------------------------------------------------

TEMPLATE_TEST_CASE("C3 vecteur nul", "[core][vecteur][C3]", float, double) {
  using T = TestType;
  const Vec2<T> zero2{};
  const Vec3<T> zero3{};

  SECTION("C3 normaliser le vecteur nul donne le vecteur nul") {
    CHECK(normalized(zero2) == zero2);
    CHECK(normalized(Vec2<T>{-T{0}, -T{0}}) == zero2);
    CHECK(normalized(zero3) == zero3);
    CHECK(normalized(Vec3<T>{-T{0}, -T{0}, -T{0}}) == zero3);
  }

  SECTION("C3 norme du vecteur nul") {
    CHECK(norm(zero2) == T{0});
    CHECK(norm(zero3) == T{0});
    CHECK(squared_norm(zero2) == T{0});
    CHECK(squared_norm(zero3) == T{0});
  }

  SECTION("C3 distance d'un vecteur à lui-même") {
    const Vec2<T> a2{T{3} / T{2}, -2};
    const Vec3<T> a3{3, -4, 12};
    CHECK(distance(a2, a2) == T{0});
    CHECK(distance(a3, a3) == T{0});
    CHECK(distance(zero2, zero2) == T{0});
    CHECK(distance(zero3, zero3) == T{0});
  }

  SECTION("C3 produit vectoriel d'un vecteur par lui-même") {
    const Vec2<T> a2{T{3} / T{2}, -2};
    const Vec3<T> a3{3, -4, 12};
    CHECK(cross(a2, a2) == T{0});
    CHECK(cross(a3, a3) == zero3);
  }

  // Contrat de normalise (table F, en-tête) : vecteur nul dès que norme_carree(v) == 0.
  SECTION("C3 vecteur trop petit pour que le carré de sa norme soit représentable") {
    const T tiny = std::numeric_limits<T>::denorm_min();
    const T smaller = std::numeric_limits<T>::min();
    CHECK(normalized(Vec2<T>{tiny, -tiny}) == zero2);
    CHECK(normalized(Vec2<T>{smaller, smaller}) == zero2);
    CHECK(normalized(Vec3<T>{tiny, 0, -tiny}) == zero3);
    CHECK(normalized(Vec3<T>{smaller, smaller, smaller}) == zero3);
  }

  // Contrat de normalise (en-tête) : jamais de NaN pour une entrée finie.
  SECTION("C3 jamais de NaN pour une entrée finie") {
    const T large = std::numeric_limits<T>::max();
    const Vec2<T> r2 = normalized(Vec2<T>{large, -large});
    const Vec3<T> r3 = normalized(Vec3<T>{large, large, -large});
    CHECK_FALSE(std::isnan(r2.x));
    CHECK_FALSE(std::isnan(r2.y));
    CHECK_FALSE(std::isnan(r3.x));
    CHECK_FALSE(std::isnan(r3.y));
    CHECK_FALSE(std::isnan(r3.z));
  }
}

// --- C15 : constantes de compilation (vecteurs) -------------------------------------------------

TEMPLATE_TEST_CASE("C15 vecteurs - constantes de compilation", "[core][vecteur][C15]", float,
                   double) {
  using T = TestType;

  SECTION("C15 Vec2") {
    constexpr Vec2<T> a{1, 2};
    constexpr Vec2<T> b{3, 5};
    constexpr Vec2<T> sum = a + b;
    constexpr Vec2<T> difference = b - a;
    constexpr Vec2<T> opposite = -a;
    constexpr Vec2<T> product_right = a * T{2};
    constexpr Vec2<T> product_left = T{2} * a;
    constexpr Vec2<T> quotient = Vec2<T>{2, 4} / T{2};
    constexpr Vec2<T> add_assign = [] {
      Vec2<T> v{1, 2};
      v += Vec2<T>{3, 5};
      return v;
    }();
    constexpr Vec2<T> subtract_assign = [] {
      Vec2<T> v{4, 7};
      v -= Vec2<T>{1, 1};
      return v;
    }();
    constexpr Vec2<T> multiplication = [] {
      Vec2<T> v{3, 6};
      v *= T{2};
      return v;
    }();
    constexpr Vec2<T> division = [] {
      Vec2<T> v{6, 12};
      v /= T{3};
      return v;
    }();
    constexpr T dot_product = dot(a, b);
    constexpr T cross_product = cross(a, b);
    constexpr T square = squared_norm(a);
    constexpr T distance_squared = squared_distance(a, b);
    constexpr Vec3<T> space = to_3d(a);
    constexpr Vec3<T> raised = to_3d(a, T{4});
    constexpr Vec2<T> plane = horizontal(Vec3<T>{1, 2, 3});

    CHECK(sum == Vec2<T>{4, 7});
    CHECK(difference == Vec2<T>{2, 3});
    CHECK(opposite == Vec2<T>{-1, -2});
    CHECK(product_right == Vec2<T>{2, 4});
    CHECK(product_left == Vec2<T>{2, 4});
    CHECK(quotient == Vec2<T>{1, 2});
    CHECK(add_assign == Vec2<T>{4, 7});
    CHECK(subtract_assign == Vec2<T>{3, 6});
    CHECK(multiplication == Vec2<T>{6, 12});
    CHECK(division == Vec2<T>{2, 4});
    CHECK(dot_product == T{13});
    CHECK(cross_product == T{-1});
    CHECK(square == T{5});
    CHECK(distance_squared == T{13});
    CHECK(space == Vec3<T>{1, 2, 0});
    CHECK(raised == Vec3<T>{1, 2, 4});
    CHECK(plane == Vec2<T>{1, 2});
  }

  SECTION("C15 Vec3") {
    constexpr Vec3<T> a{1, 2, 3};
    constexpr Vec3<T> b{4, 6, 3};
    constexpr Vec3<T> sum = a + b;
    constexpr Vec3<T> difference = b - a;
    constexpr Vec3<T> opposite = -a;
    constexpr Vec3<T> product_right = a * T{2};
    constexpr Vec3<T> product_left = T{2} * a;
    constexpr Vec3<T> quotient = Vec3<T>{2, 4, 6} / T{2};
    constexpr Vec3<T> add_assign = [] {
      Vec3<T> v{1, 2, 3};
      v += Vec3<T>{3, 5, 7};
      return v;
    }();
    constexpr Vec3<T> subtract_assign = [] {
      Vec3<T> v{4, 7, 10};
      v -= Vec3<T>{1, 1, 1};
      return v;
    }();
    constexpr Vec3<T> multiplication = [] {
      Vec3<T> v{3, 6, 9};
      v *= T{2};
      return v;
    }();
    constexpr Vec3<T> division = [] {
      Vec3<T> v{6, 12, 18};
      v /= T{3};
      return v;
    }();
    constexpr T dot_product = dot(a, Vec3<T>{4, 5, 6});
    constexpr Vec3<T> cross_product = cross(a, Vec3<T>{4, 5, 6});
    constexpr T square = squared_norm(a);
    constexpr T distance_squared = squared_distance(a, b);

    CHECK(sum == Vec3<T>{5, 8, 6});
    CHECK(difference == Vec3<T>{3, 4, 0});
    CHECK(opposite == Vec3<T>{-1, -2, -3});
    CHECK(product_right == Vec3<T>{2, 4, 6});
    CHECK(product_left == Vec3<T>{2, 4, 6});
    CHECK(quotient == Vec3<T>{1, 2, 3});
    CHECK(add_assign == Vec3<T>{4, 7, 10});
    CHECK(subtract_assign == Vec3<T>{3, 6, 9});
    CHECK(multiplication == Vec3<T>{6, 12, 18});
    CHECK(division == Vec3<T>{2, 4, 6});
    CHECK(dot_product == T{32});
    CHECK(cross_product == Vec3<T>{-3, 6, -3});
    CHECK(square == T{14});
    CHECK(distance_squared == T{25});
  }
}
