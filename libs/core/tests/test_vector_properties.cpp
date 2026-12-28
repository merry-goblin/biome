// SPDX-License-Identifier: MIT
// Vecteurs (tranche T0.4, interface V) : propriétés sur le domaine D (fiche, section 1,
// « Invariants »). Exactes : formules de la table F (C4), symétries (C5). Avec tolérance :
// inégalité triangulaire (C6), orthogonalité du produit vectoriel (C7), normalisation (C8),
// rotation (C9). RapidCheck, graine fixe du projet, cent cas par propriété.

#include <cmath>
#include <string>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/vector.hpp"
#include "test_helpers.hpp"

namespace {

using alife::core::Vec2;
using alife::core::Vec3;
using alife::core::tests::epsilon;
using alife::core::tests::gen_angle;
using alife::core::tests::gen_components;
using alife::core::tests::gen_coordinate;
using alife::core::tests::gen_nonzero_components;
using alife::core::tests::gen_nonzero_number;
using alife::core::tests::gen_number;
using alife::core::tests::to_text;
using alife::core::tests::vec2;
using alife::core::tests::vec3;

template <class T>
Vec2<T> draw_vec2() {
  return vec2(*gen_components<T, 2>());
}

template <class T>
Vec3<T> draw_vec3() {
  return vec3(*gen_components<T, 3>());
}

/// Égalité exacte (au sens de ==, -0 et +0 égaux), avec les deux valeurs dans le journal de
/// RapidCheck en cas d'échec.
template <class T>
void require_equal(Vec2<T> actual, Vec2<T> expected) {
  RC_LOG() << "obtenu " << to_text(actual) << ", attendu " << to_text(expected) << '\n';
  RC_ASSERT(actual.x == expected.x);
  RC_ASSERT(actual.y == expected.y);
}

template <class T>
void require_equal(Vec3<T> actual, Vec3<T> expected) {
  RC_LOG() << "obtenu " << to_text(actual) << ", attendu " << to_text(expected) << '\n';
  RC_ASSERT(actual.x == expected.x);
  RC_ASSERT(actual.y == expected.y);
  RC_ASSERT(actual.z == expected.z);
}

template <class T>
void require_equal_number(T actual, T expected) {
  RC_LOG() << "obtenu " << to_text(actual) << ", attendu " << to_text(expected) << '\n';
  RC_ASSERT(actual == expected);
}

// Formules de la table F, écrites sur les composantes, évaluées en T de gauche à droite.

template <class T>
T dot_formula(Vec2<T> a, Vec2<T> b) {
  return a.x * b.x + a.y * b.y;
}

template <class T>
T dot_formula(Vec3<T> a, Vec3<T> b) {
  return (a.x * b.x + a.y * b.y) + a.z * b.z;
}

template <class T>
Vec2<T> difference_formula(Vec2<T> a, Vec2<T> b) {
  return {a.x - b.x, a.y - b.y};
}

template <class T>
Vec3<T> difference_formula(Vec3<T> a, Vec3<T> b) {
  return {a.x - b.x, a.y - b.y, a.z - b.z};
}

template <class T>
Vec2<T> normalized_formula(Vec2<T> v) {
  const T square = dot_formula(v, v);
  if (square == T{0}) {
    return {};
  }
  const T n = std::sqrt(square);
  return {v.x / n, v.y / n};
}

template <class T>
Vec3<T> normalized_formula(Vec3<T> v) {
  const T square = dot_formula(v, v);
  if (square == T{0}) {
    return {};
  }
  const T n = std::sqrt(square);
  return {v.x / n, v.y / n, v.z / n};
}

template <class T>
Vec2<T> rotation_formula(Vec2<T> v, T angle) {
  const T c = std::cos(angle);
  const T s = std::sin(angle);
  return {v.x * c - v.y * s, v.x * s + v.y * c};
}

template <class T>
Vec3<T> rotation_formula(Vec3<T> v, T angle) {
  const T c = std::cos(angle);
  const T s = std::sin(angle);
  return {v.x * c - v.y * s, v.x * s + v.y * c, v.z};
}

}  // namespace

// --- C4 : formules exactes ----------------------------------------------------------------------

