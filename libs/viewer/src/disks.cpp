// SPDX-License-Identifier: MIT
#include "alife/viewer/disks.hpp"

#include <span>
#include <stdexcept>
#include <vector>

#include "alife/core/quantity.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/world/particles.hpp"

// Squelette (T1.2) : rien n'est implémenté.

namespace alife::viewer {

Color energy_color(core::Energy /*energy*/, core::Energy /*full*/) noexcept {
  return {};
}

void prepare_disks(std::span<const world::Particle> /*particles*/, core::Energy /*full_energy*/,
                   const Camera& /*camera*/, std::vector<Disk>& /*disks*/) {
  throw std::logic_error("prepare_disks : non implémenté");
}

}  // namespace alife::viewer
