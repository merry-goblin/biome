// SPDX-License-Identifier: MIT
// Critère C12, cas NC1 (tranche T0.4, interface N) : additionner une énergie et une longueur ne
// compile pas.
//   - variante interdite (ALIFE_NON_COMPILATION définie) : énergie + longueur ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : énergie + énergie.
// Une seule expression diffère entre les deux variantes.

#include "alife/core/quantite.hpp"

namespace alife::core::tests::non_compilation {

Energie nc1_energie_plus_longueur(Energie e, [[maybe_unused]] Longueur l) {
#ifdef ALIFE_NON_COMPILATION
  return e + l;
#else
  return e + e;
#endif
}

}  // namespace alife::core::tests::non_compilation
