// SPDX-License-Identifier: MIT
// Découpage en lots de taille fixe (tranche T0.9, C1). Valeurs attendues : table L de la fiche de
// tranche, section 1.

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/sched/chunks.hpp"
#include "sched_helpers.hpp"

namespace {

using namespace alife::sched::tests;
using alife::sched::Partition;
using alife::sched::Chunk;

/// 2^64 - 1.
constexpr std::size_t max_int = (std::numeric_limits<std::size_t>::max)();

}  // namespace

TEST_CASE("C1 T09 - lots de la table L", "[sched][lots][C1]") {
  struct Row {
    std::size_t elements;
    std::size_t size;
    std::size_t count;
    std::vector<Chunk> chunks;  ///< les lots à vérifier, donnés par leur numéro
  };
  const std::vector<Row> table{
      {0, 4, 0, {}},
      {8, 4, 2, {{0, 0, 4}, {1, 4, 8}}},
      {10, 4, 3, {{0, 0, 4}, {1, 4, 8}, {2, 8, 10}}},
      {10, max_int, 1, {{0, 0, 10}}},
      {max_int, max_int - 1, 2, {{0, 0, max_int - 1}, {1, max_int - 1, max_int}}},
      {max_int,
       2,
       max_int / 2 + 1,
       {{0, 0, 2}, {max_int / 2, max_int - 1, max_int}}},
      {max_int, 1, max_int, {{0, 0, 1}, {max_int - 1, max_int - 1, max_int}}},
  };
  for (const Row& row : table) {
    INFO(row.elements << " elements, lots de " << row.size);
    const Partition partition{row.elements, row.size};
    CHECK(partition.chunk_count() == row.count);
    for (const Chunk& expected : row.chunks) {
      CHECK(partition.chunk(expected.number) == expected);
    }
    // Premier numéro refusé, et le plus grand.
    CHECK(error_from([&] { static_cast<void>(partition.chunk(row.count)); }) == Error::OutOfRange);
    CHECK(error_from([&] { static_cast<void>(partition.chunk(max_int)); }) == Error::OutOfRange);
  }
}

TEST_CASE("C1 T09 - taille de lot nulle refusee", "[sched][lots][C1]") {
  for (const std::size_t elements : {std::size_t{0}, std::size_t{10}, max_int}) {
    CHECK(error_from([&] { static_cast<void>(Partition{elements, 0}); }) ==
          Error::InvalidArgument);
  }
}

TEST_CASE("C1 T09 - propriete - les lots se suivent sans trou", "[sched][lots][C1]") {
  rc::prop("C1 lots de la taille donnée, sauf le dernier, sans trou ni recouvrement", [] {
    const auto elements =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 2001)).as("éléments");
    const auto size = *rc::gen::resize(100, rc::gen::weightedOneOf<std::size_t>(
                                                  {{1, rc::gen::inRange<std::size_t>(1, 20)},
                                                   {1, rc::gen::inRange<std::size_t>(1, 2501)}}))
                             .as("taille de lot");
    const Partition partition{elements, size};
    std::size_t next = 0;  // premier élément qui n'est encore dans aucun lot
    for (std::size_t number = 0; number < partition.chunk_count(); ++number) {
      const Chunk chunk = partition.chunk(number);
      RC_ASSERT(chunk.number == number);
      RC_ASSERT(chunk.start == next);
      RC_ASSERT(chunk.start < elements);
      RC_ASSERT(chunk.end == chunk.start + (std::min)(size, elements - chunk.start));
      next = chunk.end;
    }
    RC_ASSERT(next == elements);
  });
}
