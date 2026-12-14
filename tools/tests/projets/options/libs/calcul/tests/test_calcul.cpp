// SPDX-License-Identifier: MIT
#include <catch2/catch_test_macros.hpp>

#include "alife/calcul/calcul.hpp"

TEST_CASE("moitie de quatre", "[calcul]") {
  CHECK(alife::calcul::moitie(4.0) == 2.0);
}
