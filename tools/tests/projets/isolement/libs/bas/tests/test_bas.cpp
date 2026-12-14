// SPDX-License-Identifier: MIT
#include <catch2/catch_test_macros.hpp>

#if defined(ESSAI_INCLURE_PRIVE)
#include "bas_interne.hpp"
#endif
#include "alife/bas/valeur.hpp"

TEST_CASE("bas donne sa valeur", "[bas]") {
  CHECK(alife::bas::valeur() == 42);
}
