// SPDX-License-Identifier: MIT
#include "alife/metrics/series.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "alife/core/time.hpp"
#include "rules.hpp"

// Contrat : alife/metrics/serie.hpp, et fiche T0.10, section 1 (tables F, V et E).
// Fusion des fenêtres deux à deux : fiche « conception/08 Références/Écrire des fichiers avec la
// bibliothèque standard.md », section 5.
//
// Les durées sont des entiers non signés de 64 bits : celle d'une fenêtre peut dépasser 2^63 - 1,
// dernier instant possible, mais jamais atteindre 2^64 (raisonnement : Serie::mesurer).

namespace alife::metrics {

namespace {

constexpr std::int64_t last_instant = (std::numeric_limits<std::int64_t>::max)();

[[noreturn]] void reject(const std::string& reason) {
  throw std::invalid_argument("alife::metrics, série : " + reason);
}

/// Début de la fenêtre de cette durée qui contient cet instant.
core::Instant start_of(core::Instant instant, std::uint64_t duration) {
  const auto microseconds = static_cast<std::uint64_t>(instant.microseconds());
  return core::Instant{static_cast<std::int64_t>(microseconds / duration * duration)};
}

/// Fin de la fenêtre de cette durée qui commence à cet instant, ramenée au dernier instant. La
/// somme ne déborde pas : `debut` est nul, ou au moins égal à la durée et inférieur à 2^63.
core::Instant end_of(core::Instant start, std::uint64_t duration) {
  const std::uint64_t end = static_cast<std::uint64_t>(start.microseconds()) + duration;
  return core::Instant{
      static_cast<std::int64_t>((std::min)(end, static_cast<std::uint64_t>(last_instant)))};
}

/// Ajoute à une fenêtre les mesures d'une autre, qui les suivent. NaN se propage par une règle
/// écrite : std::min et std::max ne le gardent que selon l'ordre de leurs arguments. Le minimum
/// d'une fenêtre est NaN si et seulement si elle a reçu NaN, et son maximum de même.
void merge(Window& window, const Window& next) {
  window.count += next.count;
  window.sum += next.sum;
  if (std::isnan(window.minimum) || std::isnan(next.minimum)) {
    window.minimum = std::numeric_limits<double>::quiet_NaN();
    window.maximum = std::numeric_limits<double>::quiet_NaN();
  } else {
    window.minimum = (std::min)(window.minimum, next.minimum);
    window.maximum = (std::max)(window.maximum, next.maximum);
  }
}

/// Donne aux fenêtres cette durée, double de la leur, et réunit celles qui n'en font alors plus
/// qu'une. Sur place, sans réserver de mémoire : on n'écrit jamais au-delà de ce qu'on a lu.
void widen(std::vector<Window>& windows, std::uint64_t duration) {
  std::size_t kept = 0;
  for (std::size_t index = 0; index < windows.size(); ++index) {
    Window window = windows[index];
    window.start = start_of(window.start, duration);
    window.end = end_of(window.start, duration);
    if (kept > 0 && windows[kept - 1].start == window.start) {
      merge(windows[kept - 1], window);
    } else {
      windows[kept] = window;
      ++kept;
    }
  }
  windows.resize(kept);
}

}  // namespace

// --- Fenetre ------------------------------------------------------------------------------------

double Window::mean() const noexcept {
  const double quotient = sum / static_cast<double>(count);
  // Un quotient NaN échoue aux deux comparaisons, et reste NaN.
  if (quotient < minimum) {
    return minimum;
  }
  if (quotient > maximum) {
    return maximum;
  }
  return quotient;
}

// --- Serie --------------------------------------------------------------------------------------

Series::Series(SeriesDefinition series_definition, std::size_t max_windows)
    : definition_{std::move(series_definition)},
      max_windows_{max_windows},
      duration_{static_cast<std::uint64_t>(definition_.period.microseconds())} {
  check_name("nom de série", definition_.name);
  const std::string label = "série « " + definition_.name + " » : ";
  check_text(label + "unité", definition_.unit);
  check_text(label + "description", definition_.description);
  if (max_windows_ == 0) {
    reject("« " + definition_.name + " » : il faut au moins une fenêtre");
  }
}

const SeriesDefinition& Series::definition() const noexcept {
  return definition_;
}

void Series::record(core::Instant instant, double value) {
  if (instant.microseconds() % definition_.period.microseconds() != 0) {
    reject("« " + definition_.name + " » : l'instant " + std::to_string(instant.microseconds()) +
            " µs n'est pas un multiple de la période (" +
            std::to_string(definition_.period.microseconds()) + " µs)");
  }
  if (last_ && instant <= last_->instant) {
    reject("« " + definition_.name + " » : l'instant " + std::to_string(instant.microseconds()) +
            " µs n'est pas après celui de la mesure précédente (" +
            std::to_string(last_->instant.microseconds()) + " µs)");
  }

  // On ne double que si la mesure tombe après la dernière fenêtre : la durée est alors au plus
  // égale à l'instant, donc inférieure à 2^63, et son double tient dans 64 bits. La boucle finit :
  // une fenêtre plus longue que l'instant commence à 0 et contient tout.
  core::Instant start = start_of(instant, duration_);
  while (windows_.size() == max_windows_ && windows_.back().start != start) {
    duration_ *= 2;
    widen(windows_, duration_);
    start = start_of(instant, duration_);
  }

  const double received = received_value(value);
  const Window sample{.start = start,
                       .end = end_of(start, duration_),
                       .count = 1,
                       .sum = received,
                       .minimum = received,
                       .maximum = received};
  if (!windows_.empty() && windows_.back().start == start) {
    merge(windows_.back(), sample);
  } else {
    windows_.push_back(sample);
  }
  last_ = Sample{instant, received};
}

std::span<const Window> Series::windows() const noexcept {
  return windows_;
}

std::optional<Sample> Series::last() const noexcept {
  return last_;
}

}  // namespace alife::metrics
