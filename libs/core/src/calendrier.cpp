// SPDX-License-Identifier: MIT
#include "alife/core/calendrier.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>

// Contrat : alife/core/calendrier.hpp, et fiche T0.7, section 1 (tables E, J et F).
// Sources : ADR-0019 (deux paramètres, quatre saisons égales, calendrier par défaut), ADR-0029
// (facteurs K et f_an) ; contrôles de débordement : fiche « conception/08 Références/SplitMix64 et
// hacheur 64 bits.md », question 7.

namespace alife::core {

namespace {

/// Jour réel, 86 400 s : jour simulé le plus long, et numérateur de K.
constexpr Pas jour_reel{86'400'000'000};

constexpr double jours_reels_par_an = 365.0;

constexpr std::int64_t saisons_par_an = 4;

}  // namespace

Calendrier::Calendrier() : Calendrier{Pas{240'000'000}, 24} {}

Calendrier::Calendrier(Pas duree, std::int64_t jours) : duree_jour_{duree}, jours_par_an_{jours} {
  if (duree > jour_reel) {
    throw std::invalid_argument("Calendrier : un jour ne peut pas durer plus de 86 400 secondes");
  }
  if (jours < 1 || jours % saisons_par_an != 0) {
    throw std::invalid_argument(
        "Calendrier : le nombre de jours par an doit être un multiple de 4 strictement positif");
  }
}

Pas Calendrier::duree_jour() const noexcept {
  return duree_jour_;
}

std::int64_t Calendrier::jours_par_an() const noexcept {
  return jours_par_an_;
}

Date Calendrier::date(Instant instant) const noexcept {
  const std::int64_t microsecondes_par_jour = duree_jour_.microsecondes();
  const std::int64_t jour = instant.microsecondes() / microsecondes_par_jour;
  const std::int64_t depuis_minuit = instant.microsecondes() % microsecondes_par_jour;
  const std::int64_t jour_de_l_annee = jour % jours_par_an_;
  // Diviser par la longueur d'une saison, et non calculer 4 * jour_de_l_annee / jours_par_an_ : le
  // produit déborderait pour une année démesurée. Les saisons étant égales, le quotient va de 0
  // à 3.
  const std::int64_t jours_par_saison = jours_par_an_ / saisons_par_an;
  return {.jour = jour,
          .annee = jour / jours_par_an_,
          .jour_de_l_annee = jour_de_l_annee,
          .saison = static_cast<Saison>(jour_de_l_annee / jours_par_saison),
          // Jamais 1 : les deux nombres sont exacts en double (un jour fait moins de 2^53 µs).
          .fraction_du_jour =
              static_cast<double>(depuis_minuit) / static_cast<double>(microsecondes_par_jour)};
}

Instant Calendrier::debut_jour(std::int64_t numero) const {
  if (numero < 0) {
    throw std::invalid_argument("Calendrier::debut_jour : numéro de jour négatif");
  }
  if (numero > (std::numeric_limits<std::int64_t>::max)() / duree_jour_.microsecondes()) {
    throw std::overflow_error("Calendrier::debut_jour : début supérieur à 2^63 - 1 microsecondes");
  }
  return Instant{numero * duree_jour_.microsecondes()};
}

// K = jour réel / jour simulé (ADR-0019, ADR-0029).
FacteurK Calendrier::facteur_k() const {
  return FacteurK{static_cast<double>(jour_reel.microsecondes()) /
                  static_cast<double>(duree_jour_.microsecondes())};
}

// f_an = 365 / jours par an (ADR-0029, point 3).
FacteurAnnuel Calendrier::facteur_annuel() const {
  return FacteurAnnuel{jours_reels_par_an / static_cast<double>(jours_par_an_)};
}

}  // namespace alife::core
