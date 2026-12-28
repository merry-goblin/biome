// SPDX-License-Identifier: MIT
// Philox4x32-10 (tranche T0.6, interface P, critère C1) : vecteurs publiés par les auteurs dans
// Random123, repris de la fiche « conception/08 Références/Philox et distributions
// aléatoires.md », question 2. Seul V3 détecte une inversion de l'ordre des mots.

#include <cstddef>
#include <cstdint>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/philox.hpp"

namespace {

using alife::core::PhiloxBlock;
using alife::core::PhiloxKey;
using alife::core::philox4x32_10;

constexpr PhiloxBlock counter_v1{0U, 0U, 0U, 0U};
constexpr PhiloxKey key_v1{0U, 0U};
constexpr PhiloxBlock block_v1{0x6627E8D5U, 0xE169C58DU, 0xBC57AC4CU, 0x9B00DBD8U};

constexpr PhiloxBlock counter_v2{0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};
constexpr PhiloxKey key_v2{0xFFFFFFFFU, 0xFFFFFFFFU};
constexpr PhiloxBlock block_v2{0x408F276DU, 0x41C83B0EU, 0xA20BC7C6U, 0x6D5451FDU};

constexpr PhiloxBlock counter_v3{0x243F6A88U, 0x85A308D3U, 0x13198A2EU, 0x03707344U};
constexpr PhiloxKey key_v3{0xA4093822U, 0x299F31D0U};
constexpr PhiloxBlock block_v3{0xD16CFE09U, 0x94FDCCEBU, 0x5001E420U, 0x24126EA1U};

/// Copie lue dans des variables volatiles : le compilateur ne peut pas calculer le bloc.
template <class Words>
Words at_runtime(const Words& words) {
  Words copy{};
  for (std::size_t i = 0; i < words.size(); ++i) {
    const volatile std::uint32_t word = words[i];
    copy[i] = word;
  }
  return copy;
}

}  // namespace

TEST_CASE("C1 aleatoire - vecteurs publies a l execution", "[core][aleatoire][C1]") {
  CHECK(philox4x32_10(at_runtime(counter_v1), at_runtime(key_v1)) == block_v1);
  CHECK(philox4x32_10(at_runtime(counter_v2), at_runtime(key_v2)) == block_v2);
  CHECK(philox4x32_10(at_runtime(counter_v3), at_runtime(key_v3)) == block_v3);
}

TEST_CASE("C1 aleatoire - vecteurs publies dans une constante", "[core][aleatoire][C1]") {
  constexpr PhiloxBlock constant_v1 = philox4x32_10(counter_v1, key_v1);
  constexpr PhiloxBlock constant_v2 = philox4x32_10(counter_v2, key_v2);
  constexpr PhiloxBlock constant_v3 = philox4x32_10(counter_v3, key_v3);
  CHECK(constant_v1 == block_v1);
  CHECK(constant_v2 == block_v2);
  CHECK(constant_v3 == block_v3);
  CHECK(noexcept(philox4x32_10(counter_v1, key_v1)));
}
