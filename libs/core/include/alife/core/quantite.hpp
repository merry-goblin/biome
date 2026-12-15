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
// Squelettes (T0.4) : les corps, regroupés en fin de fichier, renvoient NaN (valeur invalide),
// pour que les tests échouent tant qu'ils ne sont pas écrits ; le constructeur de FacteurK ne
// vérifie rien. Le constructeur et valeur() de Quantite, qui ne font que porter la valeur, sont
// déjà écrits. L'implémenteur écrit les autres corps sans changer aucune déclaration ni aucun
// contrat.

namespace alife::core {

/// Unités : types étiquettes, sans valeur.
namespace unite {

/// Mètre : longueur.
struct Metre {};
/// Joule : énergie.
struct Joule {};
/// Watt : puissance, en joules par seconde écologique.
struct Watt {};
/// Seconde de temps neuronal : cerveau, corps, mouvement, perception.
struct SecondeNeuronale {};
/// Seconde de temps écologique : bilans d'énergie et de matière, physiologie, croissance.
struct SecondeEcologique {};

}  // namespace unite

/// Grandeur d'unité Unite, de valeur numérique T (float ou double).
template <class Unite, class T = double>
class Quantite {
  static_assert(std::is_same_v<T, float> || std::is_same_v<T, double>, "T : float ou double");

 public:
  using unite_type = Unite;
  using valeur_type = T;

  /// Grandeur nulle.
  constexpr Quantite() noexcept = default;

  /// Grandeur de valeur `nombre` dans l'unité. Explicite : aucune conversion implicite.
  constexpr explicit Quantite(T nombre) noexcept;

  /// Valeur numérique dans l'unité ; seule façon d'obtenir un nombre.
  constexpr T valeur() const noexcept;

  /// a += b équivaut à a = a + b ; de même pour -=, *= et /=.
  constexpr Quantite& operator+=(Quantite autre) noexcept;
  constexpr Quantite& operator-=(Quantite autre) noexcept;
  constexpr Quantite& operator*=(T facteur) noexcept;
  constexpr Quantite& operator/=(T diviseur) noexcept;

  /// Comparaisons par les valeurs, entre grandeurs de même unité et de même T (ordre partiel
  /// des flottants : NaN n'est ni inférieur, ni égal, ni supérieur à rien).
  friend constexpr bool operator==(const Quantite&, const Quantite&) = default;
  friend constexpr auto operator<=>(const Quantite&, const Quantite&) = default;

 private:
  T valeur_{};
};

// --- Opérations entre grandeurs de même unité ---------------------------------------------------
// Le nombre (facteur, diviseur) est de type T et ne sert pas à déduire T.

/// {a.valeur() + b.valeur()}.
template <class U, class T>
constexpr Quantite<U, T> operator+(Quantite<U, T> a, Quantite<U, T> b) noexcept;

/// {a.valeur() - b.valeur()}.
template <class U, class T>
constexpr Quantite<U, T> operator-(Quantite<U, T> a, Quantite<U, T> b) noexcept;

/// {-q.valeur()}.
template <class U, class T>
constexpr Quantite<U, T> operator-(Quantite<U, T> q) noexcept;

/// {q.valeur() * facteur}.
template <class U, class T>
constexpr Quantite<U, T> operator*(Quantite<U, T> q, std::type_identity_t<T> facteur) noexcept;

/// {facteur * q.valeur()}.
template <class U, class T>
constexpr Quantite<U, T> operator*(std::type_identity_t<T> facteur, Quantite<U, T> q) noexcept;

/// {q.valeur() / diviseur}.
template <class U, class T>
constexpr Quantite<U, T> operator/(Quantite<U, T> q, std::type_identity_t<T> diviseur) noexcept;

/// Rapport sans dimension : a.valeur() / b.valeur().
template <class U, class T>
constexpr T operator/(Quantite<U, T> a, Quantite<U, T> b) noexcept;

// --- Grandeurs du palier 0 ----------------------------------------------------------------------

using Longueur = Quantite<unite::Metre>;
using Energie = Quantite<unite::Joule>;
using Puissance = Quantite<unite::Watt>;
using DureeNeuronale = Quantite<unite::SecondeNeuronale>;
using DureeEcologique = Quantite<unite::SecondeEcologique>;

// --- Opérations entre unités différentes : les seules déclarées --------------------------------
// En double seulement (bilans en double, ADR-0015). Toute autre opération entre grandeurs
// d'unités différentes ne compile pas, en particulier puissance × durée neuronale : convertir
// d'abord la durée par vers_ecologique.

/// Puissance moyenne : {e.valeur() / t.valeur()}.
constexpr Puissance operator/(Energie e, DureeEcologique t) noexcept;

/// Énergie : {p.valeur() * t.valeur()}.
constexpr Energie operator*(Puissance p, DureeEcologique t) noexcept;

/// Énergie : {t.valeur() * p.valeur()}.
constexpr Energie operator*(DureeEcologique t, Puissance p) noexcept;

/// Durée écologique : {e.valeur() / p.valeur()}.
constexpr DureeEcologique operator/(Energie e, Puissance p) noexcept;

// --- Temps neuronal et temps écologique (ADR-0029) ----------------------------------------------

/// Facteur K de compression du jour : nombre de secondes écologiques représentées par une
/// seconde neuronale (ADR-0019, ADR-0029). Sa valeur vient du calendrier (T0.7).
class FacteurK {
 public:
  /// Lève std::invalid_argument si `nombre` n'est pas un réel fini strictement positif (zéro,
  /// négatif, infini ou NaN). Tout réel fini strictement positif est accepté.
  constexpr explicit FacteurK(double nombre);

