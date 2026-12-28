// SPDX-License-Identifier: MIT
// Une petite simulation complète, calculée à la main (tranche T0.11, C13) : table J de la fiche.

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
#include "alife/metrics/series.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "command_helpers.hpp"

namespace {

using namespace alife::command::tests;
using alife::command::AddParticle;
using alife::command::JournalEntry;
using alife::command::SetParameter;
using alife::command::RemoveParticle;
using alife::command::Simulation;
using alife::metrics::EventField;
using alife::metrics::Event;
using alife::metrics::EventLog;
using alife::metrics::Window;
using alife::metrics::Registry;
using alife::metrics::Series;
using alife::world::Particle;

using Lines = std::vector<std::string>;

// --- Table J ------------------------------------------------------------------------------------

Setup table_j_setup() {
  return {.seed = 9,
          .space = Space{{8.0F, 8.0F}, Topology::Torus},
          .parameters = {.max_speed = 0.0, .exchange_range = 1.0, .exchange_fraction = 0.5},
          .total_energy = Energy{100.0},
          .movement_period = Step{10},
          .exchange_period = Step{20}};
}

std::vector<TimedCommand> table_j_commands() {
  const auto add = [](float x, float y, double joules) {
    return AddParticle{{x, y}, {}, Energy{joules}};
  };
  return {
      {Instant{0}, add(1.0F, 1.0F, 8.0)},
      {Instant{0}, add(1.5F, 1.0F, 4.0)},
      {Instant{0}, add(9.0F, 1.0F, 1.0)},
      {Instant{5}, SetParameter{Parameter::ExchangeFraction, 1.0}},
      {Instant{20}, add(4.0F, 4.0F, 80.0)},
      {Instant{25}, add(4.0F, 4.0F, 9.0)},
      {Instant{30}, RemoveParticle{EntityId{1}}},
      {Instant{30}, RemoveParticle{EntityId{1}}},
      {Instant{40}, SetParameter{Parameter::ExchangeFraction, 2.0}},
  };
}

const Lines table_j_journal{
    "0 : ajouter en (1 ; 1), 8 J -> acceptee, particule 1",
    "0 : ajouter en (1.5 ; 1), 4 J -> acceptee, particule 2",
    "0 : ajouter en (9 ; 1), 1 J -> PositionHorsDuMonde",
    "5 : PartEchangee = 1 -> acceptee",
    "20 : ajouter en (4 ; 4), 80 J -> acceptee, particule 3",
    "25 : ajouter en (4 ; 4), 9 J -> ReservoirInsuffisant",
    "30 : retirer 1 -> acceptee, particule 1",
    "30 : retirer 1 -> ParticuleInconnue",
    "40 : PartEchangee = 2 -> ValeurInvalide",
};

// --- Lecture en clair ---------------------------------------------------------------------------

Lines journal_of(const Simulation& simulation) {
  Lines lines;
  for (const JournalEntry& entry : simulation.journal()) {
    lines.push_back(to_text(entry));
  }
  return lines;
}

/// « identifiant : énergie » de chaque particule, puis le réservoir.
Lines energies_of(const Simulation& simulation) {
  Lines lines;
  for (const Particle& item : simulation.world().particles()) {
    lines.push_back(to_text(item.id.value) + " : " + to_text(item.energy.value()));
  }
  lines.push_back("reservoir : " + to_text(simulation.world().reservoir().value()));
  return lines;
}

/// Unité et période d'une série, puis chaque mesure : « instant : valeur ».
Lines series_of(const Registry& registry, const std::string& name) {
  const Series* const series = registry.series(name);
  if (series == nullptr) {
    return {"aucune serie " + name};
  }
  Lines lines{"en " + series->definition().unit + " toutes les " +
                to_text(series->definition().period.microseconds()) + " us"};
  for (const Window& window : series->windows()) {
    lines.push_back(to_text(window.start.microseconds()) + " : " + to_text(window.sum));
  }
  return lines;
}

/// Champs d'un type d'événements, avec leurs unités, puis chaque événement : « instant ; entité ;
/// valeurs ».
Lines events_of(const Registry& registry, const std::string& name) {
  for (const EventLog& type : registry.event_logs()) {
    if (type.definition().name != name) {
      continue;
    }
    std::string header;
    for (const EventField& field : type.definition().fields) {
      header += field.name + " en " + field.unit + " ; ";
    }
    Lines lines{header};
    for (std::size_t index = 0; index < type.count(); ++index) {
      const Event event = type.event(index);
      std::string line =
          to_text(event.instant.microseconds()) + " ; " + to_text(event.entity.value);
      for (const double value : event.values) {
        line += " ; " + to_text(value);
      }
      lines.push_back(line);
    }
    return lines;
  }
  return {"aucun type " + name};
}

/// Les quatre séries et les deux types d'événements de la table J, et rien d'autre.
void check_samples(const Registry& registry) {
  CHECK(registry.series_list().size() == 4);
  CHECK(registry.event_logs().size() == 2);
  CHECK(series_of(registry, "energie_totale") ==
        Lines{"en J toutes les 10 us", "0 : 100", "10 : 100", "20 : 100", "30 : 100", "40 : 100"});
  CHECK(series_of(registry, "energie_reservoir") ==
        Lines{"en J toutes les 10 us", "0 : 88", "10 : 88", "20 : 8", "30 : 14", "40 : 14"});
  CHECK(series_of(registry, "particules") ==
        Lines{"en 1 toutes les 10 us", "0 : 2", "10 : 2", "20 : 3", "30 : 2", "40 : 2"});
  CHECK(series_of(registry, "particules_hors_monde") ==
        Lines{"en 1 toutes les 10 us", "0 : 0", "10 : 0", "20 : 0", "30 : 0", "40 : 0"});
  const std::string fields = "energie en J ; x en m ; y en m ; ";
  CHECK(events_of(registry, "ajout") ==
        Lines{fields, "0 ; 1 ; 8 ; 1 ; 1", "0 ; 2 ; 4 ; 1.5 ; 1", "20 ; 3 ; 80 ; 4 ; 4"});
  CHECK(events_of(registry, "retrait") == Lines{fields, "30 ; 1 ; 6 ; 1 ; 1"});
}

}  // namespace

