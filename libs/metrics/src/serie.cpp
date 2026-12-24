// SPDX-License-Identifier: MIT
#include "alife/metrics/serie.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>

#include "alife/core/temps.hpp"

// Contrat : alife/metrics/serie.hpp, et fiche T0.10, section 1.
//
// Squelettes (T0.10), à remplacer par l'implémenteur : le constructeur ne vérifie rien ; moyenne
// rend toujours 0 ; mesurer lève std::runtime_error, qu'aucun contrat de la brique n'emploie. Une
// série n'a donc jamais ni fenêtre ni dernière mesure.

namespace alife::metrics {

double Fenetre::moyenne() const noexcept {
  return 0.0;
}

Serie::Serie(DefinitionSerie definition_serie, std::size_t fenetres_max)
    : definition_{std::move(definition_serie)}, fenetres_max_{fenetres_max} {}

const DefinitionSerie& Serie::definition() const noexcept {
  return definition_;
}

void Serie::mesurer(core::Instant /*instant*/, double /*valeur*/) {
  static_cast<void>(fenetres_max_);  // évite l'avertissement « champ privé inutilisé »
  throw std::runtime_error("alife::metrics, série : non implémenté (T0.10)");
}

std::span<const Fenetre> Serie::fenetres() const noexcept {
  return fenetres_;
}

std::optional<Mesure> Serie::derniere() const noexcept {
  return derniere_;
}

}  // namespace alife::metrics
