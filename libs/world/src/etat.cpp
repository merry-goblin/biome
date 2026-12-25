// SPDX-License-Identifier: MIT
#include "etat.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/world/particules.hpp"

// Contrat : alife/world/particules.hpp (Depart, Parametres), et fiche T0.11, section 1 (table E).

namespace alife::world {

namespace {

/// Dans l'ordre de l'énumération Parametre.
constexpr std::array<Domaine, 4> domaines{{
    {"vitesse_max", &Parametres::vitesse_max, 1'000'000.0},
    {"agitation", &Parametres::agitation, 1.0},
    {"portee_echange", &Parametres::portee_echange, 1'000'000.0},
    {"part_echangee", &Parametres::part_echangee, 1.0},
}};

[[noreturn]] void refuser(const std::string& raison) {
  throw std::invalid_argument("alife::world, départ du monde de particules : " + raison);
}

void exiger_energie(const std::string& nom, core::Energie energie) {
  if (!std::isfinite(energie.valeur()) || energie.valeur() < 0.0) {
    refuser(nom + " vaut " + std::to_string(energie.valeur()) +
            " J ; il faut un nombre fini, positif ou nul");
  }
}

/// Rend ce départ, ou lève std::invalid_argument.
const Depart& exiger_valide(const Depart& depart) {
  for (const Domaine& domaine : domaines) {
    const double valeur = depart.parametres.*domaine.champ;
    if (!domaine.contient(valeur)) {
      refuser(std::string{domaine.nom} + " vaut " + std::to_string(valeur) +
              " ; il faut un nombre de 0 à " + std::to_string(domaine.maximum));
    }
  }
  exiger_energie("energie_totale", depart.energie_totale);
  exiger_energie("energie_max_initiale", depart.energie_max_initiale);
  // Le réservoir paie les particules du départ : cette limite, qui ne dépend pas des tirages,
  // garantit qu'il peut toutes les payer.
  if (static_cast<double>(depart.nombre_particules) * depart.energie_max_initiale >
      depart.energie_totale) {
    refuser(std::to_string(depart.nombre_particules) + " particules d'au plus " +
            std::to_string(depart.energie_max_initiale.valeur()) +
            " J peuvent dépasser l'énergie totale, " +
            std::to_string(depart.energie_totale.valeur()) + " J");
  }
  return depart;
}

/// Particule de cet identifiant à l'instant 0 : contrat de Depart::nombre_particules. Chaque tirage
/// a sa ligne, car leur ordre fait partie du contrat.
Particule placer(core::IdEntite id, const core::Aleatoire& aleatoire, const Depart& depart) {
  core::FluxAleatoire flux = aleatoire.flux(id, core::Usage::PlacementInitial, core::NumeroPas{0});
  const core::Vec2<float> cotes = depart.espace.taille();
  const auto vitesse_max = static_cast<float>(depart.parametres.vitesse_max);
  Particule particule{.id = id};
  particule.position.x = flux.uniformef() * cotes.x;
  particule.position.y = flux.uniformef() * cotes.y;
  particule.vitesse.x = vitesse_max * (2.0F * flux.uniformef() - 1.0F);
  particule.vitesse.y = vitesse_max * (2.0F * flux.uniformef() - 1.0F);
  particule.energie = depart.energie_max_initiale * flux.uniforme();
  return particule;
}

}  // namespace

Etat::Etat(const Depart& depart_du_monde)
    : depart{exiger_valide(depart_du_monde)},
      parametres{depart_du_monde.parametres},
      reservoir{depart_du_monde.energie_totale} {
  const core::Aleatoire aleatoire{depart.graine};
  particules.reserve(depart.nombre_particules);
  while (particules.size() < depart.nombre_particules) {
    particules.push_back(placer(identifiants.suivant(), aleatoire, depart));
    reservoir -= particules.back().energie;
  }
}

const Domaine* domaine_de(Parametre parametre) noexcept {
  const auto rang = static_cast<std::size_t>(parametre);
  return rang < domaines.size() ? &domaines[rang] : nullptr;
}

}  // namespace alife::world
