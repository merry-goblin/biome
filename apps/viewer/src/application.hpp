// SPDX-License-Identifier: MIT
#pragma once

#include <span>

// Tout biome-viewer, hors du point d'entrée : lire les arguments, puis regarder, mesurer, dessiner
// la mire ou afficher l'aide. Contrat : fiche T1.2, section 1, « Le programme ».

namespace alife::viewer {

/// Rend le code de sortie (options.hpp). Lève std::exception pour une erreur en cours de route.
[[nodiscard]] int run_application(std::span<const char* const> arguments);

}  // namespace alife::viewer