  /// Valeur de K.
  constexpr double valeur() const noexcept;

 private:
  double valeur_{};
};

/// Durée écologique représentée par une durée neuronale : {duree.valeur() * k.valeur()}.
constexpr DureeEcologique vers_ecologique(DureeNeuronale duree, FacteurK k) noexcept;

/// Durée neuronale qui représente une durée écologique : {duree.valeur() / k.valeur()} (une
/// division, jamais une multiplication par 1 / K).
constexpr DureeNeuronale vers_neuronale(DureeEcologique duree, FacteurK k) noexcept;

// --- Corps (squelettes T0.4 : NaN, à écrire par l'implémenteur) ---------------------------------

template <class Unite, class T>
constexpr Quantite<Unite, T>::Quantite(T nombre) noexcept : valeur_{nombre} {}

template <class Unite, class T>
constexpr T Quantite<Unite, T>::valeur() const noexcept {
  return valeur_;
}

template <class Unite, class T>
constexpr Quantite<Unite, T>& Quantite<Unite, T>::operator+=(Quantite) noexcept {
  valeur_ = std::numeric_limits<T>::quiet_NaN();
  return *this;
}

template <class Unite, class T>
constexpr Quantite<Unite, T>& Quantite<Unite, T>::operator-=(Quantite) noexcept {
  valeur_ = std::numeric_limits<T>::quiet_NaN();
  return *this;
}

template <class Unite, class T>
constexpr Quantite<Unite, T>& Quantite<Unite, T>::operator*=(T) noexcept {
  valeur_ = std::numeric_limits<T>::quiet_NaN();
  return *this;
}

template <class Unite, class T>
constexpr Quantite<Unite, T>& Quantite<Unite, T>::operator/=(T) noexcept {
  valeur_ = std::numeric_limits<T>::quiet_NaN();
  return *this;
}

template <class U, class T>
constexpr Quantite<U, T> operator+(Quantite<U, T>, Quantite<U, T>) noexcept {
  return Quantite<U, T>{std::numeric_limits<T>::quiet_NaN()};
}

template <class U, class T>
constexpr Quantite<U, T> operator-(Quantite<U, T>, Quantite<U, T>) noexcept {
  return Quantite<U, T>{std::numeric_limits<T>::quiet_NaN()};
}

template <class U, class T>
constexpr Quantite<U, T> operator-(Quantite<U, T>) noexcept {
  return Quantite<U, T>{std::numeric_limits<T>::quiet_NaN()};
}

template <class U, class T>
constexpr Quantite<U, T> operator*(Quantite<U, T>, std::type_identity_t<T>) noexcept {
  return Quantite<U, T>{std::numeric_limits<T>::quiet_NaN()};
}

template <class U, class T>
constexpr Quantite<U, T> operator*(std::type_identity_t<T>, Quantite<U, T>) noexcept {
  return Quantite<U, T>{std::numeric_limits<T>::quiet_NaN()};
}

template <class U, class T>
constexpr Quantite<U, T> operator/(Quantite<U, T>, std::type_identity_t<T>) noexcept {
  return Quantite<U, T>{std::numeric_limits<T>::quiet_NaN()};
}

template <class U, class T>
constexpr T operator/(Quantite<U, T>, Quantite<U, T>) noexcept {
  return std::numeric_limits<T>::quiet_NaN();
}

constexpr Puissance operator/(Energie, DureeEcologique) noexcept {
  return Puissance{std::numeric_limits<double>::quiet_NaN()};
}

constexpr Energie operator*(Puissance, DureeEcologique) noexcept {
  return Energie{std::numeric_limits<double>::quiet_NaN()};
}

constexpr Energie operator*(DureeEcologique, Puissance) noexcept {
  return Energie{std::numeric_limits<double>::quiet_NaN()};
}

constexpr DureeEcologique operator/(Energie, Puissance) noexcept {
  return DureeEcologique{std::numeric_limits<double>::quiet_NaN()};
}

constexpr FacteurK::FacteurK(double nombre) : valeur_{nombre} {}

constexpr double FacteurK::valeur() const noexcept {
  return valeur_;
}

constexpr DureeEcologique vers_ecologique(DureeNeuronale, FacteurK) noexcept {
  return DureeEcologique{std::numeric_limits<double>::quiet_NaN()};
}

constexpr DureeNeuronale vers_neuronale(DureeEcologique, FacteurK) noexcept {
  return DureeNeuronale{std::numeric_limits<double>::quiet_NaN()};
}

}  // namespace alife::core
