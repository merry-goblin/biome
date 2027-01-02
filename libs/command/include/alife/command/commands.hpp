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

/// Voir world::ParticleWorld::add.
struct AddParticle {
  core::Vec2<float> position{};
  core::Vec2<float> velocity{};
  core::Energy energy{};

  friend bool operator==(const AddParticle&, const AddParticle&) = default;
};

/// Voir world::ParticleWorld::remove.
struct RemoveParticle {
  core::EntityId id{};

  friend bool operator==(const RemoveParticle&, const RemoveParticle&) = default;
};

/// Voir world::ParticleWorld::set_parameter.
struct SetParameter {
  world::Parameter parameter{};
  double value{};

  friend bool operator==(const SetParameter&, const SetParameter&) = default;
};

/// Une commande pour le monde de particules. Un autre monde a son propre type (ADR-0055).
using Command = std::variant<AddParticle, RemoveParticle, SetParameter>;

/// Fait faire cette commande au monde, aussitôt, à l'instant qu'il a atteint, et rend sa réponse :
/// ParticleWorld::add, remove ou set_parameter. C'est ce que demande BasicSimulation
/// (basic_simulation.hpp) ; une application passe par elle, qui tient le journal.
world::Response execute(world::ParticleWorld& world, const Command& command);

}  // namespace alife::command
