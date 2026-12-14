// SPDX-License-Identifier: MIT
#include "alife/bas/valeur.hpp"

#include "bas_interne.hpp"

namespace alife::bas {

int valeur() {
  return detail::base() + 1;
}

}  // namespace alife::bas
