// SPDX-License-Identifier: MIT
// Avancement du temps (tranche T0.9) : nombre d'appels (C2), ordre à instant égal (C3), avancer en
// une ou plusieurs fois (C4), inscriptions (C5). Valeurs attendues : tables A, O et E de la fiche
// de tranche, section 1. Les propriétés comparent à une référence naïve, qui essaie tous les
// instants un par un.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/scheduler.hpp"
#include "alife/sched/system.hpp"
#include "sched_helpers.hpp"

namespace {

using namespace alife::sched::tests;
using alife::sched::Context;
using alife::sched::Partition;
using alife::sched::Registration;
using alife::sched::Chunk;
using alife::sched::Scheduler;
using alife::sched::System;

/// 2^63 - 1 : dernier instant, plus grande période.
constexpr std::int64_t last_instant = (std::numeric_limits<std::int64_t>::max)();

// --- Suite des appels ---------------------------------------------------------------------------

/// Un appel d'une phase d'un système.
struct Call {
  std::int64_t instant{};
  std::size_t system{};  ///< rang d'inscription
  std::uint64_t number{};
  char phase{};  ///< p, r ou a

  friend bool operator==(const Call&, const Call&) = default;
};

using Sequence = std::vector<Call>;

std::string to_text(const Call& call) {
  return "instant " + std::to_string(call.instant) + ", systeme " + std::to_string(call.system) +
         ", pas " + std::to_string(call.number) + ", phase " + std::string(1, call.phase);
}

/// Première différence entre deux suites, en clair ; vide si elles sont égales.
std::string difference(const Sequence& actual, const Sequence& expected) {
  const std::size_t common = (std::min)(actual.size(), expected.size());
  for (std::size_t index = 0; index < common; ++index) {
    if (actual[index] != expected[index]) {
      return "appel " + std::to_string(index) + " : obtenu " + to_text(actual[index]) + " ; attendu " +
             to_text(expected[index]);
    }
  }
  if (actual.size() != expected.size()) {
    return std::to_string(actual.size()) + " appels au lieu de " + std::to_string(expected.size());
  }
  return {};
}

/// Système qui note ses appels dans une suite commune.
class Probe final : public System {
 public:
  Probe(std::size_t index, Sequence& sequence) : index_{index}, sequence_{&sequence} {}

  void prepare(const Context& context) override { log_call(context, 'p'); }
  void resolve(const Context& context) override { log_call(context, 'r'); }
  void apply(const Context& context) override { log_call(context, 'a'); }

 private:
  void log_call(const Context& context, char phase) {
    sequence_->push_back(
        {context.now().microseconds(), index_, context.number().value, phase});
  }

  std::size_t index_;
  Sequence* sequence_;
};

/// Horloge et priorité d'un système, dans l'ordre des inscriptions.
using Setting = std::pair<int, int>;

/// Un ordonnanceur et ses témoins.
class Trial {
 public:
  explicit Trial(const std::vector<Setting>& settings) {
    for (const auto& [period, priority] : settings) {
      probes_.push_back(std::make_unique<Probe>(probes_.size(), sequence_));
      scheduler_.add({.name = "systeme " + std::to_string(probes_.size()),
                             .period = Step{period},
                             .priority = priority},
                            *probes_.back());
    }
  }

  Scheduler& scheduler() { return scheduler_; }
  [[nodiscard]] const Sequence& sequence() const { return sequence_; }

