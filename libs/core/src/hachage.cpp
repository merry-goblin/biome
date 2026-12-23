// SPDX-License-Identifier: MIT
#include "alife/core/hachage.hpp"

#include <cstdint>

// Contrat : alife/core/hachage.hpp, et fiche T0.7, section 1.
//
// Squelette (T0.7), à remplacer par l'implémenteur : le hash vaut toujours 0.

namespace alife::core {

std::uint64_t HacheurEtat::valeur() const noexcept {
  return 0;
}

}  // namespace alife::core
