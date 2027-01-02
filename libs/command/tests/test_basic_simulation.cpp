// SPDX-License-Identifier: MIT
// Le modèle de simulation commun à tous les mondes (tranche T1.3, C1 et C2, ADR-0055), essayé avec
// un faux monde : dates, ordre, journal, rejeu, erreurs ; et ce qui ne doit pas compiler.
//
// Le faux monde est un compteur, dans son propre espace de noms. Un pas commence toutes les 10 us
// et transforme le compteur ; les ordres l'augmentent, le multiplient ou le diminuent. Aucune de
// ces opérations ne s'échange avec une autre : une date ou un ordre faux change le résultat.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/command/basic_simulation.hpp"
#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/world/particles.hpp"
#include "command_helpers.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests, comme dans
// scenario_helpers.hpp : avant l'implémentation, tout appel de la simulation lève une erreur.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

// --- Le faux monde -------------------------------------------------------------------------------

namespace counter_world {

using alife::core::Instant;

struct Setup {
  std::int64_t start{};
  const bool* breakdown{nullptr};  ///< tant qu'il désigne « vrai », un ordre Fragile lève
};

enum class Kind : std::uint8_t { Add, Multiply, Withdraw, Fragile };

struct Order {
  Kind kind{};
  std::int64_t value{};
  std::string label{};  ///< en mémoire allouée s'il est long : une référence perdue se voit

  friend bool operator==(const Order&, const Order&) = default;
};

/// La réponse : elle dit si l'ordre est accepté, et le compteur après lui.
struct Reply {
  bool accepted{false};
  std::int64_t counter{};

  friend bool operator==(const Reply&, const Reply&) = default;
};

class Counter {
 public:
  static constexpr std::int64_t period = 10;
  static constexpr std::int64_t modulus = 1'000'003;

  Counter(const Setup& setup, std::size_t thread_count, alife::metrics::Registry* registry)
      : setup_{setup}, thread_count_{thread_count}, registry_{registry}, value_{setup.start} {
    if (thread_count == 0) {
      throw std::invalid_argument("Counter : aucun thread");
    }
  }

  [[nodiscard]] const Setup& setup() const { return setup_; }
  [[nodiscard]] Instant now() const { return now_; }
  [[nodiscard]] std::size_t thread_count() const { return thread_count_; }
  [[nodiscard]] const alife::metrics::Registry* registry() const { return registry_; }
  [[nodiscard]] std::int64_t value() const { return value_; }
  [[nodiscard]] std::uint64_t hash() const {
    return static_cast<std::uint64_t>(value_) * 1'000'000'007U +
           static_cast<std::uint64_t>(now_.microseconds());
  }

  /// Fait les pas qui commencent avant `end`, comme le planificateur du projet.
  void advance_to(Instant end) {
    if (end < now_) {
      throw std::invalid_argument("Counter : le temps ne recule pas");
    }
    for (; next_step_ < end.microseconds(); next_step_ += period) {
      value_ = (value_ * 5 + 1) % modulus;
    }
    now_ = end;
  }

  Reply obey(const Order& order) {
    switch (order.kind) {
      case Kind::Add:
        value_ = (value_ + order.value) % modulus;
        break;
      case Kind::Multiply:
        value_ = (value_ * order.value) % modulus;
        break;
      case Kind::Withdraw:
        if (order.value > value_) {
          return {false, value_};
        }
        value_ -= order.value;
        break;
      case Kind::Fragile:
        if (setup_.breakdown != nullptr && *setup_.breakdown) {
          throw std::runtime_error("panne");
        }
        value_ = (value_ + order.value) % modulus;
        break;
    }
    return {true, value_};
  }

 private:
  Setup setup_;
  std::size_t thread_count_;
  const alife::metrics::Registry* registry_;
  std::int64_t value_;
  std::int64_t next_step_{0};
  Instant now_{};
};

Reply execute(Counter& world, const Order& order);

Reply execute(Counter& world, const Order& order) {
  return world.obey(order);
}

/// Un faux monde auquel il manque le hash.
class WithoutHash {
 public:
  WithoutHash(const Setup& setup, std::size_t /*threads*/, alife::metrics::Registry* /*registry*/)
      : setup_{setup} {}
  [[nodiscard]] const Setup& setup() const { return setup_; }
  [[nodiscard]] Instant now() const { return {}; }
  void advance_to(Instant /*end*/) {}
  friend Reply execute(WithoutHash& /*world*/, const Order& /*order*/) { return {}; }

