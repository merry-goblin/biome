// SPDX-License-Identifier: MIT
#include "alife/metrics/registre.hpp"

#include <cstddef>
#include <deque>
#include <stdexcept>
#include <string_view>

#include "alife/metrics/evenements.hpp"
#include "alife/metrics/serie.hpp"

// Contrat : alife/metrics/registre.hpp, et fiche T0.10, section 1.
//
// Squelettes (T0.10), à remplacer par l'implémenteur : le constructeur ne vérifie rien ;
// ajouter_serie et ajouter_evenements lèvent std::runtime_error, qu'aucun contrat de la brique
// n'emploie ; serie rend toujours nullptr. Un registre reste donc vide.

namespace alife::metrics {

namespace {

[[noreturn]] void non_implemente() {
  throw std::runtime_error("alife::metrics, registre : non implémenté (T0.10)");
}

}  // namespace

Registre::Registre(std::size_t fenetres_max) : fenetres_max_{fenetres_max} {}

Serie& Registre::ajouter_serie(const DefinitionSerie& /*definition*/) {
  static_cast<void>(fenetres_max_);  // évite l'avertissement « champ privé inutilisé »
  non_implemente();
}

Evenements& Registre::ajouter_evenements(const DefinitionEvenements& /*definition*/) {
  non_implemente();
}

const Serie* Registre::serie(std::string_view /*nom*/) const noexcept {
  return nullptr;
}

const std::deque<Serie>& Registre::series() const noexcept {
  return series_;
}

const std::deque<Evenements>& Registre::evenements() const noexcept {
  return evenements_;
}

}  // namespace alife::metrics