TEMPLATE_TEST_CASE("C4 formules exactes - Vec2", "[core][vecteur][C4]", float, double) {
  using T = TestType;

  rc::prop("C4 a + b", [] {
    const auto a = draw_vec2<T>();
    const auto b = draw_vec2<T>();
    require_equal(a + b, Vec2<T>{a.x + b.x, a.y + b.y});
  });
  rc::prop("C4 a - b", [] {
    const auto a = draw_vec2<T>();
    const auto b = draw_vec2<T>();
    require_equal(a - b, Vec2<T>{a.x - b.x, a.y - b.y});
  });
  rc::prop("C4 -v", [] {
    const auto v = draw_vec2<T>();
    require_equal(-v, Vec2<T>{-v.x, -v.y});
  });
  rc::prop("C4 v * s", [] {
    const auto v = draw_vec2<T>();
    const T s = *gen_number<T>();
    require_equal(v * s, Vec2<T>{v.x * s, v.y * s});
  });
  rc::prop("C4 s * v", [] {
    const auto v = draw_vec2<T>();
    const T s = *gen_number<T>();
    require_equal(s * v, Vec2<T>{s * v.x, s * v.y});
  });
  rc::prop("C4 v / s", [] {
    const auto v = draw_vec2<T>();
    const T s = *gen_nonzero_number<T>();
    require_equal(v / s, Vec2<T>{v.x / s, v.y / s});
  });
  rc::prop("C4 a += b", [] {
    const auto a = draw_vec2<T>();
    const auto b = draw_vec2<T>();
    auto r = a;
    r += b;
    require_equal(r, Vec2<T>{a.x + b.x, a.y + b.y});
  });
  rc::prop("C4 a -= b", [] {
    const auto a = draw_vec2<T>();
    const auto b = draw_vec2<T>();
    auto r = a;
    r -= b;
    require_equal(r, Vec2<T>{a.x - b.x, a.y - b.y});
  });
  rc::prop("C4 v *= s", [] {
    const auto v = draw_vec2<T>();
    const T s = *gen_number<T>();
    auto r = v;
    r *= s;
    require_equal(r, Vec2<T>{v.x * s, v.y * s});
  });
  rc::prop("C4 v /= s", [] {
    const auto v = draw_vec2<T>();
    const T s = *gen_nonzero_number<T>();
    auto r = v;
    r /= s;
    require_equal(r, Vec2<T>{v.x / s, v.y / s});
  });
  rc::prop("C4 produit_scalaire", [] {
    const auto a = draw_vec2<T>();
    const auto b = draw_vec2<T>();
    require_equal_number(dot(a, b), a.x * b.x + a.y * b.y);
  });
  rc::prop("C4 produit_vectoriel", [] {
    const auto a = draw_vec2<T>();
    const auto b = draw_vec2<T>();
    require_equal_number(cross(a, b), a.x * b.y - a.y * b.x);
  });
  rc::prop("C4 norme_carree et norme", [] {
    const auto v = draw_vec2<T>();
    const T square = dot_formula(v, v);
    require_equal_number(squared_norm(v), square);
    require_equal_number(norm(v), std::sqrt(square));
  });
  rc::prop("C4 distance_carree et distance", [] {
    const auto a = draw_vec2<T>();
    const auto b = draw_vec2<T>();
    const auto d = difference_formula(a, b);
    const T square = dot_formula(d, d);
    require_equal_number(squared_distance(a, b), square);
    require_equal_number(distance(a, b), std::sqrt(square));
  });
  rc::prop("C4 normalise", [] {
    const auto v = draw_vec2<T>();
    require_equal(normalized(v), normalized_formula(v));
  });
  rc::prop("C4 rotation_z", [] {
    const auto v = draw_vec2<T>();
    const T angle = *gen_angle<T>();
    require_equal(rotation_z(v, angle), rotation_formula(v, angle));
  });
  rc::prop("C4 en_3d", [] {
    const auto v = draw_vec2<T>();
    const T z = *gen_coordinate<T>();
    require_equal(to_3d(v), Vec3<T>{v.x, v.y, T{0}});
    require_equal(to_3d(v, z), Vec3<T>{v.x, v.y, z});
  });
}

