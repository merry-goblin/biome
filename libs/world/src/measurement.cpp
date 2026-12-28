// SPDX-License-Identifier: MIT
#include "measurement.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/system.hpp"
#include "alife/world/particles.hpp"
#include "state.hpp"

// Contrat : alife/world/particules.hpp (MondeParticules), et fiche T0.11, section 1 (table J).

namespace alife::world {

namespace {

/// Fixé par le contrat : une autre taille changerait les derniers bits de l'énergie totale.
constexpr std::size_t particles_per_chunk = 256;

[[noreturn]] void reject_name(const std::string& name) {
  throw std::invalid_argument("alife::world, monde de particules : le registre contient déjà « " +
                              name + " »");
}

std::vector<metrics::EventField> event_fields(const std::string& energy_meaning) {
  return {{.name = "energie", .unit = "J", .description = energy_meaning},
          {.name = "x", .unit = "m", .description = "position"},
          {.name = "y", .unit = "m", .description = "position"}};
}

void append(metrics::EventLog& events, core::Instant instant, const Particle& particle) {
  events.append(instant, particle.id,
                {particle.energy.value(), static_cast<double>(particle.position.x),
                 static_cast<double>(particle.position.y)});
}

}  // namespace

MeasurementSystem::Definitions MeasurementSystem::checked_definitions(
    const metrics::Registry& registry, core::Step sampling_period) {
  Definitions definitions{
      .series_list = {{{.name = "energie_totale",
                        .unit = "J",
                        .description = "reservoir et particules",
                        .period = sampling_period},
                       {.name = "energie_reservoir",
                        .unit = "J",
                        .description = "energie disponible pour les ajouts",
                        .period = sampling_period},
                       {.name = "particules",
                        .unit = "1",
                        .description = "nombre de particules",
                        .period = sampling_period},
                       {.name = "particules_hors_monde",
                        .unit = "1",
                        .description = "particules hors de l espace ; toujours 0",
                        .period = sampling_period}}},
      .events = {{{.name = "ajout",
                   .description = "particule ajoutee par une commande",
                   .fields = event_fields("payee par le reservoir")},
                  {.name = "retrait",
                   .description = "particule retiree par une commande",
                   .fields = event_fields("rendue au reservoir")}}}};
  for (const metrics::SeriesDefinition& definition : definitions.series_list) {
    if (registry.series(definition.name) != nullptr) {
      reject_name(definition.name);
    }
  }
  for (const metrics::EventDefinition& definition : definitions.events) {
    const auto has_this_name = [&](const metrics::EventLog& type) {
      return type.definition().name == definition.name;
    };
    if (std::ranges::any_of(registry.event_logs(), has_this_name)) {
      reject_name(definition.name);
    }
  }
  return definitions;
}

MeasurementSystem::MeasurementSystem(const State& state, metrics::Registry& registry)
    : MeasurementSystem{state, registry,
                        checked_definitions(registry, state.setup.movement_period)} {}

MeasurementSystem::MeasurementSystem(const State& state, metrics::Registry& registry,
                                     const Definitions& definitions)
    : state_{state},
      total_energy_{registry.add_series(definitions.series_list[0])},
      reservoir_energy_{registry.add_series(definitions.series_list[1])},
      particle_count_{registry.add_series(definitions.series_list[2])},
      particles_outside_world_{registry.add_series(definitions.series_list[3])},
      additions_{registry.add_event_log(definitions.events[0])},
      removals_{registry.add_event_log(definitions.events[1])} {}

void MeasurementSystem::prepare(const sched::Context& context) {
  const std::vector<Particle>& particles = state_.particles;
  const sched::Partition chunks{particles.size(), particles_per_chunk};
  total_ = context.sum_chunks(chunks, state_.reservoir, [&](const sched::Chunk& chunk) {
    core::Energy chunk_total{};
    for (std::size_t index = chunk.start; index < chunk.end; ++index) {
      chunk_total += particles[index].energy;
    }
    return chunk_total;
  });
  outside_count_ = context.sum_chunks(chunks, std::size_t{0}, [&](const sched::Chunk& chunk) {
    std::size_t chunk_total = 0;
    for (std::size_t index = chunk.start; index < chunk.end; ++index) {
      if (!state_.setup.space.contains(core::horizontal(particles[index].position))) {
        ++chunk_total;
      }
    }
    return chunk_total;
  });
}

void MeasurementSystem::resolve(const sched::Context& context) {
  const core::Instant instant = context.now();
  total_energy_.record(instant, total_.value());
  reservoir_energy_.record(instant, state_.reservoir.value());
  particle_count_.record(instant, static_cast<double>(state_.particles.size()));
  particles_outside_world_.record(instant, static_cast<double>(outside_count_));
}

void MeasurementSystem::log_addition(core::Instant instant, const Particle& particle) {
  append(additions_, instant, particle);
}

void MeasurementSystem::log_removal(core::Instant instant, const Particle& particle) {
  append(removals_, instant, particle);
}

}  // namespace alife::world
