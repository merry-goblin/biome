// SPDX-License-Identifier: MIT
#include "alife/low/value.hpp"

#include "low_internal.hpp"

namespace alife::low {

int value() {
  return detail::base() + 1;
}

}  // namespace alife::low
