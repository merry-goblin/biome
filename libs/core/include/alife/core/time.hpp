// SPDX-License-Identifier: MIT
#pragma once

#include <compare>
#include <cstdint>
#include <stdexcept>

#include "alife/core/random.hpp"
#include "alife/core/quantity.hpp"

// Temps de simulation (tranche T0.7, ADR-0015). Contrat complet : fiche de tranche
// « conception/07 Tranches/T0.7 - Temps, calendrier, hash.md », section 1.
//
// Le temps est compté en microsecondes entières de temps neuronal, jamais en flottant : aucune
// erreur ne s'accumule, et deux exécutions passent par exactement les mêmes instants.
//
//   constexpr Pas periode{10'000};                        // horloge du corps : 10 ms
//   const NumeroPas n = numero_pas(maintenant, periode);  // pas en cours, pour Aleatoire::flux
//   const Instant suivant = maintenant + periode;
//   const DureeNeuronale dt = vers_duree(periode);        // 0,01 s, pour les équations
//
// Trois types à ne pas confondre : Instant (une date), Pas (une durée) et NumeroPas (un rang,
// aleatoire.hpp). Seules les opérations déclarées ici existent ; toute autre ne compile pas, en
// particulier instant + instant, ou un nombre nu à la place d'un instant ou d'un pas.
//
// Erreurs : std::invalid_argument pour une valeur qui n'a pas de sens ; std::overflow_error pour
// un résultat qui dépasserait 2^63 - 1 microsecondes (292 000 ans de temps neuronal). Le calcul
// ne déborde jamais en silence.

namespace alife::core {

/// Durée d'un pas : période d'une horloge, durée d'un jour, période d'échantillonnage. Nombre
/// entier de microsecondes de temps neuronal, de 1 à 2^63 - 1. Jamais nulle : le temps avance
/// toujours, et diviser par un pas est toujours permis. Pas de valeur par défaut.
class Step {
 public:
  /// Pas de `nombre` microsecondes. Lève std::invalid_argument si nombre < 1.
  constexpr explicit Step(std::int64_t count);

  /// Nombre de microsecondes.
  [[nodiscard]] constexpr std::int64_t microseconds() const noexcept;

  friend constexpr bool operator==(const Step&, const Step&) = default;
  friend constexpr auto operator<=>(const Step&, const Step&) = default;

 private:
  std::int64_t microseconds_;
};

/// Date dans la simulation : nombre entier de microsecondes de temps neuronal écoulées depuis son
/// début, de 0 à 2^63 - 1. Jamais négatif : rien n'existe avant le début.
class Instant {
 public:
  /// Début de la simulation (0).
  constexpr Instant() noexcept = default;

  /// Instant situé `nombre` microsecondes après le début. Lève std::invalid_argument si
  /// nombre < 0.
  constexpr explicit Instant(std::int64_t count);

  /// Microsecondes écoulées depuis le début.
  [[nodiscard]] constexpr std::int64_t microseconds() const noexcept;

  friend constexpr bool operator==(const Instant&, const Instant&) = default;
  friend constexpr auto operator<=>(const Instant&, const Instant&) = default;

 private:
  std::int64_t microseconds_{};
};

/// Instant situé `pas` après `instant`. Lève std::overflow_error si le résultat dépasse
/// 2^63 - 1 microsecondes.
[[nodiscard]] Instant operator+(Instant instant, Step step);

// --- Instant et numéro de pas -------------------------------------------------------------------
// Une horloge de période p commence son pas 0 au début de la simulation, sans décalage. Son pas n
// va de l'instant n * p (compris) à l'instant (n + 1) * p (non compris).

/// Numéro du pas en cours à cet instant, pour une horloge de cette période : quotient entier de
/// l'instant par la période. L'instant est le début d'un pas si et seulement si
/// debut_pas(numero_pas(instant, periode), periode) == instant.
///
/// Le résultat peut dépasser Aleatoire::pas_max (2^48 - 1) : après 2 230 ans avec une période de
/// 250 µs. C'est Aleatoire::flux qui le refuse, pas cette fonction.
[[nodiscard]] StepNumber step_number(Instant instant, Step period) noexcept;

/// Instant où commence ce pas : numero * periode. Lève std::overflow_error si le résultat dépasse
/// 2^63 - 1 microsecondes.
[[nodiscard]] Instant step_start(StepNumber number, Step period);

// --- Temps entier et durées en secondes ---------------------------------------------------------
// Pour les équations des modèles et les paramètres donnés en secondes ; jamais pour compter le
// temps. En temps écologique, la conversion passe explicitement par K (quantite.hpp) :
//   vers_ecologique(vers_duree(pas), k)      vers_pas(vers_neuronale(duree, k))

/// Durée du pas en secondes neuronales : {microsecondes / 1 000 000}, une seule division en
/// double (jamais une multiplication par 0,000001, qui arrondirait deux fois). C'est le double le
/// plus proche de la durée exacte jusqu'à 2^53 microsecondes (285 ans).
[[nodiscard]] NeuralDuration to_duration(Step step) noexcept;

/// Durée écoulée depuis le début de la simulation, en secondes neuronales : même calcul.
[[nodiscard]] NeuralDuration to_duration(Instant instant) noexcept;

/// Pas le plus proche de cette durée : x = duree.valeur() * 1 000 000, en double, arrondi à
/// l'entier le plus proche (les demis s'éloignent de zéro). Pour tout pas d'au plus 2^32 secondes
/// (136 ans), vers_pas(vers_duree(pas)) == pas exactement.
///
/// Lève std::invalid_argument si la durée est NaN, infinie, négative ou nulle, ou trop courte
/// pour faire une microseconde (x < 0,5) ; std::overflow_error si elle est finie et x >= 2^63.
[[nodiscard]] Step to_step(NeuralDuration duration);

// --- Corps ---------------------------------------------------------------------------------------
// Seulement ce qui doit être constexpr (périodes et instants constants du programme) ; le reste
// est dans src/temps.cpp. Dans une constante, une valeur refusée est une erreur de compilation.

constexpr Step::Step(std::int64_t count) : microseconds_{count} {
  if (count < 1) {
    throw std::invalid_argument("Pas : la durée doit être d'au moins une microseconde");
  }
}

constexpr std::int64_t Step::microseconds() const noexcept {
  return microseconds_;
}

constexpr Instant::Instant(std::int64_t count) : microseconds_{count} {
  if (count < 0) {
    throw std::invalid_argument("Instant : rien n'existe avant le début de la simulation");
  }
}

constexpr std::int64_t Instant::microseconds() const noexcept {
  return microseconds_;
}

}  // namespace alife::core
