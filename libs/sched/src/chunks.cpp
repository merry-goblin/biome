// SPDX-License-Identifier: MIT
#include "alife/sched/chunks.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>

// Contrat : alife/sched/chunks.hpp, et fiche T0.9, section 1 (table L).
//
// Aucun calcul ne déborde, jusqu'à 2^64 - 1 éléments : l'arrondi à l'entier supérieur n'ajoute rien
// au nombre d'éléments, et le début d'un lot qui existe est plus petit que lui.

namespace alife::sched {

namespace {

[[noreturn]] void reject_number(std::size_t number, std::size_t chunk_count) {
  throw std::out_of_range("alife::sched, lots : lot " + std::to_string(number) +
                          " demandé, sur un découpage de " + std::to_string(chunk_count) +
                          " lot(s) numérotés à partir de 0");
}

std::size_t count_chunks(std::size_t element_count, std::size_t chunk_size) {
  if (chunk_size == 0) {
    throw std::invalid_argument("alife::sched, lots : la taille de lot doit être d'au moins 1");
  }
  return element_count / chunk_size + (element_count % chunk_size == 0 ? 0U : 1U);
}

}  // namespace

Partition::Partition(std::size_t element_count, std::size_t chunk_size)
    : element_count_{element_count},
      chunk_size_{chunk_size},
      chunk_count_{count_chunks(element_count, chunk_size)} {}

std::size_t Partition::chunk_count() const noexcept {
  return chunk_count_;
}

Chunk Partition::chunk(std::size_t number) const {
  if (number >= chunk_count_) {
    reject_number(number, chunk_count_);
  }
  const std::size_t start = number * chunk_size_;
  return {number, start, start + (std::min)(chunk_size_, element_count_ - start)};
}

}  // namespace alife::sched
