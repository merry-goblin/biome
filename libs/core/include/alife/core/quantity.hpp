// SPDX-License-Identifier: MIT
#pragma once

#include <compare>
#include <limits>
#include <stdexcept>
#include <type_traits>

// Grandeurs physiques typées (tranche T0.4). Contrat complet : fiche de tranche
// « conception/07 Tranches/T0.4 - Géométrie, unités, identifiants.md », section 1.
//
// Une grandeur porte son unité dans son type. Additionner, soustraire ou comparer deux grandeurs
// d'unités différentes (ou de précisions différentes) ne compile pas. Les opérations entre unités
// différentes sont déclarées une à une ; toutes les autres ne compilent pas. Pas d'analyse
// dimensionnelle complète : une unité s'ajoute quand un palier en a besoin.
//
// Une opération interdite n'est pas déclarée : une expression requires la détecte comme
// invalide, et l'erreur de compilation est signalée à l'endroit de l'expression fautive. Aucune
// opération n'est refusée par une assertion statique placée dans un corps de fonction.
//
// Chaque opération donne, bit à bit, le résultat de la même opération sur les valeurs numériques
// (valeur()), calculée en T, sans conversion intermédiaire.
//
// Deux unités de temps (ADR-0029) : la seconde neuronale (temps du cerveau, du corps et du
// mouvement) et la seconde écologique (temps des bilans d'énergie et de matière). Une seconde
// neuronale représente K secondes écologiques (ADR-0019 : K = 360 avec le calendrier par
// défaut) ; la conversion passe explicitement par FacteurK. Le watt est un joule par seconde
// écologique.
//
// Les corps sont regroupés en fin de fichier, après les déclarations et leurs contrats.

namespace alife::core {

/// Unités : types étiquettes, sans valeur.
namespace unit {

/// Mètre : longueur.
struct Meter {};
/// Joule : énergie.
struct Joule {};
/// Watt : puissance, en joules par seconde écologique.
struct Watt {};
/// Seconde de temps neuronal : cerveau, corps, mouvement, perception.
struct NeuralSecond {};
/// Seconde de temps écologique : bilans d'énergie et de matière, physiologie, croissance.
struct EcologicalSecond {};

}  // namespace unite

/// Grandeur d'unité Unite, de valeur numérique T (float ou double).
template <class Unit, class T = double>
class Quantity {
  static_assert(std::is_same_v<T, float> || std::is_same_v<T, double>, "T : float ou double");

 public:
  using unit_type = Unit;
  using value_type = T;

  /// Grandeur nulle.
  constexpr Quantity() noexcept = default;

  /// Grandeur de valeur `nombre` dans l'unité. Explicite : aucune conversion implicite.
  constexpr explicit Quantity(T number) noexcept;

  /// Valeur numérique dans l'unité ; seule façon d'obtenir un nombre.
  constexpr T value() const noexcept;

  /// a += b équivaut à a = a + b ; de même pour -=, *= et /=.
  constexpr Quantity& operator+=(Quantity other) noexcept;
  constexpr Quantity& operator-=(Quantity other) noexcept;
  constexpr Quantity& operator*=(T factor) noexcept;
  constexpr Quantity& operator/=(T divisor) noexcept;

  /// Comparaisons par les valeurs, entre grandeurs de même unité et de même T (ordre partiel
  /// des flottants : NaN n'est ni inférieur, ni égal, ni supérieur à rien).
  friend constexpr bool operator==(const Quantity&, const Quantity&) = default;
  friend constexpr auto operator<=>(const Quantity&, const Quantity&) = default;

