// SPDX-License-Identifier: MIT
#include "alife/viewer/worlds.hpp"

#include <stdexcept>

#include "alife/world/particles.hpp"

// Squelette (T1.2) : rien n'est implémenté.

namespace alife::viewer {

world::Setup starting_world() {
  throw std::logic_error("starting_world : non implémenté");
}

world::Setup crowded_world() {
  throw std::logic_error("crowded_world : non implémenté");
}

TestCard test_card() {
  throw std::logic_error("test_card : non implémenté");
}

}  // namespace alife::viewer
