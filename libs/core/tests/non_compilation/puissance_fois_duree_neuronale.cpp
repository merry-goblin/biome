// SPDX-License-Identifier: MIT
// Critère C12, cas NC3 (tranche T0.4, interface N) : multiplier une puissance par une durée
// neuronale ne compile pas (le watt est un joule par seconde écologique).
//   - variante interdite (ALIFE_NON_COMPILATION définie) : puissance × durée neuronale ;
//   - témoin (sans la macro, compilé dans alife_core_tests) :
//     puissance × vers_ecologique(durée neuronale, k).
// Une seule expression diffère entre les deux variantes.

#include "alife/core/quantite.hpp"

namespace alife::core::tests::non_compilation {

Energie nc3_puissance_fois_duree_neuronale(Puissance p, DureeNeuronale n,
                                           [[maybe_unused]] FacteurK k) {
#ifdef ALIFE_NON_COMPILATION
  return p * n;
#else
  return p * vers_ecologique(n, k);
#endif
}

}  // namespace alife::core::tests::non_compilation
