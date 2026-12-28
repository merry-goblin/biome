// SPDX-License-Identifier: MIT
#pragma once

// Référence naïve du monde de particules (tranche T0.11, C1, C5 et C8) : une seconde version du
// monde, écrite d'après les seuls contrats de particules.hpp, pour être évidente et non rapide. Un
// seul thread, des boucles simples, toutes les paires examinées une à une. Elle emploie Espace,
// Aleatoire et HacheurEtat, vérifiés par les tests de leurs briques ; ni Index, ni Ordonnanceur.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "alife/core/random.hpp"
#include "alife/core/hashing.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "world_helpers.hpp"

namespace alife::world::tests {

/// Hash d'un état, d'après le contrat de MondeParticules::hash.
inline std::uint64_t contract_hash(const State& state, std::uint64_t last_id) {
  core::StateHasher hasher;
  hasher.add(state.instant.microseconds());
  hasher.add(last_id);
  hasher.add(state.reserve.value());
  hasher.add(state.settings.max_speed);
  hasher.add(state.settings.agitation);
  hasher.add(state.settings.exchange_range);
  hasher.add(state.settings.exchange_fraction);
  hasher.add(state.present.size());
  for (const Particle& item : state.present) {
    hasher.add(item.id.value);
    hasher.add(item.position.x);
    hasher.add(item.position.y);
    hasher.add(item.position.z);
    hasher.add(item.velocity.x);
    hasher.add(item.velocity.y);
    hasher.add(item.velocity.z);
    hasher.add(item.energy.value());
  }
  return hasher.value();
}

class NaiveWorld {
 public:
  explicit NaiveWorld(const Setup& setup) : setup_{setup}, random_{setup.seed} {
    state_.reserve = setup.total_energy;
    state_.settings = setup.parameters;
    const Vec2<float> sides = setup.space.size();
    const float limit = static_cast<float>(setup.parameters.max_speed);
    for (std::size_t n = 0; n < setup.particle_count; ++n) {
      Particle item;
      item.id = EntityId{++last_};
      core::RandomStream stream =
          random_.stream(item.id, core::Usage::InitialPlacement, core::StepNumber{0});
      item.position.x = stream.uniformf() * sides.x;
      item.position.y = stream.uniformf() * sides.y;
      item.velocity.x = limit * (2.0F * stream.uniformf() - 1.0F);
      item.velocity.y = limit * (2.0F * stream.uniformf() - 1.0F);
      item.energy = Energy{setup.max_initial_energy.value() * stream.uniform()};
      state_.reserve -= item.energy;
      state_.present.push_back(item);
    }
  }

  [[nodiscard]] const State& state() const { return state_; }
  [[nodiscard]] std::uint64_t hash() const { return contract_hash(state_, last_); }

  void advance_to(Instant end) {
    while (true) {
      const std::int64_t movement =
          static_cast<std::int64_t>(movement_steps_) * setup_.movement_period.microseconds();
      const std::int64_t exchange =
          static_cast<std::int64_t>(exchange_steps_) * setup_.exchange_period.microseconds();
      if (std::min(movement, exchange) >= end.microseconds()) {
        break;
      }
      // À instant égal, le mouvement passe le premier.
      if (movement <= exchange) {
        move_particles();
        ++movement_steps_;
      } else {
        exchange_energy();
        ++exchange_steps_;
      }
    }
    state_.instant = end;
  }

  Response add(Vec2<float> position, Vec2<float> velocity, Energy energy) {
    if (!setup_.space.contains(position)) {
      return {Rejection::PositionOutsideWorld};
    }
    if (!std::isfinite(velocity.x) || !std::isfinite(velocity.y)) {
      return {Rejection::InvalidVelocity};
    }
    if (!std::isfinite(energy.value()) || energy.value() < 0.0) {
      return {Rejection::InvalidEnergy};
    }
    if (state_.reserve < energy) {
      return {Rejection::InsufficientReservoir};
    }
    const EntityId id{++last_};
    state_.reserve -= energy;
    state_.present.push_back({id, core::to_3d(position), core::to_3d(velocity), energy});
    return {Rejection::None, id};
  }

  Response remove(EntityId id) {
    for (std::size_t index = 0; index < state_.present.size(); ++index) {
      if (state_.present[index].id == id) {
        state_.reserve += state_.present[index].energy;
        state_.present.erase(state_.present.begin() + static_cast<std::ptrdiff_t>(index));
        return {Rejection::None, id};
      }
    }
    return {Rejection::UnknownParticle};
  }

