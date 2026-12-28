// SPDX-License-Identifier: MIT
// Le monde entier, comparé pas à pas : à la référence naïve (tranche T0.11, C5), et à lui-même avec
// un autre nombre de threads (C9).

#include <cstddef>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "world_helpers.hpp"
#include "naive_reference.hpp"

namespace {

using namespace alife::world::tests;
using alife::world::Setup;
using alife::world::ParticleWorld;
using alife::world::Parameter;
using alife::world::Particle;
using alife::world::Rejection;
using alife::world::Response;

/// Deux périodes, et un avancement assez petit pour s'arrêter après chaque pas de l'une ou de
/// l'autre, et parfois entre deux. En microsecondes.
struct Pace {
  std::int64_t movement{};
  std::int64_t exchange{};
  std::int64_t stride{};
};

constexpr Pace usual{10'000, 15'000, 5'000};
/// 7 ms : une durée dont la valeur en float dépend de la façon de la calculer.
constexpr Pace unusual{7'000, 11'000, 1'000};

/// La référence, et deux mondes qui reçoivent les mêmes modifications.
class Lockstep {
 public:
  explicit Lockstep(const Setup& setup)
      : space_{setup.space},
        reference_{setup},
        one_thread_{setup, 1},
        eight_threads_{setup, 8} {}

  /// Applique la même modification aux trois, et compare les réponses et les hash.
  template <class Change>
  Response modify(const Change& change) {
    const Response expected = change(reference_);
    CHECK(change(one_thread_) == expected);
    CHECK(change(eight_threads_) == expected);
    compare();
    return expected;
  }

  void add(Vec2<float> position, Vec2<float> velocity, Energy energy) {
    modify([&](auto& world) { return world.add(position, velocity, energy); });
  }

  void add_random(Draws& draws) {
    const Vec2<float> position = draws.point(space_);
    const Vec2<float> velocity = draws.velocity(8.0F);
    add(position, velocity, draws.energy(4.0));
  }

  void set_parameter(Parameter parameter, double value) {
    const Response response = modify([&](auto& world) { return world.set_parameter(parameter, value); });
    CHECK(response.rejection == Rejection::None);
  }

  /// Ne garde qu'une particule sur six, sans suite dans les identifiants.
  void thin_out() {
    const std::vector<Particle> before = reference_.state().present;
    for (std::size_t index = 0; index < before.size(); ++index) {
      if (index % 6 != 4) {
        modify([&](auto& world) { return world.remove(before[index].id); });
      }
    }
  }

  void advance_to(Instant end) {
    reference_.advance_to(end);
    one_thread_.advance_to(end);
    eight_threads_.advance_to(end);
    compare();
  }

  [[nodiscard]] std::size_t count() const { return reference_.state().present.size(); }

 private:
  void compare() const {
    {
      INFO("1 thread, a l instant " << reference_.state().instant.microseconds() << " us");
      REQUIRE(hash_difference(one_thread_, reference_) == "");
    }
    INFO("8 threads, a l instant " << reference_.state().instant.microseconds() << " us");
    REQUIRE(hash_difference(eight_threads_, reference_) == "");
  }

  Space space_;
  NaiveWorld reference_;
  ParticleWorld one_thread_;
  ParticleWorld eight_threads_;
};

/// Deux cents avancements : ajouts, changements de chaque réglage, puis des retraits qui ne
/// laissent qu'une particule sur six, et de nouveaux ajouts.
void follow_reference(Lockstep& lockstep, Draws& draws, std::int64_t stride) {
  for (std::int64_t number = 0; number < 200; ++number) {
    if (number % (number < 130 ? 3 : 10) == 0) {
      lockstep.add_random(draws);
    }
    switch (number) {
      case 20:
        // Six particules confondues, qui le restent tant qu'il n'y a pas de hasard : à distance
        // égale, l'ordre des échanges décide du dernier chiffre. L'une n'a presque rien.
        lockstep.set_parameter(Parameter::Agitation, 0.0);
        lockstep.add({9.3F, 5.1F}, {1.3F, -0.7F}, Energy{1e-12});
        for (int repeat = 0; repeat < 5; ++repeat) {
          lockstep.add({9.3F, 5.1F}, {1.3F, -0.7F}, draws.energy(4.0));
        }
        break;
      case 50:
        lockstep.set_parameter(Parameter::Agitation, 0.6);
        break;
      case 55:
        // Tout s'arrête quelques pas : la vitesse vaut 0 ou -0, comme le veut std::clamp.
        lockstep.set_parameter(Parameter::MaxSpeed, 0.0);
        break;
      case 68:
        lockstep.set_parameter(Parameter::MaxSpeed, 5.3);
        break;
      case 70:
        lockstep.set_parameter(Parameter::ExchangeRange, 2.3);
        break;
      case 90:
        lockstep.set_parameter(Parameter::ExchangeFraction, 1.0);
        break;
      case 110:
        // Vingt-trois mètres par pas : plusieurs tours, plusieurs rebonds.
        lockstep.set_parameter(Parameter::MaxSpeed, 2300.0);
        break;
      case 120:
        lockstep.set_parameter(Parameter::MaxSpeed, 7.7);
        break;
      case 130:
        lockstep.thin_out();
        CHECK(lockstep.count() < 64);  // un seul lot d'échange, là où il y en avait cinq ou six
        break;
      case 160:
        lockstep.set_parameter(Parameter::ExchangeRange, 30.0);
        break;
      case 180:
        lockstep.set_parameter(Parameter::Agitation, 1.0);
        lockstep.set_parameter(Parameter::ExchangeRange, 0.0);
        break;
      default:
        break;
    }
    lockstep.advance_to(Instant{(number + 1) * stride});
  }
}

}  // namespace

TEST_CASE("C5 T11 - meme hash que la reference naive a chaque pas", "[world][reference][C5]") {
  std::uint64_t seed = 500;
  const auto follow = [&](Topology topology, std::size_t count, const Pace& pace) {
    ++seed;
    CAPTURE(name_of(topology), count, seed, pace.movement, pace.exchange);
    Lockstep lockstep{{.seed = seed,
                     .space = Space{{20.0F, 11.3F}, topology},
                     .parameters = {.max_speed = 5.3, .agitation = 0.3, .exchange_fraction = 0.7},
                     .particle_count = count,
                     .total_energy = Energy{4.0 * static_cast<double>(count + 50)},
                     .max_initial_energy = Energy{4.0},
                     .movement_period = Step{pace.movement},
                     .exchange_period = Step{pace.exchange}}};
    Draws draws{seed};
    follow_reference(lockstep, draws, pace.stride);
  };
  for (const Topology topology : both_topologies) {
    for (const std::size_t count :
         {std::size_t{0}, std::size_t{1}, std::size_t{40}, std::size_t{300}}) {
      follow(topology, count, usual);
    }
    follow(topology, 40, unusual);
  }
}

TEST_CASE("C9 T11 - meme hash avec 1 2 8 et 16 threads", "[world][reference][C9]") {
  for (const Topology topology : both_topologies) {
    const Setup setup{.seed = 900,
                        .space = Space{{30.0F, 25.0F}, topology},
                        .particle_count = 1000,
                        .total_energy = Energy{4000.0},
                        .max_initial_energy = Energy{4.0},
                        .movement_period = Step{usual.movement},
                        .exchange_period = Step{usual.exchange}};
    ParticleWorld single{setup, 1};
    ParticleWorld two{setup, 2};
    ParticleWorld eight{setup, 8};
    ParticleWorld sixteen{setup, 16};
    for (std::int64_t number = 0; number <= 60; ++number) {
      const Instant instant{number * usual.stride};
      single.advance_to(instant);
      for (ParticleWorld* const other : {&two, &eight, &sixteen}) {
        other->advance_to(instant);
      }
      CAPTURE(name_of(topology), setup.seed, instant.microseconds());
      REQUIRE(hash_difference(two, single) == "");
      REQUIRE(hash_difference(eight, single) == "");
      REQUIRE(hash_difference(sixteen, single) == "");
    }
  }
}
