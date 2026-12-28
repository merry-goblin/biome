// SPDX-License-Identifier: MIT
#include "formatting.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

#include "alife/core/time.hpp"
#include "alife/scenario/scenario.hpp"

namespace alife::headless {

namespace {

template <class Real>
std::string shortest(Real number) {
  if (std::isnan(number)) {
    return "nan";  // le contrat (outputs.hpp) ; to_chars, elle, écrit aussi « -nan », « nan(ind) »
  }
  std::array<char, 32> digits{};  // 24 au plus pour un double
  // `general`, comme l'exige le contrat : pour 100000, la forme sans format écrirait « 1e+05 ».
  const auto written = std::to_chars(digits.data(), digits.data() + digits.size(), number,
                                     std::chars_format::general);
  return {digits.data(), written.ptr};
}

}  // namespace

std::string to_text(double number) {
  return shortest(number);
}

std::string to_text(float number) {
  return shortest(number);
}

std::string to_text(core::Instant instant) {
  // En entiers : exact, quelle que soit la date.
  constexpr std::int64_t per_second = 1'000'000;
  std::string seconds = std::to_string(instant.microseconds() / per_second);
  const std::int64_t remainder = instant.microseconds() % per_second;
  if (remainder != 0) {
    std::string decimals = std::to_string(per_second + remainder);  // « 1000025 »
    decimals.erase(decimals.find_last_not_of('0') + 1);
    decimals.front() = '.';
    seconds += decimals;
  }
  return seconds + " s";
}

std::string format_hash(std::uint64_t hash) {
  constexpr std::size_t width = 16;
  std::array<char, width> digits{};
  const auto written = std::to_chars(digits.data(), digits.data() + digits.size(), hash, 16);
  const std::string significant{digits.data(), written.ptr};
  return "0x" + std::string(width - significant.size(), '0') + significant;
}

std::string requirement(const scenario::Criterion& criterion) {
  const std::string value = to_text(criterion.value);
  switch (criterion.condition) {
    case scenario::Condition::AtLeast:
      return "au moins " + value;
    case scenario::Condition::AtMost:
      return "au plus " + value;
    case scenario::Condition::EqualTo:
      break;
  }
  return "constant à " + value +
         (criterion.relative_tolerance == 0.0
              ? ", exactement"
              : ", à " + to_text(criterion.relative_tolerance) + " près (écart relatif)");
}

std::string when(const scenario::Criterion& criterion) {
  return criterion.time ? "à " + to_text(*criterion.time) : "à tout instant";
}

std::string required_fraction(const scenario::Criterion& criterion) {
  return to_text(criterion.min_seed_fraction) +
         (criterion.min_seed_fraction == 1.0 ? " (toutes)" : "");
}

}  // namespace alife::headless
