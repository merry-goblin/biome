// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

// Règles communes aux séries et aux événements (tranche T0.10) : forme des textes d'une
// déclaration, et valeur reçue. Privé à la brique ; les contrats sont dans
// alife/metrics/series.hpp.

namespace alife::metrics {

/// Lève std::invalid_argument si `name` n'est pas un nom simple (SeriesDefinition::name). `what`
/// dit de quel nom il s'agit, pour le message : « nom de série ».
void check_name(std::string_view what, std::string_view name);

/// Lève std::invalid_argument si `contents` n'est pas un texte simple (SeriesDefinition::unit).
void check_text(std::string_view what, std::string_view contents);

/// Valeur gardée pour une valeur reçue : 0 pour -0, sinon la même.
[[nodiscard]] double received_value(double value) noexcept;

}  // namespace alife::metrics
