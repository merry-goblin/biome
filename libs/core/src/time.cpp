// SPDX-License-Identifier: MIT
#include "alife/core/time.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

// Contrat : alife/core/temps.hpp, et fiche T0.7, section 1 (tables E, P et S).
// Source des conversions et des contrôles : fiche « conception/08 Références/SplitMix64 et hacheur
// 64 bits.md », questions 6 (secondes) et 7 (débordements).
//
// Le débordement d'un entier signé est indéfini : chaque contrôle précède l'opération, et aucun
// calcul intermédiaire ne déborde.

namespace alife::core {

namespace {

constexpr std::int64_t max_microseconds = (std::numeric_limits<std::int64_t>::max)();

constexpr double microseconds_per_second = 1'000'000.0;

// Une seule division : multiplier par 0,000001, qui n'est pas représentable, arrondirait deux fois
// et changerait 29 % des résultats (question 6).
NeuralDuration to_seconds(std::int64_t microseconds) noexcept {
  return NeuralDuration{static_cast<double>(microseconds) / microseconds_per_second};
}

}  // namespace

Instant operator+(Instant instant, Step step) {
  if (instant.microseconds() > max_microseconds - step.microseconds()) {
    throw std::overflow_error("Instant + Pas : résultat supérieur à 2^63 - 1 microsecondes");
  }
  return Instant{instant.microseconds() + step.microseconds()};
}

StepNumber step_number(Instant instant, Step period) noexcept {
  return StepNumber{static_cast<std::uint64_t>(instant.microseconds() / period.microseconds())};
}

// Comparaison en non signé : un numéro peut dépasser 2^63 - 1. Une fois le contrôle passé, il tient
// dans un entier signé.
Instant step_start(StepNumber number, Step period) {
  if (number.value > static_cast<std::uint64_t>(max_microseconds / period.microseconds())) {
    throw std::overflow_error("debut_pas : début supérieur à 2^63 - 1 microsecondes");
  }
  return Instant{static_cast<std::int64_t>(number.value) * period.microseconds()};
}

NeuralDuration to_duration(Step step) noexcept {
  return to_seconds(step.microseconds());
}

NeuralDuration to_duration(Instant instant) noexcept {
  return to_seconds(instant.microseconds());
}

Step to_step(NeuralDuration duration) {
  const double count = duration.value() * microseconds_per_second;
  // C'est la durée qui doit être finie, et non le produit : une durée finie dont le produit devient
  // infini est trop longue, pas dépourvue de sens.
  if (!std::isfinite(duration.value()) || count < 0.5) {
    throw std::invalid_argument(
        "vers_pas : la durée doit être finie et faire au moins une microseconde");
  }
  // « >= 2^63 » et non « > 2^63 - 1 » : converti en double, 2^63 - 1 vaut 2^63 (question 6).
  if (count >= 0x1p63) {
    throw std::overflow_error("vers_pas : durée supérieure à 2^63 - 1 microsecondes");
  }
  // llround et non lround, dont le résultat n'a que 32 bits sous Windows ; ni la partie entière de
  // x + 0,5, fausse pour 2^52 + 1 (question 6).
  return Step{std::llround(count)};
}

}  // namespace alife::core
