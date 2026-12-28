// SPDX-License-Identifier: MIT
#include "alife/core/entity_id.hpp"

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
constexpr std::uint64_t exhausted = std::numeric_limits<std::uint64_t>::max();

}  // namespace

IdGenerator::IdGenerator(State saved) noexcept : last_{saved.last} {}

// La source devient épuisée : elle ne peut plus attribuer un identifiant que la destination
// attribuera aussi.
IdGenerator::IdGenerator(IdGenerator&& source) noexcept
    : last_{std::exchange(source.last_, exhausted)} {}

// std::exchange lit l'état de la source avant de l'épuiser : en cas d'auto-affectation
// (g = std::move(g), non spécifiée), l'état est donc conservé.
IdGenerator& IdGenerator::operator=(IdGenerator&& source) noexcept {
  last_ = std::exchange(source.last_, exhausted);
  return *this;
}

EntityId IdGenerator::next() {
  if (last_ == exhausted) {
    throw std::overflow_error("GenerateurIds : plus aucun identifiant disponible (épuisé)");
  }
  ++last_;
  return EntityId{last_};
}

IdGenerator::State IdGenerator::state() const noexcept {
  return State{last_};
}

}  // namespace alife::core
