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

#include "alife/core/vecteur.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::Vec2;
using alife::core::Vec3;
using alife::core::tests::epsilon;
using alife::core::tests::inconnu_du_compilateur;

/// Chaque composante de `obtenu` est à `tolerance` près de celle de `attendu`.
template <class T>
void verifier_proche(Vec2<T> obtenu, Vec2<T> attendu, T tolerance) {
  INFO("obtenu " << alife::core::tests::texte(obtenu) << ", attendu "
                 << alife::core::tests::texte(attendu));
  CHECK(std::abs(obtenu.x - attendu.x) <= tolerance);
  CHECK(std::abs(obtenu.y - attendu.y) <= tolerance);
}

template <class T>
void verifier_proche(Vec3<T> obtenu, Vec3<T> attendu, T tolerance) {
  INFO("obtenu " << alife::core::tests::texte(obtenu) << ", attendu "
                 << alife::core::tests::texte(attendu));
  CHECK(std::abs(obtenu.x - attendu.x) <= tolerance);
  CHECK(std::abs(obtenu.y - attendu.y) <= tolerance);
  CHECK(obtenu.z == attendu.z);  // z inchangé exactement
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
    CHECK(produit_scalaire(Vec3<T>{1, 2, 3}, Vec3<T>{4, 5, 6}) == T{32});
    CHECK(produit_scalaire(Vec2<T>{1, 2}, Vec2<T>{3, 4}) == T{11});
  }

  SECTION("C1 produit vectoriel : repère direct") {
    const Vec3<T> x{1, 0, 0};
    const Vec3<T> y{0, 1, 0};
    const Vec3<T> z{0, 0, 1};
    CHECK(produit_vectoriel(x, y) == z);
    CHECK(produit_vectoriel(y, z) == x);
    CHECK(produit_vectoriel(z, x) == y);
    CHECK(produit_vectoriel(Vec2<T>{1, 0}, Vec2<T>{0, 1}) == T{1});
    // Valeurs quelconques, exactes : formule de la table F.
    CHECK(produit_vectoriel(Vec3<T>{1, 2, 3}, Vec3<T>{4, 5, 6}) == Vec3<T>{-3, 6, -3});
    CHECK(produit_vectoriel(Vec2<T>{1, 2}, Vec2<T>{3, 4}) == T{-2});
  }

  SECTION("C1 norme et norme au carré") {
    CHECK(norme(Vec3<T>{3, 4, 0}) == T{5});
    CHECK(norme_carree(Vec3<T>{3, 4, 0}) == T{25});
    CHECK(norme(Vec2<T>{3, 4}) == T{5});
    CHECK(norme_carree(Vec2<T>{3, 4}) == T{25});
  }

  SECTION("C1 distance et distance au carré") {
    CHECK(distance(Vec3<T>{1, 2, 3}, Vec3<T>{4, 6, 3}) == T{5});
    CHECK(distance_carree(Vec3<T>{1, 2, 3}, Vec3<T>{4, 6, 3}) == T{25});
    CHECK(distance(Vec2<T>{1, 2}, Vec2<T>{4, 6}) == T{5});
    CHECK(distance_carree(Vec2<T>{1, 2}, Vec2<T>{4, 6}) == T{25});
  }

  SECTION("C1 normalisation") {
    CHECK(normalise(Vec3<T>{3, 4, 0}) == Vec3<T>{T{3} / T{5}, T{4} / T{5}, T{0}});
    CHECK(normalise(Vec3<T>{0, 0, 2}) == Vec3<T>{0, 0, 1});
    CHECK(normalise(Vec2<T>{3, 4}) == Vec2<T>{T{3} / T{5}, T{4} / T{5}});
    CHECK(normalise(Vec2<T>{0, -2}) == Vec2<T>{0, -1});
  }

  SECTION("C1 passage du plan à l'espace et retour") {
    CHECK(en_3d(Vec2<T>{1, 2}) == Vec3<T>{1, 2, 0});
    CHECK(en_3d(Vec2<T>{1, 2}, T{3}) == Vec3<T>{1, 2, 3});
    CHECK(horizontal(Vec3<T>{1, 2, 3}) == Vec2<T>{1, 2});
  }
}