 private:
  Sequence sequence_{};
  std::vector<std::unique_ptr<Probe>> probes_{};
  Scheduler scheduler_{1};
};

/// Référence naïve : tous les instants avant `fin`, un par un ; à chacun, toutes les priorités du
/// domaine, puis tous les systèmes dans l'ordre des inscriptions.
Sequence naive_sequence(const std::vector<Setting>& settings, int end) {
  Sequence sequence;
  for (int instant = 0; instant < end; ++instant) {
    for (int priority = -2; priority <= 2; ++priority) {
      for (std::size_t index = 0; index < settings.size(); ++index) {
        const auto& [period, own_priority] = settings[index];
        if (own_priority == priority && instant % period == 0) {
          for (const char phase : {'p', 'r', 'a'}) {
            sequence.push_back({instant, index, static_cast<std::uint64_t>(instant / period), phase});
          }
        }
      }
    }
  }
  return sequence;
}

/// Zéro à six systèmes, périodes de 1 à 12, priorités de -2 à 2 : beaucoup de priorités égales.
std::vector<Setting> draw_settings() {
  const auto count =
      *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 7)).as("nombre de systèmes");
  return *rc::gen::container<std::vector<Setting>>(
              count,
              rc::gen::resize(100, rc::gen::pair(rc::gen::inRange(1, 13), rc::gen::inRange(-2, 3))))
              .as("périodes et priorités");
}

int draw_end() {
  return *rc::gen::resize(100, rc::gen::inRange(0, 81)).as("fin");
}

}  // namespace

// --- C2 : nombre d'appels -----------------------------------------------------------------------

