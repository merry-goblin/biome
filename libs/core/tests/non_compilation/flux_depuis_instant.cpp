// SPDX-License-Identifier: MIT
// Critère C17 (tranche T0.7, table NC) : ouvrir un flux aléatoire avec un instant, au lieu d'un
// numéro de pas, ne compile pas.
//   - variante interdite (ALIFE_NON_COMPILATION définie) : flux(id, usage, t) ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : flux(id, usage, numero_pas(t, p)).
// Un seul argument diffère entre les deux variantes.

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"

namespace alife::core::tests::non_compilation {

FluxAleatoire c17_flux_depuis_instant(const Aleatoire& aleatoire, IdEntite id, Usage usage,
                                      Instant t, [[maybe_unused]] Pas p) {
#ifdef ALIFE_NON_COMPILATION
  return aleatoire.flux(id, usage, t);
#else
  return aleatoire.flux(id, usage, numero_pas(t, p));
#endif
}

}  // namespace alife::core::tests::non_compilation
