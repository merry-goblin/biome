// SPDX-License-Identifier: MIT
#include "alife/sched/lots.hpp"

#include <cstddef>
#include <stdexcept>

// Contrat : alife/sched/lots.hpp, et fiche T0.9, section 1.
//
// Squelettes (T0.9), à remplacer par l'implémenteur : le constructeur ne vérifie rien ; nombre_lots
// rend toujours 0 ; lot lève std::runtime_error, qu'aucun contrat de la brique n'emploie.

namespace alife::sched {

Decoupage::Decoupage(std::size_t /*nombre_elements*/, std::size_t /*taille_lot*/) {}

std::size_t Decoupage::nombre_lots() const noexcept {
  return 0;
}

Lot Decoupage::lot(std::size_t /*numero*/) const {
  throw std::runtime_error("alife::sched, lots : non implémenté (T0.9)");
}

}  // namespace alife::sched
