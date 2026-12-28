// SPDX-License-Identifier: MIT
// Départ d'un monde (tranche T0.11, C1) : état à l'instant 0, départs refusés, et registre de
// mesures intact après un refus.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "world_helpers.hpp"
#include "naive_reference.hpp"

namespace {

using namespace alife::world::tests;
using alife::metrics::Registry;
using alife::metrics::Series;
using alife::world::Setup;
using alife::world::ParticleWorld;

/// Départ de `nombre` particules d'au plus 2 J, pour 100 J en tout.
Setup small_setup(std::size_t count) {
  return {.seed = 11,
          .space = Space{{8.0F, 8.0F}, Topology::Torus},
          .particle_count = count,
          .total_energy = Energy{100.0},
          .max_initial_energy = Energy{2.0}};
}

// --- Contenu d'un registre ----------------------------------------------------------------------

void add_one_series(Registry& registry, const std::string& name) {
  registry.add_series(
      {.name = name, .unit = "K", .description = "serie etrangere", .period = Step{10}});
}

void add_one_event_log(Registry& registry, const std::string& name) {
  registry.add_event_log({.name = name, .description = "type etranger"});
}

/// Tout ce que contient un registre : noms, unités, champs, nombre de mesures et d'événements.
std::vector<std::string> contents_of(const Registry& registry) {
  std::vector<std::string> lines;
  for (const Series& series : registry.series_list()) {
    lines.push_back("serie " + series.definition().name + " en " + series.definition().unit + ", " +
                     std::to_string(series.windows().size()) + " mesures");
  }
  for (const alife::metrics::EventLog& type : registry.event_logs()) {
    lines.push_back("evenements " + type.definition().name + ", " +
                     std::to_string(type.definition().fields.size()) + " champs, " +
                     std::to_string(type.count()) + " notes");
  }
  return lines;
}

// --- Départs refusés ----------------------------------------------------------------------------

struct RejectedSetup {
  std::string reason{};
  std::function<void(Setup&)> corrupt{};
};

std::vector<RejectedSetup> rejected_setups() {
  std::vector<RejectedSetup> rejected_values;
  const auto reject = [&](const std::string& reason, const std::function<void(Setup&)>& corrupt) {
    rejected_values.push_back({reason, corrupt});
  };
  for (const double x : {-0.1, 1'000'000.1, quiet_nan, infinity, -infinity}) {
    reject("vitesse_max " + to_text(x), [x](Setup& d) { d.parameters.max_speed = x; });
    reject("portee_echange " + to_text(x), [x](Setup& d) { d.parameters.exchange_range = x; });
  }
  for (const double x : {-0.1, 1.0000001, quiet_nan, infinity, -infinity}) {
    reject("agitation " + to_text(x), [x](Setup& d) { d.parameters.agitation = x; });
    reject("part_echangee " + to_text(x), [x](Setup& d) { d.parameters.exchange_fraction = x; });
  }
  for (const double x : {-1.0, quiet_nan, infinity, -infinity}) {
    reject("energie_totale " + to_text(x), [x](Setup& d) { d.total_energy = Energy{x}; });
    reject("energie_max_initiale " + to_text(x),
            [x](Setup& d) { d.max_initial_energy = Energy{x}; });
  }
  return rejected_values;
}

}  // namespace

