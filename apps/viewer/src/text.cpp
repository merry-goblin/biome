// SPDX-License-Identifier: MIT
#include "text.hpp"

#include <algorithm>
#include <cstdint>
#include <format>
#include <optional>
#include <string>

namespace alife::viewer {

std::string decimal(double number, int decimals) {
  std::string text = std::format("{:.{}f}", number, decimals);
  std::replace(text.begin(), text.end(), '.', ',');
  return text;
}

std::string speed_text(std::optional<std::int64_t> thousandths) {
  if (!thousandths) {
    return "maximale";
  }
  // Le texte le plus court qui redonne ce nombre : 0,1 ; 0,25 ; 500.
  std::string text = std::format("× {}", static_cast<double>(*thousandths) / 1'000.0);
  std::replace(text.begin(), text.end(), '.', ',');
  return text;
}

}  // namespace alife::viewer
