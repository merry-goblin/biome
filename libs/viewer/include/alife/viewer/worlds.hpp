// SPDX-License-Identifier: MIT
#pragma once

#include <vector>

#include "alife/command/commands.hpp"
#include "alife/core/vector.hpp"
#include "alife/world/particles.hpp"

// Les mondes que biome-viewer sait ouvrir en attendant les scénarios (tranche T1.2 ; T1.3 ouvrira
// un fichier). Seulement des départs : rien n'est simulé ici.

namespace alife::viewer {

/// 400 particules, 30 × 30 m, en tore, graine 1. Énergie totale 2 000 J, 4 J au plus par particule.
/// Agitation 0 : chacune va tout droit, à sa vitesse tirée au départ, de -1 à 1 m/s sur chaque axe.
/// Avec l'agitation par défaut (0,1), elle tremblerait sur place : 0,2 m parcourus en dix secondes.
/// Le reste a les valeurs par défaut de world::Setup.
///
/// Mêmes effectif, côtés et énergies que « scenarios/p0/particles.toml », mais pas la même
/// simulation : l'agitation diffère, et ses événements n'y sont pas.
[[nodiscard]] world::Setup starting_world();

/// 11 000 particules, 100 × 100 m, en tore, graine 1, agitation 0 : autant de disques, aussi
/// serrés, que les plantes d'un monde `standard` (1,1 par m²). Énergie totale 50 000 J, 4 J au plus
/// par particule ; le reste par défaut.
[[nodiscard]] world::Setup crowded_world();

/// La mire : une petite scène dont chaque pixel se calcule à la main.
struct TestCard {
  /// 8 × 6 m, en tore, vide, graine 0 ; 100 J, 4 J au plus ; le reste par défaut.
  world::Setup setup;
  std::vector<command::Command> commands{};  ///< quatre AddParticle, à soumettre à l'instant 0
  core::Vec2<float> image_size{640.0F, 480.0F};
};

/// Particules, dans cet ordre, immobiles :
///   1 : (2 ; 1,5), 0 J ;  2 : (6 ; 1,5), 4 J ;  3 : (4 ; 4,5), 1 J ;  4 : (4,25 ; 4,5), 4 J.
/// La 4 recouvre une partie de la 3.
[[nodiscard]] TestCard test_card();

}  // namespace alife::viewer
