// SPDX-License-Identifier: MIT
// Grandeurs typées (tranche T0.4, interface Q) : valeurs exactes (C10), temps neuronal et
// écologique et facteur K (C13), transparence et conversions de durées sur le domaine des
// grandeurs (C14), constantes de compilation (C15).

#include <cmath>
#include <limits>
#include <stdexcept>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/quantity.hpp"
#include "test_helpers.hpp"

namespace {

using alife::core::EcologicalDuration;
using alife::core::NeuralDuration;
using alife::core::Energy;
using alife::core::KFactor;
using alife::core::Power;
using alife::core::Quantity;
using alife::core::to_ecological;
using alife::core::to_neural;
using alife::core::tests::epsilon;
using alife::core::tests::gen_duration;
using alife::core::tests::gen_nonzero_duration;
using alife::core::tests::gen_k;
using alife::core::tests::gen_value;
using alife::core::tests::gen_nonzero_value;
using alife::core::tests::to_text;
namespace unit = alife::core::unit;

/// Égalité exacte des valeurs, avec les deux nombres dans le journal de RapidCheck en cas
/// d'échec.
template <class T>
void require_equal(T actual, T expected) {
  RC_LOG() << "obtenu " << to_text(actual) << ", attendu " << to_text(expected) << '\n';
  RC_ASSERT(actual == expected);
}

}  // namespace

// --- C10 : valeurs exactes ----------------------------------------------------------------------

// Passe dès la porte : constructeur, valeur() et comparaisons par défaut sont déjà écrits.
TEMPLATE_TEST_CASE("C10 grandeurs - valeur par defaut valeur et comparaisons",
                   "[core][quantite][C10]", float, double) {
  using T = TestType;
  using Q = Quantity<unit::Joule, T>;

  SECTION("C10 grandeur par défaut nulle") {
    const Q q;
    CHECK(q.value() == T{0});
    CHECK(Q{}.value() == T{0});
  }

  SECTION("C10 valeur() rend le nombre donné") {
    CHECK(Q{static_cast<T>(2.5)}.value() == static_cast<T>(2.5));
    CHECK(Q{-T{3}}.value() == -T{3});
    CHECK(Energy{2.5}.value() == 2.5);
  }

  SECTION("C10 comparaisons") {
    const Q one{T{1}};
    const Q two{T{2}};
    const Q minus_one{-T{1}};
    CHECK(one == Q{T{1}});
    CHECK_FALSE(one == two);
    CHECK(one != two);
    CHECK_FALSE(one != Q{T{1}});
    CHECK(one < two);
    CHECK_FALSE(two < one);
    CHECK(minus_one < one);
    CHECK(one <= two);
    CHECK(one <= Q{T{1}});
    CHECK_FALSE(two <= one);
    CHECK(two > one);
    CHECK_FALSE(one > two);
    CHECK(two >= one);
    CHECK(two >= Q{T{2}});
    CHECK_FALSE(one >= two);
  }
}

TEMPLATE_TEST_CASE("C10 grandeurs - operations sur des valeurs exactes", "[core][quantite][C10]",
                   float, double) {
  using T = TestType;
  using Q = Quantity<unit::Joule, T>;

  SECTION("C10 somme, différence, opposé") {
    CHECK(Q{static_cast<T>(1.5)} + Q{static_cast<T>(2.25)} == Q{static_cast<T>(3.75)});
    CHECK(Q{static_cast<T>(3.75)} - Q{static_cast<T>(1.5)} == Q{static_cast<T>(2.25)});
    CHECK(-Q{T{2}} == Q{-T{2}});
  }

  SECTION("C10 produit et division par un nombre, rapport de deux grandeurs") {
    CHECK(Q{static_cast<T>(1.5)} * T{2} == Q{T{3}});
    CHECK(T{2} * Q{static_cast<T>(1.5)} == Q{T{3}});
    CHECK(Q{T{3}} / T{2} == Q{static_cast<T>(1.5)});
    CHECK(Q{T{6}} / Q{T{3}} == T{2});
    CHECK(Energy{6} / Energy{3} == 2.0);
  }

  SECTION("C10 opérations composées") {
    Q q{static_cast<T>(1.5)};
    const Q& r1 = (q += Q{static_cast<T>(2.25)});
    CHECK(&r1 == &q);
    CHECK(q == Q{static_cast<T>(3.75)});
    const Q& r2 = (q -= Q{static_cast<T>(0.75)});
    CHECK(&r2 == &q);
    CHECK(q == Q{T{3}});
    const Q& r3 = (q *= T{2});
    CHECK(&r3 == &q);
    CHECK(q == Q{T{6}});
    const Q& r4 = (q /= T{4});
    CHECK(&r4 == &q);
    CHECK(q == Q{static_cast<T>(1.5)});
  }
}

TEST_CASE("C10 grandeurs - operations entre unites", "[core][quantite][C10]") {
  CHECK(Energy{6} / EcologicalDuration{2} == Power{3});
  CHECK(Power{3} * EcologicalDuration{2} == Energy{6});
  CHECK(EcologicalDuration{2} * Power{3} == Energy{6});
  CHECK(Energy{6} / Power{3} == EcologicalDuration{2});
}

