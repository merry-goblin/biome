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
class SystemeEchange final : public sched::Systeme {
 public:
  explicit SystemeEchange(Etat& etat);

  void preparer(const sched::Contexte& contexte) override;
  void resoudre(const sched::Contexte& contexte) override;

 private:
  /// Ce que i donne à j ; négatif si c'est j qui donne. Les particules sont désignées par leur rang
  /// dans l'état, jamais par leur identifiant : après un retrait, les deux diffèrent.
  struct Transfert {
    std::size_t rang_i{};
    std::size_t rang_j{};
    core::Energie quantite{};
  };

  /// Ce qu'écrit un lot.
  struct Case {
    std::vector<spatial::Resultat> voisines{};  ///< d'une seule particule ; tableau réemployé
    std::vector<Transfert> transferts{};        ///< de toutes celles du lot, dans l'ordre
  };

  void indexer(float portee);

  Etat& etat_;
  float portee_indexee_;  ///< celle qui a donné la taille des cellules de l'index
  spatial::Index index_;

  // Tableaux de travail, réemployés d'un pas à l'autre. `preparer` leur donne exactement la taille
  // du pas en cours : ni lui ni `resoudre` ne peuvent donc y trouver une case d'un pas précédent,
  // même après des retraits.
  std::vector<spatial::Element> elements_{};    ///< par particule
  std::vector<std::size_t> nombre_voisines_{};  ///< par particule
  std::vector<Case> cases_{};                   ///< par lot
};

}  // namespace alife::world
