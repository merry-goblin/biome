// SPDX-License-Identifier: MIT
#include "alife/metrics/registry.hpp"

#include <cstddef>
#include <deque>
#include <stdexcept>
#include <string>
#include <string_view>

#include "alife/metrics/events.hpp"
#include "alife/metrics/series.hpp"

// Contrat : alife/metrics/registry.hpp, et fiche T0.10, section 1 (table E).

namespace alife::metrics {

namespace {

[[noreturn]] void reject(const std::string& reason) {
  throw std::invalid_argument("alife::metrics, registre : " + reason);
}

/// La série, ou le type d'événements, de ce nom ; nullptr si aucun ne le porte.
template <class Element>
const Element* find(const std::deque<Element>& elements, std::string_view name) noexcept {
  for (const Element& element : elements) {
    if (element.definition().name == name) {
      return &element;
    }
  }
  return nullptr;
}

}  // namespace

Registry::Registry(std::size_t max_windows) : max_windows_{max_windows} {
  if (max_windows == 0) {
    reject("il faut au moins une fenêtre par série");
  }
}

// Dans les deux ajouts, une erreur du constructeur laisse la liste telle quelle : c'est une
// garantie de std::deque pour un élément ajouté au bout.

Series& Registry::add_series(const SeriesDefinition& definition) {
  if (find(series_, definition.name) != nullptr) {
    reject("la série « " + definition.name + " » existe déjà");
  }
  return series_.emplace_back(definition, max_windows_);
}

EventLog& Registry::add_event_log(const EventDefinition& definition) {
  if (find(event_logs_, definition.name) != nullptr) {
    reject("le type d'événements « " + definition.name + " » existe déjà");
  }
  return event_logs_.emplace_back(definition);
}

const Series* Registry::series(std::string_view name) const noexcept {
  return find(series_, name);
}

const std::deque<Series>& Registry::series_list() const noexcept {
  return series_;
}

const std::deque<EventLog>& Registry::event_logs() const noexcept {
  return event_logs_;
}

}  // namespace alife::metrics
