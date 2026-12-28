// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>

#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"

// Calendrier de la simulation (tranche T0.7, ADR-0019 et ADR-0029). Contrat complet : fiche de
// tranche « conception/07 Tranches/T0.7 - Temps, calendrier, hash.md », section 1.
//
// Le calendrier comprime le temps deux fois : le jour (facteur K) et l'année (facteur annuel). Il
// se règle par deux paramètres, la durée d'un jour et le nombre de jours par an ; ce sont des
// paramètres de simulation, portés par un objet Calendrier, jamais des constantes du code.
//
//   const Calendrier calendrier;                       // jour de 4 min, année de 24 jours
//   const Date date = calendrier.date(maintenant);
//   const bool midi_passe = date.fraction_du_jour >= 0.5;
//   const Instant fin = calendrier.debut_jour(120);    // après 120 jours entiers
//
// Tous les numéros partent de 0. L'instant 0 est minuit, au début du premier jour du printemps de
// l'année 0. Tout est calculé en entiers, donc exact ; seule la fraction du jour est un double,
// obtenu par une seule division.

namespace alife::core {

/// Les quatre saisons, dans l'ordre de l'année, qui commence au printemps.
enum class Season : std::uint8_t { Spring = 0, Summer = 1, Autumn = 2, Winter = 3 };

/// Facteur annuel f_an : nombre de jours réels représentés par un jour du calendrier, 365 / jours
/// par an (ADR-0029, point 3 : un taux journalier de croissance de la littérature est multiplié
/// par lui). Type distinct de FacteurK : donner l'un à la place de l'autre ne compile pas.
class AnnualFactor {
 public:
  /// Lève std::invalid_argument si `nombre` n'est pas un réel fini strictement positif, comme
  /// FacteurK.
  constexpr explicit AnnualFactor(double number);

  /// Valeur de f_an.
  [[nodiscard]] constexpr double value() const noexcept;

 private:
  double value_{};
};

/// Date du calendrier. Tous les numéros partent de 0.
struct Date {
  /// Jours entiers écoulés depuis le début de la simulation.
  std::int64_t day{};
  /// Années entières écoulées depuis le début de la simulation.
  std::int64_t year{};
  /// Jour dans l'année, de 0 à jours_par_an - 1.
  std::int64_t day_of_year{};
  /// Saison de ce jour : elle change à minuit.
  Season season{};
  /// Heure du jour, en fraction de jour, dans [0, 1), jamais 1 : 0 à minuit, 0,25 à 6 h, 0,5 à
  /// midi.
  double day_fraction{};
};

/// Règle de conversion entre les instants et les dates. Objet constant après sa construction,
/// copiable, partageable entre threads.
class Calendar {
 public:
  /// Calendrier par défaut (ADR-0019) : jour de 240 000 000 microsecondes (4 min), 24 jours par
  /// an ; K = 360, f_an = 365 / 24.
  Calendar();

  /// Calendrier dont un jour dure `duree` et dont une année compte `jours` jours, répartis en
  /// quatre saisons de jours / 4 jours. Lève std::invalid_argument si la durée dépasse
  /// 86 400 secondes (un jour simulé ne dure jamais plus qu'un jour réel : K >= 1), ou si
  /// `jours` n'est pas un multiple de 4 strictement positif.
  Calendar(Step duration, std::int64_t days);

  /// Durée d'un jour, en temps neuronal.
  [[nodiscard]] Step day_duration() const noexcept;

  /// Nombre de jours par an.
  [[nodiscard]] std::int64_t days_per_year() const noexcept;

  /// Date de cet instant. Définie pour tout instant. fraction_du_jour vaut
  /// (microsecondes depuis minuit) / (microsecondes par jour), une seule division en double.
  [[nodiscard]] Date date(Instant instant) const noexcept;

  /// Premier instant (minuit) du jour de ce numéro, compté depuis le début de la simulation ;
  /// c'est aussi l'instant où `numero` jours entiers se sont écoulés. Lève std::invalid_argument
  /// si numero < 0, std::overflow_error si le résultat dépasse 2^63 - 1 microsecondes.
  [[nodiscard]] Instant day_start(std::int64_t number) const;

  /// Facteur K : secondes écologiques représentées par une seconde neuronale, soit
  /// 86 400 000 000 / (microsecondes par jour), une seule division en double.
  [[nodiscard]] KFactor k_factor() const;

  /// Facteur annuel : 365 / jours_par_an, une seule division en double.
  [[nodiscard]] AnnualFactor annual_factor() const;

 private:
  Step day_duration_;
  std::int64_t days_per_year_;
};

// --- Corps ---------------------------------------------------------------------------------------

// Même contrôle que FacteurK (quantite.hpp) : la comparaison est écrite pour que NaN échoue, et
// std::isfinite n'est pas constexpr en C++20. (max)() entre parenthèses : pas d'expansion de la
// macro max de <windows.h> sans NOMINMAX.
constexpr AnnualFactor::AnnualFactor(double number) : value_{number} {
  if (!(number > 0.0 && number <= (std::numeric_limits<double>::max)())) {
    throw std::invalid_argument("FacteurAnnuel : f_an doit être un réel fini strictement positif");
  }
}

constexpr double AnnualFactor::value() const noexcept {
  return value_;
}

}  // namespace alife::core
