// SPDX-License-Identifier: MIT
// Critère C12, cas NC2 (tranche T0.4, interface N) : additionner une durée neuronale et une durée
// écologique ne compile pas.
//   - variante interdite (ALIFE_NON_COMPILATION définie) : durée neuronale + durée écologique ;
//   - témoin (sans la macro, compilé dans alife_core_tests) :
//     vers_ecologique(durée neuronale, k) + durée écologique.
// Une seule expression diffère entre les deux variantes.

#include "alife/core/quantity.hpp"

namespace alife::core::tests::non_compilation {

EcologicalDuration nc2_neural_plus_ecological(NeuralDuration n, EcologicalDuration t,
                                              [[maybe_unused]] KFactor k) {
#ifdef ALIFE_NON_COMPILATION
  return n + t;
#else
  return to_ecological(n, k) + t;
#endif
}

}  // namespace alife::core::tests::non_compilation
