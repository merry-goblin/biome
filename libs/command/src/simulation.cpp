// SPDX-License-Identifier: MIT
#include "alife/command/simulation.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "alife/command/commandes.hpp"
#include "alife/core/temps.hpp"
#include "alife/world/particules.hpp"

// Contrat : alife/command/simulation.hpp, et fiche T0.11, section 1.
//
// Squelettes (T0.11), à remplacer par l'implémenteur : soumettre et avancer_jusqua lèvent
// std::runtime_error, qu'aucun contrat de la brique n'emploie. Tant que world n'est pas implémenté,
// son constructeur en lève déjà une : aucune simulation n'existe.

namespace alife::command {

namespace {

[[noreturn]] void non_implemente() {
  throw std::runtime_error("alife::command, simulation : non implémenté (T0.11)");
}

}  // namespace

Simulation::Simulation(const world::Depart& depart, std::size_t nb_threads,
                       metrics::Registre* registre)
    : monde_{depart, nb_threads, registre} {}

void Simulation::soumettre(core::Instant /*instant*/, const Commande& /*commande*/) {
  non_implemente();
}

void Simulation::avancer_jusqua(core::Instant /*fin*/) {
  non_implemente();
}

const world::MondeParticules& Simulation::monde() const noexcept {
  return monde_;
}

const std::vector<Entree>& Simulation::journal() const noexcept {
  return journal_;
}

}  // namespace alife::command
