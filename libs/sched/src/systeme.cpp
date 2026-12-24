// SPDX-License-Identifier: MIT
#include "alife/sched/systeme.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

#include "alife/core/aleatoire.hpp"
#include "alife/core/temps.hpp"
#include "alife/sched/lots.hpp"
#include "pool.hpp"

// Contrat : alife/sched/systeme.hpp, et fiche T0.9, section 1.

namespace alife::sched {

Contexte::Contexte(Pool& pool, core::Instant maintenant_du_pas, core::NumeroPas numero_du_pas,
                   core::Pas periode_du_pas, core::Pas periode_des_sous_pas) noexcept
    : pool_{&pool},
      maintenant_{maintenant_du_pas},
      numero_{numero_du_pas},
      periode_{periode_du_pas},
      periode_fine_{periode_des_sous_pas},
      nombre_sous_pas_{static_cast<std::uint64_t>(periode_du_pas.microsecondes() /
                                                  periode_des_sous_pas.microsecondes())} {}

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
  return nombre_sous_pas_;
}

core::NumeroPas Contexte::sous_pas(std::uint64_t rang) const {
  if (rang >= nombre_sous_pas_) {
    throw std::out_of_range("alife::sched, contexte : petit pas de rang " + std::to_string(rang) +
                            " demandé, sur " + std::to_string(nombre_sous_pas_) +
                            " numérotés à partir de 0");
  }
  // Aucun débordement : le pas commence avant 2^63 microsecondes et en dure moins de 2^63. Il finit
  // donc avant 2^64, et le numéro de son dernier petit pas est plus petit encore.
  return core::NumeroPas{numero_.valeur * nombre_sous_pas_ + rang};
}

void Contexte::exiger_boucles_permises() const {
  if (!boucles_permises_) {
    throw std::logic_error(
        "alife::sched, contexte : aucune boucle par lots dans la phase resoudre, qui est "
        "séquentielle ; la lancer dans preparer ou dans appliquer");
  }
}

void Contexte::executer(const Decoupage& decoupage, const void* action, Appel appeler) const {
  exiger_boucles_permises();
  pool_->executer(decoupage, action, appeler);
}

void Systeme::preparer(const Contexte& /*contexte*/) {}

void Systeme::resoudre(const Contexte& /*contexte*/) {}

void Systeme::appliquer(const Contexte& /*contexte*/) {}

}  // namespace alife::sched
