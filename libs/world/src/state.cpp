// SPDX-License-Identifier: MIT
#include "state.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>

#include "alife/core/random.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"
#include "alife/world/particles.hpp"

// Contrat : alife/world/particules.hpp (Depart, Parametres), et fiche T0.11, section 1 (table E).

namespace alife::world {

namespace {

/// Dans l'ordre de l'énumération Parametre.
constexpr std::array<Domain, 4> domains{{
    {"vitesse_max", &Parameters::max_speed, 1'000'000.0},
    {"agitation", &Parameters::agitation, 1.0},
    {"portee_echange", &Parameters::exchange_range, 1'000'000.0},
    {"part_echangee", &Parameters::exchange_fraction, 1.0},
}};

[[noreturn]] void reject(const std::string& reason) {
  throw std::invalid_argument("alife::world, départ du monde de particules : " + reason);
}

void require_valid_energy(const std::string& name, core::Energy energy) {
  if (!std::isfinite(energy.value()) || energy.value() < 0.0) {
    reject(name + " vaut " + std::to_string(energy.value()) +
            " J ; il faut un nombre fini, positif ou nul");
  }
}

/// Rend ce départ, ou lève std::invalid_argument.
const Setup& require_valid(const Setup& setup) {
  for (const Domain& domain : domains) {
    const double value = setup.parameters.*domain.field;
    if (!domain.contains(value)) {
      reject(std::string{domain.name} + " vaut " + std::to_string(value) +
              " ; il faut un nombre de 0 à " + std::to_string(domain.maximum));
    }
  }
  require_valid_energy("energie_totale", setup.total_energy);
  require_valid_energy("energie_max_initiale", setup.max_initial_energy);
  // Le réservoir paie les particules du départ : cette limite, qui ne dépend pas des tirages,
  // garantit qu'il peut toutes les payer.
  if (static_cast<double>(setup.particle_count) * setup.max_initial_energy >
      setup.total_energy) {
    reject(std::to_string(setup.particle_count) + " particules d'au plus " +
            std::to_string(setup.max_initial_energy.value()) +
            " J peuvent dépasser l'énergie totale, " +
            std::to_string(setup.total_energy.value()) + " J");
  }
  return setup;
}

/// Particule de cet identifiant à l'instant 0 : contrat de Depart::nombre_particules. Chaque tirage
/// a sa ligne, car leur ordre fait partie du contrat.
Particle place(core::EntityId id, const core::Random& random, const Setup& setup) {
  core::RandomStream stream = random.stream(id, core::Usage::InitialPlacement, core::StepNumber{0});
  const core::Vec2<float> sides = setup.space.size();
  const auto max_speed = static_cast<float>(setup.parameters.max_speed);
  Particle particle{.id = id};
  particle.position.x = stream.uniformf() * sides.x;
  particle.position.y = stream.uniformf() * sides.y;
  particle.velocity.x = max_speed * (2.0F * stream.uniformf() - 1.0F);
  particle.velocity.y = max_speed * (2.0F * stream.uniformf() - 1.0F);
  particle.energy = setup.max_initial_energy * stream.uniform();
  return particle;
}

}  // namespace

State::State(const Setup& world_setup)
    : setup{require_valid(world_setup)},
      parameters{world_setup.parameters},
      reservoir{world_setup.total_energy} {
  const core::Random random{setup.seed};
  particles.reserve(setup.particle_count);
  while (particles.size() < setup.particle_count) {
    particles.push_back(place(ids.next(), random, setup));
    reservoir -= particles.back().energy;
  }
}

const Domain* domain_of(Parameter parameter) noexcept {
  const auto index = static_cast<std::size_t>(parameter);
  return index < domains.size() ? &domains[index] : nullptr;
}

}  // namespace alife::world
