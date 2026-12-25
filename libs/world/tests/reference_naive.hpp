// SPDX-License-Identifier: MIT
#pragma once

// Référence naïve du monde de particules (tranche T0.11, C1, C5 et C8) : une seconde version du
// monde, écrite d'après les seuls contrats de particules.hpp, pour être évidente et non rapide. Un
// seul thread, des boucles simples, toutes les paires examinées une à une. Elle emploie Espace,
// Aleatoire et HacheurEtat, vérifiés par les tests de leurs briques ; ni Index, ni Ordonnanceur.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "alife/core/aleatoire.hpp"
#include "alife/core/hachage.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_world.hpp"

namespace alife::world::tests {

/// Hash d'un état, d'après le contrat de MondeParticules::hash.
inline std::uint64_t hash_du_contrat(const Etat& etat, std::uint64_t dernier_identifiant) {
  core::HacheurEtat hacheur;
  hacheur.ajouter(etat.instant.microsecondes());
  hacheur.ajouter(dernier_identifiant);
  hacheur.ajouter(etat.reserve.valeur());
  hacheur.ajouter(etat.reglages.vitesse_max);
  hacheur.ajouter(etat.reglages.agitation);
  hacheur.ajouter(etat.reglages.portee_echange);
  hacheur.ajouter(etat.reglages.part_echangee);
  hacheur.ajouter(etat.presentes.size());
  for (const Particule& une : etat.presentes) {
    hacheur.ajouter(une.id.valeur);
    hacheur.ajouter(une.position.x);
    hacheur.ajouter(une.position.y);
    hacheur.ajouter(une.position.z);
    hacheur.ajouter(une.vitesse.x);
    hacheur.ajouter(une.vitesse.y);
    hacheur.ajouter(une.vitesse.z);
    hacheur.ajouter(une.energie.valeur());
  }
  return hacheur.valeur();
}

class MondeNaif {
 public:
  explicit MondeNaif(const Depart& depart) : depart_{depart}, aleatoire_{depart.graine} {
    etat_.reserve = depart.energie_totale;
    etat_.reglages = depart.parametres;
    const Vec2<float> cotes = depart.espace.taille();
    const float limite = static_cast<float>(depart.parametres.vitesse_max);
    for (std::size_t n = 0; n < depart.nombre_particules; ++n) {
      Particule une;
      une.id = IdEntite{++dernier_};
      core::FluxAleatoire flux =
          aleatoire_.flux(une.id, core::Usage::PlacementInitial, core::NumeroPas{0});
      une.position.x = flux.uniformef() * cotes.x;
      une.position.y = flux.uniformef() * cotes.y;
      une.vitesse.x = limite * (2.0F * flux.uniformef() - 1.0F);
      une.vitesse.y = limite * (2.0F * flux.uniformef() - 1.0F);
      une.energie = Energie{depart.energie_max_initiale.valeur() * flux.uniforme()};
      etat_.reserve -= une.energie;
      etat_.presentes.push_back(une);
    }
  }

  [[nodiscard]] const Etat& etat() const { return etat_; }
  [[nodiscard]] std::uint64_t hash() const { return hash_du_contrat(etat_, dernier_); }

  void avancer_jusqua(Instant fin) {
    while (true) {
      const std::int64_t mouvement =
          static_cast<std::int64_t>(pas_de_mouvement_) * depart_.periode_mouvement.microsecondes();
      const std::int64_t echange =
          static_cast<std::int64_t>(pas_d_echange_) * depart_.periode_echange.microsecondes();
      if (std::min(mouvement, echange) >= fin.microsecondes()) {
        break;
      }
      // À instant égal, le mouvement passe le premier.
      if (mouvement <= echange) {
        deplacer();
        ++pas_de_mouvement_;
      } else {
        echanger();
        ++pas_d_echange_;
      }
    }
    etat_.instant = fin;
  }

  Reponse ajouter(Vec2<float> position, Vec2<float> vitesse, Energie energie) {
    if (!depart_.espace.contient(position)) {
      return {Refus::PositionHorsDuMonde};
    }
    if (!std::isfinite(vitesse.x) || !std::isfinite(vitesse.y)) {
      return {Refus::VitesseInvalide};
    }
    if (!std::isfinite(energie.valeur()) || energie.valeur() < 0.0) {
      return {Refus::EnergieInvalide};
    }
    if (etat_.reserve < energie) {
      return {Refus::ReservoirInsuffisant};
    }
    const IdEntite id{++dernier_};
    etat_.reserve -= energie;
    etat_.presentes.push_back({id, core::en_3d(position), core::en_3d(vitesse), energie});
    return {Refus::Aucun, id};
  }

