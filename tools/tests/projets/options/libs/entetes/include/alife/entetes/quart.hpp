// SPDX-License-Identifier: MIT
#pragma once

#include "alife/calcul/calcul.hpp"

namespace alife::entetes {

inline double quart(double x) {
  return alife::calcul::moitie(alife::calcul::moitie(x));
}

}  // namespace alife::entetes
