// SPDX-License-Identifier: MIT
#include <cstdlib>
#include <iostream>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/alea/identite.hpp"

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

TEST_CASE("valeurs generees", "[alea]") {
  std::cout << "RC_PARAMS=[" << parametres_rapidcheck() << "]\n";
  rc::prop("ecrit chaque valeur tiree", [](const int x) {
    std::cout << "VALEUR " << x << '\n';
    RC_ASSERT(alife::alea::identite(x) == x);
  });
  std::cout.flush();
}

TEST_CASE("propriete en echec", "[alea]") {
  rc::prop("echoue toujours", [](const int x) {
    RC_ASSERT(alife::alea::identite(x) != x);
  });
}
