// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique core (tranche T0.4) :
//   - affichage des types de core par Catch2 (la bibliothèque n'en fournit pas) ;
//   - générateurs RapidCheck des domaines de la fiche de tranche (section 1, « Invariants »).
//
// Aucun <random> ni horloge : RapidCheck tire avec la graine fixe du projet (variable
// d'environnement RC_PARAMS, posée par alife_add_brick). Les générateurs ramènent des entiers à
// l'échelle voulue. Ils sont figés à la taille nominale de RapidCheck (100), pour que tout le
// domaine soit parcouru dès le premier cas, au lieu de valeurs proches du minimum au début.

#include <array>
#include <cstddef>
#include <limits>
#include <numbers>
#include <sstream>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"

namespace alife::core::tests {

/// ε de la fiche : std::numeric_limits<T>::epsilon().
template <class T>
inline constexpr T epsilon = std::numeric_limits<T>::epsilon();

/// Copie lue dans une variable volatile : valeur inconnue du compilateur (note sur C2), qui ne
/// peut donc pas calculer sin ou cos à la compilation.
template <class T>
T hide_from_compiler(T value) {
  volatile T copy = value;
  return copy;
}

// --- Affichage ----------------------------------------------------------------------------------

/// Nombre écrit avec tous ses chiffres significatifs (deux valeurs différentes s'écrivent
/// différemment).
template <class T>
std::string to_text(T number) {
  std::ostringstream stream;
  stream.precision(std::numeric_limits<T>::max_digits10);
  stream << number;
  return stream.str();
}

template <class T>
std::string to_text(Vec2<T> v) {
  return "{" + to_text(v.x) + ", " + to_text(v.y) + "}";
}

template <class T>
std::string to_text(Vec3<T> v) {
  return "{" + to_text(v.x) + ", " + to_text(v.y) + ", " + to_text(v.z) + "}";
}

// --- Domaines (fiche, section 1, « Invariants ») ------------------------------------------------

/// mantisse × 10^exposant, calculé en double par une seule multiplication ou division par une
/// puissance de dix exacte (|exposant| ≤ 22).
inline double decimal(int mantissa, int exponent) {
  double power = 1.0;
  const int factor_count = exponent < 0 ? -exponent : exponent;
  for (int i = 0; i < factor_count; ++i) {
    power *= 10.0;
  }
  const auto m = static_cast<double>(mantissa);
  return exponent < 0 ? m / power : m * power;
}

/// Nombre nul (un tirage sur neuf environ, si `with_zero`), ou de valeur absolue
/// m × 10^e, m entier de 1001 à 9999 et e entier de `min_exponent` à `max_exponent` : valeur
/// absolue comprise entre 1,001 × 10^min_exponent et 9,999 × 10^max_exponent. Négatif une fois
/// sur deux environ si `with_negatives`.
template <class T>
rc::Gen<T> gen_decimal(int min_exponent, int max_exponent, bool with_zero, bool with_negatives) {
  return rc::gen::resize(100, rc::gen::apply(
                                  [=](int choice, int mantissa, int exponent) {
                                    if (with_zero && choice == 0) {
                                      return T{0};
                                    }
                                    const double magnitude = decimal(mantissa, exponent);
                                    const bool negative = with_negatives && choice % 2 == 1;
                                    return static_cast<T>(negative ? -magnitude : magnitude);
                                  },
                                  rc::gen::inRange(0, 9), rc::gen::inRange(1001, 10000),
                                  rc::gen::inRange(min_exponent, max_exponent + 1)));
}

/// Domaine D : coordonnée nulle, ou de valeur absolue comprise entre 1e-3 et 1e3
/// (1,001e-3 à 999,9).
template <class T>
rc::Gen<T> gen_coordinate() {
  return gen_decimal<T>(-6, -1, true, true);
}

/// Domaine D : nombre (facteur) de même forme qu'une coordonnée.
template <class T>
rc::Gen<T> gen_number() {
  return gen_coordinate<T>();
}

/// Domaine D : nombre non nul (diviseur).
template <class T>
rc::Gen<T> gen_nonzero_number() {
  return gen_decimal<T>(-6, -1, false, true);
}

/// Domaine D : angle dans [-pi, pi], k × pi / 10^6 pour k entier de -10^6 à 10^6.
template <class T>
rc::Gen<T> gen_angle() {
  return rc::gen::resize(
      100, rc::gen::map(rc::gen::inRange(-1000000, 1000001), [](int k) {
        return static_cast<T>(std::numbers::pi * (static_cast<double>(k) / 1.0e6));
      }));
}

/// Composantes d'un vecteur du domaine D (tableau : RapidCheck sait l'afficher).
template <class T, std::size_t N>
rc::Gen<std::array<T, N>> gen_components() {
  return rc::gen::container<std::array<T, N>>(gen_coordinate<T>());
}

/// Composantes d'un vecteur non nul du domaine D (propriétés de normalisation).
template <class T, std::size_t N>
rc::Gen<std::array<T, N>> gen_nonzero_components() {
  return rc::gen::suchThat(gen_components<T, N>(), [](const std::array<T, N>& c) {
    for (const T component : c) {
      if (component != T{0}) {
        return true;
      }
    }
    return false;
  });
}

template <class T>
Vec2<T> vec2(const std::array<T, 2>& c) {
  return {c[0], c[1]};
}

template <class T>
Vec3<T> vec3(const std::array<T, 3>& c) {
  return {c[0], c[1], c[2]};
}

/// Domaine des grandeurs : valeur nulle, ou de valeur absolue comprise entre 1e-12 et 1e12.
template <class T>
rc::Gen<T> gen_value() {
  return gen_decimal<T>(-15, 8, true, true);
}

/// Domaine des grandeurs : diviseur non nul, de valeur absolue comprise entre 1e-12 et 1e12.
template <class T>
rc::Gen<T> gen_nonzero_value() {
  return gen_decimal<T>(-15, 8, false, true);
}

/// Domaine des grandeurs : durée nulle ou comprise entre 1e-6 et 1e9.
template <class T>
rc::Gen<T> gen_duration() {
  return gen_decimal<T>(-9, 5, true, false);
}

/// Domaine des grandeurs : durée non nulle (diviseur), comprise entre 1e-6 et 1e9.
template <class T>
rc::Gen<T> gen_nonzero_duration() {
  return gen_decimal<T>(-9, 5, false, false);
}

/// Domaine des grandeurs : K compris entre 1e-3 et 1e4.
inline rc::Gen<double> gen_k() {
  return gen_decimal<double>(-6, 0, false, false);
}

}  // namespace alife::core::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <class T>
struct StringMaker<alife::core::Vec2<T>> {
  static std::string convert(const alife::core::Vec2<T>& v) {
    return alife::core::tests::to_text(v);
  }
};

template <class T>
struct StringMaker<alife::core::Vec3<T>> {
  static std::string convert(const alife::core::Vec3<T>& v) {
    return alife::core::tests::to_text(v);
  }
};

template <class U, class T>
struct StringMaker<alife::core::Quantity<U, T>> {
  static std::string convert(const alife::core::Quantity<U, T>& q) {
    return "Quantity{" + alife::core::tests::to_text(q.value()) + "}";
  }
};

template <>
struct StringMaker<alife::core::EntityId> {
  static std::string convert(const alife::core::EntityId& id) {
    return "EntityId{" + std::to_string(id.value) + "}";
  }
};

template <>
struct StringMaker<alife::core::IdGenerator::State> {
  static std::string convert(const alife::core::IdGenerator::State& state) {
    return "State{" + std::to_string(state.last) + "}";
  }
};

}  // namespace Catch
