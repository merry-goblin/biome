// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <initializer_list>
#include <span>
#include <string>
#include <vector>

#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"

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
struct Champ {
  std::string nom{};          ///< nom simple (DefinitionSerie::nom), unique dans le type
  std::string unite{};        ///< texte simple (DefinitionSerie::unite)
  std::string description{};  ///< texte simple
};

/// Ce qui décrit un type d'événements : tout figure dans le fichier de schéma (export.hpp).
struct DefinitionEvenements {
  std::string nom{};            ///< nom simple, unique parmi les types d'événements
  std::string description{};    ///< texte simple
  std::vector<Champ> champs{};  ///< peut être vide
};

/// Un événement. `valeurs` suit l'ordre des champs de la définition ; vue valable jusqu'au
/// prochain événement noté.
struct Evenement {
  core::Instant instant{};
  core::IdEntite entite{};  ///< IdEntite{} : aucune entité (une averse, par exemple)
  std::span<const double> valeurs{};
};

/// Les événements d'un type, dans l'ordre où ils ont été notés. Ni copiable ni déplaçable, comme
/// une Serie. Employé par un seul thread à la fois (registre.hpp).
class Evenements {
 public:
  /// Aucun événement. Lève std::invalid_argument si un nom, une unité ou une description n'a pas la
  /// forme demandée, si deux champs ont le même nom, ou si un champ s'appelle « t_us » ou
  /// « entite », les deux premières colonnes de tout fichier d'événements.
  explicit Evenements(DefinitionEvenements definition_type);

  Evenements(const Evenements&) = delete;
  Evenements& operator=(const Evenements&) = delete;
  Evenements(Evenements&&) = delete;
  Evenements& operator=(Evenements&&) = delete;
  ~Evenements() = default;

  [[nodiscard]] const DefinitionEvenements& definition() const noexcept;

  /// Note un événement, avec une valeur par champ, dans l'ordre des champs. Plusieurs événements au
  /// même instant, même pour la même entité, sont permis. Toute valeur est acceptée ; -0 est reçu
  /// comme 0. Un entier jusqu'à 2^53, donc un identifiant d'entité, est exact en double.
  ///
  /// Lève std::invalid_argument, sans rien changer, si le nombre de valeurs n'est pas celui des
  /// champs, ou si l'instant est avant celui de l'événement précédent de ce type.
  void noter(core::Instant instant, core::IdEntite entite, std::initializer_list<double> valeurs);

  [[nodiscard]] std::size_t nombre() const noexcept;

  /// L'événement de ce rang, compté depuis 0. Lève std::out_of_range si rang >= nombre().
  [[nodiscard]] Evenement evenement(std::size_t rang) const;

 private:
  DefinitionEvenements definition_;
  std::vector<core::Instant> instants_{};
  std::vector<core::IdEntite> entites_{};
  std::vector<double> valeurs_{};  // celles du premier événement, puis du deuxième…
};

}  // namespace alife::metrics
