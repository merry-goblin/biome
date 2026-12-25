// SPDX-License-Identifier: MIT
#pragma once

#include "alife/core/aleatoire.hpp"
#include "alife/sched/systeme.hpp"
#include "etat.hpp"

// Mouvement du monde de particules (tranche T0.11). Privé à la brique ; formules : contrat de
// MondeParticules::avancer_jusqua.

namespace alife::world {

/// Change un peu la vitesse au hasard, avance, puis raccorde le tore ou rebondit sur les murs. Une
/// particule ne regarde pas les autres : tout se fait sur place, dans `appliquer`.
class SystemeMouvement final : public sched::Systeme {
 public:
  explicit SystemeMouvement(Etat& etat);

  void appliquer(const sched::Contexte& contexte) override;

 private:
  Etat& etat_;
  core::Aleatoire aleatoire_;
};

}  // namespace alife::world