 private:
  Setup setup_;
};

}  // namespace counter_world

namespace {

using namespace alife::command::tests;
using alife::command::BasicSimulation;
using alife::command::DrivableWorld;
using alife::world::ParticleWorld;
using alife::world::Response;
using counter_world::Counter;
using counter_world::Kind;
using counter_world::Order;
using counter_world::Reply;
using counter_world::WithoutHash;

using CounterSimulation = BasicSimulation<Counter, Order>;
using Entry = CounterSimulation::JournalEntry;
using Entries = std::vector<Entry>;

struct Request {
  std::int64_t time{};
  Order order{};
};

Order add(std::int64_t value, std::string label = {}) {
  return {Kind::Add, value, std::move(label)};
}
Order multiply(std::int64_t value) {
  return {Kind::Multiply, value, {}};
}
Order withdraw(std::int64_t value) {
  return {Kind::Withdraw, value, {}};
}
Order fragile(std::int64_t value) {
  return {Kind::Fragile, value, {}};
}

/// Le journal en clair : « date : sorte valeur -> accepté ou refusé, compteur ».
std::vector<std::string> written(const Entries& journal) {
  constexpr std::array<const char*, 4> names{"ajouter", "multiplier", "retirer", "fragile"};
  std::vector<std::string> lines;
  for (const Entry& entry : journal) {
    lines.push_back(to_text(entry.instant.microseconds()) + " : " +
                    names.at(static_cast<std::size_t>(entry.command.kind)) + " " +
                    to_text(entry.command.value) + " -> " +
                    (entry.response.accepted ? "accepte, " : "refuse, ") +
                    to_text(entry.response.counter));
  }
  return lines;
}

using Lines = std::vector<std::string>;

/// Ce que donnent ces demandes jusqu'à `end`, refait à la main sur le monde seul : rangées par
/// date, à date égale dans l'ordre où elles ont été faites.
struct Expected {
  Entries journal{};
  std::int64_t value{};
  std::uint64_t hash{};
};

Expected by_hand(std::vector<Request> requests, std::int64_t start, std::int64_t end) {
  std::stable_sort(requests.begin(), requests.end(),
                   [](const Request& a, const Request& b) { return a.time < b.time; });
  Counter world{{start}, 1, nullptr};
  Expected expected;
  for (const Request& request : requests) {
    world.advance_to(Instant{request.time});
    expected.journal.push_back({Instant{request.time}, request.order, world.obey(request.order)});
  }
  world.advance_to(Instant{end});
  expected.value = world.value();
  expected.hash = world.hash();
  return expected;
}

/// Une simulation de ce type accepte-t-elle cette commande ? Jugé à la compilation.
template <class Simulation, class Command>
concept Accepts = requires(Simulation& simulation, const Command& command) {
  simulation.submit(alife::core::Instant{}, command);
};

/// Ce type de simulation existe-t-il ?
template <class World, class Command>
concept HasSimulation = requires { typename BasicSimulation<World, Command>; };
}  // namespace

// --- C1 : dates et ordre -------------------------------------------------------------------------

TEST_CASE("C1 T1.3 - dates et ordre des demandes", "[command][basic_simulation][C1]") {
  CounterSimulation simulation{{2}, 1};
  CHECK(simulation.journal().empty());
  CHECK(simulation.world().now() == Instant{});
  // Datée de now() : aussitôt. Les autres attendent, demandées dans le désordre.
  simulation.submit(Instant{0}, multiply(3));
  CHECK(written(simulation.journal()) == Lines{"0 : multiplier 3 -> accepte, 6"});
  simulation.submit(Instant{20}, add(4));
  simulation.submit(Instant{5}, add(9));
  simulation.submit(Instant{20}, multiply(2));
  simulation.submit(Instant{10}, add(1));
  CHECK(simulation.journal().size() == 1);
  CHECK(simulation.world().value() == 6);

  // Jusqu'à 20 compris. Le pas de 0 précède la commande de 5 (6 devient 31, puis 40) ; celui de 10
  // suit la commande de 10 (41, puis 206) ; celui de 20 n'est pas fait.
  simulation.advance_to(Instant{20});
  CHECK(written(simulation.journal()) ==
        Lines{"0 : multiplier 3 -> accepte, 6", "5 : ajouter 9 -> accepte, 40",
              "10 : ajouter 1 -> accepte, 41", "20 : ajouter 4 -> accepte, 210",
              "20 : multiplier 2 -> accepte, 420"});
  CHECK(simulation.world().now() == Instant{20});
  CHECK(simulation.world().value() == 420);

  // Encore à 20 : après les précédentes, et avant le pas de 20.
  simulation.submit(Instant{20}, add(1));
  CHECK(simulation.world().value() == 421);
  simulation.advance_to(Instant{20});
  CHECK(simulation.world().value() == 421);
  simulation.advance_to(Instant{21});
  CHECK(simulation.world().value() == 421 * 5 + 1);
  CHECK(simulation.journal().size() == 6);
}