TEMPLATE_TEST_CASE("C4 formules exactes - Vec3", "[core][vecteur][C4]", float, double) {
  using T = TestType;

  rc::prop("C4 a + b", [] {
    const auto a = draw_vec3<T>();
    const auto b = draw_vec3<T>();
    require_equal(a + b, Vec3<T>{a.x + b.x, a.y + b.y, a.z + b.z});
  });
  rc::prop("C4 a - b", [] {
    const auto a = draw_vec3<T>();
    const auto b = draw_vec3<T>();
    require_equal(a - b, Vec3<T>{a.x - b.x, a.y - b.y, a.z - b.z});
  });
  rc::prop("C4 -v", [] {
    const auto v = draw_vec3<T>();
    require_equal(-v, Vec3<T>{-v.x, -v.y, -v.z});
  });
  rc::prop("C4 v * s", [] {
    const auto v = draw_vec3<T>();
    const T s = *gen_number<T>();
    require_equal(v * s, Vec3<T>{v.x * s, v.y * s, v.z * s});
  });
  rc::prop("C4 s * v", [] {
    const auto v = draw_vec3<T>();
    const T s = *gen_number<T>();
    require_equal(s * v, Vec3<T>{s * v.x, s * v.y, s * v.z});
  });
  rc::prop("C4 v / s", [] {
    const auto v = draw_vec3<T>();
    const T s = *gen_nonzero_number<T>();
    require_equal(v / s, Vec3<T>{v.x / s, v.y / s, v.z / s});
  });
  rc::prop("C4 a += b", [] {
    const auto a = draw_vec3<T>();
    const auto b = draw_vec3<T>();
    auto r = a;
    r += b;
    require_equal(r, Vec3<T>{a.x + b.x, a.y + b.y, a.z + b.z});
  });
  rc::prop("C4 a -= b", [] {
    const auto a = draw_vec3<T>();
    const auto b = draw_vec3<T>();
    auto r = a;
    r -= b;
    require_equal(r, Vec3<T>{a.x - b.x, a.y - b.y, a.z - b.z});
  });
  rc::prop("C4 v *= s", [] {
    const auto v = draw_vec3<T>();
    const T s = *gen_number<T>();
    auto r = v;
    r *= s;
    require_equal(r, Vec3<T>{v.x * s, v.y * s, v.z * s});
  });
  rc::prop("C4 v /= s", [] {
    const auto v = draw_vec3<T>();
    const T s = *gen_nonzero_number<T>();
    auto r = v;
    r /= s;
    require_equal(r, Vec3<T>{v.x / s, v.y / s, v.z / s});
  });
  rc::prop("C4 produit_scalaire", [] {
    const auto a = draw_vec3<T>();
    const auto b = draw_vec3<T>();
    require_equal_number(dot(a, b), (a.x * b.x + a.y * b.y) + a.z * b.z);
  });
  rc::prop("C4 produit_vectoriel", [] {
    const auto a = draw_vec3<T>();
    const auto b = draw_vec3<T>();
    require_equal(cross(a, b),
                  Vec3<T>{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x});
  });
  rc::prop("C4 norme_carree et norme", [] {
    const auto v = draw_vec3<T>();
    const T square = dot_formula(v, v);
    require_equal_number(squared_norm(v), square);
    require_equal_number(norm(v), std::sqrt(square));
  });
  rc::prop("C4 distance_carree et distance", [] {
    const auto a = draw_vec3<T>();
    const auto b = draw_vec3<T>();
    const auto d = difference_formula(a, b);
    const T square = dot_formula(d, d);
    require_equal_number(squared_distance(a, b), square);
    require_equal_number(distance(a, b), std::sqrt(square));
  });
  rc::prop("C4 normalise", [] {
    const auto v = draw_vec3<T>();
    require_equal(normalized(v), normalized_formula(v));
  });
  rc::prop("C4 rotation_z", [] {
    const auto v = draw_vec3<T>();
    const T angle = *gen_angle<T>();
    require_equal(rotation_z(v, angle), rotation_formula(v, angle));
  });
  rc::prop("C4 horizontal", [] {
    const auto w = draw_vec3<T>();
    require_equal(horizontal(w), Vec2<T>{w.x, w.y});
  });
}

// --- C5 : symétries exactes ---------------------------------------------------------------------

