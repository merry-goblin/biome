// SPDX-License-Identifier: MIT
// Mesure de la fluidité (tranche T1.3, C10) : quelles images comptent, quand le monde repart, et
// la taille de l'image. Aucune horloge : les durées sont écrites ici.
//
// Chaque image porte son numéro, compté depuis 1, dans FrameTimes::world_microseconds : on lit
// ainsi lesquelles ont été gardées.

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/time.hpp"
#include "alife/viewer/frame.hpp"
#include "alife/viewer/measurement.hpp"
#include "alife/viewer/time_control.hpp"
#include "viewer_helpers.hpp"

namespace {

using alife::core::Step;
using alife::viewer::FrameTimes;
using alife::viewer::ImageSize;
using alife::viewer::Measurement;
using alife::viewer::TimeControl;
using alife::viewer::tests::Micros;

using Numbers = std::vector<std::int64_t>;

constexpr std::int64_t second = 1'000'000;
constexpr ImageSize usual_size{1280, 720};
constexpr ImageSize other_size{1280, 721};

/// Une mesure et son contrôle du temps, en pause au départ, comme dans le programme.
class Bench {
 public:
  Bench() { control_.toggle_pause(); }

  /// Une image de cette durée ; rend la réponse de add.
  bool add(std::int64_t total, ImageSize size = usual_size) {
    ++count_;
    return measurement_.add({Micros{total}, Micros{count_ + 1}, Micros{count_ + 2}, count_}, size,
                            control_);
  }

  /// Des images toutes pareilles ; vrai si chaque réponse est vraie.
  bool add_many(int images, std::int64_t total, ImageSize size = usual_size) {
    bool all_true = true;
    for (int image = 0; image < images; ++image) {
      all_true = add(total, size) && all_true;
    }
    return all_true;
  }

  [[nodiscard]] bool paused() const { return control_.paused(); }
  [[nodiscard]] const TimeControl& control() const { return control_; }
  [[nodiscard]] const Measurement& measurement() const { return measurement_; }
  [[nodiscard]] Numbers stopped() const { return numbers(measurement_.stopped()); }
  [[nodiscard]] Numbers running() const { return numbers(measurement_.running()); }

 private:
  static Numbers numbers(const std::vector<FrameTimes>& frames) {
    Numbers list;
    for (const FrameTimes& frame : frames) {
      list.push_back(frame.world_microseconds);
    }
    return list;
  }