TEST_CASE("C1 T1.3 - demande entre deux avancees", "[command][basic_simulation][C1]") {
  CounterSimulation simulation{{1}, 1};
  simulation.submit(Instant{30}, add(3));
  simulation.advance_to(Instant{15});
  // À la même date que celle qui attend déjà : derrière elle. Plus tôt : devant.
  simulation.submit(Instant{30}, multiply(7));
  simulation.submit(Instant{16}, add(8));
  simulation.submit(Instant{15}, add(2));
  CHECK(simulation.journal().size() == 1);
  simulation.advance_to(Instant{29});
  CHECK(simulation.journal().size() == 2);
  simulation.advance_to(Instant{47});
  const Expected expected =
      by_hand({{30, add(3)}, {30, multiply(7)}, {16, add(8)}, {15, add(2)}}, 1, 47);
  CHECK(written(simulation.journal()) == written(expected.journal));
  CHECK(simulation.world().hash() == expected.hash);
}

TEST_CASE("C1 T1.3 - le passe est refuse sans rien changer", "[command][basic_simulation][C1]") {
  CounterSimulation simulation{{1}, 1};
  simulation.submit(Instant{60}, add(5));
  simulation.advance_to(Instant{50});
  const std::uint64_t hash = simulation.world().hash();
  CHECK(error_from([&] { simulation.submit(Instant{49}, add(1)); }) == Error::InvalidArgument);
  CHECK(error_from([&] { simulation.advance_to(Instant{49}); }) == Error::InvalidArgument);
  // Le texte donne les deux dates, en microsecondes.
  std::string message;
  try {
    simulation.submit(Instant{49}, add(1));
  } catch (const std::invalid_argument& error) {
    message = error.what();
  }
  CAPTURE(message);
  CHECK(message.find("49") != std::string::npos);
  CHECK(message.find("50") != std::string::npos);
  CHECK(simulation.world().now() == Instant{50});
  CHECK(simulation.world().hash() == hash);
  CHECK(simulation.journal().empty());
  // Ni la demande refusée ni son refus n'ont touché à celle qui attend.
  simulation.advance_to(Instant{60});
  CHECK(written(simulation.journal()) == written(by_hand({{60, add(5)}}, 1, 60).journal));
}

TEST_CASE("C1 T1.3 - un refus du monde est au journal", "[command][basic_simulation][C1]") {
  CounterSimulation simulation{{4}, 1};
  simulation.submit(Instant{0}, withdraw(5));
  simulation.submit(Instant{3}, withdraw(22));
  simulation.submit(Instant{3}, withdraw(21));
  simulation.advance_to(Instant{3});
  CHECK(written(simulation.journal()) == Lines{"0 : retirer 5 -> refuse, 4",
                                               "3 : retirer 22 -> refuse, 21",
                                               "3 : retirer 21 -> accepte, 0"});
}

TEST_CASE("C1 T1.3 - le monde recoit ses arguments", "[command][basic_simulation][C1]") {
  alife::metrics::Registry registry;
  CounterSimulation simulation{{7}, 3, &registry};
  CHECK(simulation.world().setup().start == 7);
  CHECK(simulation.world().thread_count() == 3);
  CHECK(simulation.world().registry() == &registry);
  CHECK(CounterSimulation{{7}, 3}.world().registry() == nullptr);
  CHECK(error_from([] { const CounterSimulation rejected{{7}, 0}; }) == Error::InvalidArgument);
  // Ce monde-là avance aussi.
  simulation.advance_to(Instant{1});
  CHECK(simulation.world().value() == 36);
}

