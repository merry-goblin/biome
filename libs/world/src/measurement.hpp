// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <cstddef>

#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/sched/system.hpp"
#include "state.hpp"

// Mesures du monde de particules (tranche T0.11). Privé à la brique ; noms, unités et champs :
// contrat de MondeParticules.

namespace alife::world {

/// Mesure l'état avant tout autre système, et note les ajouts et les retraits. Ne lit l'état qu'en
/// constante : mesurer ne peut rien y changer.
class MeasurementSystem final : public sched::System {
 public:
  /// Déclare les quatre séries et les deux types d'événements du monde. Lève std::invalid_argument
  /// si le registre contient déjà l'un des six noms ; il n'a alors pas changé.
  MeasurementSystem(const State& state, metrics::Registry& registry);

  void prepare(const sched::Context& context) override;
  void resolve(const sched::Context& context) override;

  void log_addition(core::Instant instant, const Particle& particle);
  void log_removal(core::Instant instant, const Particle& particle);

 private:
  struct Definitions {
    std::array<metrics::SeriesDefinition, 4> series_list;
    std::array<metrics::EventDefinition, 2> events;
  };

  /// Les définitions, une fois vérifié qu'aucun de leurs noms n'est pris dans ce registre.
  static Definitions checked_definitions(const metrics::Registry& registry,
                                         core::Step sampling_period);

  /// `definitions` vient de definitions_libres : c'est la seule façon d'arriver aux déclarations,
  /// qui ne peuvent donc plus être refusées une fois commencées.
  MeasurementSystem(const State& state, metrics::Registry& registry,
                    const Definitions& definitions);

  const State& state_;
  metrics::Series& total_energy_;
  metrics::Series& reservoir_energy_;
  metrics::Series& particle_count_;
  metrics::Series& particles_outside_world_;
  metrics::EventLog& additions_;
  metrics::EventLog& removals_;

  // Calculés par lots dans `preparer`, donnés au registre par `resoudre`.
  core::Energy total_{};
  std::size_t outside_count_{};
};

}  // namespace alife::world
