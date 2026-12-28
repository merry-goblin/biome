// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <initializer_list>
#include <span>
#include <string>
#include <vector>

#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"

// Événements : des faits datés, rangés par type (tranche T0.10, ADR-0049). Contrat complet : fiche
// de tranche « conception/07 Tranches/T0.10 - Séries, événements, export.md », section 1. Un type
// se crée par Registre::ajouter_evenements (registre.hpp).
//
//   Evenements& retraits = registre.ajouter_evenements(
//       {.nom = "retrait",
//        .description = "particule retiree par une commande",
//        .champs = {{.nom = "energie", .unite = "J", .description = "rendue au reservoir"}}});
//   retraits.noter(maintenant, particule.id, {particule.energie.valeur()});
//
// Tous les événements sont gardés, contrairement aux mesures : en perdre rendrait faux un compte ou
// une généalogie. La mémoire croît donc avec leur nombre : 16 octets, plus 8 par champ, pour chacun
// (un million d'événements à quatre champs : 48 Mo).

namespace alife::metrics {

/// Un nombre qui accompagne chaque événement d'un type.
struct EventField {
  std::string name{};         ///< nom simple (DefinitionSerie::nom), unique dans le type
  std::string unit{};         ///< texte simple (DefinitionSerie::unite)
  std::string description{};  ///< texte simple
};

/// Ce qui décrit un type d'événements : tout figure dans le fichier de schéma (export.hpp).
struct EventDefinition {
  std::string name{};                ///< nom simple, unique parmi les types d'événements
  std::string description{};         ///< texte simple
  std::vector<EventField> fields{};  ///< peut être vide
};

/// Un événement. `valeurs` suit l'ordre des champs de la définition ; vue valable jusqu'au
/// prochain événement noté.
struct Event {
  core::Instant instant{};
  core::EntityId entity{};  ///< IdEntite{} : aucune entité (une averse, par exemple)
  std::span<const double> values{};
};

/// Les événements d'un type, dans l'ordre où ils ont été notés. Ni copiable ni déplaçable, comme
/// une Serie. Employé par un seul thread à la fois (registre.hpp).
class EventLog {
 public:
  /// Aucun événement. Lève std::invalid_argument si un nom, une unité ou une description n'a pas la
  /// forme demandée, si deux champs ont le même nom, ou si un champ s'appelle « t_us » ou
  /// « entite », les deux premières colonnes de tout fichier d'événements.
  explicit EventLog(EventDefinition event_definition);

  EventLog(const EventLog&) = delete;
  EventLog& operator=(const EventLog&) = delete;
  EventLog(EventLog&&) = delete;
  EventLog& operator=(EventLog&&) = delete;
  ~EventLog() = default;

  [[nodiscard]] const EventDefinition& definition() const noexcept;

  /// Note un événement, avec une valeur par champ, dans l'ordre des champs. Plusieurs événements au
  /// même instant, même pour la même entité, sont permis. Toute valeur est acceptée ; -0 est reçu
  /// comme 0. Un entier jusqu'à 2^53, donc un identifiant d'entité, est exact en double.
  ///
  /// Lève std::invalid_argument, sans rien changer, si le nombre de valeurs n'est pas celui des
  /// champs, ou si l'instant est avant celui de l'événement précédent de ce type.
  void append(core::Instant instant, core::EntityId entity, std::initializer_list<double> values);

  [[nodiscard]] std::size_t count() const noexcept;

  /// L'événement de ce rang, compté depuis 0. Lève std::out_of_range si rang >= nombre().
  [[nodiscard]] Event event(std::size_t index) const;

 private:
  EventDefinition definition_;
  std::vector<core::Instant> instants_{};
  std::vector<core::EntityId> entities_{};
  std::vector<double> values_{};  // celles du premier événement, puis du deuxième…
};

}  // namespace alife::metrics
