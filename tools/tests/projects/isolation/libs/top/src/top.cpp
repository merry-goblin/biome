// SPDX-License-Identifier: MIT
#include "alife/top/top.hpp"

#include "alife/high/high.hpp"
#if defined(TRIAL_INCLUDE_PRIVATE)
#include "low_internal.hpp"
#else
#include "alife/low/value.hpp"
#endif

namespace alife::top {

#if defined(TRIAL_INCLUDE_PRIVATE)
int triple_value() {
  return alife::high::double_value() + alife::low::detail::base() + 1;
}
#else
int triple_value() {
  return alife::high::double_value() + alife::low::value();
}
#endif

}  // namespace alife::top
