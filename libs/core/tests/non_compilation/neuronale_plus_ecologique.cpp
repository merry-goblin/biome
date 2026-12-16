// SPDX-License-Identifier: MIT
// Critère C12, cas NC2 (tranche T0.4, interface N) : additionner une durée neuronale et une durée
// écologique ne compile pas.
//   - variante interdite (ALIFE_NON_COMPILATION définie) : durée neuronale + durée écologique ;
//   - témoin (sans la macro, compilé dans alife_core_tests) :
//     vers_ecologique(durée neuronale, k) + durée écologique.
// Une seule expression diffère entre les deux variantes.

#include "alife/core/quantite.hpp"

namespace alife::core::tests::non_compilation {

DureeEcologique nc2_neuronale_plus_ecologique(DureeNeuronale n, DureeEcologique t,
                                              [[maybe_unused]] FacteurK k) {
#ifdef ALIFE_NON_COMPILATION
  return n + t;
#else
  return vers_ecologique(n, k) + t;
#endif
}

}  // namespace alife::core::tests::non_compilation
