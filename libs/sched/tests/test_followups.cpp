// SPDX-License-Identifier: MIT
// Reports de la revue de T0.9 (tranche T0.10, C12 à C15) : erreurs entre ouvriers (R4), petites
// boucles (R5 et R6), ordonnanceur en erreur au pas 0 et usages en conflit (R7), action donnée par
// le nom d'une fonction (R11). Ces tests passent dès la porte : ils protègent les retouches
// futures.

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <string>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/time.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/scheduler.hpp"
#include "alife/sched/system.hpp"
#include "sched_helpers.hpp"

namespace {

using namespace alife::sched::tests;
using alife::sched::Chunk;
using alife::sched::Context;
using alife::sched::Partition;
using alife::sched::Scheduler;

}  // namespace

// --- C12 : erreurs entre ouvriers ---------------------------------------------------------------

TEST_CASE("C12 T10 - plus petit numero parmi les ouvriers", "[sched][followups][C12]") {
  // Un lot par thread, finis dans l'ordre inverse. Le lot de l'appelant ne lève rien : sa propre
  // erreur, presque toujours celle du lot 0, cacherait une erreur mal choisie entre les ouvriers.
  for (const std::size_t n : {8U, 16U}) {
    for (int pass = 0; pass < 20; ++pass) {
      INFO(n << " threads, passage " << pass);
      Deadline deadline;
      std::atomic<std::size_t> arrived{0};
      // Le lot k attend le signal k + 1 : la fin du lot suivant ou, pour le dernier, l'arrivée de
      // tous. Chacun attend donc que tous soient arrivés, puis que le suivant ait fini.
      std::vector<Signal> signals(n + 1);
      std::size_t caller_chunk = n;
      const std::string message = test_error_message([&] {
        run_in_phase(n, [&](const Context& context) {
          const std::thread::id caller = std::this_thread::get_id();
          context.for_each_chunk(Partition{n, 1}, [&](const Chunk& chunk) {
            if (++arrived == n) {
              signals[n].raise();
            }
            deadline.wait_for_signal(signals[chunk.number + 1]);
            signals[chunk.number].raise();
            if (std::this_thread::get_id() == caller) {
              caller_chunk = chunk.number;
              return;
            }
            throw TestError{"lot " + std::to_string(chunk.number)};
          });
        });
      });
      REQUIRE_FALSE(deadline.expired());
      REQUIRE(caller_chunk < n);
      CHECK(message == (caller_chunk == 0 ? "lot 1" : "lot 0"));
    }
  }
}

// --- C13 : petites boucles ----------------------------------------------------------------------

TEST_CASE("C13 T10 - moins de lots que de threads", "[sched][followups][C13]") {
  struct TestCase {
    std::size_t thread_count;
    std::size_t chunks;
  };
  constexpr std::array<TestCase, 5> table{{{3, 2}, {8, 2}, {8, 3}, {8, 7}, {16, 9}}};
  for (const TestCase& test_case : table) {
    INFO(test_case.chunks << " lots, " << test_case.thread_count << " threads");
    int passed_counts = 0;
    run_in_phase(test_case.thread_count, [&](const Context& context) {
      while (passed_counts < 3 && all_together(context, test_case.chunks)) {
        ++passed_counts;
      }
    });
    CHECK(passed_counts == 3);
  }
}

TEST_CASE("C13 T10 - boucle d un seul lot", "[sched][followups][C13]") {
  constexpr std::size_t inner_chunks = 16;
  for (const std::size_t thread_count : thread_counts) {
    INFO(thread_count << " threads");
    std::atomic<std::size_t> done{0};
    std::atomic<std::size_t> elsewhere{0};  // dans un autre thread que l'unique lot externe
    bool error_caught = false;
    bool together_afterwards = false;
    run_in_phase(thread_count, [&](const Context& context) {
      context.for_each_chunk(Partition{1, 1}, [&](const Chunk&) {
        const std::thread::id here = std::this_thread::get_id();
        context.for_each_chunk(Partition{inner_chunks, 1}, [&](const Chunk&) {
          ++done;
          elsewhere += std::this_thread::get_id() == here ? 0U : 1U;
          // Assez long pour qu'un ouvrier appelé à tort ait le temps de prendre un lot.
          std::this_thread::sleep_for(std::chrono::milliseconds{1});
        });
      });
      error_caught = all_together(context, 1, true);
      together_afterwards = all_together(context, thread_count);
    });
    CHECK(done == inner_chunks);
    CHECK(elsewhere == 0);
    CHECK(error_caught);
    CHECK(together_afterwards);
  }
}

