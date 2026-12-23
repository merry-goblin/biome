// SPDX-License-Identifier: MIT
// Philox4x32-10 (tranche T0.6, interface P, critère C1) : vecteurs publiés par les auteurs dans
// Random123, repris de la fiche « conception/08 Références/Philox et distributions
// aléatoires.md », question 2. Seul V3 détecte une inversion de l'ordre des mots.

#include <cstddef>
#include <cstdint>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/philox.hpp"

namespace {

using alife::core::BlocPhilox;
using alife::core::ClePhilox;
using alife::core::philox4x32_10;

constexpr BlocPhilox compteur_v1{0U, 0U, 0U, 0U};
constexpr ClePhilox cle_v1{0U, 0U};
constexpr BlocPhilox bloc_v1{0x6627E8D5U, 0xE169C58DU, 0xBC57AC4CU, 0x9B00DBD8U};

constexpr BlocPhilox compteur_v2{0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};
constexpr ClePhilox cle_v2{0xFFFFFFFFU, 0xFFFFFFFFU};
constexpr BlocPhilox bloc_v2{0x408F276DU, 0x41C83B0EU, 0xA20BC7C6U, 0x6D5451FDU};

constexpr BlocPhilox compteur_v3{0x243F6A88U, 0x85A308D3U, 0x13198A2EU, 0x03707344U};
constexpr ClePhilox cle_v3{0xA4093822U, 0x299F31D0U};
constexpr BlocPhilox bloc_v3{0xD16CFE09U, 0x94FDCCEBU, 0x5001E420U, 0x24126EA1U};

/// Copie lue dans des variables volatiles : le compilateur ne peut pas calculer le bloc.
template <class Mots>
Mots a_l_execution(const Mots& mots) {
  Mots copie{};
  for (std::size_t i = 0; i < mots.size(); ++i) {
    const volatile std::uint32_t mot = mots[i];
    copie[i] = mot;
  }
  return copie;
}

}  // namespace

TEST_CASE("C1 aleatoire - vecteurs publies a l execution", "[core][aleatoire][C1]") {
  CHECK(philox4x32_10(a_l_execution(compteur_v1), a_l_execution(cle_v1)) == bloc_v1);
  CHECK(philox4x32_10(a_l_execution(compteur_v2), a_l_execution(cle_v2)) == bloc_v2);
  CHECK(philox4x32_10(a_l_execution(compteur_v3), a_l_execution(cle_v3)) == bloc_v3);
}

TEST_CASE("C1 aleatoire - vecteurs publies dans une constante", "[core][aleatoire][C1]") {
  constexpr BlocPhilox constante_v1 = philox4x32_10(compteur_v1, cle_v1);
  constexpr BlocPhilox constante_v2 = philox4x32_10(compteur_v2, cle_v2);
  constexpr BlocPhilox constante_v3 = philox4x32_10(compteur_v3, cle_v3);
  CHECK(constante_v1 == bloc_v1);
  CHECK(constante_v2 == bloc_v2);
  CHECK(constante_v3 == bloc_v3);
  CHECK(noexcept(philox4x32_10(compteur_v1, cle_v1)));
}
