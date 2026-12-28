// SPDX-License-Identifier: MIT
// Critère C17 (tranche T0.7, table NC) : convertir une durée avec le facteur annuel, au lieu du
// facteur K, ne compile pas.
//   - variante interdite (ALIFE_NON_COMPILATION définie) : vers_ecologique(d, facteur annuel) ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : vers_ecologique(d, facteur K).
// Un seul argument diffère entre les deux variantes.

#include "alife/core/calendar.hpp"
#include "alife/core/quantity.hpp"

namespace alife::core::tests::non_compilation {

EcologicalDuration c17_annual_factor_as_k_factor(NeuralDuration d, const Calendar& c) {
#ifdef ALIFE_NON_COMPILATION
  return to_ecological(d, c.annual_factor());
#else
  return to_ecological(d, c.k_factor());
#endif
}

}  // namespace alife::core::tests::non_compilation
