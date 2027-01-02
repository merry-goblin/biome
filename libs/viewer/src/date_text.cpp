// SPDX-License-Identifier: MIT
#include "alife/viewer/date_text.hpp"

#include <stdexcept>
#include <string>

#include "alife/core/calendar.hpp"
#include "alife/core/time.hpp"

namespace alife::viewer {

// Squelettes (T1.3).

std::string date_text(core::Instant /*now*/, core::Instant /*start*/,
                      const core::Calendar& /*calendar*/) {
  throw std::logic_error("date_text : non implémenté");
}

std::string elapsed_text(core::Instant /*now*/) {
  throw std::logic_error("elapsed_text : non implémenté");
}

}  // namespace alife::viewer
