// SPDX-License-Identifier: MIT
#include <cstdint>
#include <stdexcept>

#include "alife/command/simulation.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/world/particles.hpp"

namespace alife::scenario {

// Squelettes (T1.3).

world::Setup setup_for_seed(const Scenario& /*scenario*/, std::uint64_t /*seed*/) {
  throw std::logic_error("setup_for_seed : non implémenté");
}

void submit_events(const Scenario& /*scenario*/, command::Simulation& /*simulation*/) {
  throw std::logic_error("submit_events : non implémenté");
}

}  // namespace alife::scenario