TEMPLATE_TEST_CASE("C5 symetries exactes", "[core][vecteur][C5]", float, double) {
  using T = TestType;

  rc::prop("C5 distance(a, b) == distance(b, a)", [] {
    const auto a2 = draw_vec2<T>();
    const auto b2 = draw_vec2<T>();
    require_equal_number(distance(a2, b2), distance(b2, a2));
    const auto a3 = draw_vec3<T>();
    const auto b3 = draw_vec3<T>();
    require_equal_number(distance(a3, b3), distance(b3, a3));
  });
  rc::prop("C5 produit_scalaire(a, b) == produit_scalaire(b, a)", [] {
    const auto a2 = draw_vec2<T>();
    const auto b2 = draw_vec2<T>();
    require_equal_number(dot(a2, b2), dot(b2, a2));
    const auto a3 = draw_vec3<T>();
    const auto b3 = draw_vec3<T>();
    require_equal_number(dot(a3, b3), dot(b3, a3));
  });
  rc::prop("C5 produit_vectoriel(a, b) == -produit_vectoriel(b, a)", [] {
    const auto a2 = draw_vec2<T>();
    const auto b2 = draw_vec2<T>();
    require_equal_number(cross(a2, b2), -cross(b2, a2));
    const auto a3 = draw_vec3<T>();
    const auto b3 = draw_vec3<T>();
    require_equal(cross(a3, b3), -cross(b3, a3));
  });
  rc::prop("C5 a + b == b + a", [] {
    const auto a2 = draw_vec2<T>();
    const auto b2 = draw_vec2<T>();
    require_equal(a2 + b2, b2 + a2);
    const auto a3 = draw_vec3<T>();
    const auto b3 = draw_vec3<T>();
    require_equal(a3 + b3, b3 + a3);
  });
  rc::prop("C5 a - b == -(b - a)", [] {
    const auto a2 = draw_vec2<T>();
    const auto b2 = draw_vec2<T>();
    require_equal(a2 - b2, -(b2 - a2));
    const auto a3 = draw_vec3<T>();
    const auto b3 = draw_vec3<T>();
    require_equal(a3 - b3, -(b3 - a3));
  });
  rc::prop("C5 horizontal(en_3d(v, z)) == v et en_3d(horizontal(w), w.z) == w", [] {
    const auto v = draw_vec2<T>();
    const T z = *gen_coordinate<T>();
    require_equal(horizontal(to_3d(v, z)), v);
    const auto w = draw_vec3<T>();
    require_equal(to_3d(horizontal(w), w.z), w);
  });
  rc::prop("C5 produit_vectoriel(en_3d(a), en_3d(b)) == {0, 0, produit_vectoriel(a, b)}", [] {
    const auto a = draw_vec2<T>();
    const auto b = draw_vec2<T>();
    require_equal(cross(to_3d(a), to_3d(b)), Vec3<T>{0, 0, cross(a, b)});
  });
}

// --- C6 à C9 : propriétés avec tolérance (table des tolérances) ---------------------------------

TEMPLATE_TEST_CASE("C6 inegalite triangulaire", "[core][vecteur][C6]", float, double) {
  using T = TestType;
  const auto check = [](T ac, T ab, T bc) {
    RC_LOG() << "d(a, c) = " << to_text(ac) << ", d(a, b) = " << to_text(ab)
             << ", d(b, c) = " << to_text(bc) << '\n';
    RC_ASSERT(ac <= (ab + bc) * (T{1} + T{16} * epsilon<T>));
  };
  rc::prop("C6 Vec2 : d(a, c) <= (d(a, b) + d(b, c)) × (1 + 16ε)", [check] {
    const auto a = draw_vec2<T>();
    const auto b = draw_vec2<T>();
    const auto c = draw_vec2<T>();
    check(distance(a, c), distance(a, b), distance(b, c));
  });
  rc::prop("C6 Vec3 : d(a, c) <= (d(a, b) + d(b, c)) × (1 + 16ε)", [check] {
    const auto a = draw_vec3<T>();
    const auto b = draw_vec3<T>();
    const auto c = draw_vec3<T>();
    check(distance(a, c), distance(a, b), distance(b, c));
  });
}

TEMPLATE_TEST_CASE("C7 orthogonalite du produit vectoriel", "[core][vecteur][C7]", float, double) {
  using T = TestType;
  rc::prop("C7 |(a × b) · a| <= 16ε‖a‖²‖b‖ et |(a × b) · b| <= 16ε‖a‖‖b‖²", [] {
    const auto a = draw_vec3<T>();
    const auto b = draw_vec3<T>();
    const Vec3<T> p = cross(a, b);
    const T na = norm(a);
    const T nb = norm(b);
    const T with_a = dot(p, a);
    const T with_b = dot(p, b);
    RC_LOG() << "a × b = " << to_text(p) << ", (a × b) · a = " << to_text(with_a)
             << ", (a × b) · b = " << to_text(with_b) << '\n';
    RC_ASSERT(std::abs(with_a) <= T{16} * epsilon<T> * na * na * nb);
    RC_ASSERT(std::abs(with_b) <= T{16} * epsilon<T> * na * nb * nb);
  });
}

