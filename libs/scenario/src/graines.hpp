// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

#include "alife/scenario/lecture.hpp"
#include "section.hpp"

namespace alife::scenario {

/// Les graines que désigne `scenario.graines` : une liste, ou le nom d'un jeu, dont le fichier se
/// cherche à partir de `chemin`, celui du scénario (analyser_scenario, lecture.hpp). Les fautes du
/// fichier de jeu s'ajoutent à `fautes_du_jeu`, les autres à celles de la section.
[[nodiscard]] std::vector<std::uint64_t> lire_graines(Section& en_tete,
                                                      const std::filesystem::path& chemin,
                                                      std::vector<Erreur>& fautes_du_jeu);

}  // namespace alife::scenario