  TimeControl control_{Step{10'000}};
  Measurement measurement_{};
  std::int64_t count_{0};
};

/// Les numéros de `first` à `last` compris.
Numbers from_to(std::int64_t first, std::int64_t last) {
  Numbers list;
  for (std::int64_t number = first; number <= last; ++number) {
    list.push_back(number);
  }
  return list;
}

}  // namespace

TEST_CASE("C10 T1.3 - echauffement d une seconde", "[viewer][measurement][C10]") {
  CHECK(Measurement::warm_up == Micros{second});
  CHECK(Measurement::part_duration == Micros{10 * second});
  {
    INFO("la troisieme commence a 0,8 s et finit a 1,2 s : elle ne compte pas");
    Bench bench;
    CHECK(bench.add_many(5, 400'000));
    CHECK(bench.stopped() == Numbers{4, 5});
  }
  {
    INFO("une image qui commence a une seconde juste compte");
    Bench bench;
    CHECK(bench.add_many(2, second));
    CHECK(bench.stopped() == Numbers{2});
  }
  {
    INFO("une microseconde plus tot, elle ne compte pas");
    Bench bench;
    CHECK(bench.add(second - 1));
    CHECK(bench.add_many(2, 50'000));
    CHECK(bench.stopped() == Numbers{3});
  }
  {
    INFO("des images de duree nulle ne font pas avancer l echauffement");
    Bench bench;
    CHECK(bench.add_many(50, 0));
    CHECK(bench.stopped().empty());
    CHECK(bench.add(second));
    CHECK(bench.add_many(2, 0));
    CHECK(bench.stopped() == Numbers{52, 53});
  }
}

TEST_CASE("C10 T1.3 - deux parties de onze secondes", "[viewer][measurement][C10]") {
  Bench bench;
  // Dix images d'une seconde : une d'échauffement, neuf comptées. La onzième finit à 11 s juste.
  CHECK(bench.add_many(10, second));
  CHECK(bench.paused());
  CHECK(bench.add(second));
  CHECK_FALSE(bench.paused());
  CHECK(bench.stopped() == from_to(2, 11));
  CHECK(bench.running().empty());
  // La seconde partie a son propre échauffement.
  CHECK(bench.add_many(10, second));
  CHECK_FALSE(bench.paused());
  CHECK(bench.running() == from_to(13, 21));
  CHECK_FALSE(bench.add(second));
  CHECK(bench.paused());
  CHECK(bench.stopped() == from_to(2, 11));
  CHECK(bench.running() == from_to(13, 22));
  // Chaque image est gardée tout entière.
  REQUIRE_FALSE(bench.measurement().running().empty());
  const FrameTimes& last = bench.measurement().running().back();
  CHECK(last.total == Micros{second});
  CHECK(last.simulation == Micros{23});
  CHECK(last.preparation == Micros{24});
}

TEST_CASE("C10 T1.3 - fin de partie a la microseconde", "[viewer][measurement][C10]") {
  Bench bench;
  CHECK(bench.add(11 * second - 1));
  CHECK(bench.paused());
  CHECK(bench.add(1));
  CHECK_FALSE(bench.paused());
  CHECK(bench.stopped() == Numbers{2});
  // Ce qui dépasse n'est pas dû à la partie suivante, qui repart de 0.
  CHECK(bench.add(second - 1));
  CHECK(bench.add(1));
  CHECK(bench.running().empty());
  CHECK_FALSE(bench.add(30 * second));
  CHECK(bench.running() == Numbers{5});
  CHECK(bench.paused());
}

TEST_CASE("C10 T1.3 - une seule image peut finir une partie", "[viewer][measurement][C10]") {
  // Plus longue que toute la partie, commencée pendant l'échauffement : elle ne compte pas.
  Bench bench;
  CHECK(bench.add(20 * second));
  CHECK_FALSE(bench.paused());
  CHECK_FALSE(bench.add(11 * second));
  CHECK(bench.paused());
  CHECK(bench.stopped().empty());
  CHECK(bench.running().empty());
  CHECK_FALSE(bench.measurement().resized());
}

TEST_CASE("C10 T1.3 - taille de l image", "[viewer][measurement][C10]") {
  CHECK_FALSE(Bench{}.measurement().resized());
  {
    INFO("toujours la meme");
    Bench bench;
    CHECK_FALSE((bench.add_many(22, second)));
    CHECK_FALSE(bench.measurement().resized());
  }
  {
    INFO("changee pendant l echauffement, puis gardee");
    Bench bench;
    bench.add_many(2, 500'000, other_size);
    bench.add_many(20, second);
    CHECK_FALSE(bench.measurement().resized());
  }
  {
    INFO("changee puis remise pendant le second echauffement");
    Bench bench;
    bench.add_many(11, second);
    bench.add(second, other_size);
    bench.add(second);
    CHECK(bench.running().size() == 1);
    CHECK_FALSE(bench.measurement().resized());
  }
  {
    INFO("changee pendant une partie, puis remise : cela reste dit");
    Bench bench;
    bench.add_many(3, second);
    CHECK_FALSE(bench.measurement().resized());
    bench.add(second, other_size);
    CHECK(bench.measurement().resized());
    bench.add(second);
    CHECK(bench.measurement().resized());
  }
  {
    INFO("autre taille pour toute la seconde partie");
    Bench bench;
    bench.add_many(11, second);
    bench.add(second, {1281, 720});
    CHECK_FALSE(bench.measurement().resized());
    bench.add(second, {1281, 720});
    CHECK(bench.measurement().resized());
  }
}

TEST_CASE("C10 T1.3 - appel apres la fin", "[viewer][measurement][C10]") {
  Bench bench;
  CHECK(bench.add_many(21, second));
  CHECK_FALSE(bench.add(second));
  for (int attempt = 0; attempt < 2; ++attempt) {
    CHECK_THROWS_AS(bench.add(12 * second, other_size), std::logic_error);
    CHECK(bench.paused());
    CHECK(bench.control().speed() == TimeControl{Step{10'000}}.speed());
    CHECK(bench.stopped() == from_to(2, 11));
    CHECK(bench.running() == from_to(13, 22));
    CHECK_FALSE(bench.measurement().resized());
  }
}

TEST_CASE("C10 T1.3 - la regle refaite sur la liste entiere",
          "[viewer][measurement][C10][property]") {
  rc::prop("mêmes images, même pause, même taille que la règle naïve", [] {
    // Des durées de 0 à 3 s, souvent rondes, pour tomber juste sur les bornes.
    using Draw = std::tuple<std::int64_t, int>;
    const auto duration =
        rc::gen::oneOf(rc::gen::element<std::int64_t>(0, 250'000, 500'000, second, 2 * second),
                       rc::gen::inRange<std::int64_t>(0, 3 * second));
    const auto draws = *rc::gen::container<std::vector<Draw>>(
        60, rc::gen::tuple(duration, rc::gen::element(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1)));

    // La règle, sur la liste : la somme des durées d'avant décide si une image compte ; une partie
    // s'arrête à la première image qui la mène à 11 s.
    Numbers stopped;
    Numbers running;
    std::vector<int> counted_sizes;
    std::size_t first = 0;
    bool finished = false;
    for (Numbers* const part : {&stopped, &running}) {
      std::size_t index = first;
      finished = false;
      while (!finished && index < draws.size()) {
        std::int64_t before = 0;
        for (std::size_t previous = first; previous < index; ++previous) {
          before += std::get<0>(draws[previous]);
        }
        if (before >= second) {
          part->push_back(static_cast<std::int64_t>(index) + 1);
          counted_sizes.push_back(std::get<1>(draws[index]));
        }
        finished = before + std::get<0>(draws[index]) >= 11 * second;
        ++index;
      }
      first = index;
    }
    bool resized = false;
    for (const int size : counted_sizes) {
      resized = resized || size != counted_sizes.front();
    }

    Bench bench;
    std::size_t given = 0;
    bool more = true;
    while (more && given < draws.size()) {
      const auto& [total, size] = draws[given];
      more = bench.add(total, size == 0 ? usual_size : other_size);
      ++given;
    }
    RC_ASSERT(more == !finished);
    RC_ASSERT(given == first);
    RC_ASSERT(bench.stopped() == stopped);
    RC_ASSERT(bench.running() == running);
    RC_ASSERT(bench.measurement().resized() == resized);
  });
}
