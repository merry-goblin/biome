// SPDX-License-Identifier: MIT
#include "alife/bas/valeur.hpp"

#include "bas_interne.hpp"

namespace alife::bas {

int value() {
  return detail::base() + 1;
}

}  // namespace alife::bas
