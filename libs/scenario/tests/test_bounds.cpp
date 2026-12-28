// SPDX-License-Identifier: MIT
// Accepté, donc exécutable (tranche T0.12, C4) : la lecture et le monde ont les mêmes bornes,
// chaque clé a celles du mode d'emploi, et une date en secondes donne exactement sa microseconde.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/simulation.hpp"
#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "scenario_helpers.hpp"

namespace {

using namespace alife::scenario::tests;
using alife::command::JournalEntry;
using alife::command::Simulation;
using alife::scenario::Error;
using alife::scenario::Event;
using alife::scenario::parse_scenario;
using alife::scenario::Scenario;
using alife::world::Parameter;
using alife::world::Parameters;
using alife::world::ParticleWorld;
using alife::world::Rejection;
using alife::world::Setup;

constexpr double infinity = std::numeric_limits<double>::infinity();
constexpr double million = 1'000'000.0;
constexpr double gigantic = 1e100;

/// Négatif, et le plus près de 0 que toutes les bibliothèques lisent de la même façon : plus
/// petits, les nombres perdent des chiffres (« dénormalisés »).
constexpr double just_below_zero = -2.2250738585072014e-308;

double just_after(double count) {
  return std::nextafter(count, infinity);
}

bool is_accepted(const std::vector<Replacement>& replacements) {
  return errors_in(scenario_with(replacements)).empty();
}

/// Le monde du texte de départ, sans particule.
Setup empty_world(Topology topology = Topology::Torus) {
  return {.space = Space{{8.0F, 8.0F}, topology}, .total_energy = Energy{100.0}};
}

bool world_builds(const Setup& setup) {
  return thrown_by([&] { return ParticleWorld{setup, 1}.hash(); }) == Thrown::Nothing;
}

struct ParameterSpec {
  Parameter parameter{};
  double Parameters::*field{};
  const char* key{};
  double maximum{};
};

constexpr std::array<ParameterSpec, 4> parameter_specs{{
    {Parameter::MaxSpeed, &Parameters::max_speed, "max_speed_m_s", million},
    {Parameter::Agitation, &Parameters::agitation, "agitation", 1.0},
    {Parameter::ExchangeRange, &Parameters::exchange_range, "exchange_range_m", million},
    {Parameter::ExchangeFraction, &Parameters::exchange_fraction, "exchange_fraction", 1.0},
}};

}  // namespace

