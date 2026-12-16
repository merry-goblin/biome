// SPDX-License-Identifier: MIT
#include "alife/core/identifiant.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>

// Contrat : alife/core/identifiant.hpp, et fiche T0.4, section 1 (interface I, critères C16 à
// C19).

namespace alife::core {

namespace {

/// Dernier identifiant attribuable : un générateur dont le dernier identifiant vaut cette valeur
/// est épuisé, et ne revient jamais à 0.
constexpr std::uint64_t epuise = std::numeric_limits<std::uint64_t>::max();

}  // namespace

GenerateurIds::GenerateurIds(Etat sauvegarde) noexcept : dernier_{sauvegarde.dernier} {}

// La source devient épuisée : elle ne peut plus attribuer un identifiant que la destination
// attribuera aussi.
GenerateurIds::GenerateurIds(GenerateurIds&& source) noexcept
    : dernier_{std::exchange(source.dernier_, epuise)} {}

// std::exchange lit l'état de la source avant de l'épuiser : en cas d'auto-affectation
// (g = std::move(g), non spécifiée), l'état est donc conservé.
GenerateurIds& GenerateurIds::operator=(GenerateurIds&& source) noexcept {
  dernier_ = std::exchange(source.dernier_, epuise);
  return *this;
}

IdEntite GenerateurIds::suivant() {
  if (dernier_ == epuise) {
    throw std::overflow_error("GenerateurIds : plus aucun identifiant disponible (épuisé)");
  }
  ++dernier_;
  return IdEntite{dernier_};
}

GenerateurIds::Etat GenerateurIds::etat() const noexcept {
  return Etat{dernier_};
}

}  // namespace alife::core
