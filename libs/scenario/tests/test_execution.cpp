// SPDX-License-Identifier: MIT
// Exécuter un scénario avec une graine (tranche T0.12, C7) : la table E, calculée à la main ; le
// même monde qu'une Simulation ordinaire ; critères à une date quand les fenêtres ont fusionné.

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "scenario_helpers.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::command::AddParticle;
using alife::command::JournalEntry;
using alife::command::SetParameter;
using alife::command::RemoveParticle;
using alife::command::Simulation;
using alife::metrics::Window;
using alife::metrics::Registry;
using alife::metrics::Series;
using alife::scenario::parse_scenario;
using alife::scenario::Condition;
using alife::scenario::Finding;
using alife::scenario::Event;
using alife::scenario::run_seed;
using alife::scenario::SeedResult;
using alife::scenario::Scenario;
using alife::world::Setup;
using alife::world::Parameter;
using alife::world::Rejection;

/// « réussi ou échoué, pire valeur, date ».
std::string finding_text(const Finding& finding) {
  return std::string{finding.passed ? "reussi, " : "echoue, "} +
         (finding.worst
              ? to_text(finding.worst->value) + ", " + to_text(finding.worst->instant.microseconds())
              : "aucune");
}

Lines findings_of(const SeedResult& result) {
  Lines lines;
  for (const Finding& finding : result.findings) {
    lines.push_back(finding_text(finding));
  }
  return lines;
}

/// Une simulation ordinaire de ce scénario, tous ses événements confiés d'avance, sans avancer.
std::unique_ptr<Simulation> plain_simulation(const Scenario& scenario, std::uint64_t seed,
                                                 Registry* registry = nullptr) {
  Setup setup = scenario.setup;
  setup.seed = seed;
  auto simulation = std::make_unique<Simulation>(setup, 1, registry);
  for (const Event& event : scenario.events) {
    simulation->submit(event.time, event.command);
  }
  return simulation;
}

// --- Table E ------------------------------------------------------------------------------------

constexpr const char* table_e = R"([scenario]
nom = "table_e"
duree_s = 0.00005
graines = [9]

[monde]
type = "particules"
taille_m = [8, 8]
energie_totale_j = 100
vitesse_max_m_s = 0
periode_mouvement_s = 0.00001
periode_echange_s = 0.00002

[[evenements]]
date_s = 0.00005
type = "retirer_particule"
particule = 2

[[evenements]]
date_s = 0
type = "ajouter_particule"
position_m = [1, 1]
energie_j = 8

[[evenements]]
date_s = 0
type = "ajouter_particule"
position_m = [1.5, 1]
energie_j = 4

[[evenements]]
date_s = 0.000005
type = "modifier_parametre"
parametre = "part_echangee"
valeur = 1

[[evenements]]
date_s = 0.00002
type = "ajouter_particule"
position_m = [4, 4]
energie_j = 80

[[evenements]]
date_s = 0.000025
type = "ajouter_particule"
position_m = [4, 4]
energie_j = 9

[[evenements]]
date_s = 0.00003
type = "retirer_particule"
particule = 1

[[evenements]]
date_s = 0.00003
type = "retirer_particule"
particule = 1

[[criteres]]
metrique = "energie_totale"
condition = "constant_a"
valeur = 100

[[criteres]]
metrique = "energie_reservoir"
condition = "constant_a"
valeur = 8
au_s = 0.00002

[[criteres]]
metrique = "energie_reservoir"
condition = "constant_a"
valeur = 14
au_s = 0.00003

[[criteres]]
metrique = "energie_reservoir"
condition = "constant_a"
valeur = 20
au_s = 0.00005

[[criteres]]
metrique = "particules"
condition = "au_plus"
valeur = 3

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = 2
au_s = 0.00004

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = 2

[[criteres]]
metrique = "energie_reservoir"
condition = "au_plus"
valeur = 87
)";

}  // namespace

