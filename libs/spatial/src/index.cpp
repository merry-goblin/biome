// SPDX-License-Identifier: MIT
#include "alife/spatial/index.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

// Contrat : alife/spatial/index.hpp, et fiche T0.8, section 1.
//
// Squelettes (T0.8), à remplacer par l'implémenteur : le constructeur ne vérifie rien ; toutes les
// autres fonctions lèvent std::logic_error, sauf l'accesseur, définitif.

namespace alife::spatial {

namespace {

[[noreturn]] void non_implemente() {
  throw std::logic_error("alife::spatial, index : non implémenté (T0.8)");
}

}  // namespace

Index::Index(Espace monde, ReglagesIndex /*reglages*/) : espace_{monde} {}

const Espace& Index::espace() const noexcept {
  return espace_;
}

void Index::reconstruire(std::span<const Element> /*elements*/) {
  non_implemente();
}

void Index::disque(core::Vec2<float> /*centre*/, float /*rayon*/, Filtre /*filtre*/,
                   std::vector<Resultat>& /*sortie*/) const {
  non_implemente();
}

void Index::k_plus_proches(core::Vec2<float> /*centre*/, std::size_t /*k*/, Filtre /*filtre*/,
                           std::vector<Resultat>& /*sortie*/) const {
  non_implemente();
}

void Index::cone(core::Vec2<float> /*origine*/, core::Vec2<float> /*direction*/,
                 float /*demi_angle*/, float /*portee*/, Filtre /*filtre*/,
                 std::vector<Resultat>& /*sortie*/) const {
  non_implemente();
}

std::optional<Resultat> Index::premier_impact(core::Vec2<float> /*origine*/,
                                              core::Vec2<float> /*direction*/, float /*portee*/,
                                              Filtre /*filtre*/) const {
  non_implemente();
}

}  // namespace alife::spatial
