// SPDX-License-Identifier: MIT
#include "alife/high/high.hpp"

#if defined(TRIAL_INCLUDE_PRIVATE)
#include "low_internal.hpp"
#else
#include "alife/low/value.hpp"
#endif

namespace alife::high {

#if defined(TRIAL_INCLUDE_PRIVATE)
int double_value() {
  return 2 * (alife::low::detail::base() + 1);
}
#else
int double_value() {
  return 2 * alife::low::value();
}
#endif

}  // namespace alife::high