TEST_CASE("C7 T12 - table E calculee a la main", "[scenario][execution][C7]") {
  const Scenario scenario = parse_scenario(table_e, "table_e.toml");
  Registry registry;
  const SeedResult result = run_seed(scenario, 9, 1, registry);
  CHECK(result.seed == 9);
  CHECK(findings_of(result) == Lines{"reussi, 100, 0", "reussi, 8, 20", "reussi, 14, 30",
                                        "reussi, 20, 50", "reussi, 3, 20", "reussi, 2, 40",
                                        "echoue, 1, 50", "echoue, 88, 0"});
  Lines rejections;
  for (const JournalEntry& entry : result.rejections) {
    rejections.push_back(to_text(entry.instant.microseconds()) + " : " + to_text(entry.command) +
                    ", refus " + to_text(static_cast<int>(entry.response.rejection)));
  }
  CHECK(rejections ==
        Lines{"25 : ajouter en (4 ; 4), vitesse (0 ; 0), 9 J, refus " +
                   to_text(static_cast<int>(Rejection::InsufficientReservoir)),
               "30 : retirer 1, refus " + to_text(static_cast<int>(Rejection::UnknownParticle))});
  const Series* const reservoir = registry.series("energie_reservoir");
  REQUIRE(reservoir != nullptr);
  CHECK(reservoir->windows().size() == 6);
  REQUIRE(reservoir->last().has_value());
  CHECK(reservoir->last()->instant == Instant{50});

  const auto plain = plain_simulation(scenario, 9);
  plain->advance_to(Instant{50});
  CHECK(result.hash == plain->world().hash());
}

// --- Le même monde qu'une Simulation ordinaire --------------------------------------------------

