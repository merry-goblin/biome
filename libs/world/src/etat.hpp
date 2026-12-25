// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/world/particules.hpp"

// État du monde de particules : ce que ses systèmes et ses modifications se partagent (tranche
// T0.11). Privé à la brique ; les contrats sont dans alife/world/particules.hpp.

namespace alife::world {

/// Tout ce qui change au cours du temps, l'instant excepté (il est dans l'ordonnanceur), et le
/// départ, qui ne change jamais. Ni copiable ni déplaçable : les systèmes gardent son adresse.
struct Etat {
  /// L'état à l'instant 0. Lève std::invalid_argument si le départ est refusé
  /// (MondeParticules::MondeParticules).
  explicit Etat(const Depart& depart_du_monde);

  Etat(const Etat&) = delete;
  Etat& operator=(const Etat&) = delete;
  Etat(Etat&&) = delete;
  Etat& operator=(Etat&&) = delete;
  ~Etat() = default;

  Depart depart;
  Parametres parametres;  ///< les paramètres courants
  core::Energie reservoir;
  std::vector<Particule> particules{};  ///< par identifiant croissant, toujours
  core::GenerateurIds identifiants{};
};

/// Domaine d'un paramètre, écrit dans Parametres, et le champ qui le porte. Le départ et les
/// réglages se jugent d'après la même liste.
struct Domaine {
  const char* nom{};
  double Parametres::*champ{};
  double maximum{};  ///< compris ; le minimum est toujours 0

  /// Faux pour un NaN : toute comparaison avec lui est fausse.
  [[nodiscard]] bool contient(double valeur) const noexcept {
    return valeur >= 0.0 && valeur <= maximum;
  }
};

/// Domaine de ce paramètre ; nullptr si la valeur n'est pas dans l'énumération (un entier converti
/// de force).
[[nodiscard]] const Domaine* domaine_de(Parametre parametre) noexcept;

}  // namespace alife::world
