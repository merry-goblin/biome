// SPDX-License-Identifier: MIT
#include "mouvement.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "alife/core/aleatoire.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/sched/lots.hpp"
#include "alife/sched/systeme.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "etat.hpp"

// Contrat : alife/world/particules.hpp (MondeParticules::avancer_jusqua), et fiche T0.11, section 1
// (table M). Les formules sont fixées, ordre des opérations compris.

namespace alife::world {

namespace {

/// Sans effet sur le résultat : chaque particule se calcule seule.
constexpr std::size_t particules_par_lot = 256;

/// Ce qui est commun à toutes les particules pendant un pas.
struct Reglages {
  float vitesse_max{};  ///< V
  float agitation{};    ///< a
  float duree{};        ///< dt, en secondes neuronales
};

/// Nouvelle vitesse sur un axe, d'après le tirage u.
float changer(float vitesse, float u, const Reglages& reglages) {
  const float cible = reglages.vitesse_max * (2.0F * u - 1.0F);
  // std::clamp et pas une autre écriture : elle donne le signe du zéro quand V vaut 0.
  return std::clamp((1.0F - reglages.agitation) * vitesse + reglages.agitation * cible,
                    -reglages.vitesse_max, reglages.vitesse_max);
}

/// Ramène entre les murs d'un axe, avec autant de rebonds qu'il faut : le trajet se replie tous les
/// deux côtés, et sa seconde moitié se parcourt à l'envers.
void rebondir(float& position, float& vitesse, float cote) {
  float r = std::fmod(position, 2.0F * cote);
  if (r < 0.0F) {
    r = r + 2.0F * cote;
  }
  if (r > cote) {
    r = 2.0F * cote - r;
    vitesse = -vitesse;
  }
  position = r + 0.0F;  // -0 devient 0
}

}  // namespace

SystemeMouvement::SystemeMouvement(Etat& etat) : etat_{etat}, aleatoire_{etat.depart.graine} {}

void SystemeMouvement::appliquer(const sched::Contexte& contexte) {
  const Reglages reglages{
      .vitesse_max = static_cast<float>(etat_.parametres.vitesse_max),
      .agitation = static_cast<float>(etat_.parametres.agitation),
      .duree = static_cast<float>(core::vers_duree(contexte.periode()).valeur())};
  const spatial::Espace& espace = etat_.depart.espace;
  const sched::Decoupage lots{etat_.particules.size(), particules_par_lot};
  contexte.pour_chaque_lot(lots, [&](const sched::Lot& lot) {
    for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
      Particule& particule = etat_.particules[rang];
      core::FluxAleatoire flux =
          aleatoire_.flux(particule.id, core::Usage::Mouvement, contexte.numero());
      core::Vec3<float>& position = particule.position;
      core::Vec3<float>& vitesse = particule.vitesse;
      vitesse.x = changer(vitesse.x, flux.uniformef(), reglages);
      vitesse.y = changer(vitesse.y, flux.uniformef(), reglages);
      position.x = position.x + vitesse.x * reglages.duree;
      position.y = position.y + vitesse.y * reglages.duree;
      if (espace.topologie() == spatial::Topologie::Tore) {
        position = core::en_3d(espace.replier(core::horizontal(position)));
      } else {
        rebondir(position.x, vitesse.x, espace.taille().x);
        rebondir(position.y, vitesse.y, espace.taille().y);
      }
    }
  });
}

}  // namespace alife::world
