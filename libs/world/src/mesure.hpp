// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <cstddef>

#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/sched/systeme.hpp"
#include "etat.hpp"

// Mesures du monde de particules (tranche T0.11). Privé à la brique ; noms, unités et champs :
// contrat de MondeParticules.

namespace alife::world {

/// Mesure l'état avant tout autre système, et note les ajouts et les retraits. Ne lit l'état qu'en
/// constante : mesurer ne peut rien y changer.
class SystemeMesure final : public sched::Systeme {
 public:
  /// Déclare les quatre séries et les deux types d'événements du monde. Lève std::invalid_argument
  /// si le registre contient déjà l'un des six noms ; il n'a alors pas changé.
  SystemeMesure(const Etat& etat, metrics::Registre& registre);

  void preparer(const sched::Contexte& contexte) override;
  void resoudre(const sched::Contexte& contexte) override;

  void noter_ajout(core::Instant instant, const Particule& particule);
  void noter_retrait(core::Instant instant, const Particule& particule);

 private:
  struct Definitions {
    std::array<metrics::DefinitionSerie, 4> series;
    std::array<metrics::DefinitionEvenements, 2> evenements;
  };

  /// Les définitions, une fois vérifié qu'aucun de leurs noms n'est pris dans ce registre.
  static Definitions definitions_libres(const metrics::Registre& registre,
                                        core::Pas periode_des_mesures);

  /// `definitions` vient de definitions_libres : c'est la seule façon d'arriver aux déclarations,
  /// qui ne peuvent donc plus être refusées une fois commencées.
  SystemeMesure(const Etat& etat, metrics::Registre& registre, const Definitions& definitions);

  const Etat& etat_;
  metrics::Serie& energie_totale_;
  metrics::Serie& energie_reservoir_;
  metrics::Serie& nombre_particules_;
  metrics::Serie& particules_hors_monde_;
  metrics::Evenements& ajouts_;
  metrics::Evenements& retraits_;

  // Calculés par lots dans `preparer`, donnés au registre par `resoudre`.
  core::Energie total_{};
  std::size_t hors_monde_{};
};

}  // namespace alife::world
