// SPDX-License-Identifier: MIT
#include "alife/core/calendar.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>

// Contrat : alife/core/calendrier.hpp, et fiche T0.7, section 1 (tables E, J et F).
// Sources : ADR-0019 (deux paramètres, quatre saisons égales, calendrier par défaut), ADR-0029
// (facteurs K et f_an) ; contrôles de débordement : fiche « conception/08 Références/SplitMix64 et
// hacheur 64 bits.md », question 7.

namespace alife::core {

namespace {

/// Jour réel, 86 400 s : jour simulé le plus long, et numérateur de K.
constexpr Step real_day{86'400'000'000};

constexpr double real_days_per_year = 365.0;

constexpr std::int64_t seasons_per_year = 4;

}  // namespace

Calendar::Calendar() : Calendar{Step{240'000'000}, 24} {}

Calendar::Calendar(Step duration, std::int64_t days)
    : day_duration_{duration}, days_per_year_{days} {
  if (duration > real_day) {
    throw std::invalid_argument("Calendrier : un jour ne peut pas durer plus de 86 400 secondes");
  }
  if (days < 1 || days % seasons_per_year != 0) {
    throw std::invalid_argument(
        "Calendrier : le nombre de jours par an doit être un multiple de 4 strictement positif");
  }
}

Step Calendar::day_duration() const noexcept {
  return day_duration_;
}

std::int64_t Calendar::days_per_year() const noexcept {
  return days_per_year_;
}

Date Calendar::date(Instant instant) const noexcept {
  const std::int64_t microseconds_per_day = day_duration_.microseconds();
  const std::int64_t day = instant.microseconds() / microseconds_per_day;
  const std::int64_t since_midnight = instant.microseconds() % microseconds_per_day;
  const std::int64_t day_of_year = day % days_per_year_;
  // Diviser par la longueur d'une saison, et non calculer 4 * jour_de_l_annee / jours_par_an_ : le
  // produit déborderait pour une année démesurée. Les saisons étant égales, le quotient va de 0
  // à 3.
  const std::int64_t days_per_season = days_per_year_ / seasons_per_year;
  return {.day = day,
          .year = day / days_per_year_,
          .day_of_year = day_of_year,
          .season = static_cast<Season>(day_of_year / days_per_season),
          // Jamais 1 : les deux nombres sont exacts en double (un jour fait moins de 2^53 µs).
          .day_fraction =
              static_cast<double>(since_midnight) / static_cast<double>(microseconds_per_day)};
}

Instant Calendar::day_start(std::int64_t number) const {
  if (number < 0) {
    throw std::invalid_argument("Calendrier::debut_jour : numéro de jour négatif");
  }
  if (number > (std::numeric_limits<std::int64_t>::max)() / day_duration_.microseconds()) {
    throw std::overflow_error("Calendrier::debut_jour : début supérieur à 2^63 - 1 microsecondes");
  }
  return Instant{number * day_duration_.microseconds()};
}

// K = jour réel / jour simulé (ADR-0019, ADR-0029).
KFactor Calendar::k_factor() const {
  return KFactor{static_cast<double>(real_day.microseconds()) /
                 static_cast<double>(day_duration_.microseconds())};
}

// f_an = 365 / jours par an (ADR-0029, point 3).
AnnualFactor Calendar::annual_factor() const {
  return AnnualFactor{real_days_per_year / static_cast<double>(days_per_year_)};
}

}  // namespace alife::core
