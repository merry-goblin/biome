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

#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/vecteur.hpp"

namespace alife::core::tests {

/// ε de la fiche : std::numeric_limits<T>::epsilon().
template <class T>
inline constexpr T epsilon = std::numeric_limits<T>::epsilon();

/// Copie lue dans une variable volatile : valeur inconnue du compilateur (note sur C2), qui ne
/// peut donc pas calculer sin ou cos à la compilation.
template <class T>
T inconnu_du_compilateur(T valeur) {
  volatile T copie = valeur;
  return copie;
}

// --- Affichage ----------------------------------------------------------------------------------

/// Nombre écrit avec tous ses chiffres significatifs (deux valeurs différentes s'écrivent
/// différemment).
template <class T>
std::string texte(T nombre) {
  std::ostringstream flux;
  flux.precision(std::numeric_limits<T>::max_digits10);
  flux << nombre;
  return flux.str();
}

template <class T>
std::string texte(Vec2<T> v) {
  return "{" + texte(v.x) + ", " + texte(v.y) + "}";
}

template <class T>
std::string texte(Vec3<T> v) {
  return "{" + texte(v.x) + ", " + texte(v.y) + ", " + texte(v.z) + "}";
}

// --- Domaines (fiche, section 1, « Invariants ») ------------------------------------------------

/// mantisse × 10^exposant, calculé en double par une seule multiplication ou division par une
/// puissance de dix exacte (|exposant| ≤ 22).
inline double decimal(int mantisse, int exposant) {
  double puissance = 1.0;
  const int nombre_de_facteurs = exposant < 0 ? -exposant : exposant;
  for (int i = 0; i < nombre_de_facteurs; ++i) {
    puissance *= 10.0;
  }
  const auto m = static_cast<double>(mantisse);
  return exposant < 0 ? m / puissance : m * puissance;
}

/// Nombre nul (un tirage sur neuf environ, si `avec_zero`), ou de valeur absolue
/// m × 10^e, m entier de 1001 à 9999 et e entier de `exposant_min` à `exposant_max` : valeur
/// absolue comprise entre 1,001 × 10^exposant_min et 9,999 × 10^exposant_max. Négatif une fois
/// sur deux environ si `avec_negatifs`.
template <class T>
rc::Gen<T> gen_decimal(int exposant_min, int exposant_max, bool avec_zero, bool avec_negatifs) {
  return rc::gen::resize(100, rc::gen::apply(
                                  [=](int choix, int mantisse, int exposant) {
                                    if (avec_zero && choix == 0) {
                                      return T{0};
                                    }
                                    const double grandeur = decimal(mantisse, exposant);
                                    const bool negatif = avec_negatifs && choix % 2 == 1;
                                    return static_cast<T>(negatif ? -grandeur : grandeur);
                                  },
                                  rc::gen::inRange(0, 9), rc::gen::inRange(1001, 10000),
                                  rc::gen::inRange(exposant_min, exposant_max + 1)));
}

/// Domaine D : coordonnée nulle, ou de valeur absolue comprise entre 1e-3 et 1e3
/// (1,001e-3 à 999,9).
template <class T>
rc::Gen<T> gen_coordonnee() {
  return gen_decimal<T>(-6, -1, true, true);
}

/// Domaine D : nombre (facteur) de même forme qu'une coordonnée.
template <class T>
rc::Gen<T> gen_nombre() {
  return gen_coordonnee<T>();
}

/// Domaine D : nombre non nul (diviseur).
template <class T>
rc::Gen<T> gen_nombre_non_nul() {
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
rc::Gen<std::array<T, N>> gen_composantes() {
  return rc::gen::container<std::array<T, N>>(gen_coordonnee<T>());
}

/// Composantes d'un vecteur non nul du domaine D (propriétés de normalisation).
template <class T, std::size_t N>
rc::Gen<std::array<T, N>> gen_composantes_non_nulles() {
  return rc::gen::suchThat(gen_composantes<T, N>(), [](const std::array<T, N>& c) {
    for (const T composante : c) {
      if (composante != T{0}) {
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
rc::Gen<T> gen_valeur() {
  return gen_decimal<T>(-15, 8, true, true);
}

/// Domaine des grandeurs : diviseur non nul, de valeur absolue comprise entre 1e-12 et 1e12.
template <class T>
rc::Gen<T> gen_valeur_non_nulle() {
  return gen_decimal<T>(-15, 8, false, true);
}

/// Domaine des grandeurs : durée nulle ou comprise entre 1e-6 et 1e9.
template <class T>
rc::Gen<T> gen_duree() {
  return gen_decimal<T>(-9, 5, true, false);
}

/// Domaine des grandeurs : durée non nulle (diviseur), comprise entre 1e-6 et 1e9.
template <class T>
rc::Gen<T> gen_duree_non_nulle() {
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
  static std::string convert(const alife::core::Vec2<T>& v) { return alife::core::tests::texte(v); }
};

template <class T>
struct StringMaker<alife::core::Vec3<T>> {
  static std::string convert(const alife::core::Vec3<T>& v) { return alife::core::tests::texte(v); }
};

template <class U, class T>
struct StringMaker<alife::core::Quantite<U, T>> {
  static std::string convert(const alife::core::Quantite<U, T>& q) {
    return "Quantite{" + alife::core::tests::texte(q.valeur()) + "}";
  }
};

template <>
struct StringMaker<alife::core::IdEntite> {
  static std::string convert(const alife::core::IdEntite& id) {
    return "IdEntite{" + std::to_string(id.valeur) + "}";
  }
};

template <>
struct StringMaker<alife::core::GenerateurIds::Etat> {
  static std::string convert(const alife::core::GenerateurIds::Etat& etat) {
    return "Etat{" + std::to_string(etat.dernier) + "}";
  }
};

}  // namespace Catch
