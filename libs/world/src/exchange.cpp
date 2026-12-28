// SPDX-License-Identifier: MIT
#include "exchange.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/system.hpp"
#include "alife/spatial/space.hpp"
#include "alife/spatial/spatial_index.hpp"
#include "alife/world/particles.hpp"
#include "state.hpp"

// Contrat : alife/world/particules.hpp (MondeParticules::avancer_jusqua), et fiche T0.11, section 1
// (table Q). Les formules sont fixées, ordre des opérations compris.

namespace alife::world {

namespace {

/// Sans effet sur le résultat : les paires s'appliquent dans l'ordre des particules, quel que soit
/// le découpage. Plus petit que celui du mouvement, car une particule coûte ici une requête.
constexpr std::size_t particules_par_lot = 64;

/// L'index emploie des cellules de la taille de la portée ; il borne lui-même leur nombre. Une
/// portée nulle est permise, une cellule nulle non.
spatial::Index creer_index(const spatial::Espace& espace, float portee) {
  return {espace, {.taille_cellule = std::max(portee, std::numeric_limits<float>::min())}};
}

}  // namespace

SystemeEchange::SystemeEchange(Etat& etat)
    : etat_{etat},
      portee_indexee_{static_cast<float>(etat.parametres.portee_echange)},
      index_{creer_index(etat.depart.espace, portee_indexee_)} {}

/// Met dans l'index les positions du moment.
void SystemeEchange::indexer(float portee) {
  if (portee != portee_indexee_) {  // une commande a changé la portée
    index_ = creer_index(etat_.depart.espace, portee);
    portee_indexee_ = portee;
  }
  elements_.clear();
  for (const Particule& particule : etat_.particules) {
    elements_.push_back(
        {.id = particule.id, .position = core::horizontal(particule.position), .categories = 1U});
  }
  index_.reconstruire(elements_);
}

void SystemeEchange::preparer(const sched::Contexte& contexte) {
  const std::vector<Particule>& particules = etat_.particules;
  const auto portee = static_cast<float>(etat_.parametres.portee_echange);
  const double part_echangee = etat_.parametres.part_echangee;
  const sched::Decoupage lots{particules.size(), particules_par_lot};
  indexer(portee);
  nombre_voisines_.resize(particules.size());
  cases_.resize(lots.nombre_lots());

  // D'abord les paires : une quantité dépend du nombre de voisines des deux particules, donc de
  // particules d'autres lots. Une paire appartient à celle de plus petit identifiant ; l'index rend
  // les voisines dans l'ordre du contrat, distance puis identifiant.
  contexte.pour_chaque_lot(lots, [&](const sched::Lot& lot) {
    // Le lot sort sa case du tableau, puis l'y remet : remplies sur place, des cases voisines en
    // mémoire font que les threads se gênent (mesuré à deux threads : 15 % du temps).
    Case du_lot = std::move(cases_[lot.numero]);
    du_lot.transferts.clear();
    for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
      const Particule& particule = particules[rang];
      index_.disque(core::horizontal(particule.position), portee, {.sauf = particule.id},
                    du_lot.voisines);
      nombre_voisines_[rang] = du_lot.voisines.size();
      for (const spatial::Resultat& voisine : du_lot.voisines) {
        if (voisine.id > particule.id) {
          du_lot.transferts.push_back({.rang_i = rang, .rang_j = voisine.indice});
        }
      }
    }
    cases_[lot.numero] = std::move(du_lot);
  });

  // Puis les quantités. Diviser par 1 + le plus grand des deux nombres de voisines empêche une
  // particule entourée de donner plus qu'elle n'a.
  contexte.pour_chaque_lot(lots, [&](const sched::Lot& lot) {
    for (Transfert& transfert : cases_[lot.numero].transferts) {
      const std::size_t voisines =
          std::max(nombre_voisines_[transfert.rang_i], nombre_voisines_[transfert.rang_j]);
      transfert.quantite =
          part_echangee *
          (particules[transfert.rang_i].energie - particules[transfert.rang_j].energie) /
          (1.0 + static_cast<double>(voisines));
    }
  });
}

void SystemeEchange::resoudre(const sched::Contexte& /*contexte*/) {
  for (const Case& du_lot : cases_) {
    for (const Transfert& transfert : du_lot.transferts) {
      etat_.particules[transfert.rang_i].energie -= transfert.quantite;
      etat_.particules[transfert.rang_j].energie += transfert.quantite;
    }
  }
}

}  // namespace alife::world