 private:
  T value_{};
};

// --- Opérations entre grandeurs de même unité ---------------------------------------------------
// Le nombre (facteur, diviseur) est de type T et ne sert pas à déduire T.

/// {a.valeur() + b.valeur()}.
template <class U, class T>
constexpr Quantity<U, T> operator+(Quantity<U, T> a, Quantity<U, T> b) noexcept;

/// {a.valeur() - b.valeur()}.
template <class U, class T>
constexpr Quantity<U, T> operator-(Quantity<U, T> a, Quantity<U, T> b) noexcept;

/// {-q.valeur()}.
template <class U, class T>
constexpr Quantity<U, T> operator-(Quantity<U, T> q) noexcept;

/// {q.valeur() * facteur}.
template <class U, class T>
constexpr Quantity<U, T> operator*(Quantity<U, T> q, std::type_identity_t<T> factor) noexcept;

/// {facteur * q.valeur()}.
template <class U, class T>
constexpr Quantity<U, T> operator*(std::type_identity_t<T> factor, Quantity<U, T> q) noexcept;

/// {q.valeur() / diviseur}.
template <class U, class T>
constexpr Quantity<U, T> operator/(Quantity<U, T> q, std::type_identity_t<T> divisor) noexcept;

/// Rapport sans dimension : a.valeur() / b.valeur().
template <class U, class T>
constexpr T operator/(Quantity<U, T> a, Quantity<U, T> b) noexcept;

// --- Grandeurs du palier 0 ----------------------------------------------------------------------

using Length = Quantity<unit::Meter>;
using Energy = Quantity<unit::Joule>;
using Power = Quantity<unit::Watt>;
using NeuralDuration = Quantity<unit::NeuralSecond>;
using EcologicalDuration = Quantity<unit::EcologicalSecond>;

// --- Opérations entre unités différentes : les seules déclarées --------------------------------
// En double seulement (bilans en double, ADR-0015). Toute autre opération entre grandeurs
// d'unités différentes ne compile pas, en particulier puissance × durée neuronale : convertir
// d'abord la durée par vers_ecologique.

/// Puissance moyenne : {e.valeur() / t.valeur()}.
constexpr Power operator/(Energy e, EcologicalDuration t) noexcept;

/// Énergie : {p.valeur() * t.valeur()}.
constexpr Energy operator*(Power p, EcologicalDuration t) noexcept;

/// Énergie : {t.valeur() * p.valeur()}.
constexpr Energy operator*(EcologicalDuration t, Power p) noexcept;

/// Durée écologique : {e.valeur() / p.valeur()}.
constexpr EcologicalDuration operator/(Energy e, Power p) noexcept;

// --- Temps neuronal et temps écologique (ADR-0029) ----------------------------------------------

/// Facteur K de compression du jour : nombre de secondes écologiques représentées par une
/// seconde neuronale (ADR-0019, ADR-0029). Sa valeur vient du calendrier (T0.7).
class KFactor {
 public:
  /// Lève std::invalid_argument si `nombre` n'est pas un réel fini strictement positif (zéro,
  /// négatif, infini ou NaN). Tout réel fini strictement positif est accepté.
  constexpr explicit KFactor(double number);

  /// Valeur de K.
  constexpr double value() const noexcept;

