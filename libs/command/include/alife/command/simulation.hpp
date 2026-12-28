// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <map>
#include <vector>

#include "alife/command/commands.hpp"
#include "alife/core/time.hpp"
#include "alife/world/particles.hpp"

// Simulation : un monde, les commandes qui l'attendent, et le journal de celles qu'il a reçues
// (tranche T0.11, ADR-0050). C'est la seule voie pour agir sur le monde (« Architecture générale »,
// principe 6) : une application crée une Simulation, y soumet des commandes datées, la fait
// avancer, et lit le monde. Contrat complet : fiche de tranche « conception/07 Tranches/T0.11 -
// Monde de particules, commandes, rejeu.md », section 1.
//
//   Simulation simulation{setup, thread_count, &registry};
//   simulation.submit(Instant{5'000'000}, RemoveParticle{EntityId{3}});
//   simulation.advance_to(end);
//
// Rejouer : une simulation neuve, du même départ, à qui l'on soumet tout le journal.
//
//   Simulation copy{simulation.world().setup(), 1};
//   for (const JournalEntry& entry : simulation.journal()) {
//     copy.submit(entry.instant, entry.command);
//   }
//   copy.advance_to(simulation.world().now());
//   // copy.world().hash() == simulation.world().hash()
//   // copy.journal() == simulation.journal()
//
// Une réserve : si une commande contient un NaN (permis, mais toujours refusé), les deux journaux
// disent la même chose, mais == répond non, car un NaN n'est jamais égal à lui-même. Comparer alors
// les instants et les réponses.

namespace alife::metrics {
class Registry;
}  // namespace alife::metrics

namespace alife::command {

/// Une ligne du journal : une commande que le monde a reçue, l'instant exact où il l'a reçue, et ce
/// qu'il a répondu. Une commande refusée y figure aussi.
struct JournalEntry {
  core::Instant instant{};
  Command command{};
  world::Response response{};

  friend bool operator==(const JournalEntry&, const JournalEntry&) = default;
};

/// Une simulation pilotée par des commandes datées. Employée par un seul thread à la fois ; des
/// simulations différentes sont indépendantes.
///
/// Entre deux appels, toutes les commandes datées de now() ou d'avant sont appliquées, et
/// aucune des autres : ce qu'on lit est l'état à cet instant, commandes comprises, avant les pas
/// qui commencent à cet instant.
///
/// Après une erreur autre que std::invalid_argument (mémoire épuisée, par exemple), abandonner la
/// simulation, et son registre : un pas peut être resté à moitié fait.
class Simulation {
 public:
  /// Crée le monde : mêmes arguments et mêmes erreurs que world::ParticleWorld.
  Simulation(const world::Setup& setup, std::size_t thread_count,
             metrics::Registry* registry = nullptr);

  /// Ni copiable ni déplaçable.
  Simulation(const Simulation&) = delete;
  Simulation& operator=(const Simulation&) = delete;
  Simulation(Simulation&&) = delete;
  Simulation& operator=(Simulation&&) = delete;
  ~Simulation() = default;

  /// Confie une commande, à appliquer exactement à cet instant : après tous les pas qui commencent
  /// avant lui, avant tous ceux qui commencent à lui, mesure comprise. Toute date convient, même
  /// entre deux pas. Datée de now(), la commande est appliquée aussitôt ; plus tard, elle
  /// attend. À date égale, l'ordre est celui des appels.
  ///
  /// Lève std::invalid_argument, sans rien changer, si l'instant est avant now() : le passé
  /// ne se modifie pas. Une commande que le monde refuse n'est pas une erreur : elle est sans
  /// effet, sa raison est notée au journal, et la simulation continue.
  void submit(core::Instant instant, const Command& command);

  /// Avance jusqu'à cet instant, en s'arrêtant à la date de chaque commande pour l'appliquer. Les
  /// commandes datées de `end` sont appliquées ; les pas qui commencent à `end` ne sont pas faits.
  /// Avancer en une ou en plusieurs fois donne donc le même résultat.
  ///
  /// Lève std::invalid_argument, sans rien changer, si end < now().
  void advance_to(core::Instant end);

  /// Le monde, en lecture seule.
  [[nodiscard]] const world::ParticleWorld& world() const noexcept;

  /// Les commandes appliquées, dans l'ordre où elles l'ont été ; celles qui attendent n'y sont pas.
  /// Référence valable tant que la simulation existe.
  [[nodiscard]] const std::vector<JournalEntry>& journal() const noexcept;

 private:
  /// Fait faire la commande au monde, à l'instant qu'il a atteint, et l'écrit au journal : les
  /// deux, ou aucun des deux si une erreur sort d'ici.
  void apply(const Command& command);

  world::ParticleWorld world_;
  std::vector<JournalEntry> journal_{};

  /// Commandes qui attendent leur date, toutes après now(). Une exception : si la mémoire a
  /// manqué pour appliquer une commande, elle attend encore, à la date now(). Rangées par
  /// date ; à date égale, dans l'ordre des appels : une multimap insère après les éléments de même
  /// clé.
  std::multimap<core::Instant, Command> pending_{};
};

}  // namespace alife::command
