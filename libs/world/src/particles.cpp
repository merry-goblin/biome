// SPDX-License-Identifier: MIT
#include "alife/world/particles.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "alife/core/random.hpp"
#include "alife/core/hashing.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/sched/scheduler.hpp"
#include "exchange.hpp"
#include "state.hpp"
#include "measurement.hpp"
#include "movement.hpp"

// Contrat : alife/world/particules.hpp, et fiche T0.11, section 1. Ici : la composition du monde et
// ses modifications. Les systèmes sont dans mesure.cpp, mouvement.cpp et echange.cpp ; l'état et le
// départ, dans etat.cpp.

namespace alife::world {

class ParticleWorld::Impl {
 public:
  Impl(const Setup& world_setup, std::size_t thread_count, metrics::Registry* registry);

  // L'ordonnanceur en dernier, donc détruit le premier : il garde l'adresse des systèmes.
  State state;
  MovementSystem movement;
  ExchangeSystem exchange;
  std::optional<MeasurementSystem> measurement{};  ///< vide sans registre
  sched::Scheduler scheduler;
};

// L'état refuse un départ faux, l'ordonnanceur un nombre de threads, la mesure un nom déjà pris. La
// mesure vient donc après tout le reste, threads compris : metrics ne sait pas retirer une série,
// et un refus doit laisser le registre intact. L'ordre des systèmes, lui, vient des priorités.
ParticleWorld::Impl::Impl(const Setup& world_setup, std::size_t thread_count,
                                  metrics::Registry* registry)
    : state{world_setup}, movement{state}, exchange{state}, scheduler{thread_count} {
  scheduler.add({.name = "mouvement",
                        .period = state.setup.movement_period,
                        .priority = 10,
                        .usages = {core::Usage::Movement}},
                       movement);
  scheduler.add({.name = "echange", .period = state.setup.exchange_period, .priority = 20},
                       exchange);
  if (registry != nullptr) {
    measurement.emplace(state, *registry);
    scheduler.add({.name = "mesure",
                          .period = state.setup.movement_period,
                          .priority = std::numeric_limits<int>::min()},
                         *measurement);
  }
}

ParticleWorld::ParticleWorld(const Setup& world_setup, std::size_t thread_count,
                                 metrics::Registry* registry)
    : impl_{std::make_unique<Impl>(world_setup, thread_count, registry)} {}

ParticleWorld::~ParticleWorld() = default;

const Setup& ParticleWorld::setup() const noexcept {
  return impl_->state.setup;
}

const Parameters& ParticleWorld::parameters() const noexcept {
  return impl_->state.parameters;
}

std::span<const Particle> ParticleWorld::particles() const noexcept {
  return impl_->state.particles;
}

core::Energy ParticleWorld::reservoir() const noexcept {
  return impl_->state.reservoir;
}

core::Instant ParticleWorld::now() const noexcept {
  return impl_->scheduler.now();
}

std::uint64_t ParticleWorld::hash() const noexcept {
  const State& state = impl_->state;
  core::StateHasher hasher;
  hasher.add(now().microseconds());
  hasher.add(state.ids.state().last);
  hasher.add(state.reservoir.value());
  hasher.add(state.parameters.max_speed);
  hasher.add(state.parameters.agitation);
  hasher.add(state.parameters.exchange_range);
  hasher.add(state.parameters.exchange_fraction);
  hasher.add(state.particles.size());
  for (const Particle& particle : state.particles) {
    hasher.add(particle.id.value);
    hasher.add(particle.position.x);
    hasher.add(particle.position.y);
    hasher.add(particle.position.z);
    hasher.add(particle.velocity.x);
    hasher.add(particle.velocity.y);
    hasher.add(particle.velocity.z);
    hasher.add(particle.energy.value());
  }
  return hasher.value();
}

void ParticleWorld::advance_to(core::Instant end) {
  impl_->scheduler.advance_to(end);
}

// --- Modifications ------------------------------------------------------------------------------
// Les refus d'abord, dans l'ordre de l'énumération Refus ; rien n'est écrit avant le dernier. Puis
// ce qui peut manquer de mémoire, la liste et l'événement ; et enfin ce qui ne peut plus échouer.
// Une modification est donc faite en entier, ou pas du tout.

Response ParticleWorld::add(core::Vec2<float> position, core::Vec2<float> velocity,
                                 core::Energy energy) {
  State& state = impl_->state;
  if (!state.setup.space.contains(position)) {
    return {.rejection = Rejection::PositionOutsideWorld};
  }
  if (!std::isfinite(velocity.x) || !std::isfinite(velocity.y)) {
    return {.rejection = Rejection::InvalidVelocity};
  }
  if (!std::isfinite(energy.value()) || energy.value() < 0.0) {
    return {.rejection = Rejection::InvalidEnergy};
  }
  if (energy > state.reservoir) {
    return {.rejection = Rejection::InsufficientReservoir};
  }
  // Une copie du générateur, gardée à la fin seulement : un échec ne consomme pas d'identifiant.
  core::IdGenerator ids{state.ids.state()};
  const Particle incoming{.id = ids.next(),
                           .position = core::to_3d(position),
                           .velocity = core::to_3d(velocity),
                           .energy = energy};
  state.particles.push_back(incoming);  // le plus grand identifiant : la liste reste rangée
  if (auto& measurement = impl_->measurement; measurement.has_value()) {
    try {
      measurement->log_addition(now(), incoming);
    } catch (...) {
      state.particles.pop_back();
      throw;
    }
  }
  state.ids = std::move(ids);
  state.reservoir -= energy;
  return {.entity = incoming.id};
}

Response ParticleWorld::remove(core::EntityId id) {
  State& state = impl_->state;
  const auto found = std::ranges::lower_bound(state.particles, id, {}, &Particle::id);
  if (found == state.particles.end() || found->id != id) {
    return {.rejection = Rejection::UnknownParticle};
  }
  if (auto& measurement = impl_->measurement; measurement.has_value()) {
    measurement->log_removal(now(), *found);
  }
  state.reservoir += found->energy;
  state.particles.erase(found);  // et non un échange avec la dernière : la liste reste rangée
  return {.entity = id};
}

Response ParticleWorld::set_parameter(Parameter parameter, double value) {
  const Domain* const domain = domain_of(parameter);
  if (domain == nullptr || !domain->contains(value)) {
    return {.rejection = Rejection::InvalidValue};
  }
  impl_->state.parameters.*domain->field = value;
  return {};
}

}  // namespace alife::world
