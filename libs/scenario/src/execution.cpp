// SPDX-License-Identifier: MIT
#include "alife/scenario/execution.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>

#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/scenario/scenario.hpp"

// Contrat : alife/scenario/execution.hpp, et fiche T0.12, section 1 (tables J et E).

namespace alife::scenario {

namespace {

[[noreturn]] void non_implemente() {
  throw std::runtime_error("alife::scenario, exécution : non implémenté (T0.12)");
}

}  // namespace

Constat juger(const Critere& /*critere*/, std::span<const metrics::Fenetre> /*fenetres*/) {
  non_implemente();
}

ResultatGraine executer_graine(const Scenario& /*scenario*/, std::uint64_t /*graine*/,
                               std::size_t /*nb_threads*/, metrics::Registre& /*registre*/) {
  non_implemente();
}

Bilan dresser_bilan(const Scenario& /*scenario*/, std::span<const ResultatGraine> /*resultats*/) {
  non_implemente();
}

}  // namespace alife::scenario
