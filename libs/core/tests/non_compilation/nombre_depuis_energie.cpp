// SPDX-License-Identifier: MIT
// Critère C12, cas NC6 (tranche T0.4, interface N) : initialiser un nombre par une énergie, par
// conversion implicite, ne compile pas (valeur() est la seule façon d'obtenir un nombre).
//   - variante interdite (ALIFE_NON_COMPILATION définie) : double x = e; ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : double x = e.valeur(); .
// Une seule expression diffère entre les deux variantes.

#include "alife/core/quantite.hpp"

namespace alife::core::tests::non_compilation {

double nc6_nombre_depuis_energie(Energie e) {
#ifdef ALIFE_NON_COMPILATION
  double x = e;
#else
  double x = e.valeur();
#endif
  return x;
}

}  // namespace alife::core::tests::non_compilation