// --- C13 : temps neuronal et écologique, facteur K ----------------------------------------------

// Passe dès la porte : le constructeur des squelettes conserve la valeur sans la vérifier.
TEST_CASE("C13 FacteurK - valeurs acceptees", "[core][quantite][C13]") {
  CHECK(KFactor{360}.value() == 360.0);

  const double smallest = std::numeric_limits<double>::denorm_min();
  const double largest = std::numeric_limits<double>::max();
  CHECK_NOTHROW(KFactor{smallest});
  CHECK_NOTHROW(KFactor{largest});
  CHECK(KFactor{smallest}.value() == smallest);
  CHECK(KFactor{largest}.value() == largest);
}

TEST_CASE("C13 FacteurK - valeurs refusees", "[core][quantite][C13]") {
  const double infinity = std::numeric_limits<double>::infinity();
  const double values[] = {0.0,
                            -0.0,
                            -1.0,
                            infinity,
                            -infinity,
                            std::numeric_limits<double>::quiet_NaN(),
                            -std::numeric_limits<double>::denorm_min()};
  for (const double value : values) {
    INFO("K = " << to_text(value));
    CHECK_THROWS_AS(KFactor{value}, std::invalid_argument);
  }
}

TEST_CASE("C13 temps neuronal et ecologique - conversions exactes avec K = 360",
          "[core][quantite][C13]") {
  const KFactor k{360};
  CHECK(to_ecological(NeuralDuration{240}, k) == EcologicalDuration{86400});
  CHECK(to_ecological(NeuralDuration{1}, k) == EcologicalDuration{360});
  CHECK(to_neural(EcologicalDuration{86400}, k) == NeuralDuration{240});
}

// --- C14 : transparence, conversions de durées --------------------------------------------------

TEMPLATE_TEST_CASE("C14 grandeurs - transparence des operations de meme unite",
                   "[core][quantite][C14]", float, double) {
  using T = TestType;
  using Q = Quantity<unit::Meter, T>;

  rc::prop("C14 a + b", [] {
    const T a = *gen_value<T>();
    const T b = *gen_value<T>();
    require_equal((Q{a} + Q{b}).value(), a + b);
  });
  rc::prop("C14 a - b", [] {
    const T a = *gen_value<T>();
    const T b = *gen_value<T>();
    require_equal((Q{a} - Q{b}).value(), a - b);
  });
  rc::prop("C14 -q", [] {
    const T a = *gen_value<T>();
    require_equal((-Q{a}).value(), -a);
  });
  rc::prop("C14 q * k et k * q", [] {
    const T a = *gen_value<T>();
    const T k = *gen_value<T>();
    require_equal((Q{a} * k).value(), a * k);
    require_equal((k * Q{a}).value(), k * a);
  });
  rc::prop("C14 q / k", [] {
    const T a = *gen_value<T>();
    const T k = *gen_nonzero_value<T>();
    require_equal((Q{a} / k).value(), a / k);
  });
  rc::prop("C14 rapport a / b", [] {
    const T a = *gen_value<T>();
    const T b = *gen_nonzero_value<T>();
    require_equal(Q{a} / Q{b}, a / b);
  });
  rc::prop("C14 opérations composées", [] {
    const T a = *gen_value<T>();
    const T b = *gen_value<T>();
    const T k = *gen_nonzero_value<T>();
    Q q{a};
    q += Q{b};
    require_equal(q.value(), a + b);
    q = Q{a};
    q -= Q{b};
    require_equal(q.value(), a - b);
    q = Q{a};
    q *= k;
    require_equal(q.value(), a * k);
    q = Q{a};
    q /= k;
    require_equal(q.value(), a / k);
  });
}

TEST_CASE("C14 grandeurs - transparence entre unites et des conversions de durees",
          "[core][quantite][C14]") {
  rc::prop("C14 énergie / durée écologique", [] {
    const double e = *gen_value<double>();
    const double t = *gen_nonzero_duration<double>();
    require_equal((Energy{e} / EcologicalDuration{t}).value(), e / t);
  });
  rc::prop("C14 puissance × durée écologique, dans les deux ordres", [] {
    const double p = *gen_value<double>();
    const double t = *gen_duration<double>();
    require_equal((Power{p} * EcologicalDuration{t}).value(), p * t);
    require_equal((EcologicalDuration{t} * Power{p}).value(), t * p);
  });
  rc::prop("C14 énergie / puissance", [] {
    const double e = *gen_value<double>();
    const double p = *gen_nonzero_value<double>();
    require_equal((Energy{e} / Power{p}).value(), e / p);
  });
  rc::prop("C14 vers_ecologique : d × K", [] {
    const double d = *gen_duration<double>();
    const double k = *gen_k();
    require_equal(to_ecological(NeuralDuration{d}, KFactor{k}).value(), d * k);
  });
  rc::prop("C14 vers_neuronale : d ÷ K", [] {
    const double d = *gen_duration<double>();
    const double k = *gen_k();
    require_equal(to_neural(EcologicalDuration{d}, KFactor{k}).value(), d / k);
  });
}

