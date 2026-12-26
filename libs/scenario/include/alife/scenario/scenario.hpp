// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "alife/command/commandes.hpp"
#include "alife/core/temps.hpp"
#include "alife/world/particules.hpp"

// Scénario : une expérience écrite d'avance (tranche T0.12, ADR-0051). D'où part le monde, ce qui
// lui arrive et quand, combien de temps il tourne, avec quelles graines, et ce qu'on exige de lui.
// De simples données. lecture.hpp les lit dans un fichier TOML, execution.hpp les exécute. Le
// format du fichier, clé par clé, est dans « scenarios/README.md ».

namespace alife::scenario {

/// Ce qu'un critère exige de chaque valeur mesurée x. Bornes comprises.
enum class Condition : std::uint8_t {
  AuMoins,    ///< « au_moins » : x >= valeur
  AuPlus,     ///< « au_plus » : x <= valeur
  ConstantA,  ///< « constant_a » : |x - valeur| <= tolerance_relative * |valeur|
};

/// Une exigence sur une série de metrics, jugée graine par graine (juger, execution.hpp).
struct Critere {
  std::string metrique{};  ///< nom de la série
  Condition condition{Condition::AuMoins};
  double valeur{};
  double tolerance_relative{0.0};  ///< pour ConstantA seulement ; 0 : égalité exacte

  /// Date de la seule mesure à juger ; absente : toutes, « à tout instant ».
  std::optional<core::Instant> date{};

  /// Le critère est rempli si (graines qui le remplissent) / (graines) >= cette proportion, avec
  /// une seule division en double : 19 graines sur 20 remplissent 0,95.
  double proportion_graines_min{1.0};
};

/// Une commande datée, écrite d'avance.
struct Evenement {
  core::Instant date{};
  command::Commande commande{};
};

/// Un scénario entier. Rendu par lecture.hpp, il est juste : world n'en refuse pas le départ, ses
/// dates vont de 0 à `fin`, chaque métrique existe et chaque date de critère est celle d'une
/// mesure. Écrit à la main, il est à la charge de qui l'écrit.
struct Scenario {
  std::string nom{};

  /// Dernier instant de la simulation, compris : l'état à cet instant est mesuré et jugé.
  core::Instant fin{};

  /// Au moins une, toutes différentes ; de 0 à 2^63 - 1, car un entier TOML est signé.
  std::vector<std::uint64_t> graines{};

  /// Le même pour toutes les graines ; sa graine vaut 0, executer_graine y met la bonne.
  world::Depart depart;

  std::vector<Evenement> evenements{};  ///< dans l'ordre du fichier
  std::vector<Critere> criteres{};      ///< au moins un, dans l'ordre du fichier
};

}  // namespace alife::scenario