// --- C2 : rotation et convention d'axes ---------------------------------------------------------

TEMPLATE_TEST_CASE("C2 rotation - angle nul : identite exacte", "[core][vecteur][C2]", float,
                   double) {
  using T = TestType;
  // Angle inconnu du compilateur (note sur C2) : sin et cos sont calculés à l'exécution.
  const T zero = inconnu_du_compilateur(T{0});

  SECTION("C2 vecteurs choisis, composantes nulles de signe quelconque") {
    const Vec2<T> vecteurs2[] = {{1, 2}, {-3, 5}, {0, -7}, {-T{0}, -2}, {5, -T{0}}, {0, 0}};
    for (const Vec2<T>& v : vecteurs2) {
      CHECK(rotation_z(v, zero) == v);
    }
    const Vec3<T> vecteurs3[] = {{1, 2, 3}, {-3, 5, -1}, {0, -7, 2}, {-T{0}, -2, 0}, {5, -T{0}, 4}};
    for (const Vec3<T>& v : vecteurs3) {
      CHECK(rotation_z(v, zero) == v);
    }
  }

  SECTION("C2 vecteurs générés dans le domaine D") {
    rc::prop("C2 Vec2 : rotation d'angle nul = identité", [] {
      const Vec2<T> v = alife::core::tests::vec2(*alife::core::tests::gen_composantes<T, 2>());
      const Vec2<T> r = rotation_z(v, inconnu_du_compilateur(T{0}));
      RC_LOG() << "obtenu " << alife::core::tests::texte(r) << '\n';
      RC_ASSERT(r.x == v.x);
      RC_ASSERT(r.y == v.y);
    });
    rc::prop("C2 Vec3 : rotation d'angle nul = identité", [] {
      const Vec3<T> v = alife::core::tests::vec3(*alife::core::tests::gen_composantes<T, 3>());
      const Vec3<T> r = rotation_z(v, inconnu_du_compilateur(T{0}));
      RC_LOG() << "obtenu " << alife::core::tests::texte(r) << '\n';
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
    verifier_proche(rotation_z(Vec3<T>{1, 0, 0}, pi / T{2}), Vec3<T>{0, 1, 0}, tolerance);
    verifier_proche(rotation_z(Vec3<T>{0, 1, 0}, pi / T{2}), Vec3<T>{-1, 0, 0}, tolerance);
    verifier_proche(rotation_z(Vec3<T>{1, 0, 0}, -pi / T{2}), Vec3<T>{0, -1, 0}, tolerance);
    verifier_proche(rotation_z(Vec3<T>{1, 0, 0}, pi), Vec3<T>{-1, 0, 0}, tolerance);
    // z non nul : inchangé exactement.
    verifier_proche(rotation_z(Vec3<T>{1, 0, 7}, pi / T{2}), Vec3<T>{0, 1, 7}, tolerance);
    verifier_proche(rotation_z(Vec3<T>{0, 1, -T{3} / T{4}}, pi), Vec3<T>{0, -1, -T{3} / T{4}},
                    tolerance);
  }

  SECTION("C2 Vec2 : un angle positif tourne de X vers Y") {
    verifier_proche(rotation_z(Vec2<T>{1, 0}, pi / T{2}), Vec2<T>{0, 1}, tolerance);
    verifier_proche(rotation_z(Vec2<T>{0, 1}, pi / T{2}), Vec2<T>{-1, 0}, tolerance);
    verifier_proche(rotation_z(Vec2<T>{1, 0}, -pi / T{2}), Vec2<T>{0, -1}, tolerance);
    verifier_proche(rotation_z(Vec2<T>{1, 0}, pi), Vec2<T>{-1, 0}, tolerance);
  }
}

TEMPLATE_TEST_CASE("C2 rotation - le plan et l espace concordent", "[core][vecteur][C2]", float,
                   double) {
  using T = TestType;
  rc::prop("C2 horizontal(rotation_z(en_3d(v, z), θ)) == rotation_z(v, θ)", [] {
    const Vec2<T> v = alife::core::tests::vec2(*alife::core::tests::gen_composantes<T, 2>());
    const T z = *alife::core::tests::gen_coordonnee<T>();
    const T angle = *alife::core::tests::gen_angle<T>();
    const Vec2<T> par_l_espace = horizontal(rotation_z(en_3d(v, z), angle));
    const Vec2<T> dans_le_plan = rotation_z(v, angle);
    RC_LOG() << "par l'espace " << alife::core::tests::texte(par_l_espace) << ", dans le plan "
             << alife::core::tests::texte(dans_le_plan) << '\n';
    RC_ASSERT(par_l_espace.x == dans_le_plan.x);
    RC_ASSERT(par_l_espace.y == dans_le_plan.y);
  });
}

// --- C3 : vecteur nul ---------------------------------------------------------------------------

TEMPLATE_TEST_CASE("C3 vecteur nul", "[core][vecteur][C3]", float, double) {
  using T = TestType;
  const Vec2<T> nul2{};
  const Vec3<T> nul3{};

  SECTION("C3 normaliser le vecteur nul donne le vecteur nul") {
    CHECK(normalise(nul2) == nul2);
    CHECK(normalise(Vec2<T>{-T{0}, -T{0}}) == nul2);
    CHECK(normalise(nul3) == nul3);
    CHECK(normalise(Vec3<T>{-T{0}, -T{0}, -T{0}}) == nul3);
  }

  SECTION("C3 norme du vecteur nul") {
    CHECK(norme(nul2) == T{0});
    CHECK(norme(nul3) == T{0});
    CHECK(norme_carree(nul2) == T{0});
    CHECK(norme_carree(nul3) == T{0});
  }

  SECTION("C3 distance d'un vecteur à lui-même") {
    const Vec2<T> a2{T{3} / T{2}, -2};
    const Vec3<T> a3{3, -4, 12};
    CHECK(distance(a2, a2) == T{0});
    CHECK(distance(a3, a3) == T{0});
    CHECK(distance(nul2, nul2) == T{0});
    CHECK(distance(nul3, nul3) == T{0});
  }

  SECTION("C3 produit vectoriel d'un vecteur par lui-même") {
    const Vec2<T> a2{T{3} / T{2}, -2};
    const Vec3<T> a3{3, -4, 12};
    CHECK(produit_vectoriel(a2, a2) == T{0});
    CHECK(produit_vectoriel(a3, a3) == nul3);
  }

  // Contrat de normalise (table F, en-tête) : vecteur nul dès que norme_carree(v) == 0.
  SECTION("C3 vecteur trop petit pour que le carré de sa norme soit représentable") {
    const T minuscule = std::numeric_limits<T>::denorm_min();
    const T petit = std::numeric_limits<T>::min();
    CHECK(normalise(Vec2<T>{minuscule, -minuscule}) == nul2);
    CHECK(normalise(Vec2<T>{petit, petit}) == nul2);
    CHECK(normalise(Vec3<T>{minuscule, 0, -minuscule}) == nul3);
    CHECK(normalise(Vec3<T>{petit, petit, petit}) == nul3);
  }

  // Contrat de normalise (en-tête) : jamais de NaN pour une entrée finie.
  SECTION("C3 jamais de NaN pour une entrée finie") {
    const T grand = std::numeric_limits<T>::max();
    const Vec2<T> r2 = normalise(Vec2<T>{grand, -grand});
    const Vec3<T> r3 = normalise(Vec3<T>{grand, grand, -grand});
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
    constexpr Vec2<T> somme = a + b;
    constexpr Vec2<T> difference = b - a;
    constexpr Vec2<T> oppose = -a;
    constexpr Vec2<T> produit_droite = a * T{2};
    constexpr Vec2<T> produit_gauche = T{2} * a;
    constexpr Vec2<T> quotient = Vec2<T>{2, 4} / T{2};
    constexpr Vec2<T> ajout = [] {
      Vec2<T> v{1, 2};
      v += Vec2<T>{3, 5};
      return v;
    }();
    constexpr Vec2<T> retrait = [] {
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
    constexpr T scalaire = produit_scalaire(a, b);
    constexpr T vectoriel = produit_vectoriel(a, b);
    constexpr T carre = norme_carree(a);
    constexpr T distance_au_carre = distance_carree(a, b);
    constexpr Vec3<T> espace = en_3d(a);
    constexpr Vec3<T> espace_haut = en_3d(a, T{4});
    constexpr Vec2<T> plan = horizontal(Vec3<T>{1, 2, 3});

    CHECK(somme == Vec2<T>{4, 7});
    CHECK(difference == Vec2<T>{2, 3});
    CHECK(oppose == Vec2<T>{-1, -2});
    CHECK(produit_droite == Vec2<T>{2, 4});
    CHECK(produit_gauche == Vec2<T>{2, 4});
    CHECK(quotient == Vec2<T>{1, 2});
    CHECK(ajout == Vec2<T>{4, 7});
    CHECK(retrait == Vec2<T>{3, 6});
    CHECK(multiplication == Vec2<T>{6, 12});
    CHECK(division == Vec2<T>{2, 4});
    CHECK(scalaire == T{13});
    CHECK(vectoriel == T{-1});
    CHECK(carre == T{5});
    CHECK(distance_au_carre == T{13});
    CHECK(espace == Vec3<T>{1, 2, 0});
    CHECK(espace_haut == Vec3<T>{1, 2, 4});
    CHECK(plan == Vec2<T>{1, 2});
  }

  SECTION("C15 Vec3") {
    constexpr Vec3<T> a{1, 2, 3};
    constexpr Vec3<T> b{4, 6, 3};
    constexpr Vec3<T> somme = a + b;
    constexpr Vec3<T> difference = b - a;
    constexpr Vec3<T> oppose = -a;
    constexpr Vec3<T> produit_droite = a * T{2};
    constexpr Vec3<T> produit_gauche = T{2} * a;
    constexpr Vec3<T> quotient = Vec3<T>{2, 4, 6} / T{2};
    constexpr Vec3<T> ajout = [] {
      Vec3<T> v{1, 2, 3};
      v += Vec3<T>{3, 5, 7};
      return v;
    }();
    constexpr Vec3<T> retrait = [] {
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
    constexpr T scalaire = produit_scalaire(a, Vec3<T>{4, 5, 6});
    constexpr Vec3<T> vectoriel = produit_vectoriel(a, Vec3<T>{4, 5, 6});
    constexpr T carre = norme_carree(a);
    constexpr T distance_au_carre = distance_carree(a, b);

    CHECK(somme == Vec3<T>{5, 8, 6});
    CHECK(difference == Vec3<T>{3, 4, 0});
    CHECK(oppose == Vec3<T>{-1, -2, -3});
    CHECK(produit_droite == Vec3<T>{2, 4, 6});
    CHECK(produit_gauche == Vec3<T>{2, 4, 6});
    CHECK(quotient == Vec3<T>{1, 2, 3});
    CHECK(ajout == Vec3<T>{4, 7, 10});
    CHECK(retrait == Vec3<T>{3, 6, 9});
    CHECK(multiplication == Vec3<T>{6, 12, 18});
    CHECK(division == Vec3<T>{2, 4, 6});
    CHECK(scalaire == T{32});
    CHECK(vectoriel == Vec3<T>{-3, 6, -3});
    CHECK(carre == T{14});
    CHECK(distance_au_carre == T{25});
  }
}
