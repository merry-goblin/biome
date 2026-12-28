// SPDX-License-Identifier: MIT
#include "alife/sommet/sommet.hpp"

#include "alife/haut/haut.hpp"
#if defined(ESSAI_INCLURE_PRIVE)
#include "bas_interne.hpp"
#else
#include "alife/bas/valeur.hpp"
#endif

namespace alife::sommet {

#if defined(ESSAI_INCLURE_PRIVE)
int triple_value() {
  return alife::haut::double_value() + alife::bas::detail::base() + 1;
}
#else
int triple_value() {
  return alife::haut::double_value() + alife::bas::value();
}
#endif

}  // namespace alife::sommet
