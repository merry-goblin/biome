// SPDX-License-Identifier: MIT
#include "alife/spatial/espace.hpp"

#include <cmath>
#include <stdexcept>

// Contrat : alife/spatial/espace.hpp, et fiche T0.8, section 1. Les formules y sont fixées, ordre
// des opérations compris : les tests les comparent bit à bit.

namespace alife::spatial {

namespace {

bool cote_valide(float cote) {
  return std::isfinite(cote) && cote > 0.0F;
}

float replier_sur_un_axe(float x, float cote) {
  float r = std::fmod(x, cote);
  if (r < 0.0F) {
    r = r + cote;
  }
  if (r >= cote) {  // reste minuscule et négatif : r + cote s'est arrondi au côté lui-même
    r = 0.0F;
  }
  return r + 0.0F;  // -0 devient +0
}

// Image minimale : fiche de référence « Recherche de voisins dans le plan et tore », section 1.
float ecart_sur_un_axe(float depart, float arrivee, float cote) {
  const float d = arrivee - depart;
  if (d >= cote / 2.0F) {
    return d - cote;
  }
  if (d < -cote / 2.0F) {
    return d + cote;
  }
  return d;
}

}  // namespace

Espace::Espace(core::Vec2<float> cotes, Topologie forme) : taille_{cotes}, topologie_{forme} {
  if (!cote_valide(cotes.x) || !cote_valide(cotes.y)) {
    throw std::invalid_argument(
        "alife::spatial, espace : chaque côté du monde doit être fini et strictement positif");
  }
}

core::Vec2<float> Espace::taille() const noexcept {
  return taille_;
}

Topologie Espace::topologie() const noexcept {
  return topologie_;
}

bool Espace::contient(core::Vec2<float> point) const noexcept {
  if (!(point.x >= 0.0F && point.y >= 0.0F)) {
    return false;
  }
  if (topologie_ == Topologie::Tore) {
    return point.x < taille_.x && point.y < taille_.y;
  }
  return point.x <= taille_.x && point.y <= taille_.y;
}

core::Vec2<float> Espace::replier(core::Vec2<float> point) const {
  if (!std::isfinite(point.x) || !std::isfinite(point.y)) {
    throw std::invalid_argument("alife::spatial, espace : coordonnée infinie ou indéfinie");
  }
  if (topologie_ == Topologie::Murs) {
    return point;
  }
  return {replier_sur_un_axe(point.x, taille_.x), replier_sur_un_axe(point.y, taille_.y)};
}

core::Vec2<float> Espace::ecart(core::Vec2<float> depart,
                                core::Vec2<float> arrivee) const noexcept {
  if (topologie_ == Topologie::Murs) {
    return arrivee - depart;
  }
  return {ecart_sur_un_axe(depart.x, arrivee.x, taille_.x),
          ecart_sur_un_axe(depart.y, arrivee.y, taille_.y)};
}

}  // namespace alife::spatial
