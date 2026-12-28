// SPDX-License-Identifier: MIT
#pragma once

#include "alife/core/random.hpp"
#include "alife/sched/system.hpp"
#include "state.hpp"

// Mouvement du monde de particules (tranche T0.11). Privé à la brique ; formules : contrat de
// MondeParticules::avancer_jusqua.

namespace alife::world {

/// Change un peu la vitesse au hasard, avance, puis raccorde le tore ou rebondit sur les murs. Une
/// particule ne regarde pas les autres : tout se fait sur place, dans `appliquer`.
class MovementSystem final : public sched::System {
 public:
  explicit MovementSystem(State& state);

  void apply(const sched::Context& context) override;

 private:
  State& state_;
  core::Random random_;
};

}  // namespace alife::world
