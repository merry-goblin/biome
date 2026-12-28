// SPDX-License-Identifier: MIT
// Erreurs (tranche T0.9) : dans les lots et dans les phases (C12), appels interdits depuis un
// système (C14). Types attendus : table E de la fiche de tranche, section 1.

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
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

constexpr std::size_t chunk_count = 64;

/// Ce que lèvent les lots 10, 11 et 63 : trois types différents, dont un qui ne dérive pas de
/// std::exception.
void fail_if_faulty(std::size_t number) {
  if (number == 10) {
    throw TestError{"lot 10"};
  }
  if (number == 11) {
    throw std::logic_error{"lot 11"};
  }
  if (number == 63) {
    throw 63;
  }
}

/// Trois systèmes : l'un tourne sans erreur, plus souvent ; le deuxième échoue à son pas 2, à
/// l'instant 20 ; le troisième passe après lui.
class FaultySimulation {
 public:
  /// `phase` : 0 preparer, 1 resoudre, 2 appliquer. `erreur` : ce que cette phase fait au pas 2.
  FaultySimulation(std::size_t thread_count, int phase, TestSystem::Phase error)
      : phase_{phase}, error_{std::move(error)}, scheduler_{thread_count} {
    scheduler_.add({.name = "avant", .period = Step{5}, .priority = -1}, before_);
    scheduler_.add({.name = "apres", .period = Step{10}, .priority = 1}, after_);
    scheduler_.add({.name = "fautif", .period = Step{10}}, faulty_);
  }

  void advance(std::int64_t end) { scheduler_.advance_to(Instant{end}); }

  /// Vérifie, dans le thread du test, l'arrêt définitif à l'instant 20.
  void check_stopped() {
    CHECK(steps_before_ == 5);                      // instants 0, 5, 10, 15 et 20
    CHECK(steps_after_ == 2);                       // instants 0 et 10
    CHECK(phases_ == 2 * 3 + 1 + phase_);           // rien après la phase en erreur
    CHECK(scheduler_.now() == Instant{20});         // et non 1000
    for (const std::int64_t end : {0, 20, 1000}) {  // quel que soit T
      CHECK(error_from([&] { advance(end); }) == Error::Logic);
    }
    CHECK(error_from([&] { scheduler_.add({.name = "tard", .period = Step{1}}, late_); }) ==
          Error::Logic);
    CHECK(scheduler_.now() == Instant{20});
    // Aucun de ces appels refusés n'a fait tourner une phase.
    CHECK(steps_before_ + steps_after_ == 7);
    CHECK(phases_ == 2 * 3 + 1 + phase_);
  }

 private:
  TestSystem::Phase faulty_phase(int phase) {
    return [this, phase](const Context& context) {
      ++phases_;
      if (context.number().value == 2 && phase == phase_) {
        error_(context);
      }
    };
  }

  int phase_;
  TestSystem::Phase error_;
  int steps_before_{};
  int steps_after_{};
  int phases_{};
  TestSystem before_{{.on_prepare = [this](const Context&) { ++steps_before_; }}};
  TestSystem after_{{.on_prepare = [this](const Context&) { ++steps_after_; }}};
  TestSystem late_{TestSystem::Phases{}};
  TestSystem faulty_{{faulty_phase(0), faulty_phase(1), faulty_phase(2)}};
  Scheduler scheduler_;
};

}  // namespace

// --- C12 : erreurs ------------------------------------------------------------------------------

