// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

// Règles communes aux séries et aux événements (tranche T0.10) : forme des textes d'une
// déclaration, et valeur reçue. Privé à la brique ; les contrats sont dans alife/metrics/serie.hpp.

namespace alife::metrics {

/// Lève std::invalid_argument si `nom` n'est pas un nom simple (DefinitionSerie::nom). `quoi` dit
/// de quel nom il s'agit, pour le message : « nom de série ».
void check_name(std::string_view what, std::string_view name);

/// Lève std::invalid_argument si `contenu` n'est pas un texte simple (DefinitionSerie::unite).
void check_text(std::string_view what, std::string_view contents);

/// Valeur gardée pour une valeur reçue : 0 pour -0, sinon la même.
[[nodiscard]] double received_value(double value) noexcept;

}  // namespace alife::metrics
