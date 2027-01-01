// SPDX-License-Identifier: MIT
// Contrôle du temps (tranche T1.2) : table T, pause, pas à pas, vitesses (C5, C6, C7). Valeurs
// attendues : table T de la fiche, section 1, refaites à la main ; formules de time_control.hpp.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/time.hpp"
#include "alife/viewer/time_control.hpp"
#include "viewer_helpers.hpp"

namespace {

using alife::core::Instant;
using alife::core::Step;
using alife::viewer::TimeControl;
using alife::viewer::tests::Micros;

using Stops = std::vector<std::int64_t>;

constexpr std::int64_t max_int = (std::numeric_limits<std::int64_t>::max)();

/// Contrôle des particules : un pas de 10 ms.
TimeControl ten_ms() {
  return TimeControl{Step{10'000}};
}

/// Arrêts d'une image commencée à `now`, comme les demande advance_frame. `spent` : ce que dit la
/// montre avant chaque morceau ; la dernière valeur est répétée. Au plus 20 000 arrêts.
Stops stops_from(const TimeControl& control, std::int64_t now, const Stops& spent = {0}) {
  Stops stops;
  for (std::size_t index = 0; index < 20'000; ++index) {
    const std::int64_t watch = spent[std::min(index, spent.size() - 1)];
    const std::optional<Instant> stop = control.next_stop(Instant{now}, Micros{watch});
    if (!stop) {
      break;
    }
    now = stop->microseconds();
    stops.push_back(now);
  }
  return stops;
}

/// Une image entière, sans budget atteint : begin_frame, puis tous les arrêts.
Stops frame(TimeControl& control, std::int64_t now, std::int64_t elapsed) {
  control.begin_frame(Instant{now}, Micros{elapsed});
  return stops_from(control, now);
}

/// Instant atteint par une image sans budget atteint.
std::int64_t reached(TimeControl& control, std::int64_t now, std::int64_t elapsed) {
  const Stops stops = frame(control, now, elapsed);
  return stops.empty() ? now : stops.back();
}

void set_speed_index(TimeControl& control, std::size_t index) {
  for (int call = 0; call < 20; ++call) {
    control.slower();
  }
  for (std::size_t call = 0; call < index; ++call) {
    control.faster();
  }
}

}  // namespace

// --- C5 : en marche -----------------------------------------------------------------------------

TEST_CASE("C5 T1.2 - table T vitesse double et budget", "[viewer][time][C5]") {
  TimeControl control = ten_ms();
  control.faster();
  CHECK(frame(control, 50'000, 16'667) == Stops{60'000, 70'000, 80'000, 83'334});

  TimeControl slow_machine = ten_ms();
  slow_machine.faster();
  slow_machine.begin_frame(Instant{50'000}, Micros{16'667});
  CHECK(stops_from(slow_machine, 50'000, {0, 5'000, 10'000, 15'000}) ==
        Stops{60'000, 70'000, 80'000});
  // Le retard est oublié : l'image suivante part de l'instant atteint. 2 × 1 000 µs.
  CHECK(frame(slow_machine, 80'000, 1'000) == Stops{82'000});
}

TEST_CASE("C5 T1.2 - le budget exact arrete", "[viewer][time][C5]") {
  TimeControl control = ten_ms();
  control.begin_frame(Instant{50'000}, Micros{16'667});
  CHECK(control.next_stop(Instant{50'000}, Micros{11'999}) == Instant{60'000});
  CHECK(control.next_stop(Instant{50'000}, Micros{12'000}) == std::nullopt);
  CHECK(control.next_stop(Instant{50'000}, Micros{50'000}) == std::nullopt);
  // Au but, ou après lui.
  CHECK(control.next_stop(Instant{66'666}, Micros{0}) == Instant{66'667});
  CHECK(control.next_stop(Instant{66'667}, Micros{0}) == std::nullopt);
  CHECK(control.next_stop(Instant{70'000}, Micros{0}) == std::nullopt);
}

TEST_CASE("C5 T1.2 - une image trop longue compte pour 100 ms", "[viewer][time][C5]") {
  for (const std::int64_t elapsed :
       {std::int64_t{100'000}, std::int64_t{100'001}, std::int64_t{5'000'000}, max_int}) {
    CAPTURE(elapsed);
    TimeControl control = ten_ms();
    CHECK(reached(control, 50'000, elapsed) == 150'000);
  }
  TimeControl control = ten_ms();
  CHECK(reached(control, 50'000, 99'999) == 149'999);
  // Une horloge qui reculerait ne fait pas reculer le monde.
  CHECK(frame(control, 50'000, -1).empty());
  CHECK(frame(control, 50'000, (std::numeric_limits<std::int64_t>::min)()).empty());
  CHECK(frame(control, 50'000, 0).empty());
  CHECK(frame(control, 0, -1).empty());
  // Ni perdre le temps déjà compté : × 0,25, trois images d'une microseconde, puis une quatrième.
  control.slower();
  control.slower();
  for (const std::int64_t elapsed : {1, 1, 1, -3}) {
    CHECK(frame(control, 50'000, elapsed).empty());
  }
  CHECK(frame(control, 50'000, 1) == Stops{50'001});
}

TEST_CASE("C5 T1.2 - le reste est garde d une image a l autre", "[viewer][time][C5]") {
  TimeControl control = ten_ms();
  control.slower();
  control.slower();
  REQUIRE(control.speed() == 250);
  for (int image = 0; image < 3; ++image) {
    CAPTURE(image);
    CHECK(frame(control, 50'000, 1).empty());
  }
  CHECK(frame(control, 50'000, 1) == Stops{50'001});
  CHECK(frame(control, 50'001, 1).empty());  // le reste est reparti de 0
}

TEST_CASE("C5 T1.2 - changer de vitesse ou s arreter oublie le reste", "[viewer][time][C5]") {
  // × 0,25, trois images d'une microseconde : reste de 750 millièmes. Il en manque 250.
  const auto almost_one = [] {
    TimeControl control = ten_ms();
    control.slower();
    control.slower();
    for (int image = 0; image < 3; ++image) {
      control.begin_frame(Instant{50'000}, Micros{1});
    }
    return control;
  };
  TimeControl witness = almost_one();
  CHECK(frame(witness, 50'000, 1) == Stops{50'001});

  // × 0,5 : 500 millièmes seulement ; avec les 750, il y aurait eu une microseconde.
  TimeControl quicker = almost_one();
  quicker.faster();
  CHECK(frame(quicker, 50'000, 1).empty());
  // × 0,1, trois microsecondes : 300 millièmes.
  TimeControl slower = almost_one();
  slower.slower();
  CHECK(frame(slower, 50'000, 3).empty());
  // Au bout de la liste, slower est sans effet : le reste est gardé. 900 + 100.
  TimeControl slowest = ten_ms();
  set_speed_index(slowest, 0);
  CHECK(frame(slowest, 50'000, 9).empty());
  slowest.slower();
  CHECK(frame(slowest, 50'000, 1) == Stops{50'001});

  TimeControl paused = almost_one();
  paused.toggle_pause();
  paused.toggle_pause();
  CHECK(frame(paused, 50'000, 1).empty());

  TimeControl stepped = almost_one();
  stepped.request_steps(Instant{50'000}, 1);
  stepped.toggle_pause();
  CHECK(frame(stepped, 50'000, 1).empty());
}

TEST_CASE("C5 T1.2 - vitesse maximale", "[viewer][time][C5]") {
  TimeControl control = ten_ms();
  for (int call = 0; call < 9; ++call) {
    control.faster();
  }
  REQUIRE(control.speed() == std::nullopt);
  // Seul le budget arrête, quel que soit le temps écoulé.
  for (const std::int64_t elapsed : {0, 1, 16'667, 5'000'000}) {
    CAPTURE(elapsed);
    control.begin_frame(Instant{50'000}, Micros{elapsed});
    CHECK(stops_from(control, 50'000, {0, 4'000, 8'000, 11'999, 12'000}) ==
          Stops{60'000, 70'000, 80'000, 90'000});
    CHECK(control.next_stop(Instant{987'654'321}, Micros{0}) == Instant{987'664'321});
  }
}

TEST_CASE("C5 T1.2 - dernier instant possible", "[viewer][time][C5]") {
  TimeControl control = ten_ms();
  control.begin_frame(Instant{max_int - 10'000}, Micros{10'000});
  CHECK(control.next_stop(Instant{max_int - 10'000}, Micros{0}) == Instant{max_int});
  CHECK_THROWS_AS(control.begin_frame(Instant{max_int - 10'000}, Micros{10'001}),
                  std::overflow_error);
  CHECK_THROWS_AS(control.begin_frame(Instant{max_int}, Micros{100'000}), std::overflow_error);

  TimeControl fastest = ten_ms();
  set_speed_index(fastest, TimeControl::speeds.size());
  fastest.begin_frame(Instant{max_int - 9'999}, Micros{1});
  CHECK_THROWS_AS(fastest.next_stop(Instant{max_int - 9'999}, Micros{0}), std::overflow_error);
}

TEST_CASE("C5 T1.2 - pres du dernier instant le but sert de borne", "[viewer][time][C5]") {
  // À moins d'un pas de la fin du temps, now + pas n'existe pas ; le but, si.
  TimeControl control = ten_ms();
  CHECK(frame(control, max_int - 15'000, 15'000) == Stops{max_int - 5'000, max_int});
  CHECK(frame(control, max_int - 9'999, 9'999) == Stops{max_int});
  CHECK(frame(control, max_int - 1, 0).empty());
  CHECK(frame(control, max_int, 0).empty());
  // De même pour un pas demandé, dont une partie serait déjà faite.
  control.request_steps(Instant{max_int - 15'000}, 1);
  control.begin_frame(Instant{max_int - 15'000}, Micros{0});
  CHECK(control.next_stop(Instant{max_int - 9'000}, Micros{0}) == Instant{max_int - 5'000});
}

TEST_CASE("C5 T1.2 - une erreur ne change rien", "[viewer][time][C5][C6]") {
  // × 0,25, trois images d'une microseconde : reste de 750 millièmes.
  TimeControl control = ten_ms();
  control.slower();
  control.slower();
  for (int image = 0; image < 3; ++image) {
    control.begin_frame(Instant{50'000}, Micros{1});
  }
  CHECK_THROWS_AS(control.begin_frame(Instant{max_int}, Micros{2}), std::overflow_error);
  CHECK_THROWS_AS(control.request_steps(Instant{50'000}, max_int), std::overflow_error);
  CHECK_THROWS_AS(control.request_steps(Instant{50'000}, 0), std::invalid_argument);
  CHECK_FALSE(control.paused());
  CHECK(control.speed() == 250);
  CHECK(frame(control, 50'000, 1) == Stops{50'001});  // le reste est intact

  // Le but de l'image en cours aussi.
  TimeControl running = ten_ms();
  running.begin_frame(Instant{50'000}, Micros{16'667});
  CHECK_THROWS_AS(running.begin_frame(Instant{max_int}, Micros{1}), std::overflow_error);
  CHECK(stops_from(running, 50'000) == Stops{60'000, 66'667});
}

TEST_CASE("C5 T1.2 - aucune derive", "[viewer][time][C5][property]") {
  rc::prop("temps du monde = partie entière de la somme des durées × vitesse", [] {
    const auto index = *rc::gen::inRange<std::size_t>(0, TimeControl::speeds.size());
    TimeControl control{Step{*rc::gen::inRange<std::int64_t>(1'000, 30'000)}};
    set_speed_index(control, index);
    const std::int64_t start = *rc::gen::inRange<std::int64_t>(0, 1'000'000);
    std::int64_t now = start;
    std::int64_t thousandths = 0;
    for (int image = 0; image < 30; ++image) {
      const std::int64_t elapsed = *rc::gen::inRange<std::int64_t>(0, 20'000);
      thousandths += elapsed * TimeControl::speeds.at(index);
      now = reached(control, now, elapsed);
    }
    RC_ASSERT(now == start + thousandths / 1'000);
  });
}

// --- C6 : pause et pas à pas --------------------------------------------------------------------

TEST_CASE("C6 T1.2 - en pause rien n avance", "[viewer][time][C6]") {
  TimeControl control = ten_ms();
  // Le but d'une image interrompue ne survit pas à la pause.
  control.begin_frame(Instant{50'000}, Micros{100'000});
  control.toggle_pause();
  CHECK(control.paused());
  for (const std::int64_t elapsed : {0, 16'667, 5'000'000}) {
    CAPTURE(elapsed);
    CHECK(frame(control, 70'000, elapsed).empty());
  }
  control.toggle_pause();
  CHECK_FALSE(control.paused());
  CHECK(frame(control, 70'000, 10'000) == Stops{80'000});

  // La pause l'emporte aussi sur la vitesse maximale.
  set_speed_index(control, TimeControl::speeds.size());
  control.toggle_pause();
  CHECK(frame(control, 80'000, 16'667).empty());
}

TEST_CASE("C6 T1.2 - table T un pas", "[viewer][time][C6]") {
  TimeControl control = ten_ms();
  control.request_steps(Instant{50'000}, 1);
  CHECK(control.paused());
  CHECK(frame(control, 50'000, 16'667) == Stops{60'000});
  CHECK(control.paused());
  CHECK(frame(control, 60'000, 16'667).empty());
  // Entre deux pas : un pas entier quand même, pas le prochain multiple.
  control.request_steps(Instant{83'334}, 1);
  CHECK(frame(control, 83'334, 16'667) == Stops{93'334});
  // Un autre pas que 10 ms.
  TimeControl other{Step{7'000}};
  other.request_steps(Instant{1'000}, 2);
  CHECK(frame(other, 1'000, 0) == Stops{8'000, 15'000});
}

TEST_CASE("C6 T1.2 - table T deux demandes de trois pas", "[viewer][time][C6]") {
  TimeControl control = ten_ms();
  control.request_steps(Instant{50'000}, 3);
  control.request_steps(Instant{50'000}, 3);
  // Budget atteint après deux, puis trois morceaux : aucun pas n'est oublié.
  control.begin_frame(Instant{50'000}, Micros{16'667});
  CHECK(stops_from(control, 50'000, {0, 7'000, 14'000}) == Stops{60'000, 70'000});
  control.begin_frame(Instant{70'000}, Micros{16'667});
  CHECK(stops_from(control, 70'000, {0, 5'000, 11'999, 12'000}) == Stops{80'000, 90'000, 100'000});
  // Changer de vitesse ne les oublie pas non plus, même pour la vitesse maximale.
  for (int call = 0; call < 9; ++call) {
    control.faster();
  }
  CHECK(frame(control, 100'000, 16'667) == Stops{110'000});
  CHECK(frame(control, 110'000, 16'667).empty());
}

TEST_CASE("C6 T1.2 - demander un pas pendant la marche", "[viewer][time][C6]") {
  // But de l'image en marche : 150 000, arrêtée à 70 000 par le budget. Il ne compte pas.
  TimeControl control = ten_ms();
  control.begin_frame(Instant{50'000}, Micros{100'000});
  control.request_steps(Instant{70'000}, 1);
  CHECK(control.paused());
  CHECK(frame(control, 70'000, 16'667) == Stops{80'000});
  // Une demande ancienne, déjà dépassée, ne compte pas non plus.
  control.toggle_pause();
  CHECK(reached(control, 80'000, 100'000) == 180'000);
  control.request_steps(Instant{180'000}, 2);
  CHECK(frame(control, 180'000, 0) == Stops{190'000, 200'000});
}

TEST_CASE("C6 T1.2 - reprendre oublie les pas restants", "[viewer][time][C6]") {
  TimeControl control = ten_ms();
  control.request_steps(Instant{50'000}, 100);
  control.begin_frame(Instant{50'000}, Micros{16'667});
  CHECK(stops_from(control, 50'000, {0, 12'000}) == Stops{60'000});
  control.toggle_pause();
  CHECK_FALSE(control.paused());
  CHECK(frame(control, 60'000, 1'000) == Stops{61'000});
  control.toggle_pause();
  CHECK(frame(control, 61'000, 1'000).empty());
  control.request_steps(Instant{61'000}, 1);
  CHECK(frame(control, 61'000, 1'000) == Stops{71'000});
}

TEST_CASE("C6 T1.2 - nombre de pas refuse", "[viewer][time][C6]") {
  for (const std::int64_t count :
       {std::int64_t{0}, std::int64_t{-1}, (std::numeric_limits<std::int64_t>::min)()}) {
    CAPTURE(count);
    TimeControl control = ten_ms();
    CHECK_THROWS_AS(control.request_steps(Instant{50'000}, count), std::invalid_argument);
    // Rien n'a changé : toujours en marche.
    CHECK_FALSE(control.paused());
    CHECK(frame(control, 50'000, 10'000) == Stops{60'000});
    // Ni les pas déjà demandés.
    control.request_steps(Instant{60'000}, 2);
    CHECK_THROWS_AS(control.request_steps(Instant{60'000}, count), std::invalid_argument);
    CHECK(frame(control, 60'000, 0) == Stops{70'000, 80'000});
  }
}

TEST_CASE("C6 T1.2 - pas au dela du dernier instant", "[viewer][time][C6]") {
  TimeControl control = ten_ms();
  CHECK_THROWS_AS(control.request_steps(Instant{max_int - 9'999}, 1), std::overflow_error);
  CHECK_THROWS_AS(control.request_steps(Instant{}, max_int / 10'000 + 1), std::overflow_error);
  CHECK_THROWS_AS(control.request_steps(Instant{}, max_int), std::overflow_error);

  // Rien n'a changé : toujours en marche, puis les pas déjà demandés et eux seuls.
  CHECK_FALSE(control.paused());
  CHECK(frame(control, 50'000, 10'000) == Stops{60'000});
  control.request_steps(Instant{60'000}, 2);
  CHECK_THROWS_AS(control.request_steps(Instant{60'000}, max_int / 10'000), std::overflow_error);
  CHECK(control.paused());
  CHECK(frame(control, 60'000, 0) == Stops{70'000, 80'000});

  TimeControl last = ten_ms();
  last.request_steps(Instant{max_int - 10'000}, 1);
  CHECK(frame(last, max_int - 10'000, 0) == Stops{max_int});
  TimeControl longest = ten_ms();
  longest.request_steps(Instant{}, max_int / 10'000);
  longest.begin_frame(Instant{}, Micros{0});
  CHECK(longest.next_stop(Instant{}, Micros{0}) == Instant{10'000});
}

// --- C7 : vitesses ------------------------------------------------------------------------------

TEST_CASE("C7 T1.2 - liste des vitesses parcourue dans les deux sens", "[viewer][time][C7]") {
  const std::vector<std::optional<std::int64_t>> expected{
      100,    250,    500,     1'000,   2'000,   5'000,       10'000,
      20'000, 50'000, 100'000, 200'000, 500'000, std::nullopt};
  TimeControl control = ten_ms();
  CHECK_FALSE(control.paused());
  CHECK(control.speed() == 1'000);

  // En marche, puis en pause : la pause ne change pas la vitesse et ne bloque pas son choix.
  for (const bool pause : {false, true}) {
    CAPTURE(pause);
    if (pause) {
      const std::optional<std::int64_t> before = control.speed();
      control.toggle_pause();
      CHECK(control.speed() == before);
    }
    for (int call = 0; call < 20; ++call) {
      control.slower();
    }
    std::vector<std::optional<std::int64_t>> upward{control.speed()};
    for (std::size_t call = 1; call < expected.size(); ++call) {
      control.faster();
      upward.push_back(control.speed());
    }
    CHECK(upward == expected);
    control.faster();
    CHECK(control.speed() == std::nullopt);

    std::vector<std::optional<std::int64_t>> downward{control.speed()};
    for (std::size_t call = 1; call < expected.size(); ++call) {
      control.slower();
      downward.push_back(control.speed());
    }
    std::reverse(downward.begin(), downward.end());
    CHECK(downward == expected);
    control.slower();
    CHECK(control.speed() == 100);
    CHECK(control.paused() == pause);
  }
}

TEST_CASE("C7 T1.2 - chaque vitesse avance d autant", "[viewer][time][C7]") {
  // 1 ms réelle à chaque vitesse, en microsecondes du monde.
  const Stops expected{100,    250,    500,    1'000,   2'000,   5'000,
                       10'000, 20'000, 50'000, 100'000, 200'000, 500'000};
  for (std::size_t index = 0; index < expected.size(); ++index) {
    CAPTURE(index);
    TimeControl control = ten_ms();
    set_speed_index(control, index);
    CHECK(reached(control, 50'000, 1'000) == 50'000 + expected[index]);
  }
}