TEST_CASE("C4 T12 - la lecture accepte ce que le monde accepte", "[scenario][bounds][C4]") {
  SECTION("les quatre reglages, au depart et par un evenement") {
    for (const ParameterSpec& spec : parameter_specs) {
      for (const double value : {0.0, just_below_zero, spec.maximum, just_after(spec.maximum)}) {
        INFO(spec.key << " = " << to_text(value));
        Setup setup = empty_world();
        setup.parameters.*(spec.field) = value;
        const bool by_world = world_builds(setup);
        CHECK(by_world == (value == 0.0 || value == spec.maximum));
        CHECK(is_accepted({{10, std::string{spec.key} + " = " + to_text(value)}}) == by_world);

        ParticleWorld world{empty_world(), 1};
        CHECK((world.set_parameter(spec.parameter, value).rejection == Rejection::None) ==
              by_world);
        CHECK(is_accepted({{17, "type = \"set_parameter\""},
                           {18, "parameter = \"" + std::string{spec.key} + "\""},
                           {19, "value = " + to_text(value)}}) == by_world);
      }
    }
  }
  SECTION("l energie des particules et celle du monde") {
    struct Share {
      std::size_t count;
      double max_each;
      double total;
    };
    // En machine, 3 fois 0,1 dépasse 0,3 : le monde refuse, la lecture aussi. Une division au lieu
    // d'une multiplication se tromperait sur 1,3 et sur 0,7.
    const std::vector<Share> shares{
        {3, 0.1, 0.3},   {3, 0.1, 0.30000000000000004}, {3, 1.3, 3.9}, {3, 0.7, 2.0999999999999996},
        {20, 4.0, 80.0}, {20, 4.0, 79.99999999999999},  {0, 4.0, 0.0}};
    std::size_t rejection = 0;
    for (const Share& share : shares) {
      INFO(share.count << " particules de " << to_text(share.max_each) << " J au plus, "
                       << to_text(share.total) << " J en tout");
      Setup setup = empty_world();
      setup.particle_count = share.count;
      setup.max_initial_energy = Energy{share.max_each};
      setup.total_energy = Energy{share.total};
      const bool by_world = world_builds(setup);
      rejection += by_world ? 0U : 1U;
      CHECK(is_accepted({{9, "total_energy_j = " + to_text(share.total)},
                         {12, "count = " + to_text(share.count)},
                         {13, "max_energy_j = " + to_text(share.max_each)}}) == by_world);
    }
    CHECK(rejection == 3);  // les deux réponses ont bien été vues
  }
  SECTION("la position d une particule") {
    // Le monde arrondit, puis juge : 7,9999999999 et 8,0000000001 y valent tous deux 8.
    const std::vector<double> coordinates{0.0, -1e-30,       7.9999995231628418, 7.9999999999,
                                          8.0, 8.0000000001, 8.0000009536743164};
    for (const Topology topology : {Topology::Torus, Topology::Walls}) {
      for (const double coordinate : coordinates) {
        for (const bool x_span : {true, false}) {
          const double x = x_span ? coordinate : 1.0;
          const double y = x_span ? 1.0 : coordinate;
          const bool torus = topology == Topology::Torus;
          INFO((torus ? "tore, " : "murs, ") << to_text(x) << " ; " << to_text(y));
          ParticleWorld world{empty_world(topology), 1};
          const bool by_world =
              world.add({static_cast<float>(x), static_cast<float>(y)}, {}, Energy{1.0})
                  .rejection == Rejection::None;
          CHECK(is_accepted({{10, torus ? "" : "topology = \"walls\""},
                             {17, "type = \"add_particle\""},
                             {18, "position_m = [" + to_text(x) + ", " + to_text(y) + "]"},
                             {19, "energy_j = 1"}}) == by_world);
        }
      }
    }
  }
}