TEST_CASE("C12 T09 - trois lots en erreur sur soixante quatre", "[sched][erreurs][C12]") {
  for (const std::size_t thread_count : thread_counts) {
    for (int pass = 0; pass < 50; ++pass) {
      INFO(thread_count << " threads, passage " << pass);
      std::array<std::atomic<int>, chunk_count> done{};
      const auto faulty_chunk = [&](const Chunk& chunk) {
        ++done[chunk.number];
        fail_if_faulty(chunk.number);
      };
      // Tour à tour dans preparer et dans appliquer, avec l'une et l'autre des deux boucles.
      const int phase = pass % 2 == 0 ? 0 : 2;
      const bool sum = pass % 4 >= 2;
      FaultySimulation simulation{
          thread_count, phase, [&](const Context& context) {
            const Partition chunks{chunk_count, 1};
            if (sum) {
              static_cast<void>(context.sum_chunks(chunks, 0, [&](const Chunk& chunk) {
                faulty_chunk(chunk);
                return 1;
              }));
            } else {
              context.for_each_chunk(chunks, faulty_chunk);
            }
          }};
      REQUIRE(test_error_message([&] { simulation.advance(1000); }) == "lot 10");
      CHECK(std::all_of(done.begin(), done.end(), [](const auto& repeat) { return repeat == 1; }));
      simulation.check_stopped();
    }
  }
}

TEST_CASE("C12 T09 - plus petit numero et non premiere erreur", "[sched][erreurs][C12]") {
  // Autant de lots que de threads, tous en erreur, dans l'ordre inverse : chacun attend que le
  // suivant soit sur le point d'échouer.
  for (const std::size_t n : {2U, 8U, 16U}) {
    INFO(n << " threads");
    Deadline deadline;
    std::vector<std::atomic<bool>> visited(n + 1);
    visited[n] = true;
    const std::string message = test_error_message([&] {
      run_in_phase(n, [&](const Context& context) {
        context.for_each_chunk(Partition{n, 1}, [&](const Chunk& chunk) {
          deadline.wait_for([&] { return visited[chunk.number + 1].load(); });
          visited[chunk.number] = true;
          throw TestError{"lot " + std::to_string(chunk.number)};
        });
      });
    });
    REQUIRE_FALSE(deadline.expired());
    CHECK(message == "lot 0");
  }
}

TEST_CASE("C12 T09 - erreur hors d une boucle", "[sched][erreurs][C12]") {
  for (const std::size_t thread_count : {1U, 8U}) {
    for (const int phase : {0, 1, 2}) {
      INFO(thread_count << " threads, phase " << phase);
      FaultySimulation simulation{thread_count, phase,
                                  [](const Context&) { throw TestError{"hors d'une boucle"}; }};
      REQUIRE(test_error_message([&] { simulation.advance(1000); }) == "hors d'une boucle");
      simulation.check_stopped();
    }
  }
}

TEST_CASE("C12 T09 - erreur attrapee par le systeme", "[sched][erreurs][C12]") {
  for (const std::size_t thread_count : thread_counts) {
    INFO(thread_count << " threads");
    std::string messages;
    int correct_sums = 0;
    int resolve = 0;
    TestSystem system{{.on_prepare =
                           [&](const Context& context) {
                             messages += test_error_message([&] {
                               context.for_each_chunk(
                                   Partition{chunk_count, 1},
                                   [](const Chunk& chunk) { fail_if_faulty(chunk.number); });
                             });
                             messages += ' ';
                           },
                       .on_resolve = [&](const Context&) { ++resolve; },
                       .on_apply =
                           [&](const Context& context) {
                             const auto sum = context.sum_chunks(
                                 Partition{chunk_count, 1}, std::uint64_t{0},
                                 [](const Chunk& chunk) { return std::uint64_t{chunk.number}; });
                             correct_sums += sum == 2016U ? 1 : 0;  // 0 + 1 + … + 63
                           }}};
    Scheduler scheduler{thread_count};
    scheduler.add({.name = "prudent", .period = Step{10}}, system);
    scheduler.advance_to(Instant{25});
    scheduler.advance_to(Instant{35});
    CHECK(messages == "lot 10 lot 10 lot 10 lot 10 ");
    CHECK(resolve == 4);
    CHECK(correct_sums == 4);
    CHECK(scheduler.now() == Instant{35});
  }
}

