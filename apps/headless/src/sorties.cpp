// SPDX-License-Identifier: MIT
#include "alife/headless/sorties.hpp"

#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"

// Contrat : alife/headless/sorties.hpp, et fiche T0.12, section 1 (table V).

namespace alife::headless {

namespace {

[[noreturn]] void non_implemente() {
  throw std::runtime_error("alife::headless, sorties : non implémenté (T0.12)");
}

}  // namespace

std::string texte_verdict(const scenario::Scenario& /*scenario*/,
                          std::span<const scenario::ResultatGraine> /*resultats*/) {
  non_implemente();
}

std::string texte_rapport(const scenario::Scenario& /*scenario*/,
                          std::span<const scenario::ResultatGraine> /*resultats*/,
                          std::string_view /*date*/) {
  non_implemente();
}

}  // namespace alife::headless
