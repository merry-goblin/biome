// SPDX-License-Identifier: MIT
// Boucles par lots (tranche T0.9) : chaque lot une fois (C6), parallélisme réel (C7), boucle lancée
// depuis un lot (C13). Chaque boucle tourne dans une phase d'un système ; les lots rangent leurs
// résultats, vérifiés ensuite par le test.

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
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

// --- C6 : chaque lot une fois -------------------------------------------------------------------

TEST_CASE("C6 T09 - chaque lot une fois et tout fini au retour", "[sched][boucles][C6]") {
  struct Tally {
    std::size_t loops{};
    std::size_t expected_chunks{};
    std::size_t chunks_done{};      ///< au retour de la boucle
    std::size_t matching_chunks{};  ///< reçus une seule fois, avec les bornes de Decoupage
    std::size_t
        outside_caller{};  ///< phases, et lots s'il n'y a qu'un thread, dans un autre thread
  };
  for (const std::size_t thread_count : thread_counts) {
    INFO(thread_count << " threads");
    const std::thread::id caller = std::this_thread::get_id();
    Tally tally;

    const auto run_one_loop = [&](const Context& context, const Partition& partition) {
      const std::size_t count = partition.chunk_count();
      std::vector<std::atomic<int>> received_counts(count);
      std::atomic<std::size_t> done{0};
      std::atomic<std::size_t> elsewhere{0};
      context.for_each_chunk(partition, [&](const Chunk& chunk) {
        elsewhere += std::this_thread::get_id() == caller ? 0U : 1U;
        if (chunk.number < count && chunk == partition.chunk(chunk.number)) {
          ++received_counts[chunk.number];
        }
        if (chunk.number + 16 >= count) {
          std::this_thread::yield();  // derniers lots retardés : un retour trop tôt se verrait
        }
        ++done;
      });
      tally.chunks_done += done;
      ++tally.loops;
      tally.expected_chunks += count;
      tally.matching_chunks +=
          static_cast<std::size_t>(std::count_if(received_counts.begin(), received_counts.end(),
                                                 [](const auto& repeat) { return repeat == 1; }));
      tally.outside_caller += thread_count == 1 ? elsewhere.load() : 0U;
    };
    const auto run_all_loops = [&](const Context& context) {
      tally.outside_caller += std::this_thread::get_id() == caller ? 0U : 1U;
      for (const std::size_t elements : {0U, 1U, 7U, 8U, 9U, 1000U}) {
        for (const std::size_t size : {1U, 8U, 5000U}) {
          run_one_loop(context, Partition{elements, size});
        }
      }
    };
    TestSystem system{{.on_prepare = run_all_loops,
                       .on_resolve =
                           [&](const Context&) {
                             tally.outside_caller += std::this_thread::get_id() == caller ? 0U : 1U;
                           },
                       .on_apply = run_all_loops}};
    Scheduler scheduler{thread_count};
    scheduler.add({.name = "essai", .period = Step{1}}, system);
    scheduler.advance_to(Instant{1});

    CHECK(tally.loops == 36);
    // Par phase : 1 025 lots d'un élément, 130 lots de huit, 5 lots de cinq mille.
    CHECK(tally.expected_chunks == 2U * (1025U + 130U + 5U));
    CHECK(tally.chunks_done == tally.expected_chunks);
    CHECK(tally.matching_chunks == tally.expected_chunks);
    CHECK(tally.outside_caller == 0);
  }
}

// --- C7 : parallélisme réel ---------------------------------------------------------------------

TEST_CASE("C7 T09 - autant de lots en cours que de threads", "[sched][boucles][C7]") {
  for (const std::size_t n : {2U, 8U, 16U}) {
    INFO(n << " threads");
    int passed_counts = 0;
    run_in_phase(n, [&](const Context& context) {
      // Trois boucles, une boucle en erreur, une dernière. La première qui échoue arrête l'essai.
      for (const bool error : {false, false, false, true, false}) {
        if (!all_together(context, n, error)) {
          return;
        }
        ++passed_counts;
      }
    });
    REQUIRE(passed_counts == 5);
  }
}

TEST_CASE("C7 T09 - jamais plus de lots en cours que de threads", "[sched][boucles][C7]") {
  for (const std::size_t n : thread_counts) {
    INFO(n << " threads");
    std::atomic<std::size_t> arrived{0};
    std::atomic<std::size_t> running{0};
    std::atomic<std::size_t> maximum{0};
    run_in_phase(n, [&](const Context& context) {
      context.for_each_chunk(Partition{4 * n, 1}, [&](const Chunk&) {
        const std::size_t here = ++running;
        std::size_t seen = maximum;
        while (seen < here && !maximum.compare_exchange_weak(seen, here)) {
        }
        // Les lots durent, surtout les premiers : un thread de trop a le temps d'en commencer un.
        const int duration = ++arrived <= n ? 100 : 20;
        for (int round = 0; round < duration; ++round) {
          std::this_thread::yield();
        }
        --running;
      });
    });
    CHECK(arrived == 4 * n);
    CHECK(maximum <= n);
  }
}

