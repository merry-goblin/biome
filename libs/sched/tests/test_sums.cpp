// SPDX-License-Identifier: MIT
// Context::sum_chunks (tranche T0.9, C8) : résultat égal, au bit près, à la formule du contrat,
// recalculée ici ; types acceptés et refusés.

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <set>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/quantity.hpp"
#include "alife/core/random.hpp"
#include "alife/core/vector.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/system.hpp"
#include "sched_helpers.hpp"

namespace {

using namespace alife::sched::tests;
using alife::core::Energy;
using alife::core::Random;
using alife::core::RandomStream;
using alife::core::Vec3;
using alife::sched::Chunk;
using alife::sched::Context;
using alife::sched::Partition;

constexpr double initial = 1234.5678;

/// Dix mille nombres des deux signes, de valeur absolue inférieure à 2^k, k de -20 à 20. La seconde
/// moitié contient les opposés de la première, dans un autre ordre : la somme exacte est nulle, et
/// il ne reste que le départ et les arrondis, qui dépendent de l'ordre des additions.
std::vector<double> mixed_numbers() {
  constexpr std::size_t half = 5000;
  RandomStream stream = Random{809}.world_stream(Usage::Test, StepNumber{0});
  std::vector<double> numbers(2 * half);
  for (std::size_t index = 0; index < half; ++index) {
    const int exponent = static_cast<int>(stream.uniform_int(41)) - 20;
    numbers[index] = std::ldexp(2.0 * stream.uniform() - 1.0, exponent);
    numbers[half + index * 7 % half] = -numbers[index];
  }
  return numbers;
}

double partial(const std::vector<double>& numbers, std::size_t start, std::size_t end) {
  double sum = 0.0;
  for (std::size_t index = start; index < end; ++index) {
    sum += numbers[index];
  }
  return sum;
}

/// Contrat de sum_chunks : ((initial + partiel du lot 0) + partiel du lot 1) + …
double formula(const std::vector<double>& numbers, std::size_t size) {
  double sum = initial;
  for (std::size_t start = 0; start < numbers.size(); start += size) {
    sum = sum + partial(numbers, start, (std::min)(start + size, numbers.size()));
  }
  return sum;
}

std::uint64_t bits(double number) {
  return std::bit_cast<std::uint64_t>(number);
}

}  // namespace

