// SPDX-License-Identifier: MIT
// Requêtes simultanées (tranche T0.8, C16) : quatre threads interrogent le même index. À lancer
// aussi avec le preset tsan : ThreadSanitizer signale toute écriture dans l'index, même sans effet
// sur les réponses.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/spatial/space.hpp"
#include "alife/spatial/spatial_index.hpp"
#include "spatial_helpers.hpp"

namespace {

using namespace alife::spatial::tests;
using alife::spatial::Result;
using alife::spatial::SpatialIndex;
using alife::spatial::Topology;

constexpr std::uint64_t seed = 1608;
constexpr std::size_t thread_count = 4;

}  // namespace

TEST_CASE("C16 T08 - quatre threads interrogent le meme index", "[spatial][spatial_index][C16]") {
  DrawnWorld drawn;
  drawn.world.sides = {100.0F, 80.0F};
  drawn.world.shape = Topology::Torus;
  drawn.world.settings = {20.0F, 2.0F, 2.5F};
  for (std::uint32_t index = 0; index < 1000; ++index) {
    drawn.world.elements.push_back(draw_element(seed, index, drawn));
  }
  const SpatialIndex spatial_index = build(drawn.world);

  // Réponses attendues, vérifiées d'abord avec un seul thread.
  std::vector<Query> queries;
  std::vector<std::vector<Result>> expected_values;
  for (std::uint64_t index = 0; index < 100; ++index) {
    queries.push_back(draw_query(seed, index, drawn));
    for (const Kind kind : all_kinds) {
      expected_values.push_back(exhaustive(kind, drawn.world, queries.back()));
      REQUIRE(run_query(kind, spatial_index, queries.back()) == expected_values.back());
    }
  }

  // Aucune assertion Catch2 dans un thread : chacun compte ses différences.
  std::array<int, thread_count> differences{};
  std::atomic<std::size_t> ready{0};
  std::vector<std::thread> threads;
  for (std::size_t number = 0; number < thread_count; ++number) {
    threads.emplace_back([&, number] {
      ++ready;
      while (ready.load() < thread_count) {
        std::this_thread::yield();
      }
      int wrong_count = 0;
      for (int round = 0; round < 3; ++round) {
        std::size_t index = 0;
        for (const Query& query : queries) {
          for (const Kind kind : all_kinds) {
            wrong_count += run_query(kind, spatial_index, query) == expected_values[index] ? 0 : 1;
            ++index;
          }
        }
      }
      differences[number] = wrong_count;
    });
  }
  for (std::thread& thread : threads) {
    thread.join();
  }
  CHECK(differences == std::array<int, thread_count>{});
}
