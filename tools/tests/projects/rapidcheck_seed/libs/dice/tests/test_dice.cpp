// SPDX-License-Identifier: MIT
#include <cstdlib>
#include <iostream>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/dice/identity.hpp"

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

TEST_CASE("valeurs generees", "[dice]") {
  std::cout << "RC_PARAMS=[" << rapidcheck_params() << "]\n";
  rc::prop("ecrit chaque valeur tiree", [](const int x) {
    std::cout << "VALEUR " << x << '\n';
    RC_ASSERT(alife::dice::identity(x) == x);
  });
  std::cout.flush();
}

TEST_CASE("propriete en echec", "[dice]") {
  rc::prop("echoue toujours", [](const int x) { RC_ASSERT(alife::dice::identity(x) != x); });
}