  Response set_parameter(Parameter parameter, double value) {
    const bool is_fraction =
        parameter == Parameter::Agitation || parameter == Parameter::ExchangeFraction;
    if (!(value >= 0.0 && value <= (is_fraction ? 1.0 : 1'000'000.0))) {
      return {Rejection::InvalidValue};
    }
    switch (parameter) {
      case Parameter::MaxSpeed:
        state_.settings.max_speed = value;
        break;
      case Parameter::Agitation:
        state_.settings.agitation = value;
        break;
      case Parameter::ExchangeRange:
        state_.settings.exchange_range = value;
        break;
      case Parameter::ExchangeFraction:
        state_.settings.exchange_fraction = value;
        break;
    }
    return {};
  }

 private:
  struct Pair {
    std::size_t i{};
    std::size_t j{};
    float distance{};
  };

  void move_particles() {
    const float limit = static_cast<float>(state_.settings.max_speed);
    const float randomness = static_cast<float>(state_.settings.agitation);
    const float dt = static_cast<float>(core::to_duration(setup_.movement_period).value());
    const Vec2<float> sides = setup_.space.size();
    for (Particle& item : state_.present) {
      core::RandomStream stream =
          random_.stream(item.id, core::Usage::Movement, core::StepNumber{movement_steps_});
      advance_on_axis(item.position.x, item.velocity.x, stream.uniformf(), limit, randomness, dt);
      advance_on_axis(item.position.y, item.velocity.y, stream.uniformf(), limit, randomness, dt);
      if (setup_.space.topology() == Topology::Torus) {
        item.position = core::to_3d(setup_.space.wrap(core::horizontal(item.position)));
      } else {
        bounce(item.position.x, item.velocity.x, sides.x);
        bounce(item.position.y, item.velocity.y, sides.y);
      }
    }
  }

  static void advance_on_axis(float& p, float& v, float u, float limit, float randomness,
                                 float dt) {
    const float c = limit * (2.0F * u - 1.0F);
    v = std::clamp((1.0F - randomness) * v + randomness * c, -limit, limit);
    p = p + v * dt;
  }

  static void bounce(float& p, float& v, float side) {
    float r = std::fmod(p, 2.0F * side);
    if (r < 0.0F) {
      r = r + 2.0F * side;
    }
    if (r > side) {
      r = 2.0F * side - r;
      v = -v;
    }
    p = r + 0.0F;
  }

  void exchange_energy() {
    std::vector<Particle>& all = state_.present;
    const float range = static_cast<float>(state_.settings.exchange_range);
    std::vector<std::size_t> neighbors(all.size(), 0);
    std::vector<Pair> pairs;
    for (std::size_t i = 0; i < all.size(); ++i) {
      const std::size_t already = pairs.size();
      for (std::size_t j = i + 1; j < all.size(); ++j) {
        const float distance = core::norm(setup_.space.displacement(
            core::horizontal(all[i].position), core::horizontal(all[j].position)));
        if (distance <= range) {
          ++neighbors[i];
          ++neighbors[j];
          pairs.push_back({i, j, distance});
        }
      }
      // Les paires de i sont déjà par j croissant : à distance égale, l'ordre reste.
      std::stable_sort(pairs.begin() + static_cast<std::ptrdiff_t>(already), pairs.end(),
                       [](const Pair& a, const Pair& b) { return a.distance < b.distance; });
    }
    std::vector<double> amounts;
    for (const Pair& pair : pairs) {
      const double divisor =
          1.0 + static_cast<double>(std::max(neighbors[pair.i], neighbors[pair.j]));
      amounts.push_back(state_.settings.exchange_fraction *
                          (all[pair.i].energy - all[pair.j].energy).value() / divisor);
    }
    for (std::size_t index = 0; index < pairs.size(); ++index) {
      all[pairs[index].i].energy -= Energy{amounts[index]};
      all[pairs[index].j].energy += Energy{amounts[index]};
    }
  }

  Setup setup_;
  core::Random random_;
  State state_{};
  std::uint64_t last_{};
  std::uint64_t movement_steps_{};
  std::uint64_t exchange_steps_{};
};

inline State state_of(const NaiveWorld& world) {
  return world.state();
}

}  // namespace alife::world::tests
