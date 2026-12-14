// SPDX-License-Identifier: MIT
#include "alife/haut/haut.hpp"

#if defined(ESSAI_INCLURE_PRIVE)
#include "bas_interne.hpp"
#else
#include "alife/bas/valeur.hpp"
#endif

namespace alife::haut {

#if defined(ESSAI_INCLURE_PRIVE)
int double_valeur() {
  return 2 * (alife::bas::detail::base() + 1);
}
#else
int double_valeur() {
  return 2 * alife::bas::valeur();
}
#endif

}  // namespace alife::haut
