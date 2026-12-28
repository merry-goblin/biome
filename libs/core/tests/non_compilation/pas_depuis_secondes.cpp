// SPDX-License-Identifier: MIT
// Critère C17 (tranche T0.7, table NC) : donner un pas en secondes au lieu de microsecondes ne
// compile pas (conversion d'un nombre à virgule en entier refusée entre accolades).
//   - variante interdite (ALIFE_NON_COMPILATION définie) : Step{0.01} ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : Step{10'000}.
// Une seule expression diffère entre les deux variantes.

#include "alife/core/time.hpp"

namespace alife::core::tests::non_compilation {

Step c17_step_from_seconds() {
#ifdef ALIFE_NON_COMPILATION
  return Step{0.01};
#else
  return Step{10'000};
#endif
}

}  // namespace alife::core::tests::non_compilation
