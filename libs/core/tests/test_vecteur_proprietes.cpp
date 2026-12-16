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

#include "alife/core/vecteur.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::Vec2;
using alife::core::Vec3;
using alife::core::tests::epsilon;
using alife::core::tests::gen_angle;
using alife::core::tests::gen_composantes;
using alife::core::tests::gen_composantes_non_nulles;
using alife::core::tests::gen_coordonnee;
using alife::core::tests::gen_nombre;
using alife::core::tests::gen_nombre_non_nul;
using alife::core::tests::texte;
using alife::core::tests::vec2;
using alife::core::tests::vec3;

template <class T>
Vec2<T> tirer_vec2() {
  return vec2(*gen_composantes<T, 2>());
}

template <class T>
Vec3<T> tirer_vec3() {
  return vec3(*gen_composantes<T, 3>());
}

/// Égalité exacte (au sens de ==, -0 et +0 égaux), avec les deux valeurs dans le journal de
/// RapidCheck en cas d'échec.
template <class T>
void exiger_egal(Vec2<T> obtenu, Vec2<T> attendu) {
  RC_LOG() << "obtenu " << texte(obtenu) << ", attendu " << texte(attendu) << '\n';
  RC_ASSERT(obtenu.x == attendu.x);
  RC_ASSERT(obtenu.y == attendu.y);
}

template <class T>
void exiger_egal(Vec3<T> obtenu, Vec3<T> attendu) {
  RC_LOG() << "obtenu " << texte(obtenu) << ", attendu " << texte(attendu) << '\n';
  RC_ASSERT(obtenu.x == attendu.x);
  RC_ASSERT(obtenu.y == attendu.y);
  RC_ASSERT(obtenu.z == attendu.z);
}

template <class T>
void exiger_egal_nombre(T obtenu, T attendu) {
  RC_LOG() << "obtenu " << texte(obtenu) << ", attendu " << texte(attendu) << '\n';
  RC_ASSERT(obtenu == attendu);
}

// Formules de la table F, écrites sur les composantes, évaluées en T de gauche à droite.

template <class T>
T scalaire_formule(Vec2<T> a, Vec2<T> b) {
  return a.x * b.x + a.y * b.y;
}

template <class T>
T scalaire_formule(Vec3<T> a, Vec3<T> b) {
  return (a.x * b.x + a.y * b.y) + a.z * b.z;
}

template <class T>
Vec2<T> difference_formule(Vec2<T> a, Vec2<T> b) {
  return {a.x - b.x, a.y - b.y};
}

template <class T>
Vec3<T> difference_formule(Vec3<T> a, Vec3<T> b) {
  return {a.x - b.x, a.y - b.y, a.z - b.z};
}

template <class T>
Vec2<T> normalise_formule(Vec2<T> v) {
  const T carre = scalaire_formule(v, v);
  if (carre == T{0}) {
    return {};
  }
  const T n = std::sqrt(carre);
  return {v.x / n, v.y / n};
}

template <class T>
Vec3<T> normalise_formule(Vec3<T> v) {
  const T carre = scalaire_formule(v, v);
  if (carre == T{0}) {
    return {};
  }
  const T n = std::sqrt(carre);
  return {v.x / n, v.y / n, v.z / n};
}

template <class T>
Vec2<T> rotation_formule(Vec2<T> v, T angle) {
  const T c = std::cos(angle);
  const T s = std::sin(angle);
  return {v.x * c - v.y * s, v.x * s + v.y * c};
}

template <class T>
Vec3<T> rotation_formule(Vec3<T> v, T angle) {
  const T c = std::cos(angle);
  const T s = std::sin(angle);
  return {v.x * c - v.y * s, v.x * s + v.y * c, v.z};
}

}  // namespace

// --- C4 : formules exactes ----------------------------------------------------------------------

