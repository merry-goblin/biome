// SPDX-License-Identifier: MIT
#include "alife/core/identifiant.hpp"

#include <stdexcept>

// Squelettes (T0.4) : corps neutres ou « non implémenté », à écrire par l'implémenteur selon le
// contrat de alife/core/identifiant.hpp.

namespace alife::core {

GenerateurIds::GenerateurIds(Etat) noexcept {}

GenerateurIds::GenerateurIds(GenerateurIds&&) noexcept {}

GenerateurIds& GenerateurIds::operator=(GenerateurIds&&) noexcept {
  return *this;
}

IdEntite GenerateurIds::suivant() {
  throw std::logic_error("non implémenté : GenerateurIds::suivant (T0.4)");
}

GenerateurIds::Etat GenerateurIds::etat() const noexcept {
  return Etat{dernier_};
}

}  // namespace alife::core
