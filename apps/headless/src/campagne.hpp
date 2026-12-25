// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"

namespace alife::headless {

/// Simule toutes les graines du scénario, plusieurs à la fois, et exporte les mesures de chacune
/// dans `dossier`/<graine>. Rend leurs résultats, dans l'ordre du scénario. Ni eux ni les fichiers
/// ne dépendent des nombres de threads.
///
/// Une erreur arrête tout : plus aucune graine ne commence, celles en cours finissent. Lève alors
/// std::runtime_error, qui nomme la première graine en erreur dans l'ordre du scénario.
[[nodiscard]] std::vector<scenario::ResultatGraine> simuler_les_graines(
    const scenario::Scenario& scenario, const std::filesystem::path& dossier,
    std::size_t graines_a_la_fois, std::size_t threads_par_graine);

}  // namespace alife::headless