TEMPLATE_TEST_CASE("C4 formules exactes - Vec2", "[core][vecteur][C4]", float, double) {
  using T = TestType;

  rc::prop("C4 a + b", [] {
    const auto a = tirer_vec2<T>();
    const auto b = tirer_vec2<T>();
    exiger_egal(a + b, Vec2<T>{a.x + b.x, a.y + b.y});
  });
  rc::prop("C4 a - b", [] {
    const auto a = tirer_vec2<T>();
    const auto b = tirer_vec2<T>();
    exiger_egal(a - b, Vec2<T>{a.x - b.x, a.y - b.y});
  });
  rc::prop("C4 -v", [] {
    const auto v = tirer_vec2<T>();
    exiger_egal(-v, Vec2<T>{-v.x, -v.y});
  });
  rc::prop("C4 v * s", [] {
    const auto v = tirer_vec2<T>();
    const T s = *gen_nombre<T>();
    exiger_egal(v * s, Vec2<T>{v.x * s, v.y * s});
  });
  rc::prop("C4 s * v", [] {
    const auto v = tirer_vec2<T>();
    const T s = *gen_nombre<T>();
    exiger_egal(s * v, Vec2<T>{s * v.x, s * v.y});
  });
  rc::prop("C4 v / s", [] {
    const auto v = tirer_vec2<T>();
    const T s = *gen_nombre_non_nul<T>();
    exiger_egal(v / s, Vec2<T>{v.x / s, v.y / s});
  });
  rc::prop("C4 a += b", [] {
    const auto a = tirer_vec2<T>();
    const auto b = tirer_vec2<T>();
    auto r = a;
    r += b;
    exiger_egal(r, Vec2<T>{a.x + b.x, a.y + b.y});
  });
  rc::prop("C4 a -= b", [] {
    const auto a = tirer_vec2<T>();
    const auto b = tirer_vec2<T>();
    auto r = a;
    r -= b;
    exiger_egal(r, Vec2<T>{a.x - b.x, a.y - b.y});
  });
  rc::prop("C4 v *= s", [] {
    const auto v = tirer_vec2<T>();
    const T s = *gen_nombre<T>();
    auto r = v;
    r *= s;
    exiger_egal(r, Vec2<T>{v.x * s, v.y * s});
  });
  rc::prop("C4 v /= s", [] {
    const auto v = tirer_vec2<T>();
    const T s = *gen_nombre_non_nul<T>();
    auto r = v;
    r /= s;
    exiger_egal(r, Vec2<T>{v.x / s, v.y / s});
  });
  rc::prop("C4 produit_scalaire", [] {
    const auto a = tirer_vec2<T>();
    const auto b = tirer_vec2<T>();
    exiger_egal_nombre(produit_scalaire(a, b), a.x * b.x + a.y * b.y);
  });
  rc::prop("C4 produit_vectoriel", [] {
    const auto a = tirer_vec2<T>();
    const auto b = tirer_vec2<T>();
    exiger_egal_nombre(produit_vectoriel(a, b), a.x * b.y - a.y * b.x);
  });
  rc::prop("C4 norme_carree et norme", [] {
    const auto v = tirer_vec2<T>();
    const T carre = scalaire_formule(v, v);
    exiger_egal_nombre(norme_carree(v), carre);
    exiger_egal_nombre(norme(v), std::sqrt(carre));
  });
  rc::prop("C4 distance_carree et distance", [] {
    const auto a = tirer_vec2<T>();
    const auto b = tirer_vec2<T>();
    const auto d = difference_formule(a, b);
    const T carre = scalaire_formule(d, d);
    exiger_egal_nombre(distance_carree(a, b), carre);
    exiger_egal_nombre(distance(a, b), std::sqrt(carre));
  });
  rc::prop("C4 normalise", [] {
    const auto v = tirer_vec2<T>();
    exiger_egal(normalise(v), normalise_formule(v));
  });
  rc::prop("C4 rotation_z", [] {
    const auto v = tirer_vec2<T>();
    const T angle = *gen_angle<T>();
    exiger_egal(rotation_z(v, angle), rotation_formule(v, angle));
  });
  rc::prop("C4 en_3d", [] {
    const auto v = tirer_vec2<T>();
    const T z = *gen_coordonnee<T>();
    exiger_egal(en_3d(v), Vec3<T>{v.x, v.y, T{0}});
    exiger_egal(en_3d(v, z), Vec3<T>{v.x, v.y, z});
  });
}

