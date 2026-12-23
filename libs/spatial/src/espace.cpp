// SPDX-License-Identifier: MIT
#include "alife/spatial/espace.hpp"

#include <limits>
#include <stdexcept>

// Contrat : alife/spatial/espace.hpp, et fiche T0.8, section 1.
//
// Squelettes (T0.8), à remplacer par l'implémenteur : le constructeur garde ses paramètres sans
// les vérifier ; contient rend toujours faux, ecart un vecteur de NaN ; replier lève
// std::logic_error. Les deux accesseurs sont définitifs.

namespace alife::spatial {

Espace::Espace(core::Vec2<float> cotes, Topologie forme) : taille_{cotes}, topologie_{forme} {}

core::Vec2<float> Espace::taille() const noexcept {
  return taille_;
}

Topologie Espace::topologie() const noexcept {
  return topologie_;
}

bool Espace::contient(core::Vec2<float> /*point*/) const noexcept {
  return false;
}

core::Vec2<float> Espace::replier(core::Vec2<float> /*point*/) const {
  throw std::logic_error("alife::spatial, espace : non implémenté (T0.8)");
}

core::Vec2<float> Espace::ecart(core::Vec2<float> /*depart*/,
                                core::Vec2<float> /*arrivee*/) const noexcept {
  constexpr float faux = std::numeric_limits<float>::quiet_NaN();
  return {faux, faux};
}

}  // namespace alife::spatial
