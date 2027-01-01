// SPDX-License-Identifier: MIT
// Une image (tranche T1.2) : advance_frame avec une fausse horloge (C8), résumé de plusieurs images
// (C9). Aucune horloge réelle : rien ne dépend de la vitesse de la machine.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/command/simulation.hpp"
#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/viewer/frame.hpp"
#include "alife/viewer/time_control.hpp"
#include "alife/viewer/worlds.hpp"
#include "viewer_helpers.hpp"

namespace {

using alife::command::Simulation;
using alife::core::Instant;
using alife::core::Step;
using alife::viewer::advance_frame;
using alife::viewer::FrameSummary;
using alife::viewer::FrameTimes;
using alife::viewer::summarize;
using alife::viewer::TimeControl;
using alife::viewer::tests::is_near;
using alife::viewer::tests::Micros;
using alife::viewer::tests::small_world;

using Numbers = std::vector<std::int64_t>;

/// Ce qu'a fait une image : durée rendue, et instant du monde à chaque lecture de l'horloge, donc
/// au début, puis avant chaque morceau, puis à la fin.
struct Observed {
  std::int64_t spent{};
  Numbers instants{};
};

/// Une image depuis l'instant atteint, avec une horloge qui part de `origin` et indique ensuite
/// `origin` + chaque valeur de `watch` ; la dernière est répétée.
Observed observe(TimeControl& control, Simulation& simulation, std::int64_t elapsed,
                 const Numbers& watch, std::int64_t origin) {
  Observed observed;
  const auto clock = [&]() {
    const std::size_t call = observed.instants.size();
    observed.instants.push_back(simulation.world().now().microseconds());
    return Micros{call == 0 ? origin : origin + watch[std::min(call, watch.size()) - 1]};
  };
  observed.spent = advance_frame(control, simulation, Micros{elapsed}, clock).count();
  return observed;
}

/// Une centaine d'images au hasard : vitesses, pauses, pas demandés, durées d'image, horloge. La
/// première est ordinaire, pour que le monde avance toujours. L'horloge avance d'au moins 100 µs à
/// chaque lecture : sans cela, la vitesse maximale n'aurait pas de fin.
void watch_at_random(Simulation& simulation, Step step, std::uint64_t seed, int images) {
  alife::core::RandomStream dice =
      alife::core::Random{seed}.world_stream(alife::core::Usage::Test, alife::core::StepNumber{0});
  TimeControl control{step};
  std::int64_t time = 1'000;
  const auto clock = [&]() {
    time += 100 + std::int64_t{dice.uniform_int(4'000)};
    return Micros{time};
  };
  static_cast<void>(advance_frame(control, simulation, Micros{16'667}, clock));
  for (int image = 1; image < images; ++image) {
    switch (dice.uniform_int(12)) {
      case 0:
        control.toggle_pause();
        break;
      case 1:
        control.request_steps(simulation.world().now(), 1 + std::int64_t{dice.uniform_int(5)});
        break;
      case 2:
      case 3:
        control.slower();
        break;
      case 4:
      case 5:
      case 6:
        control.faster();
        break;
      default:
        break;
    }
    const Micros elapsed{dice.uniform_int(10) == 0 ? 3'000'000 : dice.uniform_int(40'000)};
    static_cast<void>(advance_frame(control, simulation, elapsed, clock));
  }
}

/// Une image : durées réelles et temps du monde, en microsecondes.
FrameTimes times(std::int64_t total, std::int64_t simulation, std::int64_t preparation,
                 std::int64_t world) {
  return {Micros{total}, Micros{simulation}, Micros{preparation}, world};
}

}  // namespace

// --- C8 : avancer pendant une image -------------------------------------------------------------

TEST_CASE("C8 T1.2 - morceaux et budget avec une fausse horloge", "[viewer][frame][C8]") {
  // L'origine de l'horloge est sans importance, même négative.
  for (const std::int64_t origin :
       {std::int64_t{0}, std::int64_t{1'000'000'000'000}, std::int64_t{-7'000}}) {
    CAPTURE(origin);
    TimeControl control{Step{10'000}};
    control.faster();
    Simulation simulation{small_world(801), 1};
    simulation.advance_to(Instant{50'000});

    // Table T : × 2, 16 667 µs ; but 83 334, et cinq lectures avant la fin.
    const Observed quick = observe(control, simulation, 16'667, {0}, origin);
    CHECK(quick.instants == Numbers{50'000, 50'000, 60'000, 70'000, 80'000, 83'334});
    CHECK(quick.spent == 0);

    // Même image, chaque morceau prend 5 ms : arrêt au budget, et la dernière lecture est rendue.
    Simulation slow{small_world(801), 1};
    slow.advance_to(Instant{50'000});
    const Observed late = observe(control, slow, 16'667, {0, 5'000, 10'000, 15'000}, origin);
    CHECK(late.instants == Numbers{50'000, 50'000, 60'000, 70'000, 80'000});
    CHECK(late.spent == 15'000);

    // En pause : deux lectures, rien n'avance.
    control.toggle_pause();
    const Observed paused = observe(control, slow, 16'667, {3}, origin);
    CHECK(paused.instants == Numbers{80'000, 80'000});
    CHECK(paused.spent == 3);
  }
}

TEST_CASE("C8 T1.2 - un pas demande est fait en entier", "[viewer][frame][C8]") {
  TimeControl control{Step{10'000}};
  Simulation simulation{small_world(802), 1};
  simulation.advance_to(Instant{83'334});
  control.request_steps(simulation.world().now(), 3);
  // Chaque morceau dépasse à lui seul le budget : un par image, aucun oublié.
  for (const std::int64_t expected : {93'334, 103'334, 113'334, 113'334}) {
    static_cast<void>(observe(control, simulation, 16'667, {0, 20'000}, 0));
    CHECK(simulation.world().now() == Instant{expected});
  }
  // Budget déjà passé à la première question : rien dans cette image, le pas attend la suivante.
  control.request_steps(simulation.world().now(), 1);
  const Observed suspended = observe(control, simulation, 16'667, {12'000}, 0);
  CHECK(suspended.instants == Numbers{113'334, 113'334});
  CHECK(suspended.spent == 12'000);
  static_cast<void>(observe(control, simulation, 16'667, {0}, 0));
  CHECK(simulation.world().now() == Instant{123'334});
  Simulation at_once{small_world(802), 1};
  at_once.advance_to(Instant{123'334});
  CHECK(simulation.world().hash() == at_once.world().hash());
}

TEST_CASE("C8 T1.2 - regarder ne change rien", "[viewer][frame][C8][property]") {
  rc::prop("même hash qu'une simulation neuve avancée d'un coup", [] {
    const auto seed = *rc::gen::arbitrary<std::uint64_t>();
    Simulation watched{small_world(803), 1};
    watch_at_random(watched, Step{10'000}, seed, 40);
    RC_ASSERT(watched.world().now() > Instant{});
    Simulation at_once{small_world(803), 1};
    at_once.advance_to(watched.world().now());
    RC_ASSERT(watched.world().hash() == at_once.world().hash());
  });
}

TEST_CASE("C8 T1.2 - regarder le monde de depart ne change rien", "[viewer][frame][C8]") {
  const alife::world::Setup setup = alife::viewer::starting_world();
  for (const std::uint64_t seed : {804U, 805U, 806U}) {
    CAPTURE(seed);
    Simulation watched{setup, 1};
    watch_at_random(watched, setup.movement_period, seed, 100);
    REQUIRE(watched.world().now() > Instant{});
    Simulation at_once{setup, 1};
    at_once.advance_to(watched.world().now());
    CHECK(watched.world().hash() == at_once.world().hash());
  }
}

// --- C9 : résumé --------------------------------------------------------------------------------

TEST_CASE("C9 T1.2 - resume sans image ou de duree nulle", "[viewer][frame][C9]") {
  const FrameSummary empty = summarize({});
  CHECK(empty.frames == 0);
  for (const double value : {empty.frames_per_second, empty.median_ms, empty.slowest_ms,
                             empty.simulation_ms, empty.preparation_ms, empty.world_speed}) {
    CHECK(value == 0.0);
  }

  // Somme des durées nulle : ni division par zéro, ni infini ; les moyennes restent justes.
  const std::vector<FrameTimes> frozen{times(0, 2'000, 1'000, 500), times(0, 4'000, 2'000, 500)};
  const FrameSummary summary = summarize(frozen);
  CHECK(summary.frames == 2);
  CHECK(summary.frames_per_second == 0.0);
  CHECK(summary.world_speed == 0.0);
  CHECK(summary.median_ms == 0.0);
  CHECK(summary.slowest_ms == 0.0);
  CHECK(is_near(summary.simulation_ms, 3.0, 1e-9));
  CHECK(is_near(summary.preparation_ms, 1.5, 1e-9));
}

TEST_CASE("C9 T1.2 - resume d une image", "[viewer][frame][C9]") {
  const std::vector<FrameTimes> one{times(20'000, 4'000, 700, 50'000)};
  const FrameSummary summary = summarize(one);
  CHECK(summary.frames == 1);
  CHECK(is_near(summary.frames_per_second, 50.0, 1e-9));
  CHECK(is_near(summary.median_ms, 20.0, 1e-9));
  CHECK(is_near(summary.slowest_ms, 20.0, 1e-9));
  CHECK(is_near(summary.simulation_ms, 4.0, 1e-9));
  CHECK(is_near(summary.preparation_ms, 0.7, 1e-9));
  CHECK(is_near(summary.world_speed, 2.5, 1e-9));
}

TEST_CASE("C9 T1.2 - resume de cent images", "[viewer][frame][C9]") {
  // Durées de 1 à 100 ms, dans le désordre : 37 et 101 sont premiers entre eux. Somme : 5,05 s.
  std::vector<FrameTimes> images;
  for (std::int64_t index = 1; index <= 100; ++index) {
    const std::int64_t ms = index * 37 % 101;
    images.push_back(times(ms * 1'000, ms * 100, ms * 10, ms * 3'000));
  }
  const FrameSummary summary = summarize(images);
  CHECK(summary.frames == 100);
  CHECK(is_near(summary.frames_per_second, 100.0 / 5.05, 1e-9));
  CHECK(is_near(summary.median_ms, 50.0, 1e-9));
  CHECK(is_near(summary.slowest_ms, 99.0, 1e-9));
  CHECK(is_near(summary.simulation_ms, 5.05, 1e-9));
  CHECK(is_near(summary.preparation_ms, 0.505, 1e-9));
  CHECK(is_near(summary.world_speed, 3.0, 1e-9));
}

TEST_CASE("C9 T1.2 - rangs de la mediane et des 99 pour cent", "[viewer][frame][C9]") {
  // Durées de n à 1 ms : la durée de rang k est k. Plafonds de n / 2 et de 99 n / 100.
  struct Case {
    std::int64_t count{};
    double median{};
    double slowest{};
  };
  for (const Case& item :
       {Case{2, 1.0, 2.0}, Case{3, 2.0, 3.0}, Case{99, 50.0, 99.0}, Case{101, 51.0, 100.0},
        Case{200, 100.0, 198.0}, Case{201, 101.0, 199.0}}) {
    CAPTURE(item.count);
    std::vector<FrameTimes> images;
    for (std::int64_t ms = item.count; ms >= 1; --ms) {
      images.push_back(times(ms * 1'000, 0, 0, 0));
    }
    const FrameSummary summary = summarize(images);
    CHECK(is_near(summary.median_ms, item.median, 1e-9));
    CHECK(is_near(summary.slowest_ms, item.slowest, 1e-9));
  }
}
