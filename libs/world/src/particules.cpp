// SPDX-License-Identifier: MIT
#include "alife/world/particules.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "alife/core/aleatoire.hpp"
#include "alife/core/hachage.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/sched/ordonnanceur.hpp"
#include "echange.hpp"
#include "etat.hpp"
#include "mesure.hpp"
#include "mouvement.hpp"

// Contrat : alife/world/particules.hpp, et fiche T0.11, section 1. Ici : la composition du monde et
// ses modifications. Les systèmes sont dans mesure.cpp, mouvement.cpp et echange.cpp ; l'état et le
// départ, dans etat.cpp.

namespace alife::world {

class MondeParticules::Interne {
 public:
  Interne(const Depart& depart_du_monde, std::size_t nb_threads, metrics::Registre* registre);

  // L'ordonnanceur en dernier, donc détruit le premier : il garde l'adresse des systèmes.
  Etat etat;
  SystemeMouvement mouvement;
  SystemeEchange echange;
  std::optional<SystemeMesure> mesure{};  ///< vide sans registre
  sched::Ordonnanceur ordonnanceur;
};

// L'état refuse un départ faux, l'ordonnanceur un nombre de threads, la mesure un nom déjà pris. La
// mesure vient donc après tout le reste, threads compris : metrics ne sait pas retirer une série,
// et un refus doit laisser le registre intact. L'ordre des systèmes, lui, vient des priorités.
MondeParticules::Interne::Interne(const Depart& depart_du_monde, std::size_t nb_threads,
                                  metrics::Registre* registre)
    : etat{depart_du_monde}, mouvement{etat}, echange{etat}, ordonnanceur{nb_threads} {
  ordonnanceur.ajouter({.nom = "mouvement",
                        .periode = etat.depart.periode_mouvement,
                        .priorite = 10,
                        .usages = {core::Usage::Mouvement}},
                       mouvement);
  ordonnanceur.ajouter({.nom = "echange", .periode = etat.depart.periode_echange, .priorite = 20},
                       echange);
  if (registre != nullptr) {
    mesure.emplace(etat, *registre);
    ordonnanceur.ajouter({.nom = "mesure",
                          .periode = etat.depart.periode_mouvement,
                          .priorite = std::numeric_limits<int>::min()},
                         *mesure);
  }
}

MondeParticules::MondeParticules(const Depart& depart_du_monde, std::size_t nb_threads,
                                 metrics::Registre* registre)
    : interne_{std::make_unique<Interne>(depart_du_monde, nb_threads, registre)} {}

MondeParticules::~MondeParticules() = default;

const Depart& MondeParticules::depart() const noexcept {
  return interne_->etat.depart;
}

const Parametres& MondeParticules::parametres() const noexcept {
  return interne_->etat.parametres;
}

std::span<const Particule> MondeParticules::particules() const noexcept {
  return interne_->etat.particules;
}

core::Energie MondeParticules::reservoir() const noexcept {
  return interne_->etat.reservoir;
}

core::Instant MondeParticules::maintenant() const noexcept {
  return interne_->ordonnanceur.maintenant();
}

std::uint64_t MondeParticules::hash() const noexcept {
  const Etat& etat = interne_->etat;
  core::HacheurEtat hacheur;
  hacheur.ajouter(maintenant().microsecondes());
  hacheur.ajouter(etat.identifiants.etat().dernier);
  hacheur.ajouter(etat.reservoir.valeur());
  hacheur.ajouter(etat.parametres.vitesse_max);
  hacheur.ajouter(etat.parametres.agitation);
  hacheur.ajouter(etat.parametres.portee_echange);
  hacheur.ajouter(etat.parametres.part_echangee);
  hacheur.ajouter(etat.particules.size());
  for (const Particule& particule : etat.particules) {
    hacheur.ajouter(particule.id.valeur);
    hacheur.ajouter(particule.position.x);
    hacheur.ajouter(particule.position.y);
    hacheur.ajouter(particule.position.z);
    hacheur.ajouter(particule.vitesse.x);
    hacheur.ajouter(particule.vitesse.y);
    hacheur.ajouter(particule.vitesse.z);
    hacheur.ajouter(particule.energie.valeur());
  }
  return hacheur.valeur();
}

void MondeParticules::avancer_jusqua(core::Instant fin) {
  interne_->ordonnanceur.avancer_jusqua(fin);
}

// --- Modifications ------------------------------------------------------------------------------
// Les refus d'abord, dans l'ordre de l'énumération Refus ; rien n'est écrit avant le dernier. Puis
// ce qui peut manquer de mémoire, la liste et l'événement ; et enfin ce qui ne peut plus échouer.
// Une modification est donc faite en entier, ou pas du tout.

Reponse MondeParticules::ajouter(core::Vec2<float> position, core::Vec2<float> vitesse,
                                 core::Energie energie) {
  Etat& etat = interne_->etat;
  if (!etat.depart.espace.contient(position)) {
    return {.refus = Refus::PositionHorsDuMonde};
  }
  if (!std::isfinite(vitesse.x) || !std::isfinite(vitesse.y)) {
    return {.refus = Refus::VitesseInvalide};
  }
  if (!std::isfinite(energie.valeur()) || energie.valeur() < 0.0) {
    return {.refus = Refus::EnergieInvalide};
  }
  if (energie > etat.reservoir) {
    return {.refus = Refus::ReservoirInsuffisant};
  }
  // Une copie du générateur, gardée à la fin seulement : un échec ne consomme pas d'identifiant.
  core::GenerateurIds identifiants{etat.identifiants.etat()};
  const Particule nouvelle{.id = identifiants.suivant(),
                           .position = core::en_3d(position),
                           .vitesse = core::en_3d(vitesse),
                           .energie = energie};
  etat.particules.push_back(nouvelle);  // le plus grand identifiant : la liste reste rangée
  if (auto& mesure = interne_->mesure; mesure.has_value()) {
    try {
      mesure->noter_ajout(maintenant(), nouvelle);
    } catch (...) {
      etat.particules.pop_back();
      throw;
    }
  }
  etat.identifiants = std::move(identifiants);
  etat.reservoir -= energie;
  return {.entite = nouvelle.id};
}

Reponse MondeParticules::retirer(core::IdEntite id) {
  Etat& etat = interne_->etat;
  const auto trouvee = std::ranges::lower_bound(etat.particules, id, {}, &Particule::id);
  if (trouvee == etat.particules.end() || trouvee->id != id) {
    return {.refus = Refus::ParticuleInconnue};
  }
  if (auto& mesure = interne_->mesure; mesure.has_value()) {
    mesure->noter_retrait(maintenant(), *trouvee);
  }
  etat.reservoir += trouvee->energie;
  etat.particules.erase(trouvee);  // et non un échange avec la dernière : la liste reste rangée
  return {.entite = id};
}

Reponse MondeParticules::regler(Parametre parametre, double valeur) {
  const Domaine* const domaine = domaine_de(parametre);
  if (domaine == nullptr || !domaine->contient(valeur)) {
    return {.refus = Refus::ValeurInvalide};
  }
  interne_->etat.parametres.*domaine->champ = valeur;
  return {};
}

}  // namespace alife::world
