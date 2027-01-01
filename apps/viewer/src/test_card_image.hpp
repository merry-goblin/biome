// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace alife::viewer {

/// biome-viewer --image : dessine la mire (worlds.hpp) sans fenêtre, relit l'image et l'écrit dans
/// `file`, au format BMP de 24 bits. `file` est en UTF-8. Rend le nom de la carte, par describe().
///
/// Lève NoGpu s'il n'y a pas de carte, même logicielle ; std::runtime_error pour toute autre
/// erreur, un fichier impossible à écrire par exemple.
[[nodiscard]] std::string draw_test_card(const std::string& file);

}  // namespace alife::viewer
