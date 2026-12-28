// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/world/particles.hpp"

// État du monde de particules : ce que ses systèmes et ses modifications se partagent (tranche
// T0.11). Privé à la brique ; les contrats sont dans alife/world/particules.hpp.

namespace alife::world {

/// Tout ce qui change au cours du temps, l'instant excepté (il est dans l'ordonnanceur), et le
/// départ, qui ne change jamais. Ni copiable ni déplaçable : les systèmes gardent son adresse.
struct State {
  /// L'état à l'instant 0. Lève std::invalid_argument si le départ est refusé
  /// (MondeParticules::MondeParticules).
  explicit State(const Setup& world_setup);

  State(const State&) = delete;
  State& operator=(const State&) = delete;
  State(State&&) = delete;
  State& operator=(State&&) = delete;
  ~State() = default;

  Setup setup;
  Parameters parameters;  ///< les paramètres courants
  core::Energy reservoir;
  std::vector<Particle> particles{};  ///< par identifiant croissant, toujours
  core::IdGenerator ids{};
};

/// Domaine d'un paramètre, écrit dans Parametres, et le champ qui le porte. Le départ et les
/// réglages se jugent d'après la même liste.
struct Domain {
  const char* name{};
  double Parameters::*field{};
  double maximum{};  ///< compris ; le minimum est toujours 0

  /// Faux pour un NaN : toute comparaison avec lui est fausse.
  [[nodiscard]] bool contains(double value) const noexcept {
    return value >= 0.0 && value <= maximum;
  }
};

/// Domaine de ce paramètre ; nullptr si la valeur n'est pas dans l'énumération (un entier converti
/// de force).
[[nodiscard]] const Domain* domain_of(Parameter parameter) noexcept;

}  // namespace alife::world
