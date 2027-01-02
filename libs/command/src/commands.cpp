// SPDX-License-Identifier: MIT
#include "alife/command/commands.hpp"

#include <stdexcept>

#include "alife/command/basic_simulation.hpp"
#include "alife/world/particles.hpp"

namespace alife::command {

static_assert(DrivableWorld<world::ParticleWorld, Command>);

// Squelette (T1.3).
world::Response execute(world::ParticleWorld& /*world*/, const Command& /*command*/) {
  throw std::logic_error("command::execute : non implémenté");
}

}  // namespace alife::command
