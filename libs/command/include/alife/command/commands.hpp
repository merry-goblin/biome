// SPDX-License-Identifier: MIT
#pragma once

#include <variant>

#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"
#include "alife/world/particles.hpp"

// Commandes : ce qu'on peut demander au monde (tranche T0.11, ADR-0050). De simples données : un
// scénario les lit dans un fichier, un visualiseur les fabrique d'un clic, un test les écrit. Rien
// n'est vérifié ici ; c'est le monde qui accepte ou refuse, au moment de les appliquer.

namespace alife::command {

/// Voir world::MondeParticules::ajouter.
struct AjouterParticule {
  core::Vec2<float> position{};
  core::Vec2<float> vitesse{};
  core::Energie energie{};

  friend bool operator==(const AjouterParticule&, const AjouterParticule&) = default;
};

/// Voir world::MondeParticules::retirer.
struct RetirerParticule {
  core::IdEntite id{};

  friend bool operator==(const RetirerParticule&, const RetirerParticule&) = default;
};

/// Voir world::MondeParticules::regler.
struct ModifierParametre {
  world::Parametre parametre{};
  double valeur{};

  friend bool operator==(const ModifierParametre&, const ModifierParametre&) = default;
};

/// Une commande. Au palier 1, d'autres s'ajouteront à la liste ; Simulation n'en dépend pas.
using Commande = std::variant<AjouterParticule, RetirerParticule, ModifierParametre>;

}  // namespace alife::command
