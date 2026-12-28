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
struct AddParticle {
  core::Vec2<float> position{};
  core::Vec2<float> velocity{};
  core::Energy energy{};

  friend bool operator==(const AddParticle&, const AddParticle&) = default;
};

/// Voir world::MondeParticules::retirer.
struct RemoveParticle {
  core::EntityId id{};

  friend bool operator==(const RemoveParticle&, const RemoveParticle&) = default;
};

/// Voir world::MondeParticules::regler.
struct SetParameter {
  world::Parameter parameter{};
  double value{};

  friend bool operator==(const SetParameter&, const SetParameter&) = default;
};

/// Une commande. Au palier 1, d'autres s'ajouteront à la liste ; Simulation n'en dépend pas.
using Command = std::variant<AddParticle, RemoveParticle, SetParameter>;

}  // namespace alife::command
