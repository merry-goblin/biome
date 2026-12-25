// SPDX-License-Identifier: MIT
#include "alife/scenario/lecture.hpp"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "alife/scenario/scenario.hpp"

// Contrat : alife/scenario/lecture.hpp, « scenarios/README.md », et fiche T0.12, section 1.

namespace alife::scenario {

namespace {

[[noreturn]] void non_implemente() {
  throw std::runtime_error("alife::scenario, lecture : non implémenté (T0.12)");
}

}  // namespace

std::string texte(const Erreur& /*erreur*/) {
  non_implemente();
}

ScenarioRefuse::ScenarioRefuse(std::vector<Erreur> liste)
    : std::runtime_error{"alife::scenario, lecture : non implémenté (T0.12)"},
      erreurs_{std::move(liste)} {}

const std::vector<Erreur>& ScenarioRefuse::erreurs() const noexcept {
  return erreurs_;
}

Scenario analyser_scenario(std::string_view /*contenu*/, const std::filesystem::path& /*chemin*/) {
  non_implemente();
}

Scenario lire_scenario(const std::filesystem::path& /*chemin*/) {
  non_implemente();
}

}  // namespace alife::scenario
