// SPDX-License-Identifier: MIT
// Critère C12, cas NC5 (tranche T0.4, interface N) : initialiser une énergie par un nombre, par
// conversion implicite, ne compile pas (constructeur explicite).
//   - variante interdite (ALIFE_NON_COMPILATION définie) : Energie e = 2.0; ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : Energie e{2.0}; .
// Une seule initialisation diffère entre les deux variantes.

#include "alife/core/quantity.hpp"

namespace alife::core::tests::non_compilation {

Energy nc5_energy_from_number() {
#ifdef ALIFE_NON_COMPILATION
  Energy e = 2.0;
#else
  Energy e{2.0};
#endif
  return e;
}

}  // namespace alife::core::tests::non_compilation