TEMPLATE_TEST_CASE("C4 formules exactes - Vec3", "[core][vecteur][C4]", float, double) {
  using T = TestType;

  rc::prop("C4 a + b", [] {
    const auto a = tirer_vec3<T>();
    const auto b = tirer_vec3<T>();
    exiger_egal(a + b, Vec3<T>{a.x + b.x, a.y + b.y, a.z + b.z});
  });
  rc::prop("C4 a - b", [] {
    const auto a = tirer_vec3<T>();
    const auto b = tirer_vec3<T>();
    exiger_egal(a - b, Vec3<T>{a.x - b.x, a.y - b.y, a.z - b.z});
  });
  rc::prop("C4 -v", [] {
    const auto v = tirer_vec3<T>();
    exiger_egal(-v, Vec3<T>{-v.x, -v.y, -v.z});
  });
  rc::prop("C4 v * s", [] {
    const auto v = tirer_vec3<T>();
    const T s = *gen_nombre<T>();
    exiger_egal(v * s, Vec3<T>{v.x * s, v.y * s, v.z * s});
  });
  rc::prop("C4 s * v", [] {
    const auto v = tirer_vec3<T>();
    const T s = *gen_nombre<T>();
    exiger_egal(s * v, Vec3<T>{s * v.x, s * v.y, s * v.z});
  });
  rc::prop("C4 v / s", [] {
    const auto v = tirer_vec3<T>();
    const T s = *gen_nombre_non_nul<T>();
    exiger_egal(v / s, Vec3<T>{v.x / s, v.y / s, v.z / s});
  });
  rc::prop("C4 a += b", [] {
    const auto a = tirer_vec3<T>();
    const auto b = tirer_vec3<T>();
    auto r = a;
    r += b;
    exiger_egal(r, Vec3<T>{a.x + b.x, a.y + b.y, a.z + b.z});
  });
  rc::prop("C4 a -= b", [] {
    const auto a = tirer_vec3<T>();
    const auto b = tirer_vec3<T>();
    auto r = a;
    r -= b;
    exiger_egal(r, Vec3<T>{a.x - b.x, a.y - b.y, a.z - b.z});
  });
  rc::prop("C4 v *= s", [] {
    const auto v = tirer_vec3<T>();
    const T s = *gen_nombre<T>();
    auto r = v;
    r *= s;
    exiger_egal(r, Vec3<T>{v.x * s, v.y * s, v.z * s});
  });
  rc::prop("C4 v /= s", [] {
    const auto v = tirer_vec3<T>();
    const T s = *gen_nombre_non_nul<T>();
    auto r = v;
    r /= s;
    exiger_egal(r, Vec3<T>{v.x / s, v.y / s, v.z / s});
  });
  rc::prop("C4 produit_scalaire", [] {
    const auto a = tirer_vec3<T>();
    const auto b = tirer_vec3<T>();
    exiger_egal_nombre(produit_scalaire(a, b), (a.x * b.x + a.y * b.y) + a.z * b.z);
  });
  rc::prop("C4 produit_vectoriel", [] {
    const auto a = tirer_vec3<T>();
    const auto b = tirer_vec3<T>();
    exiger_egal(produit_vectoriel(a, b),
                Vec3<T>{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x});
  });
  rc::prop("C4 norme_carree et norme", [] {
    const auto v = tirer_vec3<T>();
    const T carre = scalaire_formule(v, v);
    exiger_egal_nombre(norme_carree(v), carre);
    exiger_egal_nombre(norme(v), std::sqrt(carre));
  });
  rc::prop("C4 distance_carree et distance", [] {
    const auto a = tirer_vec3<T>();
    const auto b = tirer_vec3<T>();
    const auto d = difference_formule(a, b);
    const T carre = scalaire_formule(d, d);
    exiger_egal_nombre(distance_carree(a, b), carre);
    exiger_egal_nombre(distance(a, b), std::sqrt(carre));
  });
  rc::prop("C4 normalise", [] {
    const auto v = tirer_vec3<T>();
    exiger_egal(normalise(v), normalise_formule(v));
  });
  rc::prop("C4 rotation_z", [] {
    const auto v = tirer_vec3<T>();
    const T angle = *gen_angle<T>();
    exiger_egal(rotation_z(v, angle), rotation_formule(v, angle));
  });
  rc::prop("C4 horizontal", [] {
    const auto w = tirer_vec3<T>();
    exiger_egal(horizontal(w), Vec2<T>{w.x, w.y});
  });
}

// --- C5 : symétries exactes ---------------------------------------------------------------------

