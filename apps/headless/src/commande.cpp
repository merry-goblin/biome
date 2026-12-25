// SPDX-License-Identifier: MIT
#include "alife/headless/commande.hpp"

#include <ostream>
#include <span>
#include <stdexcept>

// Contrat : alife/headless/commande.hpp, et fiche T0.12, section 1.

namespace alife::headless {

int executer_commande(std::span<const char* const> /*arguments*/, std::ostream& /*sortie*/,
                      std::ostream& /*erreurs*/) {
  throw std::runtime_error("alife::headless, commande : non implémenté (T0.12)");
}

}  // namespace alife::headless