TEST_CASE("C14 conversions de durees - croissance et aller-retour", "[core][quantite][C14]") {
  rc::prop("C14 vers_ecologique est croissante", [] {
    const double d1 = *gen_duration<double>();
    const double d2 = *gen_duration<double>();
    const KFactor k{*gen_k()};
    const double smaller = d1 < d2 ? d1 : d2;
    const double larger = d1 < d2 ? d2 : d1;
    RC_ASSERT(to_ecological(NeuralDuration{smaller}, k) <=
              to_ecological(NeuralDuration{larger}, k));
  });
  rc::prop("C14 vers_neuronale est croissante", [] {
    const double d1 = *gen_duration<double>();
    const double d2 = *gen_duration<double>();
    const KFactor k{*gen_k()};
    const double smaller = d1 < d2 ? d1 : d2;
    const double larger = d1 < d2 ? d2 : d1;
    RC_ASSERT(to_neural(EcologicalDuration{smaller}, k) <=
              to_neural(EcologicalDuration{larger}, k));
  });
  rc::prop("C14 aller-retour par K, à 2ε × d près", [] {
    const double d = *gen_duration<double>();
    const KFactor k{*gen_k()};
    const double round_trip = to_neural(to_ecological(NeuralDuration{d}, k), k).value();
    RC_LOG() << "d = " << to_text(d) << ", retour = " << to_text(round_trip) << '\n';
    RC_ASSERT(std::abs(round_trip - d) <= 2.0 * epsilon<double> * d);
  });
}

// --- C15 : constantes de compilation (grandeurs) ------------------------------------------------

TEMPLATE_TEST_CASE("C15 grandeurs - constantes de compilation", "[core][quantite][C15]", float,
                   double) {
  using T = TestType;
  using Q = Quantity<unit::Joule, T>;

  constexpr Q a{static_cast<T>(1.5)};
  constexpr Q b{static_cast<T>(2.25)};
  constexpr T value = a.value();
  constexpr Q zero{};
  constexpr Q sum = a + b;
  constexpr Q difference = b - a;
  constexpr Q opposite = -a;
  constexpr Q product_right = a * T{2};
  constexpr Q product_left = T{2} * a;
  constexpr Q quotient = b / T{3};
  constexpr T ratio = Q{T{6}} / Q{T{3}};
  constexpr Q add_assign = [] {
    Q q{static_cast<T>(1.5)};
    q += Q{static_cast<T>(2.25)};
    return q;
  }();
  constexpr Q subtract_assign = [] {
    Q q{static_cast<T>(3.75)};
    q -= Q{static_cast<T>(0.75)};
    return q;
  }();
  constexpr Q multiplication = [] {
    Q q{T{3}};
    q *= T{2};
    return q;
  }();
  constexpr Q division = [] {
    Q q{T{6}};
    q /= T{4};
    return q;
  }();

  CHECK(value == static_cast<T>(1.5));
  CHECK(zero.value() == T{0});
  CHECK(sum == Q{static_cast<T>(3.75)});
  CHECK(difference == Q{static_cast<T>(0.75)});
  CHECK(opposite == Q{-static_cast<T>(1.5)});
  CHECK(product_right == Q{T{3}});
  CHECK(product_left == Q{T{3}});
  CHECK(quotient == Q{static_cast<T>(0.75)});
  CHECK(ratio == T{2});
  CHECK(add_assign == Q{static_cast<T>(3.75)});
  CHECK(subtract_assign == Q{T{3}});
  CHECK(multiplication == Q{T{6}});
  CHECK(division == Q{static_cast<T>(1.5)});
}

TEST_CASE("C15 grandeurs entre unites et conversions de durees - constantes de compilation",
          "[core][quantite][C15]") {
  constexpr Power power = Energy{6} / EcologicalDuration{2};
  constexpr Energy energy_pt = Power{3} * EcologicalDuration{2};
  constexpr Energy energy_tp = EcologicalDuration{2} * Power{3};
  constexpr EcologicalDuration duration = Energy{6} / Power{3};
  constexpr KFactor k{360};
  constexpr EcologicalDuration ecological = to_ecological(NeuralDuration{240}, k);
  constexpr NeuralDuration neural = to_neural(EcologicalDuration{86400}, k);

  CHECK(power == Power{3});
  CHECK(energy_pt == Energy{6});
  CHECK(energy_tp == Energy{6});
  CHECK(duration == EcologicalDuration{2});
  CHECK(ecological == EcologicalDuration{86400});
  CHECK(neural == NeuralDuration{240});
}

// Passe dès la porte : le constructeur des squelettes conserve la valeur.
TEST_CASE("C15 FacteurK - constante de compilation", "[core][quantite][C15]") {
  constexpr KFactor k{360};
  constexpr double value = k.value();
  CHECK(value == 360.0);
}