TEMPLATE_TEST_CASE("C8 normalisation d un vecteur non nul", "[core][vecteur][C8]", float, double) {
  using T = TestType;
  rc::prop("C8 Vec2 : longueur 1 et même direction", [] {
    const auto v = vec2(*gen_nonzero_components<T, 2>());
    const Vec2<T> n = normalized(v);
    RC_LOG() << "normalise(v) = " << to_text(n) << '\n';
    RC_ASSERT(std::abs(norm(n) - T{1}) <= T{8} * epsilon<T>);
    RC_ASSERT(dot(n, v) > T{0});
    RC_ASSERT(std::abs(cross(n, v)) <= T{16} * epsilon<T> * norm(v));
  });
  rc::prop("C8 Vec3 : longueur 1 et même direction", [] {
    const auto v = vec3(*gen_nonzero_components<T, 3>());
    const Vec3<T> n = normalized(v);
    RC_LOG() << "normalise(v) = " << to_text(n) << '\n';
    RC_ASSERT(std::abs(norm(n) - T{1}) <= T{8} * epsilon<T>);
    RC_ASSERT(dot(n, v) > T{0});
    RC_ASSERT(norm(cross(n, v)) <= T{16} * epsilon<T> * norm(v));
  });
}

TEMPLATE_TEST_CASE("C9 rotation", "[core][vecteur][C9]", float, double) {
  using T = TestType;

  rc::prop("C9 Vec2 : conserve la norme", [] {
    const auto v = draw_vec2<T>();
    const T angle = *gen_angle<T>();
    const T n = norm(v);
    RC_ASSERT(std::abs(norm(rotation_z(v, angle)) - n) <= T{16} * epsilon<T> * n);
  });
  rc::prop("C9 Vec3 : conserve la norme et z exactement", [] {
    const auto v = draw_vec3<T>();
    const T angle = *gen_angle<T>();
    const T n = norm(v);
    const Vec3<T> r = rotation_z(v, angle);
    RC_LOG() << "rotation_z(v, θ) = " << to_text(r) << '\n';
    RC_ASSERT(std::abs(norm(r) - n) <= T{16} * epsilon<T> * n);
    RC_ASSERT(r.z == v.z);
  });
  rc::prop("C9 Vec2 : deux rotations d'angles α et β = une rotation d'angle α + β", [] {
    const auto v = draw_vec2<T>();
    const T alpha = *gen_angle<T>();
    const T beta = *gen_angle<T>();
    const T sum = alpha + beta;
    RC_ASSERT(distance(rotation_z(rotation_z(v, alpha), beta), rotation_z(v, sum)) <=
              T{32} * epsilon<T> * norm(v));
  });
  rc::prop("C9 Vec3 : deux rotations d'angles α et β = une rotation d'angle α + β", [] {
    const auto v = draw_vec3<T>();
    const T alpha = *gen_angle<T>();
    const T beta = *gen_angle<T>();
    const T sum = alpha + beta;
    RC_ASSERT(distance(rotation_z(rotation_z(v, alpha), beta), rotation_z(v, sum)) <=
              T{32} * epsilon<T> * norm(v));
  });
  rc::prop("C9 Vec2 : une rotation suivie de la rotation opposée rend le vecteur", [] {
    const auto v = draw_vec2<T>();
    const T angle = *gen_angle<T>();
    RC_ASSERT(distance(rotation_z(rotation_z(v, angle), -angle), v) <=
              T{32} * epsilon<T> * norm(v));
  });
  rc::prop("C9 Vec3 : une rotation suivie de la rotation opposée rend le vecteur", [] {
    const auto v = draw_vec3<T>();
    const T angle = *gen_angle<T>();
    RC_ASSERT(distance(rotation_z(rotation_z(v, angle), -angle), v) <=
              T{32} * epsilon<T> * norm(v));
  });
}