// --- C14 : appels interdits ---------------------------------------------------------------------

TEST_CASE("C14 T09 - appels interdits depuis un systeme", "[sched][erreurs][C14]") {
  constexpr std::size_t tried_chunks = 8;
  for (const std::size_t thread_count : {1U, 8U}) {
    INFO(thread_count << " threads");
    std::vector<Error> from_phases;
    std::vector<Error> loops_in_resolve;
    std::array<Error, tried_chunks> add_in_chunk{};
    std::array<Error, tried_chunks> advance_in_chunk{};
    std::atomic<int> resolve_chunks{0};
    int phases = 0;
    std::vector<std::uint64_t> step;

    TestSystem never_registered{{.on_prepare = [&](const Context&) { phases += 1000; }}};
    Scheduler* current = nullptr;
    const auto add = [&] {
      return error_from(
          [&] { current->add({.name = "jamais", .period = Step{1}}, never_registered); });
    };
    const auto advance = [&] { return error_from([&] { current->advance_to(Instant{1000}); }); };
    // Au pas 0, maintenant() vaut 0 : le refus d'ajouter vient donc bien de l'avancement. Le nombre
    // de phases arrête la récursion d'un ordonnanceur qui accepterait d'avancer. Au pas 1,
    // l'instant visé est passé.
    const auto try_calls = [&](const Context& context) {
      if (context.number().value == 0 && ++phases <= 3) {
        from_phases.push_back(add());
        from_phases.push_back(advance());
        // Inscription fautive en plus : le moment l'emporte sur les arguments.
        from_phases.push_back(
            error_from([&] { current->add({.name = "", .period = Step{1}}, never_registered); }));
      }
      if (context.number().value == 1) {
        from_phases.push_back(error_from([&] { current->advance_to(Instant{5}); }));
      }
    };
    TestSystem system{
        {.on_prepare = try_calls,
         .on_resolve =
             [&](const Context& context) {
               try_calls(context);
               for (const std::size_t elements : {0U, 8U}) {
                 const Partition chunks{elements, 1};
                 loops_in_resolve.push_back(error_from([&] {
                   context.for_each_chunk(chunks, [&](const Chunk&) { ++resolve_chunks; });
                 }));
                 loops_in_resolve.push_back(error_from([&] {
                   static_cast<void>(context.sum_chunks(chunks, 0, [&](const Chunk&) {
                     ++resolve_chunks;
                     return 1;
                   }));
                 }));
               }
             },
         .on_apply =
             [&](const Context& context) {
               try_calls(context);
               step.push_back(context.number().value);
               if (context.number().value == 0 && step.size() == 1) {
                 context.for_each_chunk(Partition{tried_chunks, 1}, [&](const Chunk& chunk) {
                   add_in_chunk[chunk.number] = add();
                   advance_in_chunk[chunk.number] = advance();
                 });
               }
             }}};
    Scheduler scheduler{thread_count};
    current = &scheduler;
    scheduler.add({.name = "curieux", .period = Step{10}}, system);
    scheduler.advance_to(Instant{11});

    // Le système a attrapé tous ces refus : la simulation continue, sans pas refait ni perdu.
    CHECK(from_phases == std::vector<Error>(12, Error::Logic));
    CHECK(loops_in_resolve == std::vector<Error>(8, Error::Logic));
    CHECK(resolve_chunks == 0);
    const auto is_rejected = [](Error error) { return error == Error::Logic; };
    CHECK(std::all_of(add_in_chunk.begin(), add_in_chunk.end(), is_rejected));
    CHECK(std::all_of(advance_in_chunk.begin(), advance_in_chunk.end(), is_rejected));
    CHECK(step == std::vector<std::uint64_t>{0, 1});
    CHECK(phases == 3);
    CHECK(scheduler.now() == Instant{11});
    scheduler.advance_to(Instant{21});
    CHECK(step == std::vector<std::uint64_t>{0, 1, 2});
  }
}
