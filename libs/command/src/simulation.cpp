// SPDX-License-Identifier: MIT
#include "alife/command/simulation.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "alife/command/commandes.hpp"
#include "alife/core/temps.hpp"
#include "alife/world/particules.hpp"

// Contrat : alife/command/simulation.hpp, et fiche T0.11, section 1 (tables D, J et E).

namespace alife::command {

namespace {

// Une fonction par commande : le reste du fichier ne sait pas ce qu'une commande contient. Une
// commande ajoutée à la liste sans la sienne ne compile pas.

world::Reponse executer(world::MondeParticules& monde, const AjouterParticule& ajout) {
  return monde.ajouter(ajout.position, ajout.vitesse, ajout.energie);
}

world::Reponse executer(world::MondeParticules& monde, const RetirerParticule& retrait) {
  return monde.retirer(retrait.id);
}

world::Reponse executer(world::MondeParticules& monde, const ModifierParametre& reglage) {
  return monde.regler(reglage.parametre, reglage.valeur);
}

}  // namespace

Simulation::Simulation(const world::Depart& depart, std::size_t nb_threads,
                       metrics::Registre* registre)
    : monde_{depart, nb_threads, registre} {}

void Simulation::soumettre(core::Instant instant, const Commande& commande) {
  const core::Instant atteint = monde_.maintenant();
  if (instant < atteint) {
    throw std::invalid_argument("alife::command, simulation : commande datée de " +
                                std::to_string(instant.microsecondes()) +
                                " µs, mais la simulation en est déjà à " +
                                std::to_string(atteint.microsecondes()) + " µs");
  }
  if (instant == atteint) {
    // Aucune autre n'attend à cette date : elle ne passe devant personne.
    appliquer(commande);
  } else {
    attentes_.emplace(instant, commande);
  }
}

void Simulation::avancer_jusqua(core::Instant fin) {
  while (!attentes_.empty() && attentes_.begin()->first <= fin) {
    const auto prochaine = attentes_.extract(attentes_.begin());
    monde_.avancer_jusqua(prochaine.key());
    appliquer(prochaine.mapped());
  }
  // Si `fin` est dans le passé, aucune commande n'était à appliquer, et c'est le monde qui refuse.
  monde_.avancer_jusqua(fin);
}

const world::MondeParticules& Simulation::monde() const noexcept {
  return monde_;
}

const std::vector<Entree>& Simulation::journal() const noexcept {
  return journal_;
}

void Simulation::appliquer(const Commande& commande) {
  const world::Reponse reponse =
      std::visit([this](const auto& une) { return executer(monde_, une); }, commande);
  journal_.push_back({monde_.maintenant(), commande, reponse});
}

}  // namespace alife::command