namespace {

constexpr std::int64_t end_us = 250'000;

/// Cent particules qui s'échangent de l'énergie pendant un quart de seconde ; des événements entre
/// deux pas, au début d'un pas, et trois à la date de la fin, écrits les premiers. À date égale,
/// l'ordre décide des numéros des deux particules ajoutées.
Scenario eventful_scenario(Topology topology) {
  return {.name = "anime",
          .end = Instant{end_us},
          .seeds = {7},
          .setup = {.space = Space{{12.0F, 9.0F}, topology},
                     .particle_count = 100,
                     .total_energy = Energy{400.0},
                     .max_initial_energy = Energy{2.5},
                     .movement_period = Step{10'000},
                     .exchange_period = Step{15'000}},
          .events = {
              {Instant{end_us}, AddParticle{{6.0F, 4.5F}, {0.5F, -1.25F}, Energy{3.0}}},
              {Instant{end_us}, AddParticle{{2.0F, 1.0F}, {}, Energy{1.0}}},
              {Instant{end_us}, RemoveParticle{EntityId{7}}},
              {Instant{100'000}, SetParameter{Parameter::MaxSpeed, 4.0}},
              {Instant{0}, AddParticle{{1.0F, 2.0F}, {0.75F, -0.5F}, Energy{20.0}}},
              {Instant{35'001}, RemoveParticle{EntityId{5}}},
          }};
}

/// Les fenêtres de toutes les séries, en clair.
Lines samples_of(const Registry& registry) {
  Lines lines;
  for (const Series& series : registry.series_list()) {
    for (const Window& item : series.windows()) {
      lines.push_back(series.definition().name + " " + to_text(item.start.microseconds()) + " : " +
                       to_text(item.minimum) + ", " + to_text(item.maximum));
    }
  }
  return lines;
}

}  // namespace

TEST_CASE("C7 T12 - meme hash qu une simulation ordinaire", "[scenario][execution][C7]") {
  // La seconde graine dépasse 32 bits ; réduite à ses 32 bits bas, elle serait la première.
  constexpr std::array<std::uint64_t, 2> seeds{7, (std::uint64_t{1} << 40U) + 7U};
  const std::vector<std::optional<Instant>> times{Instant{0}, Instant{120'000}, Instant{end_us}};
  for (const Topology topology : {Topology::Torus, Topology::Walls}) {
    const Scenario without_criteria = eventful_scenario(topology);
    Scenario with_criteria = without_criteria;
    with_criteria.criteria.push_back({.metric = "energie_totale"});
    for (const std::optional<Instant>& time : times) {
      with_criteria.criteria.push_back({.metric = "particules", .time = time});
    }
    for (const std::uint64_t seed : seeds) {
      INFO((topology == Topology::Torus ? "tore" : "murs") << ", graine " << seed);
      const auto plain = plain_simulation(without_criteria, seed);
      plain->advance_to(Instant{end_us});
      Registry plain_registry;
      const auto recorded = plain_simulation(without_criteria, seed, &plain_registry);
      recorded->advance_to(Instant{end_us + 1});

      for (const std::size_t thread_count : {std::size_t{1}, std::size_t{4}}) {
        for (const Scenario* const scenario :
             std::array<const Scenario*, 2>{&without_criteria, &with_criteria}) {
          INFO(thread_count << " threads, " << scenario->criteria.size() << " criteres");
          Registry registry;
          const SeedResult result = run_seed(*scenario, seed, thread_count, registry);
          CHECK(result.seed == seed);
          CHECK(result.hash == plain->world().hash());
          CHECK(result.rejections.empty());
          CHECK(samples_of(registry) == samples_of(plain_registry));
          // La dernière mesure décrit l'état dont on a le hash, événements de la fin compris.
          const Series* const reservoir = registry.series("energie_reservoir");
          REQUIRE(reservoir != nullptr);
          REQUIRE(reservoir->last().has_value());
          CHECK(reservoir->last()->instant == Instant{end_us});
          CHECK(reservoir->last()->value == plain->world().reservoir().value());
        }
      }
    }
  }
}

TEST_CASE("C7 T12 - une date se juge sur sa seule mesure", "[scenario][execution][C7]") {
  // Un registre de deux fenêtres mélange vite les mesures : à une date, seule la sienne compte. Un
  // événement à chaque pas donne au réservoir une valeur différente à chaque date.
  Scenario scenario{.name = "dates",
                    .end = Instant{90'000},
                    .seeds = {1},
                    .setup = {.space = Space{{8.0F, 8.0F}, Topology::Torus},
                               .total_energy = Energy{100.0}}};
  Lines expected_values;
  for (std::int64_t index = 9; index >= 0; --index) {
    const Instant time{index * 10'000};
    scenario.events.push_back({time, AddParticle{{1.0F, 1.0F}, {}, Energy{1.0}}});
    const double reserve = 99.0 - static_cast<double>(index);
    scenario.criteria.push_back({.metric = "energie_reservoir",
                                 .condition = Condition::EqualTo,
                                 .value = reserve,
                                 .time = time});
    expected_values.push_back("reussi, " + to_text(reserve) + ", " + to_text(time.microseconds()));
  }
  for (const std::size_t max_windows : {std::size_t{2}, Registry::default_max_windows}) {
    INFO(max_windows << " fenetres au plus");
    Registry registry{max_windows};
    CHECK(findings_of(run_seed(scenario, 1, 1, registry)) == expected_values);
  }
}

TEST_CASE("C7 T12 - executions refusees", "[scenario][execution][C7]") {
  Scenario scenario = eventful_scenario(Topology::Torus);
  const auto execute = [&](std::size_t thread_count) {
    return thrown_by([&] {
      Registry registry;
      return run_seed(scenario, 1, thread_count, registry);
    });
  };
  CHECK(execute(0) == Thrown::InvalidArgument);
  for (const std::optional<Instant>& time :
       std::array<std::optional<Instant>, 2>{std::nullopt, Instant{0}}) {
    scenario.criteria = {{.metric = "biomasse", .time = time}};
    CHECK(execute(1) == Thrown::InvalidArgument);
  }
}