TEST_CASE("C1 T1.3 - soumettre une entree du journal", "[command][basic_simulation][C1]") {
  // La commande donnée est dans le journal, que l'ajout d'une ligne déplace en mémoire. Son texte
  // est assez long pour être alloué à part.
  const std::string label(200, 'x');
  CounterSimulation simulation{{0}, 1};
  simulation.submit(Instant{0}, add(1, label));
  for (int repeat = 0; repeat < 100; ++repeat) {
    simulation.submit(Instant{0}, simulation.journal().front().command);
  }
  REQUIRE(simulation.journal().size() == 101);
  CHECK(simulation.world().value() == 101);
  CHECK(std::all_of(simulation.journal().begin(), simulation.journal().end(),
                    [&](const Entry& entry) { return entry.command == add(1, label); }));
}

// --- C1 : erreurs --------------------------------------------------------------------------------

TEST_CASE("C1 T1.3 - execute leve pendant l avance", "[command][basic_simulation][C1]") {
  bool breakdown = true;
  CounterSimulation simulation{{1, &breakdown}, 1};
  simulation.submit(Instant{25}, add(2));
  simulation.submit(Instant{25}, fragile(3));
  simulation.submit(Instant{25}, multiply(4));
  simulation.submit(Instant{40}, add(5));
  for (int attempt = 0; attempt < 2; ++attempt) {
    CAPTURE(attempt);
    // L'erreur sort telle quelle ; le monde est à la date de la commande, qui attend encore.
    CHECK_THROWS_AS(simulation.advance_to(Instant{50}), std::runtime_error);
    CHECK(simulation.world().now() == Instant{25});
    CHECK(simulation.journal().size() == 1);
  }
  // Demandée à cette date, une commande passe derrière celles qui attendent.
  simulation.submit(Instant{25}, add(6));
  CHECK(simulation.journal().size() == 1);

  breakdown = false;
  simulation.advance_to(Instant{50});
  const Expected expected = by_hand(
      {{25, add(2)}, {25, fragile(3)}, {25, multiply(4)}, {40, add(5)}, {25, add(6)}}, 1, 50);
  CHECK(written(simulation.journal()) == written(expected.journal));
  CHECK(simulation.world().hash() == expected.hash);
}

TEST_CASE("C1 T1.3 - execute leve des la demande", "[command][basic_simulation][C1]") {
  bool breakdown = true;
  CounterSimulation simulation{{1, &breakdown}, 1};
  simulation.submit(Instant{30}, add(2));
  simulation.advance_to(Instant{10});
  const std::uint64_t hash = simulation.world().hash();
  CHECK_THROWS_AS(simulation.submit(Instant{10}, fragile(3)), std::runtime_error);
  CHECK(simulation.journal().empty());
  CHECK(simulation.world().hash() == hash);
  // Datée de now(), elle est perdue ; l'autre attend toujours.
  breakdown = false;
  simulation.advance_to(Instant{30});
  const Expected expected = by_hand({{30, add(2)}}, 1, 30);
  CHECK(written(simulation.journal()) == written(expected.journal));
  CHECK(simulation.world().hash() == expected.hash);
}

// --- C1 : propriété ------------------------------------------------------------------------------

