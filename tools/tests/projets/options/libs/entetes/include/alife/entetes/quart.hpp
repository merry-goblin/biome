// SPDX-License-Identifier: MIT
#pragma once

#include "alife/calcul/calcul.hpp"

namespace alife::entetes {

inline double quarter(double x) {
  return alife::calcul::half(alife::calcul::half(x));
}

}  // namespace alife::entetes
