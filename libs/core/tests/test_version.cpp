// SPDX-License-Identifier: MIT
#include <regex>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/version.hpp"

TEST_CASE("La version suit le format MAJEUR.MINEUR.CORRECTIF", "[core][version]") {
  const std::string v{alife::core::version()};
  CHECK(std::regex_match(v, std::regex{R"(\d+\.\d+\.\d+)"}));
}
