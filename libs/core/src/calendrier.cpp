// SPDX-License-Identifier: MIT
#include "alife/core/calendrier.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>

// Contrat : alife/core/calendrier.hpp, et fiche T0.7, section 1.
//
// Squelettes (T0.7), à remplacer par l'implémenteur : le constructeur garde les paramètres sans
// les vérifier ; date rend une date toujours fausse (numéros négatifs, fraction NaN) ; les autres
// calculs lèvent std::logic_error. Le calendrier par défaut et les deux accesseurs sont définitifs.

namespace alife::core {

namespace {

[[noreturn]] void non_implemente() {
  throw std::logic_error("alife::core, calendrier : non implémenté (T0.7)");
}

}  // namespace

Calendrier::Calendrier() : Calendrier{Pas{240'000'000}, 24} {}

Calendrier::Calendrier(Pas duree, std::int64_t jours) : duree_jour_{duree}, jours_par_an_{jours} {}

Pas Calendrier::duree_jour() const noexcept {
  return duree_jour_;
}

std::int64_t Calendrier::jours_par_an() const noexcept {
  return jours_par_an_;
}

Date Calendrier::date(Instant /*instant*/) const noexcept {
  return {.jour = -1,
          .annee = -1,
          .jour_de_l_annee = -1,
          .saison = static_cast<Saison>(255),
          .fraction_du_jour = std::numeric_limits<double>::quiet_NaN()};
}

Instant Calendrier::debut_jour(std::int64_t /*numero*/) const {
  non_implemente();
}

FacteurK Calendrier::facteur_k() const {
  non_implemente();
}

FacteurAnnuel Calendrier::facteur_annuel() const {
  non_implemente();
}

}  // namespace alife::core
