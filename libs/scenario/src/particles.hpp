// SPDX-License-Identifier: MIT
#pragma once

#include <optional>
#include <vector>

#include "alife/command/commands.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/series.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "section.hpp"

// Ce que le monde de particules met dans un scénario : son départ, ses commandes, ses séries. Un
// autre monde aura son propre fichier ; le reste d'un scénario leur est commun (parsing.cpp).

namespace alife::scenario {

/// Le départ, et ce qui sert à contrôler le reste du scénario.
struct ParsedSetup {
  /// Une valeur refusée y est remplacée par une autre, sans importance : le scénario est refusé.
  world::Setup setup;

  /// Vides si une clé dont ils dépendent est refusée : ce qui dépend d'eux ne se contrôle pas.
  std::optional<spatial::Space> space{};
  std::optional<core::Step> movement_period{};
};

/// Lit la section `monde`, dont le type est déjà lu, et, dans le fichier, `population_initiale`.
[[nodiscard]] ParsedSetup read_setup(Section& world, Section& root);

/// Lit la commande d'un événement, dont la date est déjà lue ; puis refuse toute autre clé. Vide si
/// une faute est notée.
[[nodiscard]] std::optional<command::Command> read_command(
    Section& event, const std::optional<spatial::Space>& space);

/// Les séries que mesurera ce monde, avec leurs périodes. C'est lui qui les donne : il n'y a pas de
/// liste à tenir à jour ici.
[[nodiscard]] std::vector<metrics::SeriesDefinition> recorded_series(const ParsedSetup& parsed);

}  // namespace alife::scenario
