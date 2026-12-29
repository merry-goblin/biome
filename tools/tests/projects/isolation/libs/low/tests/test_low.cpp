// SPDX-License-Identifier: MIT
#include <catch2/catch_test_macros.hpp>

#if defined(TRIAL_INCLUDE_PRIVATE)
#include "low_internal.hpp"
#endif
#include "alife/low/value.hpp"

TEST_CASE("bas donne sa valeur", "[low]") {
  CHECK(alife::low::value() == 42);
}
