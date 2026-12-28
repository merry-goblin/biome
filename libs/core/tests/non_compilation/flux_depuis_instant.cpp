// SPDX-License-Identifier: MIT
// Critère C17 (tranche T0.7, table NC) : ouvrir un flux aléatoire avec un instant, au lieu d'un
// numéro de pas, ne compile pas.
//   - variante interdite (ALIFE_NON_COMPILATION définie) : stream(id, usage, t) ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : stream(id, usage, step_number(t, p)).
// Un seul argument diffère entre les deux variantes.

#include "alife/core/entity_id.hpp"
#include "alife/core/random.hpp"
#include "alife/core/time.hpp"

namespace alife::core::tests::non_compilation {

RandomStream c17_stream_from_instant(const Random& random, EntityId id, Usage usage, Instant t,
                                     [[maybe_unused]] Step p) {
#ifdef ALIFE_NON_COMPILATION
  return random.stream(id, usage, t);
#else
  return random.stream(id, usage, step_number(t, p));
#endif
}

}  // namespace alife::core::tests::non_compilation
