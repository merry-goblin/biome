// SPDX-License-Identifier: MIT
#include "alife/viewer/worlds.hpp"

#include <cstddef>

#include "alife/command/commands.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"

namespace alife::viewer {

namespace {

/// Énergie d'une particule pleine : la couleur la plus chaude.
constexpr core::Energy full_energy{4.0};

/// Des particules qui vont tout droit, dans un carré en tore.
world::Setup straight_lines(float side, std::size_t particle_count, core::Energy total_energy) {
  return {.seed = 1,
          .space = spatial::Space{{side, side}, spatial::Topology::Torus},
          .parameters = {.agitation = 0.0},
          .particle_count = particle_count,
          .total_energy = total_energy,
          .max_initial_energy = full_energy};
}

}  // namespace

world::Setup starting_world() {
  return straight_lines(30.0F, 400, core::Energy{2'000.0});
}

world::Setup crowded_world() {
  return straight_lines(100.0F, 11'000, core::Energy{50'000.0});
}

TestCard test_card() {
  using command::AddParticle;
  using core::Energy;
  return {.setup = {.seed = 0,
                    .space = spatial::Space{{8.0F, 6.0F}, spatial::Topology::Torus},
                    .particle_count = 0,
                    .total_energy = Energy{100.0},
                    .max_initial_energy = full_energy},
          .commands = {AddParticle{.position = {2.0F, 1.5F}, .energy = Energy{0.0}},
                       AddParticle{.position = {6.0F, 1.5F}, .energy = Energy{4.0}},
                       AddParticle{.position = {4.0F, 4.5F}, .energy = Energy{1.0}},
                       AddParticle{.position = {4.25F, 4.5F}, .energy = Energy{4.0}}}};
}

}  // namespace alife::viewer