namespace {

/// Une valeur à la borne d'une clé, ou la première au-delà.
struct Bound {
  std::vector<Replacement> replacements{};
  std::string error{};  ///< vide : acceptée
};

std::vector<Bound> documented_bounds() {
  const std::string too_small = to_text(std::nextafter(0.001, 0.0));
  const std::string just_over_one_million = to_text(just_after(million));
  std::vector<Bound> bounds{
      {{{3, "duration_s = 0.000001"}, {10, "movement_period_s = 0.000001"}, {16, "time_s = 0"}},
       ""},
      {{{8, "size_m = [8, 0.001]"}}, ""},
      {{{8, "size_m = [1000000, 8]"}}, ""},
      {{{8, "size_m = [" + too_small + ", 8]"}}, "8 world.size_m"},
      {{{8, "size_m = [8, " + too_small + "]"}}, "8 world.size_m"},
      {{{8, "size_m = [" + just_over_one_million + ", 8]"}}, "8 world.size_m"},
      {{{8, "size_m = [8, " + just_over_one_million + "]"}}, "8 world.size_m"},
      {{{12, "count = 1000000"}, {13, "max_energy_j = 0"}}, ""},
      {{{12, "count = 1000001"}, {13, "max_energy_j = 0"}}, "12 initial_population.count"},
      {{{18, "particle = 1"}}, ""},
      {{{18, "particle = 9223372036854775807"}}, ""},
      {{{18, "particle = -1"}}, "18 events.particle"},
      {{{25, "at_s = 0"}}, ""},
      {{{25, "at_s = -0.01"}}, "25 criteria.at_s"},
      {{{23, "value = 1.7976931348623157e308"}}, ""},
      {{{23, "value = -1.7976931348623157e308"}}, ""},
      {{{24, "relative_tolerance = 0"}}, ""},
      {{{24, "relative_tolerance = 1"}}, ""},
      {{{24, "relative_tolerance = " + to_text(just_below_zero)}},
       "24 criteria.relative_tolerance"},
      {{{24, "relative_tolerance = " + to_text(just_after(1.0))}},
       "24 criteria.relative_tolerance"},
      {{{25, "min_seed_fraction = " + to_text(-just_below_zero)}}, ""},
      {{{25, "min_seed_fraction = 1"}}, ""},
      {{{25, "min_seed_fraction = " + to_text(just_after(1.0))}}, "25 criteria.min_seed_fraction"},
  };
  for (const char* const key : {"movement_period_s", "exchange_period_s"}) {
    const std::string start = std::string{key} + " = ";
    const std::string error = std::string{"10 world."} + key;
    const Replacement one_billion{3, "duration_s = 1000000000"};
    bounds.push_back({{{10, start + "0.000001"}}, ""});
    bounds.push_back({{one_billion, {10, start + "1000000000"}}, ""});
    bounds.push_back({{{10, start + "0"}}, error});
    bounds.push_back({{{10, start + "0.0000005"}}, error});
    bounds.push_back({{one_billion, {10, start + "1000000000.0000001"}}, error});
  }
  // Énergies : de 0 à 10^100 J. Sans particule au départ, leur partage n'est jamais en cause.
  const std::string too_much = to_text(just_after(gigantic));
  const std::string negative = to_text(just_below_zero);
  const Replacement nobody{12, "count = 0"};
  const Replacement addition{17, "type = \"add_particle\""};
  const Replacement here{18, "position_m = [1, 1]"};
  for (const char* const allowed : {"0", "1e100"}) {
    bounds.push_back({{nobody, {9, std::string{"total_energy_j = "} + allowed}}, ""});
    bounds.push_back({{nobody, {13, std::string{"max_energy_j = "} + allowed}}, ""});
    // Plus que n'en a le réservoir : seul le monde peut le dire, à la date de l'événement.
    bounds.push_back({{addition, here, {19, std::string{"energy_j = "} + allowed}}, ""});
  }
  for (const std::string& rejected : {negative, too_much}) {
    bounds.push_back({{nobody, {9, "total_energy_j = " + rejected}}, "9 world.total_energy_j"});
    bounds.push_back(
        {{nobody, {13, "max_energy_j = " + rejected}}, "13 initial_population.max_energy_j"});
    bounds.push_back({{addition, here, {19, "energy_j = " + rejected}}, "19 events.energy_j"});
  }
  const auto launch_at = [&](const std::string& velocity, const std::string& error) {
    bounds.push_back({{addition, here, {19, "energy_j = 1\nvelocity_m_s = " + velocity}}, error});
  };
  launch_at("[-1000000, 1000000]", "");
  launch_at("[1000000, -1000000]", "");
  launch_at("[" + just_over_one_million + ", 0]", "20 events.velocity_m_s");
  launch_at("[0, -" + just_over_one_million + "]", "20 events.velocity_m_s");
  return bounds;
}

/// Fait exécuter ce scénario par une vraie Simulation : elle n'en refuse pas le départ, et le monde
/// n'en refuse aucun événement, sauf pour une raison qui dépend de son état. Vide si tout va bien.
std::string rejection_at_runtime(const Scenario& scenario) {
  Simulation simulation{scenario.setup, 1};
  for (const Event& event : scenario.events) {
    simulation.submit(Instant{0}, event.command);
  }
  for (const JournalEntry& entry : simulation.journal()) {
    const Rejection rejection = entry.response.rejection;
    if (rejection != Rejection::None && rejection != Rejection::InsufficientReservoir &&
        rejection != Rejection::UnknownParticle) {
      return to_text(entry.command) + " refusee par le monde";
    }
  }
  return {};
}

}  // namespace