// --- C14 : ordonnanceur -------------------------------------------------------------------------

TEST_CASE("C14 T10 - erreur au pas zero", "[sched][followups][C14]") {
  // À l'instant 0, seul l'arrêt peut faire refuser une inscription : le temps n'a pas avancé.
  const TestSystem::Phase throw_error = [](const Context&) { throw TestError{"pas 0"}; };
  const std::array<TestSystem::Phases, 3> error_list{
      {{.on_prepare = throw_error}, {.on_resolve = throw_error}, {.on_apply = throw_error}}};
  for (std::size_t phase = 0; phase < error_list.size(); ++phase) {
    INFO("phase " << phase);
    TestSystem faulty{error_list[phase]};
    TestSystem late{TestSystem::Phases{}};
    Scheduler scheduler{2};
    scheduler.add({.name = "fautif", .period = Step{10}}, faulty);
    CHECK(test_error_message([&] { scheduler.advance_to(Instant{100}); }) == "pas 0");
    CHECK(scheduler.now() == Instant{0});
    CHECK(error_from([&] { scheduler.add({.name = "tard", .period = Step{10}}, late); }) ==
          Error::Logic);
  }
}

TEST_CASE("C14 T10 - usage en conflit avec chacun des inscrits", "[sched][followups][C14]") {
  struct Registered {
    const char* name;
    Usage usage;
    TestSystem* system;
  };
  std::string journal;
  const auto write_letter = [&](char letter) {
    return TestSystem::Phases{.on_prepare = [&, letter](const Context&) { journal += letter; }};
  };
  TestSystem zebra{write_letter('z')};
  TestSystem yak{write_letter('y')};
  TestSystem wapiti{write_letter('w')};
  TestSystem fresh{write_letter('x')};
  const std::array<Registered, 3> registered_systems{{{"zebre", Usage::InitialPlacement, &zebra},
                                                      {"yack", Usage::Movement, &yak},
                                                      {"wapiti", Usage::NeuralNoise, &wapiti}}};
  Scheduler scheduler{1};
  for (const Registered& registered_system : registered_systems) {
    scheduler.add(
        {.name = registered_system.name, .period = Step{10}, .usages = {registered_system.usage}},
        *registered_system.system);
  }
  for (const Registered& registered_system : registered_systems) {
    INFO("usage de " << registered_system.name);
    std::string message;
    CHECK(error_from(
              [&] {
                scheduler.add({.name = "xerus",
                               .period = Step{10},
                               .usages = {Usage::Climate, registered_system.usage}},
                              fresh);
              },
              &message) == Error::InvalidArgument);
    CHECK(message.find(registered_system.name) != std::string::npos);
  }
  scheduler.add({.name = "xerus", .period = Step{10}, .usages = {Usage::Climate}}, fresh);
  scheduler.advance_to(Instant{1});
  CHECK(journal == "zywx");
}

// --- C15 : action donnée par le nom d'une fonction ----------------------------------------------

namespace {

/// Une fonction ordinaire n'a où ranger un résultat que dans une variable globale. Elle lève donc
/// une erreur, qui dit quel lot elle a reçu.
void reject_from_chunk_five(const Chunk& chunk) {
  if (chunk.number >= 5) {
    throw TestError{"lot " + std::to_string(chunk.number) + ", debut " +
                    std::to_string(chunk.start)};
  }
}

double start_squared(const Chunk& chunk) {
  return static_cast<double>(chunk.start * chunk.start);
}

}  // namespace

TEST_CASE("C15 T10 - action donnee par le nom d une fonction", "[sched][followups][C15]") {
  const Partition chunks{16, 2};  // débuts 0, 2, 4… 14
  std::array<std::string, 2> messages{};
  double sum = 0.0;
  run_in_phase(2, [&](const Context& context) {
    messages[0] =
        test_error_message([&] { context.for_each_chunk(chunks, reject_from_chunk_five); });
    messages[1] =
        test_error_message([&] { context.for_each_chunk(chunks, &reject_from_chunk_five); });
    sum = context.sum_chunks(chunks, 0.0, start_squared);
  });
  CHECK(messages[0] == "lot 5, debut 10");
  CHECK(messages[1] == "lot 5, debut 10");
  CHECK(sum == 560.0);  // 0 + 4 + 16 + 36 + 64 + 100 + 144 + 196
}
