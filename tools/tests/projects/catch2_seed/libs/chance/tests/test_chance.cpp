// SPDX-License-Identifier: MIT
#include <cstdlib>
#include <iostream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_adapters.hpp>
#include <catch2/generators/catch_generators_random.hpp>

#include "alife/chance/identity.hpp"

namespace {

// Valeur de RC_PARAMS reçue par l'exécutable de tests (vide si absente).
const char* rapidcheck_params() {
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
  const char* value = std::getenv("RC_PARAMS");
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
  return value != nullptr ? value : "";
}

}  // namespace

// Le générateur aléatoire de Catch2 tire ses valeurs de la graine interne de
// Catch2 (--rng-seed) : chaque valeur tirée est écrite sur une ligne.
TEST_CASE("tirages premier cas", "[chance]") {
  const long long draw = GENERATE(take(12, random(0LL, 999999999999LL)));
  std::cout << "RC_PARAMS=[" << rapidcheck_params() << "]\n";
  std::cout << "TIRAGE_A " << alife::chance::identity(draw) << '\n';
  std::cout.flush();
  CHECK(alife::chance::identity(draw) == draw);
}

TEST_CASE("tirages second cas", "[chance]") {
  const long long draw = GENERATE(take(12, random(-999999999999LL, 0LL)));
  std::cout << "TIRAGE_B " << alife::chance::identity(draw) << '\n';
  std::cout.flush();
  CHECK(alife::chance::identity(draw) == draw);
}