TEST_CASE("C8 T09 - somme egale a sa formule au bit pres", "[sched][sums][C8]") {
  const std::vector<double> numbers = mixed_numbers();
  constexpr std::array<std::size_t, 5> sizes{1, 7, 64, 1000, 20'000};
  for (const std::size_t thread_count : thread_counts) {
    INFO(thread_count << " threads");
    std::array<double, sizes.size()> sums{};
    std::array<Energy, sizes.size()> energies{};
    run_in_phase(thread_count, [&](const Context& context) {
      for (std::size_t trial = 0; trial < sizes.size(); ++trial) {
        const Partition chunks{numbers.size(), sizes[trial]};
        sums[trial] = context.sum_chunks(chunks, initial, [&](const Chunk& chunk) {
          return partial(numbers, chunk.start, chunk.end);
        });
        energies[trial] = context.sum_chunks(chunks, Energy{initial}, [&](const Chunk& chunk) {
          return Energy{partial(numbers, chunk.start, chunk.end)};
        });
      }
    });
    std::set<std::uint64_t> distinct;
    for (std::size_t trial = 0; trial < sizes.size(); ++trial) {
      INFO("lots de " << sizes[trial]);
      const double expected = formula(numbers, sizes[trial]);
      CHECK(bits(sums[trial]) == bits(expected));
      CHECK(bits(energies[trial].value()) == bits(expected));
      distinct.insert(bits(sums[trial]));
    }
    // Contre-épreuve : chaque taille de lot donne une autre somme, sinon l'égalité ne prouverait
    // rien.
    CHECK(distinct.size() == sizes.size());
  }
}

TEST_CASE("C8 T09 - partiels reunis dans l ordre des lots", "[sched][sums][C8]") {
  // Autant de lots que de threads, qui finissent toujours dans l'ordre inverse : chacun attend la
  // fin du suivant.
  const std::vector<double> numbers = mixed_numbers();
  for (const std::size_t n : {2U, 8U, 16U}) {
    INFO(n << " threads");
    const std::size_t size = numbers.size() / n;
    Deadline deadline;
    std::vector<std::atomic<bool>> finished(n + 1);
    finished[n] = true;
    double sum = 0.0;
    run_in_phase(n, [&](const Context& context) {
      sum = context.sum_chunks(Partition{numbers.size(), size}, initial, [&](const Chunk& chunk) {
        const double result = partial(numbers, chunk.start, chunk.end);
        deadline.wait_for([&] { return finished[chunk.number + 1].load(); });
        finished[chunk.number] = true;
        return result;
      });
    });
    REQUIRE_FALSE(deadline.expired());
    CHECK(bits(sum) == bits(formula(numbers, size)));
  }
}

TEST_CASE("C8 T09 - somme sans aucun element", "[sched][sums][C8]") {
  for (const std::size_t thread_count : thread_counts) {
    INFO(thread_count << " threads");
    double sum = 1.0;
    int calls = 0;
    run_in_phase(thread_count, [&](const Context& context) {
      sum = context.sum_chunks(Partition{0, 8}, -0.0, [&](const Chunk&) {
        ++calls;
        return 1.0;
      });
    });
    CHECK(bits(sum) == bits(-0.0));  // le départ lui-même, et non 0 + départ
    CHECK(calls == 0);
  }
}

// --- Typage -------------------------------------------------------------------------------------

namespace {

/// Vrai si sum_chunks accepte ce type de départ avec ce type de partiels, et rend le type du
/// départ.
template <class Initial, class Partial>
concept summable = requires(const Context& context, const Partition& chunks, Initial value,
                            Partial (*compute)(const Chunk&)) {
  { context.sum_chunks(chunks, value, compute) } -> std::same_as<Initial>;
};

/// Vrai si for_each_chunk accepte cette action.
template <class Action>
concept loop_accepted = requires(const Context& context, const Partition& chunks,
                                 const Action& action) { context.for_each_chunk(chunks, action); };

/// Nombre additionnable et copiable, avec ou sans valeur par défaut ; rien d'autre ne change.
template <bool WithDefault>
struct Number {
  Number()
    requires WithDefault
  = default;
  explicit Number(double number) : value{number} {}
  Number operator+(const Number& other) const { return Number{value + other.value}; }

  double value{};
};

struct ConstAction {
  void operator()(const Chunk& /*chunk*/) const {}
};
struct MutableAction {  // comme une lambda mutable : plusieurs threads la modifieraient
  void operator()(const Chunk& /*chunk*/) {}
};

}  // namespace

// Passe dès la porte.
TEST_CASE("C8 T09 - types de sommes acceptes et refuses", "[sched][sums][C8]") {
  STATIC_REQUIRE(summable<double, double>);
  STATIC_REQUIRE(summable<std::uint64_t, std::uint64_t>);
  STATIC_REQUIRE(summable<Energy, Energy>);
  STATIC_REQUIRE(summable<Vec3<double>, Vec3<double>>);
  STATIC_REQUIRE(summable<Number<true>, Number<true>>);

  STATIC_REQUIRE_FALSE(summable<int, double>);
  STATIC_REQUIRE_FALSE(summable<double, float>);
  STATIC_REQUIRE_FALSE(summable<bool, bool>);
  STATIC_REQUIRE_FALSE(summable<short, short>);
  STATIC_REQUIRE_FALSE(summable<std::uint8_t, std::uint8_t>);
  STATIC_REQUIRE_FALSE(summable<Number<false>, Number<false>>);

  STATIC_REQUIRE(loop_accepted<ConstAction>);
  STATIC_REQUIRE_FALSE(loop_accepted<MutableAction>);
}
