// SPDX-License-Identifier: MIT
#include "alife/metrics/events.hpp"

#include <cstddef>
#include <initializer_list>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>

#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "rules.hpp"

// Contrat : alife/metrics/evenements.hpp, et fiche T0.10, section 1 (table E).

namespace alife::metrics {

namespace {

[[noreturn]] void reject(const EventDefinition& definition, const std::string& reason) {
  throw std::invalid_argument("alife::metrics, événements « " + definition.name + " » : " + reason);
}

/// Vérifie le champ de ce rang, et que son nom est encore libre.
void check_field(const EventDefinition& definition, std::size_t index) {
  const EventField& field = definition.fields[index];
  const std::string type_label = "type d'événements « " + definition.name + " » : ";
  check_name(type_label + "nom de champ", field.name);
  const std::string field_label = type_label + "champ « " + field.name + " » : ";
  check_text(field_label + "unité", field.unit);
  check_text(field_label + "description", field.description);
  if (field.name == "t_us" || field.name == "entite") {
    reject(definition, "« " + field.name + " » est déjà une colonne de tout fichier d'événements");
  }
  for (std::size_t other = 0; other < index; ++other) {
    if (definition.fields[other].name == field.name) {
      reject(definition, "deux champs s'appellent « " + field.name + " »");
    }
  }
}

}  // namespace

EventLog::EventLog(EventDefinition event_definition)
    : definition_{std::move(event_definition)} {
  check_name("nom de type d'événements", definition_.name);
  check_text("type d'événements « " + definition_.name + " » : description",
                 definition_.description);
  for (std::size_t index = 0; index < definition_.fields.size(); ++index) {
    check_field(definition_, index);
  }
}

const EventDefinition& EventLog::definition() const noexcept {
  return definition_;
}

void EventLog::append(core::Instant instant, core::EntityId entity,
                       std::initializer_list<double> values) {
  if (values.size() != definition_.fields.size()) {
    reject(definition_, std::to_string(values.size()) + " valeur(s), pour " +
                             std::to_string(definition_.fields.size()) + " champ(s)");
  }
  if (!instants_.empty() && instant < instants_.back()) {
    reject(definition_, "l'instant " + std::to_string(instant.microseconds()) +
                             " µs est avant celui de l'événement précédent (" +
                             std::to_string(instants_.back().microseconds()) + " µs)");
  }
  // L'instant s'ajoute en dernier : c'est lui que compte nombre(). Si la mémoire a manqué pendant
  // un appel précédent, l'entité et les valeurs de l'événement perdu sont restées : on les retire.
  entities_.resize(count());
  values_.resize(count() * values.size());
  for (const double value : values) {
    values_.push_back(received_value(value));
  }
  entities_.push_back(entity);
  instants_.push_back(instant);
}

std::size_t EventLog::count() const noexcept {
  return instants_.size();
}

Event EventLog::event(std::size_t index) const {
  if (index >= count()) {
    throw std::out_of_range("alife::metrics, événements « " + definition_.name + " » : rang " +
                            std::to_string(index) + " demandé, pour " + std::to_string(count()) +
                            " événement(s) numérotés à partir de 0");
  }
  const std::size_t field_count = definition_.fields.size();
  return {instants_[index], entities_[index],
          std::span{values_}.subspan(index * field_count, field_count)};
}

}  // namespace alife::metrics