  Reponse retirer(IdEntite id) {
    for (std::size_t rang = 0; rang < etat_.presentes.size(); ++rang) {
      if (etat_.presentes[rang].id == id) {
        etat_.reserve += etat_.presentes[rang].energie;
        etat_.presentes.erase(etat_.presentes.begin() + static_cast<std::ptrdiff_t>(rang));
        return {Refus::Aucun, id};
      }
    }
    return {Refus::ParticuleInconnue};
  }

  Reponse regler(Parametre parametre, double valeur) {
    const bool est_une_part =
        parametre == Parametre::Agitation || parametre == Parametre::PartEchangee;
    if (!(valeur >= 0.0 && valeur <= (est_une_part ? 1.0 : 1'000'000.0))) {
      return {Refus::ValeurInvalide};
    }
    switch (parametre) {
      case Parametre::VitesseMax:
        etat_.reglages.vitesse_max = valeur;
        break;
      case Parametre::Agitation:
        etat_.reglages.agitation = valeur;
        break;
      case Parametre::PorteeEchange:
        etat_.reglages.portee_echange = valeur;
        break;
      case Parametre::PartEchangee:
        etat_.reglages.part_echangee = valeur;
        break;
    }
    return {};
  }

 private:
  struct Paire {
    std::size_t i{};
    std::size_t j{};
    float distance{};
  };

  void deplacer() {
    const float limite = static_cast<float>(etat_.reglages.vitesse_max);
    const float hasard = static_cast<float>(etat_.reglages.agitation);
    const float dt = static_cast<float>(core::vers_duree(depart_.periode_mouvement).valeur());
    const Vec2<float> cotes = depart_.espace.taille();
    for (Particule& une : etat_.presentes) {
      core::FluxAleatoire flux =
          aleatoire_.flux(une.id, core::Usage::Mouvement, core::NumeroPas{pas_de_mouvement_});
      avancer_sur_un_axe(une.position.x, une.vitesse.x, flux.uniformef(), limite, hasard, dt);
      avancer_sur_un_axe(une.position.y, une.vitesse.y, flux.uniformef(), limite, hasard, dt);
      if (depart_.espace.topologie() == Topologie::Tore) {
        une.position = core::en_3d(depart_.espace.replier(core::horizontal(une.position)));
      } else {
        rebondir(une.position.x, une.vitesse.x, cotes.x);
        rebondir(une.position.y, une.vitesse.y, cotes.y);
      }
    }
  }

  static void avancer_sur_un_axe(float& p, float& v, float u, float limite, float hasard,
                                 float dt) {
    const float c = limite * (2.0F * u - 1.0F);
    v = std::clamp((1.0F - hasard) * v + hasard * c, -limite, limite);
    p = p + v * dt;
  }

  static void rebondir(float& p, float& v, float cote) {
    float r = std::fmod(p, 2.0F * cote);
    if (r < 0.0F) {
      r = r + 2.0F * cote;
    }
    if (r > cote) {
      r = 2.0F * cote - r;
      v = -v;
    }
    p = r + 0.0F;
  }

  void echanger() {
    std::vector<Particule>& toutes = etat_.presentes;
    const float portee = static_cast<float>(etat_.reglages.portee_echange);
    std::vector<std::size_t> voisines(toutes.size(), 0);
    std::vector<Paire> paires;
    for (std::size_t i = 0; i < toutes.size(); ++i) {
      const std::size_t deja = paires.size();
      for (std::size_t j = i + 1; j < toutes.size(); ++j) {
        const float distance = core::norme(depart_.espace.ecart(
            core::horizontal(toutes[i].position), core::horizontal(toutes[j].position)));
        if (distance <= portee) {
          ++voisines[i];
          ++voisines[j];
          paires.push_back({i, j, distance});
        }
      }
      // Les paires de i sont déjà par j croissant : à distance égale, l'ordre reste.
      std::stable_sort(paires.begin() + static_cast<std::ptrdiff_t>(deja), paires.end(),
                       [](const Paire& a, const Paire& b) { return a.distance < b.distance; });
    }
    std::vector<double> quantites;
    for (const Paire& paire : paires) {
      const double diviseur =
          1.0 + static_cast<double>(std::max(voisines[paire.i], voisines[paire.j]));
      quantites.push_back(etat_.reglages.part_echangee *
                          (toutes[paire.i].energie - toutes[paire.j].energie).valeur() / diviseur);
    }
    for (std::size_t rang = 0; rang < paires.size(); ++rang) {
      toutes[paires[rang].i].energie -= Energie{quantites[rang]};
      toutes[paires[rang].j].energie += Energie{quantites[rang]};
    }
  }

  Depart depart_;
  core::Aleatoire aleatoire_;
  Etat etat_{};
  std::uint64_t dernier_{};
  std::uint64_t pas_de_mouvement_{};
  std::uint64_t pas_d_echange_{};
};

inline Etat etat_de(const MondeNaif& monde) {
  return monde.etat();
}

}  // namespace alife::world::tests
