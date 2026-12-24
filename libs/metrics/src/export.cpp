// SPDX-License-Identifier: MIT
#include "alife/metrics/export.hpp"

#include <filesystem>
#include <stdexcept>

#include "alife/metrics/registre.hpp"

// Contrat : alife/metrics/export.hpp, et fiche T0.10, section 1.
//
// Squelette (T0.10), à remplacer par l'implémenteur : lève std::runtime_error et n'écrit rien.
// Attention : std::filesystem::filesystem_error, celle du contrat, dérive de std::runtime_error.

namespace alife::metrics {

void exporter(const Registre& /*registre*/, const std::filesystem::path& /*dossier*/) {
  throw std::runtime_error("alife::metrics, export : non implémenté (T0.10)");
}

}  // namespace alife::metrics
