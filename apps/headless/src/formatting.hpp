// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>

#include "alife/core/time.hpp"
#include "alife/scenario/scenario.hpp"

// Nombres, dates et critères tels qu'on les lit dans un fichier de résultats ou à l'écran. Les
// mêmes octets sur tous les systèmes, quelle que soit la « locale ».

namespace alife::headless {

/// Comme dans les CSV de metrics (export.hpp) : le texte le plus court qui redonne ce nombre.
[[nodiscard]] std::string to_text(double number);
[[nodiscard]] std::string to_text(float number);

/// « 2.5 s », avec toutes ses décimales, jusqu'à la microseconde.
[[nodiscard]] std::string to_text(core::Instant instant);

/// « 0x000000000000002a » : toujours 16 chiffres.
[[nodiscard]] std::string format_hash(std::uint64_t hash);

/// Ce qu'exige un critère de chaque mesure : « au moins 201 ».
[[nodiscard]] std::string requirement(const scenario::Criterion& criterion);

/// Les mesures qu'il juge : « à 3 s », ou « à tout instant ».
[[nodiscard]] std::string when(const scenario::Criterion& criterion);

/// La part des graines qui doivent le remplir : « 0.95 », ou « 1 (toutes) ».
[[nodiscard]] std::string required_fraction(const scenario::Criterion& criterion);

}  // namespace alife::headless
