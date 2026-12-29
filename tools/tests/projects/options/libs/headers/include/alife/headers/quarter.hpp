// SPDX-License-Identifier: MIT
#pragma once

#include "alife/arithmetic/arithmetic.hpp"

namespace alife::headers {

inline double quarter(double x) {
  return alife::arithmetic::half(alife::arithmetic::half(x));
}

}  // namespace alife::headers
