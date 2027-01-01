// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <optional>
#include <string>

// Nombres tels qu'on les lit à l'écran, quelle que soit la langue du système.

namespace alife::viewer {

/// « 16,67 » : ce nombre arrondi à `decimals` décimales, avec une virgule.
[[nodiscard]] std::string decimal(double number, int decimals);

/// « × 0,25 », ou « maximale » : une vitesse de TimeControl, en millièmes.
[[nodiscard]] std::string speed_text(std::optional<std::int64_t> thousandths);

}  // namespace alife::viewer
