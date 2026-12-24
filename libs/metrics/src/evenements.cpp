// SPDX-License-Identifier: MIT
#include "alife/metrics/evenements.hpp"

#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <utility>

#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"

// Contrat : alife/metrics/evenements.hpp, et fiche T0.10, section 1.
//
// Squelettes (T0.10), à remplacer par l'implémenteur : le constructeur ne vérifie rien ; noter et
// evenement lèvent std::runtime_error, qu'aucun contrat de la brique n'emploie ; nombre rend donc
// toujours 0.

namespace alife::metrics {

namespace {

[[noreturn]] void non_implemente() {
  throw std::runtime_error("alife::metrics, événements : non implémenté (T0.10)");
}

}  // namespace

Evenements::Evenements(DefinitionEvenements definition_type)
    : definition_{std::move(definition_type)} {}

const DefinitionEvenements& Evenements::definition() const noexcept {
  return definition_;
}

void Evenements::noter(core::Instant /*instant*/, core::IdEntite /*entite*/,
                       std::initializer_list<double> /*valeurs*/) {
  non_implemente();
}

std::size_t Evenements::nombre() const noexcept {
  return instants_.size();
}

Evenement Evenements::evenement(std::size_t /*rang*/) const {
  non_implemente();
}

}  // namespace alife::metrics
