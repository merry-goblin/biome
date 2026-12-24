// SPDX-License-Identifier: MIT
#include "alife/sched/ordonnanceur.hpp"

#include <cstddef>
#include <stdexcept>

#include "alife/core/temps.hpp"

// Contrat : alife/sched/ordonnanceur.hpp, et fiche T0.9, section 1.
//
// Squelettes (T0.9), à remplacer par l'implémenteur : le constructeur ne vérifie rien et ne crée
// aucun thread ; maintenant rend toujours 0 ; ajouter et avancer_jusqua lèvent std::runtime_error,
// qu'aucun contrat de la brique n'emploie.

namespace alife::sched {

namespace {

[[noreturn]] void non_implemente() {
  throw std::runtime_error("alife::sched, ordonnanceur : non implémenté (T0.9)");
}

}  // namespace

class Ordonnanceur::Interne {};

Ordonnanceur::Ordonnanceur(std::size_t /*nb_threads*/) {}

Ordonnanceur::~Ordonnanceur() = default;

void Ordonnanceur::ajouter(const Inscription& /*inscription*/, Systeme& /*systeme*/) {
  non_implemente();
}

void Ordonnanceur::avancer_jusqua(core::Instant /*fin*/) {
  non_implemente();
}

core::Instant Ordonnanceur::maintenant() const noexcept {
  return core::Instant{};
}

}  // namespace alife::sched
