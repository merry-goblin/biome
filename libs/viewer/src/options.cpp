// SPDX-License-Identifier: MIT
#include "alife/viewer/options.hpp"

#include <span>
#include <stdexcept>
#include <string_view>

// Squelette (T1.2) : rien n'est implémenté.

namespace alife::viewer {

Options parse_options(std::span<const char* const> /*arguments*/) {
  throw std::logic_error("parse_options : non implémenté");
}

std::string_view help_text() noexcept {
  return {};
}

}  // namespace alife::viewer
