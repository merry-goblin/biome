// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>

// Lots de taille fixe (tranche T0.9, ADR-0048). Contrat complet : fiche de tranche
// « conception/07 Tranches/T0.9 - Horloges, phases, parallélisme.md », section 1.
//
// Une boucle parallèle coupe ses éléments en lots ; chaque lot est calculé par un seul thread. Les
// lots ne dépendent que du nombre d'éléments et de la taille de lot, jamais du nombre de threads :
// c'est ce qui donne la même somme en flottant avec 1 ou 16 threads.
//
// La taille de lot fait partie de la simulation : la changer change les derniers bits des sommes en
// flottant, donc, à la longue, les trajectoires et les hash de référence. C'est une constante du
// code de chaque système, jamais calculée d'après la machine. Ordre de grandeur : un lot doit
// représenter au moins 10 à 30 microsecondes de calcul (un millier d'éléments légers, quelques
// cerveaux).

namespace alife::sched {

/// Éléments consécutifs d'un lot : du rang `debut` (compris) au rang `fin` (non compris). Un lot
/// contient toujours au moins un élément.
struct Chunk {
  std::size_t number{};  ///< 0 pour le premier lot, puis 1, 2…
  std::size_t start{};
  std::size_t end{};

  friend constexpr bool operator==(const Chunk&, const Chunk&) = default;
};

/// Découpage de `nombre_elements` éléments, de rangs 0, 1, 2…, en lots de `taille_lot` éléments ;
/// le dernier lot prend ce qui reste. Valeur légère, jamais modifiée après sa construction.
class Partition {
 public:
  /// Lève std::invalid_argument si taille_lot vaut 0. Toute autre valeur est acceptée : aucun
  /// élément (aucun lot), taille plus grande que le nombre d'éléments (un seul lot).
  Partition(std::size_t element_count, std::size_t chunk_size);

  /// Nombre d'éléments divisé par la taille de lot, arrondi à l'entier supérieur. Sert à préparer
  /// un tableau d'une case par lot, à remplir ensuite au rang Lot::numero.
  [[nodiscard]] std::size_t chunk_count() const noexcept;

  /// Le lot de ce numéro : debut = numero * taille_lot, et fin = debut + taille_lot, ou le nombre
  /// d'éléments s'il est plus petit. Lève std::out_of_range si numero >= nombre_lots().
  [[nodiscard]] Chunk chunk(std::size_t number) const;

 private:
  std::size_t element_count_;
  std::size_t chunk_size_;
  std::size_t chunk_count_;  // calculé une fois : une division par boucle, et non par lot
};

}  // namespace alife::sched
