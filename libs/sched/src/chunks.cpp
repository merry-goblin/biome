// SPDX-License-Identifier: MIT
#include "alife/sched/chunks.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>

// Contrat : alife/sched/lots.hpp, et fiche T0.9, section 1 (table L).
//
// Aucun calcul ne déborde, jusqu'à 2^64 - 1 éléments : l'arrondi à l'entier supérieur n'ajoute rien
// au nombre d'éléments, et le début d'un lot qui existe est plus petit que lui.

namespace alife::sched {

namespace {

[[noreturn]] void refuser_numero(std::size_t numero, std::size_t nombre_lots) {
  throw std::out_of_range("alife::sched, lots : lot " + std::to_string(numero) +
                          " demandé, sur un découpage de " + std::to_string(nombre_lots) +
                          " lot(s) numérotés à partir de 0");
}

std::size_t compter_lots(std::size_t nombre_elements, std::size_t taille_lot) {
  if (taille_lot == 0) {
    throw std::invalid_argument("alife::sched, lots : la taille de lot doit être d'au moins 1");
  }
  return nombre_elements / taille_lot + (nombre_elements % taille_lot == 0 ? 0U : 1U);
}

}  // namespace

Decoupage::Decoupage(std::size_t nombre_elements, std::size_t taille_lot)
    : nombre_elements_{nombre_elements},
      taille_lot_{taille_lot},
      nombre_lots_{compter_lots(nombre_elements, taille_lot)} {}

std::size_t Decoupage::nombre_lots() const noexcept {
  return nombre_lots_;
}

Lot Decoupage::lot(std::size_t numero) const {
  if (numero >= nombre_lots_) {
    refuser_numero(numero, nombre_lots_);
  }
  const std::size_t debut = numero * taille_lot_;
  return {numero, debut, debut + (std::min)(taille_lot_, nombre_elements_ - debut)};
}

}  // namespace alife::sched
