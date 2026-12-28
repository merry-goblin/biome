// SPDX-License-Identifier: MIT
// Mesures d'un monde (tranche T0.11, C10) : elles décrivent l'état à leur date, commandes de cet
// instant comprises, avant les pas qui y commencent. Les noms, les unités et les champs sont
// vérifiés sur une simulation complète dans libs/command/tests (C13).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "world_helpers.hpp"

namespace {

using namespace alife::world::tests;
using alife::metrics::Event;
using alife::metrics::EventLog;
using alife::metrics::Registry;
using alife::metrics::Series;
using alife::world::ParticleWorld;
using alife::world::Particle;
using alife::world::Rejection;

/// Énergie totale d'après le contrat : le réservoir, plus la somme de chaque lot de 256 particules,
/// dans l'ordre. Avec un lot plus grand que le monde, c'est la somme ordinaire des particules.
double total_by_chunks(const State& state, std::size_t chunk_size) {
  double total = state.reserve.value();
  for (std::size_t start = 0; start < state.present.size(); start += chunk_size) {
    const std::size_t end = std::min(start + chunk_size, state.present.size());
    double partial = 0.0;
    for (std::size_t index = start; index < end; ++index) {
      partial += state.present[index].energy.value();
    }
    total += partial;
  }
  return total;
}

/// Dernière mesure d'une série : « valeur a instant ».
std::string last_of(const Registry& registry, const std::string& name) {
  const Series* const series = registry.series(name);
  if (series == nullptr || !series->last().has_value()) {
    return "aucune mesure de " + name;
  }
  const auto sample = *series->last();
  return to_text(sample.value) + " a " + to_text(sample.instant.microseconds());
}

/// Événements d'un type : leur nombre, puis le dernier, « instant ; entite ; valeurs ».
std::string events_of(const Registry& registry, const std::string& name) {
  for (const EventLog& type : registry.event_logs()) {
    if (type.definition().name == name && type.count() > 0) {
      const Event last = type.event(type.count() - 1);
      std::string line = to_text(type.count()) + " : " + to_text(last.instant.microseconds()) +
                          " ; " + to_text(last.entity.value);
      for (const double value : last.values) {
        line += " ; " + to_text(value);
      }
      return line;
    }
  }
  return "aucun evenement " + name;
}

std::string expected_events(std::size_t count, Instant instant, const Particle& item) {
  return to_text(count) + " : " + to_text(instant.microseconds()) + " ; " + to_text(item.id.value) +
         " ; " + to_text(item.energy.value()) + " ; " +
         to_text(static_cast<double>(item.position.x)) + " ; " +
         to_text(static_cast<double>(item.position.y));
}

}  // namespace

TEST_CASE("C10 T11 - energie totale mesuree avant les pas", "[world][mesures][C10]") {
  constexpr std::int64_t step_count = 60;
  constexpr std::int64_t step = 10'000;
  for (const std::size_t count : {std::size_t{200}, std::size_t{700}}) {
    CAPTURE(count);
    const Space space{{15.0F, 15.0F}, Topology::Torus};
    Registry registry;
    ParticleWorld world{{.seed = 1010 + count,
                           .space = space,
                           .particle_count = count,
                           .total_energy = Energy{4.1 * static_cast<double>(count)},
                           .max_initial_energy = Energy{4.0}},
                          count == 700 ? std::size_t{8} : std::size_t{1},
                          &registry};
    Draws draws{count};
    int step_differences = 0;   // dates où les pas changent le dernier chiffre de la somme
    int chunk_differences = 0;  // dates où une somme sans lots ne donne pas le même dernier chiffre
    std::size_t repeat = 0;
    // Un ajout, un retrait et un refus. Les particules du départ ne sont pas des ajouts.
    const auto modify = [&](std::int64_t number) {
      ++repeat;
      const Vec2<float> position = draws.point(space);
      const Vec2<float> velocity = draws.velocity(1.0F);
      REQUIRE(world.add(position, velocity, draws.energy(2.0)).rejection == Rejection::None);
      const Particle added = world.particles().back();
      const Particle chosen = world.particles()[static_cast<std::size_t>(number)];
      REQUIRE(world.remove(chosen.id).rejection == Rejection::None);
      REQUIRE(world.remove(chosen.id).rejection == Rejection::UnknownParticle);
      CHECK(events_of(registry, "ajout") ==
            expected_events(repeat, world.now(), added));
      CHECK(events_of(registry, "retrait") ==
            expected_events(repeat, world.now(), chosen));
    };
    for (std::int64_t number = 0; number < step_count; ++number) {
      if (number % 3 == 0) {
        modify(number);
      }
      const State state = state_of(world);
      const double total = total_by_chunks(state, 256);
      chunk_differences += total != total_by_chunks(state, state.present.size()) ? 1 : 0;

      // Un peu après l'instant, une modification de plus : la mesure ne la voit pas.
      world.advance_to(Instant{number * step + 1});
      step_differences += total != total_by_chunks(state_of(world), 256) ? 1 : 0;
      if (number % 7 == 5) {
        modify(number);
      }
      CAPTURE(number);
      const std::string time = " a " + to_text(number * step);
      REQUIRE(last_of(registry, "energie_totale") == to_text(total) + time);
      REQUIRE(last_of(registry, "energie_reservoir") == to_text(state.reserve.value()) + time);
      REQUIRE(last_of(registry, "particules") == to_text(state.present.size()) + time);
      REQUIRE(last_of(registry, "particules_hors_monde") == "0" + time);
      world.advance_to(Instant{(number + 1) * step});
      REQUIRE(last_of(registry, "energie_totale") == to_text(total) + time);
    }
    // Le test verrait une mesure faite après les pas, ou une somme faite autrement.
    CHECK(step_differences > 10);
    if (count > 256) {
      CHECK(chunk_differences > 10);
    }
  }
}