TEST_CASE("C1 T11 - depart refait d apres le contrat", "[world][depart][C1]") {
  // Des côtés différents, et des nombres que float et double n'arrondissent pas pareil. La
  // deuxième graine emploie ses 64 bits.
  for (const Topology topology : both_topologies) {
    for (const std::uint64_t seed : {std::uint64_t{7}, std::uint64_t{0x0123'4567'89AB'CDEF}}) {
      CAPTURE(name_of(topology), seed);
      const Setup setup{.seed = seed,
                          .space = Space{{30.0F, 12.7F}, topology},
                          .parameters = {.max_speed = 1.7},
                          .particle_count = 200,
                          .total_energy = Energy{1000.0},
                          .max_initial_energy = Energy{4.1}};
      const ParticleWorld world{setup, 2};
      const State state = state_of(world);
      CHECK(difference(state, NaiveWorld{setup}.state()) == "");
      CHECK(world.now() == Instant{0});
      REQUIRE(state.present.size() == 200);
      CHECK(state.present.front().id == EntityId{1});
      CHECK(state.present.back().id == EntityId{200});
    }
  }

  // Un monde vide, sans énergie, avance.
  ParticleWorld empty{{.seed = 1, .space = Space{{8.0F, 8.0F}, Topology::Walls}}, 1};
  empty.advance_to(Instant{50'000});
  CHECK(empty.now() == Instant{50'000});
  CHECK(empty.particles().empty());
  CHECK(empty.reservoir() == Energy{0.0});
}

TEST_CASE("C1 T11 - departs refuses sans toucher au registre", "[world][depart][C1]") {
  Registry registry;
  Series& temperature = registry.add_series(
      {.name = "temperature", .unit = "K", .description = "etrangere", .period = Step{10}});
  temperature.record(Instant{0}, 280.0);
  temperature.record(Instant{10}, 281.0);
  add_one_event_log(registry, "averse");
  const std::vector<std::string> before = contents_of(registry);

  const auto reject = [&](const Setup& setup, std::size_t thread_count) {
    CHECK(error_from([&] { const ParticleWorld world{setup, thread_count}; }) ==
          Error::InvalidArgument);
    CHECK(error_from([&] { const ParticleWorld world{setup, thread_count, &registry}; }) ==
          Error::InvalidArgument);
    CHECK(contents_of(registry) == before);
  };
  for (const RejectedSetup& rejected : rejected_setups()) {
    for (const std::size_t count : {std::size_t{0}, std::size_t{5}}) {
      CAPTURE(rejected.reason, count);
      Setup setup = small_setup(count);
      rejected.corrupt(setup);
      reject(setup, 1);
    }
  }
  // Nombre de particules fois énergie maximale : un cheveu au-dessus de l'énergie totale.
  Setup valid_setup = small_setup(50);
  Setup too_much = valid_setup;
  too_much.total_energy = Energy{std::nextafter(100.0, 0.0)};
  reject(too_much, 1);
  // Nombres de threads que sched refuse aussi.
  reject(valid_setup, 0);
  reject(valid_setup, 257);

  // Exactement à la limite : accepté, avec ce même registre, et ce qui était étranger le reste.
  ParticleWorld world{valid_setup, 1, &registry};
  world.advance_to(Instant{20'000});
  CHECK(registry.series_list().size() == 5);
  CHECK(registry.event_logs().size() == 3);
  CHECK(temperature.windows().size() == 2);
  const Series* const total = registry.series("energie_totale");
  REQUIRE(total != nullptr);
  CHECK(total->windows().size() == 2);
  CHECK(world.reservoir() >= Energy{0.0});

  // Sans particule, l'énergie maximale peut dépasser l'énergie totale.
  Setup without_energy = small_setup(0);
  without_energy.total_energy = Energy{0.0};
  CHECK(ParticleWorld{without_energy, 1}.particles().empty());
}

TEST_CASE("C1 T11 - noms deja pris dans le registre", "[world][depart][C1]") {
  const std::vector<std::string> series_names{"energie_totale", "energie_reservoir",
                                                 "particules", "particules_hors_monde"};
  const std::vector<std::string> event_names{"ajout", "retrait"};
  const auto reject = [](const Registry& registry, Registry* given) {
    const std::vector<std::string> before = contents_of(registry);
    CHECK(error_from([&] { const ParticleWorld world{small_setup(5), 1, given}; }) ==
          Error::InvalidArgument);
    CHECK(contents_of(registry) == before);
  };
  for (const std::string& name : series_names) {
    CAPTURE(name);
    Registry registry;
    add_one_series(registry, name);
    reject(registry, &registry);
  }
  for (const std::string& name : event_names) {
    CAPTURE(name);
    Registry registry;
    add_one_event_log(registry, name);
    reject(registry, &registry);
  }

  // Une série et un type d'événements peuvent porter le même nom : rien n'est pris ici.
  Registry crossed;
  add_one_series(crossed, "ajout");
  add_one_event_log(crossed, "energie_totale");
  const ParticleWorld world{small_setup(5), 1, &crossed};
  CHECK(crossed.series_list().size() == 5);
  CHECK(crossed.event_logs().size() == 3);
}
