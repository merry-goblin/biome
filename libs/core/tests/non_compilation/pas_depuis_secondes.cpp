// SPDX-License-Identifier: MIT
// Critère C17 (tranche T0.7, table NC) : donner un pas en secondes au lieu de microsecondes ne
// compile pas (conversion d'un nombre à virgule en entier refusée entre accolades).
//   - variante interdite (ALIFE_NON_COMPILATION définie) : Pas{0.01} ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : Pas{10'000}.
// Une seule expression diffère entre les deux variantes.

#include "alife/core/temps.hpp"

namespace alife::core::tests::non_compilation {

Pas c17_pas_depuis_secondes() {
#ifdef ALIFE_NON_COMPILATION
  return Pas{0.01};
#else
  return Pas{10'000};
#endif
}

}  // namespace alife::core::tests::non_compilation
