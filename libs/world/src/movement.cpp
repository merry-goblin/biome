// SPDX-License-Identifier: MIT
#include "movement.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/system.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "state.hpp"

// Contrat : alife/world/particules.hpp (MondeParticules::avancer_jusqua), et fiche T0.11, section 1
// (table M). Les formules sont fixées, ordre des opérations compris.

namespace alife::world {

namespace {

/// Sans effet sur le résultat : chaque particule se calcule seule.
constexpr std::size_t particles_per_chunk = 256;

/// Ce qui est commun à toutes les particules pendant un pas.
struct Settings {
  float max_speed{};  ///< V
  float agitation{};    ///< a
  float duration{};        ///< dt, en secondes neuronales
};

/// Nouvelle vitesse sur un axe, d'après le tirage u.
float change(float velocity, float u, const Settings& settings) {
  const float target = settings.max_speed * (2.0F * u - 1.0F);
  // std::clamp et pas une autre écriture : elle donne le signe du zéro quand V vaut 0.
  return std::clamp((1.0F - settings.agitation) * velocity + settings.agitation * target,
                    -settings.max_speed, settings.max_speed);
}

/// Ramène entre les murs d'un axe, avec autant de rebonds qu'il faut : le trajet se replie tous les
/// deux côtés, et sa seconde moitié se parcourt à l'envers.
void bounce(float& position, float& velocity, float side) {
  float r = std::fmod(position, 2.0F * side);
  if (r < 0.0F) {
    r = r + 2.0F * side;
  }
  if (r > side) {
    r = 2.0F * side - r;
    velocity = -velocity;
  }
  position = r + 0.0F;  // -0 devient 0
}

}  // namespace

MovementSystem::MovementSystem(State& state) : state_{state}, random_{state.setup.seed} {}

void MovementSystem::apply(const sched::Context& context) {
  const Settings settings{
      .max_speed = static_cast<float>(state_.parameters.max_speed),
      .agitation = static_cast<float>(state_.parameters.agitation),
      .duration = static_cast<float>(core::to_duration(context.period()).value())};
  const spatial::Space& space = state_.setup.space;
  const sched::Partition chunks{state_.particles.size(), particles_per_chunk};
  context.for_each_chunk(chunks, [&](const sched::Chunk& chunk) {
    for (std::size_t index = chunk.start; index < chunk.end; ++index) {
      Particle& particle = state_.particles[index];
      core::RandomStream stream =
          random_.stream(particle.id, core::Usage::Movement, context.number());
      core::Vec3<float>& position = particle.position;
      core::Vec3<float>& velocity = particle.velocity;
      velocity.x = change(velocity.x, stream.uniformf(), settings);
      velocity.y = change(velocity.y, stream.uniformf(), settings);
      position.x = position.x + velocity.x * settings.duration;
      position.y = position.y + velocity.y * settings.duration;
      if (space.topology() == spatial::Topology::Torus) {
        position = core::to_3d(space.wrap(core::horizontal(position)));
      } else {
        bounce(position.x, velocity.x, space.size().x);
        bounce(position.y, velocity.y, space.size().y);
      }
    }
  });
}

}  // namespace alife::world