 private:
  double value_{};
};

/// Durée écologique représentée par une durée neuronale : {duree.valeur() * k.valeur()}.
constexpr EcologicalDuration to_ecological(NeuralDuration duration, KFactor k) noexcept;

/// Durée neuronale qui représente une durée écologique : {duree.valeur() / k.valeur()} (une
/// division, jamais une multiplication par 1 / K).
constexpr NeuralDuration to_neural(EcologicalDuration duration, KFactor k) noexcept;

// --- Corps ---------------------------------------------------------------------------------------
// Source : contrats de la section 1 de la fiche T0.4 (interface Q) ; ADR-0029 pour les deux
// unités de temps et le facteur K. Chaque opération est l'opération correspondante sur les
// valeurs, en T, sans conversion intermédiaire (tests C14, bit à bit).

template <class Unit, class T>
constexpr Quantity<Unit, T>::Quantity(T number) noexcept : value_{number} {}

template <class Unit, class T>
constexpr T Quantity<Unit, T>::value() const noexcept {
  return value_;
}

template <class Unit, class T>
constexpr Quantity<Unit, T>& Quantity<Unit, T>::operator+=(Quantity other) noexcept {
  value_ = value_ + other.value_;
  return *this;
}

template <class Unit, class T>
constexpr Quantity<Unit, T>& Quantity<Unit, T>::operator-=(Quantity other) noexcept {
  value_ = value_ - other.value_;
  return *this;
}

template <class Unit, class T>
constexpr Quantity<Unit, T>& Quantity<Unit, T>::operator*=(T factor) noexcept {
  value_ = value_ * factor;
  return *this;
}

template <class Unit, class T>
constexpr Quantity<Unit, T>& Quantity<Unit, T>::operator/=(T divisor) noexcept {
  value_ = value_ / divisor;
  return *this;
}

template <class U, class T>
constexpr Quantity<U, T> operator+(Quantity<U, T> a, Quantity<U, T> b) noexcept {
  return Quantity<U, T>{a.value() + b.value()};
}

template <class U, class T>
constexpr Quantity<U, T> operator-(Quantity<U, T> a, Quantity<U, T> b) noexcept {
  return Quantity<U, T>{a.value() - b.value()};
}

template <class U, class T>
constexpr Quantity<U, T> operator-(Quantity<U, T> q) noexcept {
  return Quantity<U, T>{-q.value()};
}

template <class U, class T>
constexpr Quantity<U, T> operator*(Quantity<U, T> q, std::type_identity_t<T> factor) noexcept {
  return Quantity<U, T>{q.value() * factor};
}

template <class U, class T>
constexpr Quantity<U, T> operator*(std::type_identity_t<T> factor, Quantity<U, T> q) noexcept {
  return Quantity<U, T>{factor * q.value()};
}

template <class U, class T>
constexpr Quantity<U, T> operator/(Quantity<U, T> q, std::type_identity_t<T> divisor) noexcept {
  return Quantity<U, T>{q.value() / divisor};
}

template <class U, class T>
constexpr T operator/(Quantity<U, T> a, Quantity<U, T> b) noexcept {
  return a.value() / b.value();
}

// W = J / s écologique (ADR-0029 : bilans d'énergie tenus en temps écologique).
constexpr Power operator/(Energy e, EcologicalDuration t) noexcept {
  return Power{e.value() / t.value()};
}

// J = W × s écologique.
constexpr Energy operator*(Power p, EcologicalDuration t) noexcept {
  return Energy{p.value() * t.value()};
}

constexpr Energy operator*(EcologicalDuration t, Power p) noexcept {
  return Energy{t.value() * p.value()};
}

// s écologique = J / W.
constexpr EcologicalDuration operator/(Energy e, Power p) noexcept {
  return EcologicalDuration{e.value() / p.value()};
}

// Test écrit pour que NaN échoue : toute comparaison avec NaN est fausse, donc NaN ne satisfait
// pas « > 0 ». La borne « <= max » écarte +∞ ; « > 0 » écarte 0, -0, les négatifs et -∞.
// std::isfinite n'est pas constexpr en C++20 : d'où les deux comparaisons.
// (max)() entre parenthèses : pas d'expansion de la macro max de <windows.h> sans NOMINMAX.
constexpr KFactor::KFactor(double number) : value_{number} {
  if (!(number > 0.0 && number <= (std::numeric_limits<double>::max)())) {
    throw std::invalid_argument("FacteurK : K doit être un réel fini strictement positif");
  }
}

constexpr double KFactor::value() const noexcept {
  return value_;
}

// Une seconde neuronale représente K secondes écologiques (ADR-0019, ADR-0029).
constexpr EcologicalDuration to_ecological(NeuralDuration duration, KFactor k) noexcept {
  return EcologicalDuration{duration.value() * k.value()};
}

// Une division, jamais une multiplication par 1 / K : celle-ci arrondirait deux fois.
constexpr NeuralDuration to_neural(EcologicalDuration duration, KFactor k) noexcept {
  return NeuralDuration{duration.value() / k.value()};
}

}  // namespace alife::core
