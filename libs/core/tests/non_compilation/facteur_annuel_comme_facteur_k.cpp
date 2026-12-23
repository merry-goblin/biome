// SPDX-License-Identifier: MIT
// Critère C17 (tranche T0.7, table NC) : convertir une durée avec le facteur annuel, au lieu du
// facteur K, ne compile pas.
//   - variante interdite (ALIFE_NON_COMPILATION définie) : vers_ecologique(d, facteur annuel) ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : vers_ecologique(d, facteur K).
// Un seul argument diffère entre les deux variantes.

#include "alife/core/calendrier.hpp"
#include "alife/core/quantite.hpp"

namespace alife::core::tests::non_compilation {

DureeEcologique c17_facteur_annuel_comme_facteur_k(DureeNeuronale d, const Calendrier& c) {
#ifdef ALIFE_NON_COMPILATION
  return vers_ecologique(d, c.facteur_annuel());
#else
  return vers_ecologique(d, c.facteur_k());
#endif
}

}  // namespace alife::core::tests::non_compilation
