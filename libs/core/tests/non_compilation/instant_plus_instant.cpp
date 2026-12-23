// SPDX-License-Identifier: MIT
// Critère C17 (tranche T0.7, table NC) : additionner deux instants ne compile pas.
//   - variante interdite (ALIFE_NON_COMPILATION définie) : instant + instant ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : instant + pas.
// Une seule expression diffère entre les deux variantes.

#include "alife/core/temps.hpp"

namespace alife::core::tests::non_compilation {

Instant c17_instant_plus_instant(Instant a, [[maybe_unused]] Instant b, [[maybe_unused]] Pas p) {
#ifdef ALIFE_NON_COMPILATION
  return a + b;
#else
  return a + p;
#endif
}

}  // namespace alife::core::tests::non_compilation
