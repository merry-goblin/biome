// SPDX-License-Identifier: MIT
// Indépendance à l'ordre (tranche T0.6, critère C6) : un tirage ne dépend ni de l'ordre des
// entités, ni de l'entrelacement des flux, ni du nombre de threads. Le dernier cas est aussi à
// passer sous ThreadSanitizer (preset tsan).

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <thread>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/random.hpp"
#include "random_helpers.hpp"

namespace {

using alife::core::EntityId;
using alife::core::Random;
using alife::core::RandomStream;
using alife::core::StepNumber;
using alife::core::Usage;
using alife::core::tests::draw_kind;
using alife::core::tests::draw_snapshot;
using alife::core::tests::kind_count;
using alife::core::tests::Snapshot;

constexpr std::size_t entity_count = 1000;
constexpr std::uint64_t seed = 20261222;

/// Flux de l'entité de rang i (identifiant i + 1), au pas 7.
RandomStream stream_of(const Random& random, std::size_t i) {
  return random.stream(EntityId{std::uint64_t{i} + 1U}, Usage::Test, StepNumber{7});
}

/// Référence : entités dans l'ordre croissant, flux vidés un par un, un seul thread.
std::vector<Snapshot> reference(const Random& random) {
  std::vector<Snapshot> snapshots(entity_count);
  for (std::size_t i = 0; i < entity_count; ++i) {
    RandomStream stream = stream_of(random, i);
    snapshots[i] = draw_snapshot(stream);
  }
  return snapshots;
}

std::size_t difference_count(const std::vector<Snapshot>& a, const std::vector<Snapshot>& b) {
  REQUIRE(a.size() == entity_count);
  REQUIRE(b.size() == entity_count);
  std::size_t differences = 0;
  for (std::size_t i = 0; i < entity_count; ++i) {
    if (!(a[i] == b[i])) {
      ++differences;
    }
  }
  return differences;
}

/// Permutation des rangs par l'algorithme de Fisher-Yates ; mélange fixe, tiré d'un générateur
/// congruentiel écrit ici (qualité sans importance).
std::vector<std::size_t> shuffled_indices() {
  std::vector<std::size_t> indices(entity_count);
  for (std::size_t i = 0; i < entity_count; ++i) {
    indices[i] = i;
  }
  std::uint64_t state = 12345;
  for (std::size_t i = entity_count - 1; i > 0; --i) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    const auto j = static_cast<std::size_t>((state >> 33U) % (std::uint64_t{i} + 1U));
    std::swap(indices[i], indices[j]);
  }
  return indices;
}

}  // namespace

TEST_CASE("C6 aleatoire - ordre des entites sans effet", "[core][aleatoire][C6]") {
  const Random random{seed};
  const std::vector<Snapshot> expected_values = reference(random);

  // Les relevés distinguent bien les entités (sinon la comparaison ne prouverait rien).
  std::size_t equal_neighbors = 0;
  for (std::size_t i = 1; i < entity_count; ++i) {
    if (expected_values[i] == expected_values[i - 1]) {
      ++equal_neighbors;
    }
  }
  CHECK(equal_neighbors == 0U);

  std::vector<Snapshot> actual_values(entity_count);
  std::size_t out_of_place = 0;
  const std::vector<std::size_t> indices = shuffled_indices();
  for (std::size_t k = 0; k < entity_count; ++k) {
    const std::size_t i = indices[k];
    if (i != k) {
      ++out_of_place;
    }
    RandomStream stream = stream_of(random, i);
    actual_values[i] = draw_snapshot(stream);
  }
  CHECK(out_of_place > 900U);
  CHECK(difference_count(actual_values, expected_values) == 0U);
}

TEST_CASE("C6 aleatoire - flux lus en alternance", "[core][aleatoire][C6]") {
  const Random random{seed};
  const std::vector<Snapshot> expected_values = reference(random);

  std::vector<RandomStream> stream;
  stream.reserve(entity_count);
  for (std::size_t i = 0; i < entity_count; ++i) {
    stream.push_back(stream_of(random, i));
  }
  std::vector<Snapshot> actual_values(entity_count);
  for (int kind = 0; kind < kind_count; ++kind) {
    for (std::size_t i = 0; i < entity_count; ++i) {
      draw_kind(stream[i], kind, actual_values[i]);
    }
  }
  CHECK(difference_count(actual_values, expected_values) == 0U);
}

TEST_CASE("C6 aleatoire - quatre threads partagent la meme source", "[core][aleatoire][C6]") {
  constexpr std::size_t thread_count = 4;
  const Random random{seed};
  const std::vector<Snapshot> expected_values = reference(random);

  std::vector<Snapshot> actual_values(entity_count);
  std::array<std::exception_ptr, thread_count> errors{};
  {
    std::vector<std::thread> threads;
    threads.reserve(thread_count);
    for (std::size_t t = 0; t < thread_count; ++t) {
      // Chaque thread n'écrit que les relevés de ses propres entités (rang modulo 4).
      threads.emplace_back([&random, &actual_values, &errors, t] {
        try {
          for (std::size_t i = t; i < entity_count; i += thread_count) {
            RandomStream stream = stream_of(random, i);
            actual_values[i] = draw_snapshot(stream);
          }
        } catch (...) {
          errors[t] = std::current_exception();
        }
      });
    }
    for (std::thread& thread : threads) {
      thread.join();
    }
  }
  for (const std::exception_ptr& error : errors) {
    if (error) {
      std::rethrow_exception(error);
    }
  }
  CHECK(difference_count(actual_values, expected_values) == 0U);
}
