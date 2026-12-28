// SPDX-License-Identifier: MIT
// Critère C12, cas NC4 (tranche T0.4, interface N) : initialiser une durée écologique par une
// durée neuronale ne compile pas (aucune conversion implicite entre les deux temps).
//   - variante interdite (ALIFE_NON_COMPILATION définie) : EcologicalDuration t = n; ;
//   - témoin (sans la macro, compilé dans alife_core_tests) :
//     EcologicalDuration t = to_ecological(n, k); .
// Une seule expression diffère entre les deux variantes.

#include "alife/core/quantity.hpp"

namespace alife::core::tests::non_compilation {

EcologicalDuration nc4_ecological_from_neural(NeuralDuration n, [[maybe_unused]] KFactor k) {
#ifdef ALIFE_NON_COMPILATION
  EcologicalDuration t = n;
#else
  EcologicalDuration t = to_ecological(n, k);
#endif
  return t;
}

}  // namespace alife::core::tests::non_compilation
