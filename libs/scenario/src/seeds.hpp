// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

#include "alife/scenario/parsing.hpp"
#include "section.hpp"

namespace alife::scenario {

/// Les graines que désigne `scenario.graines` : une liste, ou le nom d'un jeu, dont le fichier se
/// cherche à partir de `path`, celui du scénario (parse_scenario, parsing.hpp). Les fautes du
/// fichier de jeu s'ajoutent à `seed_set_errors`, les autres à celles de la section.
[[nodiscard]] std::vector<std::uint64_t> read_seeds(Section& header,
                                                    const std::filesystem::path& path,
                                                    std::vector<Error>& seed_set_errors);

}  // namespace alife::scenario