TEMPLATE_TEST_CASE("C5 symetries exactes", "[core][vecteur][C5]", float, double) {
  using T = TestType;

  rc::prop("C5 distance(a, b) == distance(b, a)", [] {
    const auto a2 = tirer_vec2<T>();
    const auto b2 = tirer_vec2<T>();
    exiger_egal_nombre(distance(a2, b2), distance(b2, a2));
    const auto a3 = tirer_vec3<T>();
    const auto b3 = tirer_vec3<T>();
    exiger_egal_nombre(distance(a3, b3), distance(b3, a3));
  });
  rc::prop("C5 produit_scalaire(a, b) == produit_scalaire(b, a)", [] {
    const auto a2 = tirer_vec2<T>();
    const auto b2 = tirer_vec2<T>();
    exiger_egal_nombre(produit_scalaire(a2, b2), produit_scalaire(b2, a2));
    const auto a3 = tirer_vec3<T>();
    const auto b3 = tirer_vec3<T>();
    exiger_egal_nombre(produit_scalaire(a3, b3), produit_scalaire(b3, a3));
  });
  rc::prop("C5 produit_vectoriel(a, b) == -produit_vectoriel(b, a)", [] {
    const auto a2 = tirer_vec2<T>();
    const auto b2 = tirer_vec2<T>();
    exiger_egal_nombre(produit_vectoriel(a2, b2), -produit_vectoriel(b2, a2));
    const auto a3 = tirer_vec3<T>();
    const auto b3 = tirer_vec3<T>();
    exiger_egal(produit_vectoriel(a3, b3), -produit_vectoriel(b3, a3));
  });
  rc::prop("C5 a + b == b + a", [] {
    const auto a2 = tirer_vec2<T>();
    const auto b2 = tirer_vec2<T>();
    exiger_egal(a2 + b2, b2 + a2);
    const auto a3 = tirer_vec3<T>();
    const auto b3 = tirer_vec3<T>();
    exiger_egal(a3 + b3, b3 + a3);
  });
  rc::prop("C5 a - b == -(b - a)", [] {
    const auto a2 = tirer_vec2<T>();
    const auto b2 = tirer_vec2<T>();
    exiger_egal(a2 - b2, -(b2 - a2));
    const auto a3 = tirer_vec3<T>();
    const auto b3 = tirer_vec3<T>();
    exiger_egal(a3 - b3, -(b3 - a3));
  });
  rc::prop("C5 horizontal(en_3d(v, z)) == v et en_3d(horizontal(w), w.z) == w", [] {
    const auto v = tirer_vec2<T>();
    const T z = *gen_coordonnee<T>();
    exiger_egal(horizontal(en_3d(v, z)), v);
    const auto w = tirer_vec3<T>();
    exiger_egal(en_3d(horizontal(w), w.z), w);
  });
  rc::prop("C5 produit_vectoriel(en_3d(a), en_3d(b)) == {0, 0, produit_vectoriel(a, b)}", [] {
    const auto a = tirer_vec2<T>();
    const auto b = tirer_vec2<T>();
    exiger_egal(produit_vectoriel(en_3d(a), en_3d(b)), Vec3<T>{0, 0, produit_vectoriel(a, b)});
  });
}

// --- C6 à C9 : propriétés avec tolérance (table des tolérances) ---------------------------------

TEMPLATE_TEST_CASE("C6 inegalite triangulaire", "[core][vecteur][C6]", float, double) {
  using T = TestType;
  const auto verifier = [](T ac, T ab, T bc) {
    RC_LOG() << "d(a, c) = " << texte(ac) << ", d(a, b) = " << texte(ab)
             << ", d(b, c) = " << texte(bc) << '\n';
    RC_ASSERT(ac <= (ab + bc) * (T{1} + T{16} * epsilon<T>));
  };
  rc::prop("C6 Vec2 : d(a, c) <= (d(a, b) + d(b, c)) × (1 + 16ε)", [verifier] {
    const auto a = tirer_vec2<T>();
    const auto b = tirer_vec2<T>();
    const auto c = tirer_vec2<T>();
    verifier(distance(a, c), distance(a, b), distance(b, c));
  });
  rc::prop("C6 Vec3 : d(a, c) <= (d(a, b) + d(b, c)) × (1 + 16ε)", [verifier] {
    const auto a = tirer_vec3<T>();
    const auto b = tirer_vec3<T>();
    const auto c = tirer_vec3<T>();
    verifier(distance(a, c), distance(a, b), distance(b, c));
  });
}

