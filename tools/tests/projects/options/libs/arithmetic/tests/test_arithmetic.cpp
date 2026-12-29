// SPDX-License-Identifier: MIT
#include <catch2/catch_test_macros.hpp>

#include "alife/arithmetic/arithmetic.hpp"

TEST_CASE("moitie de quatre", "[arithmetic]") {
  CHECK(alife::arithmetic::half(4.0) == 2.0);
}
