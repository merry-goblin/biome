// SPDX-License-Identifier: MIT
#include "alife/metrics/registre.hpp"

#include <cstddef>
#include <deque>
#include <stdexcept>
#include <string>
#include <string_view>

#include "alife/metrics/evenements.hpp"
#include "alife/metrics/serie.hpp"

// Contrat : alife/metrics/registre.hpp, et fiche T0.10, section 1 (table E).

namespace alife::metrics {

namespace {

[[noreturn]] void refuser(const std::string& raison) {
  throw std::invalid_argument("alife::metrics, registre : " + raison);
}

/// La série, ou le type d'événements, de ce nom ; nullptr si aucun ne le porte.
template <class Element>
const Element* chercher(const std::deque<Element>& elements, std::string_view nom) noexcept {
  for (const Element& element : elements) {
    if (element.definition().nom == nom) {
      return &element;
    }
  }
  return nullptr;
}

}  // namespace

Registre::Registre(std::size_t fenetres_max) : fenetres_max_{fenetres_max} {
  if (fenetres_max == 0) {
    refuser("il faut au moins une fenêtre par série");
  }
}

// Dans les deux ajouts, une erreur du constructeur laisse la liste telle quelle : c'est une
// garantie de std::deque pour un élément ajouté au bout.

Serie& Registre::ajouter_serie(const DefinitionSerie& definition) {
  if (chercher(series_, definition.nom) != nullptr) {
    refuser("la série « " + definition.nom + " » existe déjà");
  }
  return series_.emplace_back(definition, fenetres_max_);
}

Evenements& Registre::ajouter_evenements(const DefinitionEvenements& definition) {
  if (chercher(evenements_, definition.nom) != nullptr) {
    refuser("le type d'événements « " + definition.nom + " » existe déjà");
  }
  return evenements_.emplace_back(definition);
}

const Serie* Registre::serie(std::string_view nom) const noexcept {
  return chercher(series_, nom);
}

const std::deque<Serie>& Registre::series() const noexcept {
  return series_;
}

const std::deque<Evenements>& Registre::evenements() const noexcept {
  return evenements_;
}

}  // namespace alife::metrics