TEST_CASE("C2 T09 - nombre d appels et numeros de la table A", "[sched][ordonnanceur][C2]") {
  struct Row {
    std::int64_t end;
    std::array<std::uint64_t, 3> calls;
  };
  constexpr std::array<std::int64_t, 3> periods{250, 10'000, 1'000'000};
  const std::vector<Row> table{
      {0, {0, 0, 0}}, {1, {1, 1, 1}}, {1'000'000, {4'000, 100, 1}}, {1'000'001, {4'001, 101, 2}}};
  for (const Row& row : table) {
    INFO("fin " << row.end);
    std::array<std::uint64_t, 3> calls{};
    int differences = 0;  // numéro, instant ou période qui n'est pas celui attendu
    std::vector<std::unique_ptr<TestSystem>> systems;
    Scheduler scheduler{1};
    for (std::size_t index = 0; index < periods.size(); ++index) {
      systems.push_back(std::make_unique<TestSystem>(
          TestSystem::Phases{.on_prepare = [&, index](const Context& context) {
            const std::uint64_t number = calls[index]++;
            const auto start = static_cast<std::int64_t>(number) * periods[index];
            const bool is_correct = context.number() == StepNumber{number} &&
                               context.now() == Instant{start} &&
                               context.period() == Step{periods[index]};
            differences += is_correct ? 0 : 1;
          }}));
      scheduler.add(
          {.name = "horloge " + std::to_string(index), .period = Step{periods[index]}},
          *systems.back());
    }
    scheduler.advance_to(Instant{row.end});
    CHECK(calls == row.calls);
    CHECK(differences == 0);
  }
}

TEST_CASE("C2 T09 - instant de l ordonnanceur pendant un avancement", "[sched][ordonnanceur][C2]") {
  for (const std::size_t thread_count : {1U, 8U}) {
    INFO(thread_count << " threads");
    std::array<int, 2> phases{};  // par système
    int differences = 0;               // phases ou lots où les deux instants diffèrent
    const Scheduler* current = nullptr;
    const auto compare = [&](std::size_t index, bool loop) {
      return [&, index, loop](const Context& context) {
        ++phases[index];
        differences += current->now() == context.now() ? 0 : 1;
        if (loop) {  // le même instant, lu par huit lots
          std::array<Instant, 8> read{};
          context.for_each_chunk(Partition{read.size(), 1}, [&](const Chunk& chunk) {
            read[chunk.number] = current->now();
          });
          differences += std::count(read.begin(), read.end(), context.now()) == 8 ? 0 : 1;
        }
      };
    };
    TestSystem fast{{compare(0, true), compare(0, false), compare(0, true)}};
    TestSystem slow{{compare(1, false), compare(1, false), compare(1, false)}};
    Scheduler scheduler{thread_count};
    current = &scheduler;
    scheduler.add({.name = "rapide", .period = Step{10}}, fast);
    scheduler.add({.name = "lent", .period = Step{15}}, slow);
    for (const std::int64_t end : {25, 47}) {  // ni l'une ni l'autre n'est le début d'un pas
      scheduler.advance_to(Instant{end});
      CHECK(scheduler.now() == Instant{end});
    }
    CHECK(phases == std::array<int, 2>{15, 12});  // instants 0, 10, 20, 30, 40 ; 0, 15, 30, 45
    CHECK(differences == 0);
  }
}

// --- C3 : ordre à instant égal ------------------------------------------------------------------

TEST_CASE("C3 T09 - ordre et phases de la table O", "[sched][ordonnanceur][C3]") {
  struct Row {
    char letter;
    int period;
    int priority;
  };
  constexpr std::array<Row, 5> table{
      {{'A', 2, 5}, {'B', 3, 1}, {'C', 2, 5}, {'D', 6, -1}, {'E', 1, 3}}};
  std::array<std::string, 7> actual{};
  std::int64_t written_by_b = -1;  // instant du dernier passage de B, écrit dans appliquer
  std::vector<std::int64_t> read_by_e;

  std::vector<std::unique_ptr<TestSystem>> systems;
  Scheduler scheduler{1};
  for (const Row& row : table) {
    const auto log_call = [&, letter = row.letter](const Context& context, char phase) {
      const std::int64_t instant = context.now().microseconds();
      actual.at(static_cast<std::size_t>(instant)) += {letter, phase};
      if (letter == 'B' && phase == 'a') {
        written_by_b = instant;
      }
      if (letter == 'E' && phase == 'p') {
        read_by_e.push_back(written_by_b);
      }
    };
    systems.push_back(std::make_unique<TestSystem>(TestSystem::Phases{
        .on_prepare = [log_call](const Context& context) { log_call(context, 'p'); },
        .on_resolve = [log_call](const Context& context) { log_call(context, 'r'); },
        .on_apply = [log_call](const Context& context) { log_call(context, 'a'); }}));
    scheduler.add({.name = std::string(1, row.letter),
                          .period = Step{row.period},
                          .priority = row.priority},
                         *systems.back());
  }
  scheduler.advance_to(Instant{7});

  constexpr std::array<const char*, 7> expected{"DBEAC", "E", "EAC", "BE", "EAC", "E", "DBEAC"};
  for (std::size_t instant = 0; instant < expected.size(); ++instant) {
    INFO("instant " << instant);
    std::string phases;  // les trois phases d'un système, puis le système suivant
    for (const char letter : std::string{expected[instant]}) {
      phases += {letter, 'p', letter, 'r', letter, 'a'};
    }
    CHECK(actual[instant] == phases);
  }
  CHECK(read_by_e == std::vector<std::int64_t>{0, 0, 0, 3, 3, 3, 6});
}

TEST_CASE("C3 T09 - quarante systemes de deux priorites", "[sched][ordonnanceur][C3]") {
  // Assez de priorités égales pour qu'un tri qui ne garde pas l'ordre des inscriptions se voie.
  std::vector<Setting> settings(40);
  int index = 0;
  for (auto& [period, priority] : settings) {
    period = 1 + index % 3;
    priority = index % 2;
    ++index;
  }
  Trial trial{settings};
  trial.scheduler().advance_to(Instant{7});
  CHECK(difference(trial.sequence(), naive_sequence(settings, 7)) == "");
}

TEST_CASE("C3 T09 - propriete - suite des appels", "[sched][ordonnanceur][C3]") {
  rc::prop("C3 même suite que la référence naïve, instant par instant", [] {
    const std::vector<Setting> settings = draw_settings();
    const int end = draw_end();
    Trial trial{settings};
    trial.scheduler().advance_to(Instant{end});
    RC_ASSERT(difference(trial.sequence(), naive_sequence(settings, end)) == "");
  });
}

// --- C4 : avancer -------------------------------------------------------------------------------

TEST_CASE("C4 T09 - pas de fin exclu puis fait et recul refuse", "[sched][ordonnanceur][C4]") {
  Trial trial{{{10, 0}}};
  Scheduler& scheduler = trial.scheduler();
  CHECK(scheduler.now() == Instant{0});
  const auto steps_done = [&] { return trial.sequence().size() / 3; };

  scheduler.advance_to(Instant{0});
  CHECK(steps_done() == 0);
  scheduler.advance_to(Instant{10});  // le pas qui commence à 10 n'est pas fait
  CHECK(steps_done() == 1);
  CHECK(scheduler.now() == Instant{10});
  scheduler.advance_to(Instant{10});  // même instant : rien
  CHECK(steps_done() == 1);
  scheduler.advance_to(Instant{11});
  CHECK(steps_done() == 2);
  scheduler.advance_to(Instant{11});
  CHECK(steps_done() == 2);

  for (const std::int64_t past : {std::int64_t{0}, std::int64_t{10}}) {
    CHECK(error_from([&] { scheduler.advance_to(Instant{past}); }) ==
          Error::InvalidArgument);
    CHECK(scheduler.now() == Instant{11});
  }
  scheduler.advance_to(Instant{21});  // on peut continuer, sans pas refait ni sauté
  CHECK(scheduler.now() == Instant{21});
  CHECK(difference(trial.sequence(), naive_sequence({{10, 0}}, 21)) == "");
}

TEST_CASE("C4 T09 - sans systeme et jusqu au dernier instant", "[sched][ordonnanceur][C4]") {
  SECTION("aucun systeme") {
    Scheduler scheduler{1};
    for (const std::int64_t end : {std::int64_t{0}, std::int64_t{12'345}, last_instant}) {
      scheduler.advance_to(Instant{end});
      CHECK(scheduler.now() == Instant{end});
    }
  }
  SECTION("periodes immenses") {
    constexpr std::int64_t half = std::int64_t{1} << 62;
    Sequence sequence;
    Probe medium{0, sequence};
    Probe large{1, sequence};
    Scheduler scheduler{1};
    scheduler.add({.name = "moyen", .period = Step{half}}, medium);
    scheduler.add({.name = "grand", .period = Step{last_instant}}, large);
    scheduler.advance_to(Instant{last_instant});
    CHECK(scheduler.now() == Instant{last_instant});
    CHECK(difference(sequence, {{0, 0, 0, 'p'},
                             {0, 0, 0, 'r'},
                             {0, 0, 0, 'a'},
                             {0, 1, 0, 'p'},
                             {0, 1, 0, 'r'},
                             {0, 1, 0, 'a'},
                             {half, 0, 1, 'p'},
                             {half, 0, 1, 'r'},
                             {half, 0, 1, 'a'}}) == "");
  }
}

TEST_CASE("C4 T09 - propriete - avancer en plusieurs fois", "[sched][ordonnanceur][C4]") {
  rc::prop("C4 coupures quelconques : même suite qu'en une fois, et instant atteint rendu", [] {
    const std::vector<Setting> settings = draw_settings();
    const int end = draw_end();
    const auto count =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 9)).as("nombre de coupures");
    std::vector<int> cuts = *rc::gen::container<std::vector<int>>(
                                     count, rc::gen::resize(100, rc::gen::inRange(0, end + 1)))
                                     .as("coupures");
    std::sort(cuts.begin(), cuts.end());
    cuts.push_back(end);

    Trial in_one_go{settings};
    in_one_go.scheduler().advance_to(Instant{end});
    Trial in_several{settings};
    for (const int cut : cuts) {
      in_several.scheduler().advance_to(Instant{cut});
      RC_ASSERT(in_several.scheduler().now().microseconds() == cut);
    }
    RC_ASSERT(difference(in_several.sequence(), in_one_go.sequence()) == "");
  });
}

// --- C5 : inscriptions --------------------------------------------------------------------------

namespace {

/// Trois systèmes inscrits, puis un quatrième. Chaque système écrit sa lettre dans le journal : z,
/// y, w pour les trois premiers, x pour le nouveau, ! pour celui d'une inscription refusée. Les
/// noms d'animaux ne risquent pas de se trouver par hasard dans un message d'erreur.
class Herd {
 public:
  Herd() {
    scheduler_.add(
        {.name = "zebre", .period = Step{10}, .usages = {Usage::InitialPlacement, Usage::Movement}},
        zebra_);
    scheduler_.add({.name = "yack", .period = Step{10}, .usages = {Usage::NeuralNoise}},
                          yak_);
    scheduler_.add({.name = "wapiti", .period = Step{10}}, wapiti_);
  }

  /// Ce que lève cette inscription, sur un système qui ne doit jamais tourner ou, si
  /// `deja_inscrit`, sur l'objet du premier inscrit.
  Error reject(const Registration& registration, bool already_registered, std::string& message) {
    TestSystem& system = already_registered ? zebra_ : rejected_;
    return error_from([&] { scheduler_.add(registration, system); }, &message);
  }

  /// Inscrit le nouveau système, puis fait le pas 0 de tous ; rend le journal.
  std::string accept(const Registration& registration) {
    scheduler_.add(registration, xerus_);
    scheduler_.advance_to(Instant{1});
    return journal_;
  }

 private:
  TestSystem::Phases write_letter(char letter) {
    return {.on_apply = [this, letter](const Context&) { journal_ += letter; }};
  }

  std::string journal_{};
  TestSystem zebra_{write_letter('z')};
  TestSystem yak_{write_letter('y')};
  TestSystem wapiti_{write_letter('w')};
  TestSystem xerus_{write_letter('x')};
  TestSystem rejected_{write_letter('!')};
  Scheduler scheduler_{1};
};

}  // namespace

TEST_CASE("C5 T09 - inscription refusee puis corrigee", "[sched][ordonnanceur][C5]") {
  struct Rejection {
    const char* test_case;
    Registration rejected;
    Registration corrected;
    std::vector<std::string> cited_names;
    bool object_already_registered{};
  };
  const Step ten{10};
  const std::vector<Rejection> table{
      {"nom vide", {.name = "", .period = ten}, {.name = "xerus", .period = ten}, {}},
      {"nom du premier inscrit",
       {.name = "zebre", .period = ten},
       {.name = "xerus", .period = ten},
       {}},
      {"periode fine qui ne divise pas la periode",
       {.name = "xerus", .period = ten, .fine_period = Step{3}},
       {.name = "xerus", .period = ten, .fine_period = Step{5}},
       {}},
      {"periode fine plus longue que la periode",
       {.name = "xerus", .period = ten, .fine_period = Step{20}},
       {.name = "xerus", .period = Step{20}, .fine_period = ten},
       {}},
      // L'usage libre, donné avant l'usage en conflit, doit le rester après le refus.
      {"usage du premier inscrit",
       {.name = "xerus", .period = ten, .usages = {Usage::Climate, Usage::Movement}},
       {.name = "xerus", .period = ten, .usages = {Usage::Climate, Usage::Test}},
       {"zebre", "xerus"}},
      {"usage deux fois dans l inscription",
       {.name = "xerus", .period = ten, .usages = {Usage::Climate, Usage::Test, Usage::Climate}},
       {.name = "xerus", .period = ten, .usages = {Usage::Climate, Usage::Test}},
       {}},
      // Accepté, le zèbre tournerait deux fois par pas.
      {"objet du premier inscrit sous un autre nom",
       {.name = "xerus", .period = ten},
       {.name = "xerus", .period = ten},
       {},
       true},
  };
  for (const Rejection& rejection : table) {
    INFO(rejection.test_case);
    Herd herd;
    std::string message;
    CHECK(herd.reject(rejection.rejected, rejection.object_already_registered, message) ==
          Error::InvalidArgument);
    INFO("message : " << message);
    for (const std::string& name : rejection.cited_names) {
      CHECK(message.find(name) != std::string::npos);
    }
    CHECK(herd.accept(rejection.corrected) == "zywx");
  }
}

TEST_CASE("C5 T09 - inscription refusee une fois le temps avance", "[sched][ordonnanceur][C5]") {
  Sequence sequence;
  Probe first{0, sequence};
  Probe second{1, sequence};
  Scheduler scheduler{1};
  scheduler.add({.name = "premier", .period = Step{10}}, first);
  scheduler.advance_to(Instant{1});
  const auto register_system = [&](const Registration& registration, System& system) {
    return error_from([&] { scheduler.add(registration, system); });
  };
  CHECK(register_system({.name = "second", .period = Step{10}}, second) == Error::Logic);
  // Inscription fautive en plus : le moment l'emporte sur les arguments.
  CHECK(register_system({.name = "", .period = Step{10}}, second) == Error::Logic);
  CHECK(register_system({.name = "premier", .period = Step{10}}, second) == Error::Logic);
  CHECK(register_system({.name = "second", .period = Step{10}, .fine_period = Step{3}}, second) ==
        Error::Logic);
  CHECK(register_system({.name = "second", .period = Step{10}}, first) == Error::Logic);
  scheduler.advance_to(Instant{11});
  CHECK(difference(sequence, naive_sequence({{10, 0}}, 11)) == "");
}

TEST_CASE("C5 T09 - inscriptions acceptees", "[sched][ordonnanceur][C5]") {
  class EmptySystem final : public System {};  // aucune phase redéfinie

  std::string journal;
  const auto write_letter = [&](char letter) {
    return TestSystem::Phases{.on_prepare = [&, letter](const Context& context) {
      journal += letter;
      journal += std::to_string(context.substep_count());
    }};
  };
  TestSystem a{write_letter('a')};
  TestSystem b{write_letter('b')};
  TestSystem c{write_letter('c')};
  TestSystem d{write_letter('d')};
  EmptySystem empty;
  Scheduler scheduler{1};
  // Priorités extrêmes : leur différence ne tient pas dans un int.
  scheduler.add(
      {.name = "a", .period = Step{10}, .priority = (std::numeric_limits<int>::max)()}, a);
  scheduler.add({.name = "b", .period = Step{10}, .priority = -1, .fine_period = Step{10}},
                       b);
  scheduler.advance_to(Instant{0});  // le temps n'a pas encore avancé
  scheduler.add(
      {.name = "c", .period = Step{10}, .priority = (std::numeric_limits<int>::min)()}, c);
  scheduler.add({.name = "vide", .period = Step{1}}, empty);
  scheduler.add({.name = "d", .period = Step{10}}, d);
  scheduler.advance_to(Instant{1});
  CHECK(journal == "c1b1d1a1");
}

TEST_CASE("C5 T09 - nombre de threads refuse", "[sched][ordonnanceur][C5]") {
  for (const std::size_t count : {std::size_t{0}, std::size_t{257}}) {
    INFO(count << " threads");
    CHECK(error_from([&] { const Scheduler scheduler{count}; }) == Error::InvalidArgument);
  }
}

// Passe dès la porte.
TEST_CASE("C5 T09 - nombre de threads accepte", "[sched][ordonnanceur][C5]") {
  STATIC_REQUIRE(Scheduler::max_thread_count == 256);
  for (const std::size_t count : {std::size_t{1}, std::size_t{256}}) {
    INFO(count << " threads");
    CHECK(error_from([&] { const Scheduler scheduler{count}; }) == Error::None);
  }
}
