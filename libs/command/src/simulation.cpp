// SPDX-License-Identifier: MIT
#include "alife/command/simulation.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "alife/command/commands.hpp"
#include "alife/core/time.hpp"
#include "alife/world/particles.hpp"

// Contrat : alife/command/simulation.hpp, et fiche T0.11, section 1 (tables D, J et E).

namespace alife::command {

namespace {

// Une fonction par commande : le reste du fichier ne sait pas ce qu'une commande contient. Une
// commande ajoutée à la liste sans la sienne ne compile pas.

world::Response execute(world::ParticleWorld& world, const AddParticle& addition) {
  return world.add(addition.position, addition.velocity, addition.energy);
}

world::Response execute(world::ParticleWorld& world, const RemoveParticle& removal) {
  return world.remove(removal.id);
}

world::Response execute(world::ParticleWorld& world, const SetParameter& change) {
  return world.set_parameter(change.parameter, change.value);
}

}  // namespace

Simulation::Simulation(const world::Setup& setup, std::size_t thread_count,
                       metrics::Registry* registry)
    : world_{setup, thread_count, registry} {}

void Simulation::submit(core::Instant instant, const Command& command) {
  const core::Instant reached = world_.now();
  if (instant < reached) {
    throw std::invalid_argument("alife::command, simulation : commande datée de " +
                                std::to_string(instant.microseconds()) +
                                " µs, mais la simulation en est déjà à " +
                                std::to_string(reached.microseconds()) + " µs");
  }
  // Aucune autre n'attend à cette date, sauf si la mémoire a manqué pour l'appliquer : la nouvelle
  // attend alors derrière elle.
  if (instant == reached && !pending_.contains(reached)) {
    apply(command);
  } else {
    pending_.emplace(instant, command);
  }
}

void Simulation::advance_to(core::Instant end) {
  while (!pending_.empty() && pending_.begin()->first <= end) {
    const auto next = pending_.begin();
    world_.advance_to(next->first);
    apply(next->second);
    pending_.erase(next);  // une fois faite seulement : un échec ne la perd pas
  }
  // Si `fin` est dans le passé, aucune commande n'était à appliquer, et c'est le monde qui refuse.
  world_.advance_to(end);
}

const world::ParticleWorld& Simulation::world() const noexcept {
  return world_;
}

const std::vector<JournalEntry>& Simulation::journal() const noexcept {
  return journal_;
}

// La ligne du journal d'abord : si la mémoire manque, le monde n'a pas changé. Si elle manque
// ensuite, il n'a pas changé non plus (particules.cpp), et la ligne s'en va. La commande est lue
// dans cette ligne, car `commande` peut être une entrée du journal, qui vient peut-être de se
// déplacer.
void Simulation::apply(const Command& command) {
  journal_.push_back({world_.now(), command, {}});
  JournalEntry& entry = journal_.back();
  try {
    entry.response =
        std::visit([this](const auto& item) { return execute(world_, item); }, entry.command);
  } catch (...) {
    journal_.pop_back();
    throw;
  }
}

}  // namespace alife::command