TEST_CASE("C1 T1.3 - toute suite de commandes et tout decoupage",
          "[command][basic_simulation][C1][property]") {
  rc::prop("état du tri par date ; journal rejoué identique", [] {
    // Chaque demande : une avance avant elle, un délai, une sorte, une valeur. Des dates souvent
    // égales entre elles, et souvent celles d'un pas.
    using Draw = std::tuple<std::int64_t, std::int64_t, int, std::int64_t>;
    const auto draws = *rc::gen::container<std::vector<Draw>>(
        rc::gen::tuple(rc::gen::element<std::int64_t>(0, 0, 0, 1, 5, 10),
                       rc::gen::element<std::int64_t>(0, 0, 1, 5, 10, 10, 20, 35),
                       rc::gen::inRange(0, 3), rc::gen::inRange<std::int64_t>(0, 50)));
    CounterSimulation simulation{{3}, 1};
    std::vector<Request> requests;
    for (const auto& [advance, delay, kind, value] : draws) {
      const std::int64_t now = simulation.world().now().microseconds() + advance;
      simulation.advance_to(Instant{now});
      const Order order{static_cast<Kind>(kind), value, {}};
      requests.push_back({now + delay, order});
      simulation.submit(Instant{now + delay}, order);
    }
    const std::int64_t end = simulation.world().now().microseconds() + 40;
    simulation.advance_to(Instant{end});

    const Expected expected = by_hand(requests, 3, end);
    RC_ASSERT(simulation.journal() == expected.journal);
    RC_ASSERT(simulation.world().hash() == expected.hash);

    CounterSimulation copy{simulation.world().setup(), 2};
    for (const Entry& entry : simulation.journal()) {
      copy.submit(entry.instant, entry.command);
    }
    copy.advance_to(simulation.world().now());
    RC_ASSERT(copy.journal() == simulation.journal());
    RC_ASSERT(copy.world().hash() == simulation.world().hash());
  });
}

// --- C2 : types ----------------------------------------------------------------------------------

TEST_CASE("C2 T1.3 - la commande d un autre monde ne compile pas",
          "[command][basic_simulation][C2]") {
  using alife::command::Command;
  using ParticleSimulation = BasicSimulation<ParticleWorld, Command>;
  CHECK(DrivableWorld<ParticleWorld, Command>);
  CHECK(DrivableWorld<Counter, Order>);
  CHECK_FALSE(DrivableWorld<ParticleWorld, Order>);
  CHECK_FALSE(DrivableWorld<Counter, Command>);
  CHECK_FALSE(DrivableWorld<WithoutHash, Order>);
  CHECK(HasSimulation<Counter, Order>);
  CHECK_FALSE(HasSimulation<Counter, Command>);
  CHECK_FALSE(HasSimulation<WithoutHash, Order>);

  CHECK(Accepts<ParticleSimulation, Command>);
  CHECK(Accepts<CounterSimulation, Order>);
  CHECK_FALSE(Accepts<ParticleSimulation, Order>);
  CHECK_FALSE(Accepts<CounterSimulation, Command>);
  CHECK_FALSE(Accepts<CounterSimulation, alife::command::AddParticle>);

  // Jugé à l'exécution, pour que ce fichier compile avant l'implémentation.
  CHECK(std::is_same_v<alife::command::Simulation, ParticleSimulation>);
  CHECK(std::is_same_v<alife::command::JournalEntry, ParticleSimulation::JournalEntry>);
}

TEST_CASE("C2 T1.3 - execute rend la reponse du monde de particules",
          "[command][basic_simulation][C2]") {
  const Setup setup = test_setup(1301, Topology::Torus);
  ParticleWorld by_command{setup, 1};
  ParticleWorld direct{setup, 1};
  by_command.advance_to(Instant{25'000});
  direct.advance_to(Instant{25'000});
  const auto check_same = [&](const alife::command::Command& command, const Response& expected) {
    INFO(to_text(command));
    CHECK(to_text(execute(by_command, command)) == to_text(expected));
    CHECK(by_command.hash() == direct.hash());
  };
  // Chaque sorte de commande, acceptée puis refusée.
  check_same(alife::command::AddParticle{{1.5F, 2.0F}, {0.5F, -0.25F}, Energy{3.0}},
             direct.add({1.5F, 2.0F}, {0.5F, -0.25F}, Energy{3.0}));
  check_same(alife::command::AddParticle{{-1.0F, 2.0F}, {}, Energy{3.0}},
             direct.add({-1.0F, 2.0F}, {}, Energy{3.0}));
  check_same(alife::command::RemoveParticle{EntityId{7}}, direct.remove(EntityId{7}));
  check_same(alife::command::RemoveParticle{EntityId{7}}, direct.remove(EntityId{7}));
  for (const Parameter parameter : {Parameter::MaxSpeed, Parameter::Agitation,
                                    Parameter::ExchangeRange, Parameter::ExchangeFraction}) {
    for (const double value : {0.5, -1.0}) {
      check_same(alife::command::SetParameter{parameter, value},
                 direct.set_parameter(parameter, value));
    }
  }
  CHECK(by_command.now() == Instant{25'000});
}
