// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

namespace alife::core {

/// Version du projet, au format MAJEUR.MINEUR.CORRECTIF.
std::string_view version() noexcept;

}  // namespace alife::core
