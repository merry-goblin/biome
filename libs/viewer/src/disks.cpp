// SPDX-License-Identifier: MIT
#include "alife/viewer/disks.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/world/particles.hpp"

// Formules : contrat de disks.hpp, et fiche T1.2, section 1, partie C (table E).

namespace alife::viewer {

namespace {

std::uint8_t mixed(std::uint8_t low, std::uint8_t high, double t) noexcept {
  const auto from = static_cast<double>(low);
  const auto to = static_cast<double>(high);
  return static_cast<std::uint8_t>(std::lround(from + t * (to - from)));
}

/// Le carré qui entoure le disque recouvre-t-il l'image, bords exclus ?
bool is_visible(core::Vec2<float> center, float radius, core::Vec2<float> image) noexcept {
  return center.x + radius > 0.0F && center.x - radius < image.x && center.y + radius > 0.0F &&
         center.y - radius < image.y;
}

}  // namespace

Color energy_color(core::Energy energy, core::Energy full) noexcept {
  const double t = full > core::Energy{} ? std::clamp(energy / full, 0.0, 1.0) : 0.0;
  return {mixed(low_energy_color.red, high_energy_color.red, t),
          mixed(low_energy_color.green, high_energy_color.green, t),
          mixed(low_energy_color.blue, high_energy_color.blue, t)};
}

void prepare_disks(std::span<const world::Particle> particles, core::Energy full_energy,
                   const Camera& camera, std::vector<Disk>& disks) {
  disks.clear();
  const core::Vec2<float> image = camera.viewport();
  const float radius =
      std::max(static_cast<float>(static_cast<double>(particle_radius) * camera.pixels_per_meter()),
               min_disk_radius);
  // Pas de reserve() : de près, il y a bien moins de disques que de particules.
  for (const world::Particle& particle : particles) {
    const core::Vec2<float> center = camera.to_screen(core::horizontal(particle.position));
    if (is_visible(center, radius, image)) {
      disks.push_back({center, radius, energy_color(particle.energy, full_energy)});
    }
  }
}

}  // namespace alife::viewer