TEST_CASE("C13 T11 - table J du debut a la fin", "[command][journal][C13]") {
  Registry registry;
  Simulation simulation{table_j_setup(), 1, &registry};
  submit_all(simulation, table_j_commands());
  // Les trois commandes datées de 0 sont déjà faites.
  CHECK(journal_of(simulation) ==
        Lines(table_j_journal.begin(), table_j_journal.begin() + 3));
  CHECK(energies_of(simulation) == Lines{"1 : 8", "2 : 4", "reservoir : 88"});

  const auto energies_at = [&](std::int64_t instant) {
    simulation.advance_to(Instant{instant});
    return energies_of(simulation);
  };
  CHECK(energies_at(1) == Lines{"1 : 7", "2 : 5", "reservoir : 88"});
  CHECK(energies_at(20) == Lines{"1 : 7", "2 : 5", "3 : 80", "reservoir : 8"});
  CHECK(energies_at(21) == Lines{"1 : 6", "2 : 6", "3 : 80", "reservoir : 8"});
  CHECK(energies_at(29) == Lines{"1 : 6", "2 : 6", "3 : 80", "reservoir : 8"});
  CHECK(energies_at(30) == Lines{"2 : 6", "3 : 80", "reservoir : 14"});
  CHECK(energies_at(50) == Lines{"2 : 6", "3 : 80", "reservoir : 14"});
  CHECK(journal_of(simulation) == table_j_journal);
  CHECK(simulation.world().parameters().exchange_fraction == 1.0);
  check_samples(registry);

  // En un seul avancement : exactement la même chose.
  Registry other_registry;
  Simulation in_one_go{table_j_setup(), 1, &other_registry};
  submit_all(in_one_go, table_j_commands());
  in_one_go.advance_to(Instant{50});
  CHECK(journal_of(in_one_go) == table_j_journal);
  CHECK(energies_of(in_one_go) == Lines{"2 : 6", "3 : 80", "reservoir : 14"});
  CHECK(in_one_go.world().hash() == simulation.world().hash());
  check_samples(other_registry);
}
