// SPDX-License-Identifier: MIT
// Dates des commandes (tranche T0.11) : table D, date exacte (C11, critère du palier) ; ordre des
// commandes (C12) ; dates refusées (C14).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "command_helpers.hpp"

namespace {

using namespace alife::command::tests;
using alife::command::AddParticle;
using alife::command::Command;
using alife::command::JournalEntry;
using alife::command::SetParameter;
using alife::command::RemoveParticle;
using alife::command::Simulation;
using alife::metrics::Registry;
using alife::world::ParticleWorld;

/// Monde de la table D : un pas de 0,5 s, sans hasard.
Setup table_d_setup() {
  return {.seed = 4,
          .space = Space{{8.0F, 8.0F}, Topology::Torus},
          .parameters = {.max_speed = 10.0, .agitation = 0.0},
          .total_energy = Energy{10.0},
          .movement_period = Step{500'000}};
}

/// Un ajout en (1 ; 1), à 2 m/s vers la droite : 1 m par pas.
const Command launch = AddParticle{{1.0F, 1.0F}, {2.0F, 0.0F}, Energy{1.0}};

/// Une ligne de la table D : date de la commande, puis position x à 2 s et à 2,5 s.
struct RowD {
  std::int64_t time;
  float x_at_2_s;  ///< 0 : absente
  float x_at_2_5_s;
};

/// Position x de la seule particule ; 0 s'il n'y en a pas.
float x_of(const Simulation& simulation) {
  const auto particles = simulation.world().particles();
  return particles.size() == 1 ? particles.front().position.x : 0.0F;
}

/// Date, en microsecondes, du seul événement « ajout » du registre ; -1 s'il n'y en a pas un seul.
std::int64_t addition_time(const Registry& registry) {
  for (const alife::metrics::EventLog& type : registry.event_logs()) {
    if (type.definition().name == "ajout" && type.count() == 1) {
      return type.event(0).instant.microseconds();
    }
  }
  return -1;
}

/// Après la dernière date de commandes_au_hasard.
constexpr Instant test_end{250'000};
constexpr std::int64_t small_step = 5'000;

}  // namespace

TEST_CASE("C11 T11 - table D date exacte", "[command][dates][C11]") {
  constexpr std::array<RowD, 9> table_d{{{0, 5.0F, 6.0F},
                                           {1, 4.0F, 5.0F},
                                           {500'000, 4.0F, 5.0F},
                                           {500'001, 3.0F, 4.0F},
                                           {750'000, 3.0F, 4.0F},
                                           {1'500'000, 2.0F, 3.0F},
                                           {1'500'001, 1.0F, 2.0F},
                                           {2'000'000, 1.0F, 2.0F},
                                           {2'000'001, 0.0F, 1.0F}}};
  for (const RowD& row : table_d) {
    CAPTURE(row.time);
    const Instant time{row.time};
    Registry registry;
    Simulation simulation{table_d_setup(), 1, &registry};
    simulation.submit(time, launch);
    simulation.advance_to(Instant{2'000'000});
    const bool absent = row.time > 2'000'000;
    CHECK(x_of(simulation) == row.x_at_2_s);
    CHECK(simulation.world().particles().size() == (absent ? 0U : 1U));
    CHECK(simulation.journal().size() == (absent ? 0U : 1U));
    CHECK(simulation.world().now() == Instant{2'000'000});

    simulation.advance_to(Instant{2'500'000});
    CHECK(x_of(simulation) == row.x_at_2_5_s);
    CHECK(simulation.world().now() == Instant{2'500'000});
    const JournalEntry expected{time, launch, {Rejection::None, EntityId{1}}};
    CHECK(difference(simulation.journal(), {expected}) == "");
    // Le monde lui-même était à cet instant exact, et non au début du pas suivant.
    CHECK(addition_time(registry) == row.time);
  }
}

TEST_CASE("C12 T11 - ordre des appels a date egale", "[command][dates][C12]") {
  Simulation simulation{table_d_setup(), 1};  // 10 J au réservoir
  const auto submit = [&](std::int64_t time, const Command& command) {
    simulation.submit(Instant{time}, command);
  };
  const auto add = [](double joules) {
    return AddParticle{{4.0F, 4.0F}, {}, Energy{joules}};
  };
  submit(9, RemoveParticle{EntityId{1}});
  submit(7, add(6.0));
  submit(9, RemoveParticle{EntityId{1}});
  submit(7, add(5.0));
  submit(8, add(2.0));
  submit(7, add(3.0));
  submit(8, add(1.0));
  submit(9, SetParameter{Parameter::Agitation, 0.25});
  CHECK(simulation.journal().empty());
  simulation.advance_to(Instant{8});
  // Même date que des commandes qui attendent déjà : après elles, donc après le retrait qui rend
  // 6 J au réservoir.
  submit(9, add(5.5));
  submit(9, SetParameter{Parameter::Agitation, 0.75});
  simulation.advance_to(Instant{100});

  std::vector<std::string> lines;
  for (const JournalEntry& entry : simulation.journal()) {
    lines.push_back(to_text(entry));
  }
  CHECK(lines == std::vector<std::string>{
                      "7 : ajouter en (4 ; 4), 6 J -> acceptee, particule 1",
                      "7 : ajouter en (4 ; 4), 5 J -> ReservoirInsuffisant",
                      "7 : ajouter en (4 ; 4), 3 J -> acceptee, particule 2",
                      "8 : ajouter en (4 ; 4), 2 J -> ReservoirInsuffisant",
                      "8 : ajouter en (4 ; 4), 1 J -> acceptee, particule 3",
                      "9 : retirer 1 -> acceptee, particule 1",
                      "9 : retirer 1 -> ParticuleInconnue",
                      "9 : Agitation = 0.25 -> acceptee",
                      "9 : ajouter en (4 ; 4), 5.5 J -> acceptee, particule 4",
                      "9 : Agitation = 0.75 -> acceptee",
                  });
  CHECK(simulation.world().parameters().agitation == 0.75);
}

TEST_CASE("C12 T11 - commandes d avance ou une a une", "[command][dates][C12]") {
  for (const Topology topology : both_topologies) {
    for (const std::uint64_t seed : {1201U, 1202U, 1203U}) {
      CAPTURE(name_of(topology), seed);
      const Setup setup = test_setup(seed, topology);
      const std::vector<TimedCommand> shuffled = random_commands(seed, 60);
      std::vector<TimedCommand> by_time = shuffled;
      std::stable_sort(
          by_time.begin(), by_time.end(),
          [](const TimedCommand& a, const TimedCommand& b) { return a.instant < b.instant; });

      // Toutes soumises d'avance, en désordre, puis un seul avancement.
      Simulation in_one_go{setup, 1};
      submit_all(in_one_go, shuffled);
      in_one_go.advance_to(test_end);

      // Les mêmes, mais de petits avancements ; et une à une, chacune à sa date.
      Simulation stepwise{setup, 1};
      submit_all(stepwise, shuffled);
      Simulation one_by_one{setup, 1};
      std::size_t next = 0;
      for (Instant instant{}; instant <= test_end; instant = instant + Step{small_step}) {
        while (next < by_time.size() && by_time[next].instant <= instant) {
          one_by_one.advance_to(by_time[next].instant);
          one_by_one.submit(by_time[next].instant, by_time[next].command);
          ++next;
        }
        one_by_one.advance_to(instant);
        stepwise.advance_to(instant);
        CAPTURE(instant.microseconds());
        REQUIRE(difference(stepwise.journal(), one_by_one.journal()) == "");
        REQUIRE(stepwise.world().hash() == one_by_one.world().hash());
      }
      REQUIRE(one_by_one.journal().size() == 60);
      CHECK(difference(in_one_go.journal(), one_by_one.journal()) == "");
      CHECK(in_one_go.world().hash() == one_by_one.world().hash());
      // Le hasard donne bien des refus et des commandes acceptées.
      CHECK(rejection_count(one_by_one.journal()) > 5);
      CHECK(rejection_count(one_by_one.journal()) < 40);
    }
  }
}

TEST_CASE("C14 T11 - dates refusees sans rien changer", "[command][dates][C14]") {
  Simulation simulation{table_d_setup(), 1};
  // Datée de maintenant : appliquée aussitôt, sans que l'instant change.
  simulation.submit(Instant{0}, launch);
  CHECK(simulation.world().particles().size() == 1);
  CHECK(simulation.journal().size() == 1);
  CHECK(simulation.world().now() == Instant{0});

  simulation.advance_to(Instant{600'000});
  simulation.submit(Instant{1'200'000}, launch);  // attend
  const std::uint64_t hash = simulation.world().hash();
  const std::vector<JournalEntry> journal = simulation.journal();
  const auto nothing_changed = [&] {
    return simulation.world().hash() == hash && simulation.journal() == journal;
  };
  CHECK(journal.size() == 1);
  for (const std::int64_t past : {0, 500'000, 599'999}) {
    CAPTURE(past);
    CHECK(error_from([&] { simulation.submit(Instant{past}, launch); }) ==
          Error::InvalidArgument);
    CHECK(nothing_changed());
    CHECK(error_from([&] { simulation.advance_to(Instant{past}); }) ==
          Error::InvalidArgument);
    CHECK(nothing_changed());
  }
  // Avancer jusqu'à maintenant est permis, et ne fait rien.
  simulation.advance_to(Instant{600'000});
  CHECK(nothing_changed());

  // La commande qui attendait s'applique à sa date, et les dates refusées n'ont rien laissé.
  simulation.advance_to(Instant{1'199'999});
  CHECK(simulation.journal().size() == 1);
  simulation.advance_to(Instant{3'000'000});
  const std::vector<JournalEntry> expected{
      {Instant{0}, launch, {Rejection::None, EntityId{1}}},
      {Instant{1'200'000}, launch, {Rejection::None, EntityId{2}}},
  };
  CHECK(difference(simulation.journal(), expected) == "");

  // De même pour le monde seul.
  ParticleWorld world{table_d_setup(), 1};
  world.advance_to(Instant{600'000});
  const std::uint64_t world_hash = world.hash();
  CHECK(error_from([&] { world.advance_to(Instant{599'999}); }) == Error::InvalidArgument);
  CHECK(world.hash() == world_hash);

  // Un départ refusé par le monde l'est aussi par la simulation, sans rien laisser au registre.
  Registry registry;
  Setup wrong = table_d_setup();
  wrong.parameters.agitation = 1.5;
  CHECK(error_from([&] { const Simulation rejected{wrong, 1, &registry}; }) ==
        Error::InvalidArgument);
  CHECK(error_from([&] { const Simulation rejected{table_d_setup(), 0, &registry}; }) ==
        Error::InvalidArgument);
  CHECK(registry.series_list().empty());
  CHECK(registry.event_logs().empty());
}
