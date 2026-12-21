// SPDX-License-Identifier: MIT
#include <cstdlib>
#include <iostream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_adapters.hpp>
#include <catch2/generators/catch_generators_random.hpp>

#include "alife/hasard/identite.hpp"

namespace {

// Valeur de RC_PARAMS reçue par l'exécutable de tests (vide si absente).
const char* parametres_rapidcheck() {
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
  const char* valeur = std::getenv("RC_PARAMS");
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
  return valeur != nullptr ? valeur : "";
}

}  // namespace

// Le générateur aléatoire de Catch2 tire ses valeurs de la graine interne de
// Catch2 (--rng-seed) : chaque valeur tirée est écrite sur une ligne.
TEST_CASE("tirages premier cas", "[hasard]") {
  const long long tirage = GENERATE(take(12, random(0LL, 999999999999LL)));
  std::cout << "RC_PARAMS=[" << parametres_rapidcheck() << "]\n";
  std::cout << "TIRAGE_A " << alife::hasard::identite(tirage) << '\n';
  std::cout.flush();
  CHECK(alife::hasard::identite(tirage) == tirage);
}

TEST_CASE("tirages second cas", "[hasard]") {
  const long long tirage = GENERATE(take(12, random(-999999999999LL, 0LL)));
  std::cout << "TIRAGE_B " << alife::hasard::identite(tirage) << '\n';
  std::cout.flush();
  CHECK(alife::hasard::identite(tirage) == tirage);
}
