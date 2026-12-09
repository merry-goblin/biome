// SPDX-License-Identifier: MIT
#include "alife/core/version.hpp"

#ifndef ALIFE_VERSION
#error "ALIFE_VERSION doit être défini par le système de build."
#endif

namespace alife::core {

std::string_view version() noexcept {
  return ALIFE_VERSION;
}

}  // namespace alife::core
