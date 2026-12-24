// SPDX-License-Identifier: MIT
#include "alife/sched/systeme.hpp"

#include <cstdint>
#include <stdexcept>

#include "alife/core/aleatoire.hpp"
#include "alife/core/temps.hpp"

// Contrat : alife/sched/systeme.hpp, et fiche T0.9, section 1.
//
// Squelettes (T0.9), à remplacer par l'implémenteur : nombre_sous_pas rend toujours 0 ; sous_pas et
// les deux boucles lèvent std::runtime_error, qu'aucun contrat de la brique n'emploie. Définitifs :
// les quatre autres accesseurs du contexte, et les trois phases par défaut, qui ne font rien.

namespace alife::sched {

Contexte::Contexte(core::Instant maintenant_du_pas, core::NumeroPas numero_du_pas,
                   core::Pas periode_du_pas, core::Pas periode_des_sous_pas) noexcept
    : maintenant_{maintenant_du_pas},
      numero_{numero_du_pas},
      periode_{periode_du_pas},
      periode_fine_{periode_des_sous_pas} {}

core::Instant Contexte::maintenant() const noexcept {
  return maintenant_;
}

core::NumeroPas Contexte::numero() const noexcept {
  return numero_;
}

core::Pas Contexte::periode() const noexcept {
  return periode_;
}

core::Pas Contexte::periode_fine() const noexcept {
  return periode_fine_;
}

std::uint64_t Contexte::nombre_sous_pas() const noexcept {
  return 0;
}

core::NumeroPas Contexte::sous_pas(std::uint64_t /*rang*/) const {
  non_implemente();
}

void Contexte::non_implemente() {
  throw std::runtime_error("alife::sched, contexte : non implémenté (T0.9)");
}

void Systeme::preparer(const Contexte& /*contexte*/) {}

void Systeme::resoudre(const Contexte& /*contexte*/) {}

void Systeme::appliquer(const Contexte& /*contexte*/) {}

}  // namespace alife::sched
