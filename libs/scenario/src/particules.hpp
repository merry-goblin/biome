// SPDX-License-Identifier: MIT
#pragma once

#include <optional>
#include <vector>

#include "alife/command/commandes.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "section.hpp"

// Ce que le monde de particules met dans un scénario : son départ, ses commandes, ses séries. Un
// autre monde aura son propre fichier ; le reste d'un scénario leur est commun (lecture.cpp).

namespace alife::scenario {

/// Le départ, et ce qui sert à contrôler le reste du scénario.
struct DepartLu {
  /// Une valeur refusée y est remplacée par une autre, sans importance : le scénario est refusé.
  world::Depart depart;

  /// Vides si une clé dont ils dépendent est refusée : ce qui dépend d'eux ne se contrôle pas.
  std::optional<spatial::Espace> espace{};
  std::optional<core::Pas> periode_mouvement{};
};

/// Lit la section `monde`, dont le type est déjà lu, et, dans le fichier, `population_initiale`.
[[nodiscard]] DepartLu lire_depart(Section& monde, Section& racine);

/// Lit la commande d'un événement, dont la date est déjà lue ; puis refuse toute autre clé. Vide si
/// une faute est notée.
[[nodiscard]] std::optional<command::Commande> lire_commande(
    Section& evenement, const std::optional<spatial::Espace>& espace);

/// Les séries que mesurera ce monde, avec leurs périodes. C'est lui qui les donne : il n'y a pas de
/// liste à tenir à jour ici.
[[nodiscard]] std::vector<metrics::DefinitionSerie> series_mesurees(const DepartLu& lu);

}  // namespace alife::scenario