TEST_CASE("C4 T12 - bornes de chaque cle", "[scenario][bounds][C4]") {
  for (const Bound& bound : documented_bounds()) {
    INFO(describe_replacements(bound.replacements));
    const std::string contents = scenario_with(bound.replacements);
    CHECK(errors_in(contents) == (bound.error.empty() ? Lines{} : Lines{bound.error}));
    if (bound.error.empty()) {
      std::string rejection;
      CHECK(errors_from([&] {
              const Scenario parsed = parse_scenario(contents, "essai.toml");
              // Un million de particules se crée, mais lentement.
              if (parsed.setup.particle_count <= 1000) {
                rejection = rejection_at_runtime(parsed);
              }
              return 0;
            }).empty());
      CHECK(rejection == "");
    }
  }
  // Là où un réel est attendu, un nombre écrit sans point est le même que suivi de « .0 », même
  // s'il a trop de chiffres pour un double.
  for (const std::string& integer :
       {std::string{"-7"}, std::string{"9007199254740993"}, std::string{"-9007199254740995"},
        std::string{"9223372036854775807"}}) {
    INFO(integer);
    const auto parsed = [&](const std::string& count) {
      return parsed_lines(scenario_with({{23, "value = " + count}}));
    };
    CHECK(errors_in(scenario_with({{23, "value = " + integer}})) == Lines{});
    CHECK(parsed(integer) == parsed(integer + ".0"));
  }
}

TEST_CASE("C4 T12 - microsecondes exactes", "[scenario][bounds][C4]") {
  // Tous les nombres de microsecondes de 1 à 3 000, les plus grands permis, des puissances de deux
  // et mille autres au hasard ; un événement pour chacun, dans un seul scénario.
  constexpr std::int64_t one_billion_seconds = 1'000'000'000'000'000;
  std::vector<std::int64_t> times;
  for (std::int64_t n = 1; n <= 3000; ++n) {
    times.push_back(n);
    times.push_back(one_billion_seconds + 1 - n);
  }
  for (std::int64_t n = 4096; n < one_billion_seconds; n *= 2) {
    times.push_back(n - 1);
    times.push_back(n + 1);
  }
  alife::core::RandomStream stream =
      alife::core::Random{12}.world_stream(alife::core::Usage::Test, alife::core::StepNumber{0});
  for (int repeat = 0; repeat < 1000; ++repeat) {
    times.push_back(static_cast<std::int64_t>(stream.uniform() * 1e15));
  }
  std::string contents = scenario_with({{3, "duration_s = 1000000000"}});
  for (const std::int64_t time : times) {
    const std::string decimals = std::to_string(time % 1'000'000);
    contents += "[[events]]\ntime_s = " + std::to_string(time / 1'000'000) + "." +
                std::string(6 - decimals.size(), '0') + decimals +
                "\ntype = \"remove_particle\"\nparticle = 1\n";
  }
  std::vector<std::int64_t> parsed_values;
  const std::vector<Error> errors = errors_from([&] {
    const Scenario parsed = parse_scenario(contents, "essai.toml");
    std::transform(parsed.events.begin(), parsed.events.end(), std::back_inserter(parsed_values),
                   [](const Event& event) { return event.time.microseconds(); });
    return 0;
  });
  REQUIRE((errors.empty() ? "" : digest(errors.front())) == "");
  REQUIRE(parsed_values.size() == times.size() + 1);  // le premier est celui du texte de départ
  std::size_t wrong_count = 0;
  for (std::size_t index = 0; index < times.size(); ++index) {
    if (parsed_values[index + 1] != times[index]) {
      if (++wrong_count <= 5) {
        UNSCOPED_INFO(times[index] << " us lues comme " << parsed_values[index + 1]);
      }
    }
  }
  CHECK(wrong_count == 0);
}
