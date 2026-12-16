// SPDX-License-Identifier: MIT
// Critère C12, cas NC4 (tranche T0.4, interface N) : initialiser une durée écologique par une
// durée neuronale ne compile pas (aucune conversion implicite entre les deux temps).
//   - variante interdite (ALIFE_NON_COMPILATION définie) : DureeEcologique t = n; ;
//   - témoin (sans la macro, compilé dans alife_core_tests) :
//     DureeEcologique t = vers_ecologique(n, k); .
// Une seule expression diffère entre les deux variantes.

#include "alife/core/quantite.hpp"

namespace alife::core::tests::non_compilation {

DureeEcologique nc4_ecologique_depuis_neuronale(DureeNeuronale n, [[maybe_unused]] FacteurK k) {
#ifdef ALIFE_NON_COMPILATION
  DureeEcologique t = n;
#else
  DureeEcologique t = vers_ecologique(n, k);
#endif
  return t;
}

}  // namespace alife::core::tests::non_compilation
