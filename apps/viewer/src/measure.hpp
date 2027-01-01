// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace alife::viewer {

/// biome-viewer --measure : montre 11 000 disques (crowded_world) pendant 22 s, sans
/// synchronisation verticale : monde arrêté, puis en marche à × 1, 10 s chacun après une seconde
/// d'échauffement. Rend le rapport à afficher, plusieurs lignes en UTF-8. Contrat : fiche T1.2, «
/// La fluidité ».
///
/// Lève NoGpu sans carte utilisable, std::runtime_error si la fenêtre est fermée avant la fin.
[[nodiscard]] std::string measure_smoothness();

}  // namespace alife::viewer
