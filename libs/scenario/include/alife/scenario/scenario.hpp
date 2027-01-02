// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "alife/command/commands.hpp"
#include "alife/core/time.hpp"
#include "alife/world/particles.hpp"

// Scénario : une expérience écrite d'avance (tranche T0.12, ADR-0051). D'où part le monde, ce qui
// lui arrive et quand, combien de temps il tourne, avec quelles graines, et ce qu'on exige de lui.
// De simples données. parsing.hpp les lit dans un fichier TOML, execution.hpp les exécute. Le
// format du fichier, clé par clé, est dans « scenarios/README.md ».

namespace alife::scenario {

/// Ce qu'un critère exige de chaque valeur mesurée x. Bornes comprises.
enum class Condition : std::uint8_t {
  AtLeast,  ///< « at_least » : x >= value
  AtMost,   ///< « at_most » : x <= value
  EqualTo,  ///< « equal_to » : |x - value| <= relative_tolerance * |value|
};

/// Une exigence sur une série de metrics, jugée graine par graine (evaluate, execution.hpp).
struct Criterion {
  std::string metric{};  ///< nom de la série
  Condition condition{Condition::AtLeast};
  double value{};
  double relative_tolerance{0.0};  ///< pour EqualTo seulement ; 0 : égalité exacte

  /// Date de la seule mesure à juger ; absente : toutes, « à tout instant ».
  std::optional<core::Instant> time{};

  /// Le critère est rempli si (graines qui le remplissent) / (graines) >= cette proportion, avec
  /// une seule division en double : 19 graines sur 20 remplissent 0,95.
  double min_seed_fraction{1.0};
};

/// Une commande datée, écrite d'avance.
struct Event {
  core::Instant time{};
  command::Command command{};
};

/// Un scénario entier. Rendu par parsing.hpp, il est juste : world n'en refuse pas le départ, ses
/// dates vont de 0 à `end`, chaque métrique existe et chaque date de critère est celle d'une
/// mesure. Écrit à la main, il est à la charge de qui l'écrit.
struct Scenario {
  std::string name{};

  /// Dernier instant de la simulation, compris : l'état à cet instant est mesuré et jugé.
  core::Instant end{};

  /// Date du calendrier au début de la simulation (« start_day ») : temps écoulé depuis le début de
  /// l'année, de 0 compris à une année de core::Calendar{} non comprise. 0 : minuit, premier jour
  /// du printemps. À l'instant t, le calendrier en est à start + t. Les dates de ce scénario,
  /// elles, se comptent depuis le début de la simulation. Le monde de particules n'en tient pas
  /// compte.
  core::Instant start{};

  /// Au moins une, toutes différentes ; de 0 à 2^63 - 1, car un entier TOML est signé.
  std::vector<std::uint64_t> seeds{};

  /// Le même pour toutes les graines ; sa graine vaut 0, run_seed y met la bonne.
  world::Setup setup;

  std::vector<Event> events{};        ///< dans l'ordre du fichier
  std::vector<Criterion> criteria{};  ///< au moins un, dans l'ordre du fichier
};

}  // namespace alife::scenario