TEMPLATE_TEST_CASE("C7 orthogonalite du produit vectoriel", "[core][vecteur][C7]", float, double) {
  using T = TestType;
  rc::prop("C7 |(a × b) · a| <= 16ε‖a‖²‖b‖ et |(a × b) · b| <= 16ε‖a‖‖b‖²", [] {
    const auto a = tirer_vec3<T>();
    const auto b = tirer_vec3<T>();
    const Vec3<T> p = produit_vectoriel(a, b);
    const T na = norme(a);
    const T nb = norme(b);
    const T avec_a = produit_scalaire(p, a);
    const T avec_b = produit_scalaire(p, b);
    RC_LOG() << "a × b = " << texte(p) << ", (a × b) · a = " << texte(avec_a)
             << ", (a × b) · b = " << texte(avec_b) << '\n';
    RC_ASSERT(std::abs(avec_a) <= T{16} * epsilon<T> * na * na * nb);
    RC_ASSERT(std::abs(avec_b) <= T{16} * epsilon<T> * na * nb * nb);
  });
}

TEMPLATE_TEST_CASE("C8 normalisation d un vecteur non nul", "[core][vecteur][C8]", float, double) {
  using T = TestType;
  rc::prop("C8 Vec2 : longueur 1 et même direction", [] {
    const auto v = vec2(*gen_composantes_non_nulles<T, 2>());
    const Vec2<T> n = normalise(v);
    RC_LOG() << "normalise(v) = " << texte(n) << '\n';
    RC_ASSERT(std::abs(norme(n) - T{1}) <= T{8} * epsilon<T>);
    RC_ASSERT(produit_scalaire(n, v) > T{0});
    RC_ASSERT(std::abs(produit_vectoriel(n, v)) <= T{16} * epsilon<T> * norme(v));
  });
  rc::prop("C8 Vec3 : longueur 1 et même direction", [] {
    const auto v = vec3(*gen_composantes_non_nulles<T, 3>());
    const Vec3<T> n = normalise(v);
    RC_LOG() << "normalise(v) = " << texte(n) << '\n';
    RC_ASSERT(std::abs(norme(n) - T{1}) <= T{8} * epsilon<T>);
    RC_ASSERT(produit_scalaire(n, v) > T{0});
    RC_ASSERT(norme(produit_vectoriel(n, v)) <= T{16} * epsilon<T> * norme(v));
  });
}

TEMPLATE_TEST_CASE("C9 rotation", "[core][vecteur][C9]", float, double) {
  using T = TestType;

  rc::prop("C9 Vec2 : conserve la norme", [] {
    const auto v = tirer_vec2<T>();
    const T angle = *gen_angle<T>();
    const T n = norme(v);
    RC_ASSERT(std::abs(norme(rotation_z(v, angle)) - n) <= T{16} * epsilon<T> * n);
  });
  rc::prop("C9 Vec3 : conserve la norme et z exactement", [] {
    const auto v = tirer_vec3<T>();
    const T angle = *gen_angle<T>();
    const T n = norme(v);
    const Vec3<T> r = rotation_z(v, angle);
    RC_LOG() << "rotation_z(v, θ) = " << texte(r) << '\n';
    RC_ASSERT(std::abs(norme(r) - n) <= T{16} * epsilon<T> * n);
    RC_ASSERT(r.z == v.z);
  });
  rc::prop("C9 Vec2 : deux rotations d'angles α et β = une rotation d'angle α + β", [] {
    const auto v = tirer_vec2<T>();
    const T alpha = *gen_angle<T>();
    const T beta = *gen_angle<T>();
    const T somme = alpha + beta;
    RC_ASSERT(distance(rotation_z(rotation_z(v, alpha), beta), rotation_z(v, somme)) <=
              T{32} * epsilon<T> * norme(v));
  });
  rc::prop("C9 Vec3 : deux rotations d'angles α et β = une rotation d'angle α + β", [] {
    const auto v = tirer_vec3<T>();
    const T alpha = *gen_angle<T>();
    const T beta = *gen_angle<T>();
    const T somme = alpha + beta;
    RC_ASSERT(distance(rotation_z(rotation_z(v, alpha), beta), rotation_z(v, somme)) <=
              T{32} * epsilon<T> * norme(v));
  });
  rc::prop("C9 Vec2 : une rotation suivie de la rotation opposée rend le vecteur", [] {
    const auto v = tirer_vec2<T>();
    const T angle = *gen_angle<T>();
    RC_ASSERT(distance(rotation_z(rotation_z(v, angle), -angle), v) <=
              T{32} * epsilon<T> * norme(v));
  });
  rc::prop("C9 Vec3 : une rotation suivie de la rotation opposée rend le vecteur", [] {
    const auto v = tirer_vec3<T>();
    const T angle = *gen_angle<T>();
    RC_ASSERT(distance(rotation_z(rotation_z(v, angle), -angle), v) <=
              T{32} * epsilon<T> * norme(v));
  });
}
