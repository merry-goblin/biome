// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <vector>

#include "alife/core/quantity.hpp"
#include "alife/sched/system.hpp"
#include "alife/spatial/spatial_index.hpp"
#include "state.hpp"

// Échange d'énergie du monde de particules (tranche T0.11). Privé à la brique ; formules : contrat
// de MondeParticules::avancer_jusqua.

namespace alife::world {

/// Deux particules proches s'échangent de l'énergie. Toutes les quantités se calculent d'abord,
/// d'après les énergies d'avant (`preparer`, par lots) ; elles s'appliquent ensuite, paire par
/// paire, dans un ordre fixe (`resoudre`, un seul thread).
class ExchangeSystem final : public sched::System {
 public:
  explicit ExchangeSystem(State& state);

  void prepare(const sched::Context& context) override;
  void resolve(const sched::Context& context) override;

 private:
  /// Ce que i donne à j ; négatif si c'est j qui donne. Les particules sont désignées par leur rang
  /// dans l'état, jamais par leur identifiant : après un retrait, les deux diffèrent.
  struct Transfer {
    std::size_t index_i{};
    std::size_t index_j{};
    core::Energy amount{};
  };

  /// Ce qu'écrit un lot.
  struct Slot {
    std::vector<spatial::Result> neighbors{};  ///< d'une seule particule ; tableau réemployé
    std::vector<Transfer> transfers{};         ///< de toutes celles du lot, dans l'ordre
  };

  void rebuild_index(float range);

  State& state_;
  float indexed_range_;  ///< celle qui a donné la taille des cellules de l'index
  spatial::SpatialIndex spatial_index_;

  // Tableaux de travail, réemployés d'un pas à l'autre. `preparer` leur donne exactement la taille
  // du pas en cours : ni lui ni `resoudre` ne peuvent donc y trouver une case d'un pas précédent,
  // même après des retraits.
  std::vector<spatial::Element> elements_{};    ///< par particule
  std::vector<std::size_t> neighbor_counts_{};  ///< par particule
  std::vector<Slot> slots_{};                   ///< par lot
};

}  // namespace alife::world