// --- C13 : boucle dans un lot -------------------------------------------------------------------

namespace {

constexpr std::size_t outer_chunks = 32;
constexpr std::size_t inner_chunks = 8;

/// Nombre sans structure particulière, d'ordre de grandeur variable, propre à un élément interne.
double inner_number(std::size_t outer, std::size_t element) {
  const auto a = static_cast<double>(outer + 1);
  const auto b = static_cast<double>(element + 1);
  return a / (b * b * b);
}

double inner_partial(std::size_t outer, const Chunk& chunk) {
  double partial = 0.0;
  for (std::size_t element = chunk.start; element < chunk.end; ++element) {
    partial += inner_number(outer, element);
  }
  return partial;
}

/// Formule du contrat de sommer, pour 100 éléments par lots de 7 et un départ de 0,1.
double expected_inner_sum(std::size_t outer) {
  double sum = 0.1;
  for (std::size_t start = 0; start < 100; start += 7) {
    sum = sum + inner_partial(outer, Chunk{0, start, (std::min)(start + 7, std::size_t{100})});
  }
  return sum;
}

}  // namespace

TEST_CASE("C13 T09 - boucles lancees depuis un lot", "[sched][boucles][C13]") {
  struct Snapshot {
    double first_sum{};
    double last_sum{};
    std::size_t correct_slots{};
    std::size_t elsewhere{};  ///< lots internes exécutés dans un autre thread que le lot externe
  };
  for (const std::size_t thread_count : thread_counts) {
    INFO(thread_count << " threads");
    std::array<Snapshot, outer_chunks> snapshots{};
    run_in_phase(thread_count, [&](const Context& context) {
      context.for_each_chunk(Partition{outer_chunks, 1}, [&](const Chunk& outer) {
        const std::thread::id here = std::this_thread::get_id();
        Snapshot snapshot;
        const auto sum_chunks = [&] {
          return context.sum_chunks(Partition{100, 7}, 0.1, [&](const Chunk& impl) {
            snapshot.elsewhere += std::this_thread::get_id() == here ? 0U : 1U;
            return inner_partial(outer.number, impl);
          });
        };
        snapshot.first_sum = sum_chunks();
        // Chaque lot interne lance lui-même une boucle : le troisième niveau suit la même règle.
        std::array<std::size_t, 9> slots{};
        context.for_each_chunk(Partition{slots.size(), 2}, [&](const Chunk& impl) {
          snapshot.elsewhere += std::this_thread::get_id() == here ? 0U : 1U;
          for (std::size_t index = impl.start; index < impl.end; ++index) {
            slots[index] =
                context.sum_chunks(Partition{index, 3}, outer.number,
                                   [](const Chunk& chunk) { return chunk.end - chunk.start; });
          }
        });
        for (std::size_t index = 0; index < slots.size(); ++index) {
          snapshot.correct_slots += slots[index] == outer.number + index ? 1U : 0U;
        }
        snapshot.last_sum = sum_chunks();
        snapshots[outer.number] = snapshot;
      });
    });
    std::size_t correct_sums = 0;
    std::size_t correct_slots = 0;
    std::size_t elsewhere = 0;
    for (std::size_t number = 0; number < outer_chunks; ++number) {
      const double expected = expected_inner_sum(number);
      correct_sums += snapshots[number].first_sum == expected ? 1U : 0U;
      correct_sums += snapshots[number].last_sum == expected ? 1U : 0U;
      correct_slots += snapshots[number].correct_slots;
      elsewhere += snapshots[number].elsewhere;
    }
    CHECK(correct_sums == 2 * outer_chunks);
    CHECK(correct_slots == 9 * outer_chunks);
    CHECK(elsewhere == 0);
  }
}

TEST_CASE("C13 T09 - erreurs dans des boucles lancees depuis un lot", "[sched][boucles][C13]") {
  for (const std::size_t thread_count : thread_counts) {
    INFO(thread_count << " threads");
    std::array<std::atomic<int>, outer_chunks> inner_done{};
    std::array<std::atomic<int>, outer_chunks> completed{};  // lots externes allés jusqu'au bout
    const std::string message = test_error_message([&] {
      run_in_phase(thread_count, [&](const Context& context) {
        context.for_each_chunk(Partition{outer_chunks, 1}, [&](const Chunk& outer) {
          const std::size_t number = outer.number;
          const bool fails = number == 5 || number == 6 || number == 20;
          context.for_each_chunk(Partition{inner_chunks, 1}, [&](const Chunk& impl) {
            ++inner_done[number];
            if (fails && impl.number >= 3) {
              throw TestError{"lot " + std::to_string(number) + ", lot interne " +
                              std::to_string(impl.number)};
            }
          });
          ++completed[number];
        });
      });
    });
    CHECK(message == "lot 5, lot interne 3");
    CHECK(std::all_of(inner_done.begin(), inner_done.end(),
                      [](const auto& done) { return done == static_cast<int>(inner_chunks); }));
    CHECK(std::count_if(completed.begin(), completed.end(),
                        [](const auto& repeat) { return repeat == 1; }) == 29);
  }
}
