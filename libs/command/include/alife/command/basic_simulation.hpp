// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "alife/core/time.hpp"

// BasicSimulation : les dates, le journal et le rejeu, écrits une seule fois pour tous les mondes
// (tranche T1.3, ADR-0055 ; règles : ADR-0050). Le compilateur en fabrique une version par monde :
// command::Simulation pour les particules (simulation.hpp), EcosystemSimulation pour l'écosystème
// (T1.4). Une commande destinée à un autre monde ne compile pas.
//
// Ce qu'un nouveau monde doit fournir :
//   - un constructeur World{départ, nombre de threads, registre}, le registre pouvant être nullptr
//   ;
//   - setup(), now() et hash(), en lecture, et advance_to(instant) ;
//   - pour son type de commande, une fonction libre execute(monde, commande), déclarée à côté de la
//     commande ou du monde (elle se trouve par la recherche selon les arguments). Elle agit
//     aussitôt, à l'instant now(), et rend la réponse du monde ; un refus est une réponse, pas une
//     erreur. Si elle lève, le monde ne doit pas avoir changé.

namespace alife::metrics {
class Registry;
}  // namespace alife::metrics

namespace alife::command {

/// Le départ d'un monde : ce que rend son setup().
template <class World>
using SetupOf = std::remove_cvref_t<decltype(std::declval<const World&>().setup())>;

/// Ce que répond un monde à ce type de commande.
template <class World, class Command>
using ResponseOf = decltype(execute(std::declval<World&>(), std::declval<const Command&>()));

/// Un monde que des commandes de ce type peuvent piloter. Vérifié à la compilation.
template <class World, class Command>
concept DrivableWorld =
    std::copyable<Command> && std::copyable<ResponseOf<World, Command>> &&
    std::default_initializable<ResponseOf<World, Command>> &&
    std::constructible_from<World, const SetupOf<World>&, std::size_t, metrics::Registry*> &&
    requires(World& world, const World& view, core::Instant instant) {
      { view.now() } -> std::same_as<core::Instant>;
      { view.hash() } -> std::same_as<std::uint64_t>;
      world.advance_to(instant);
    };

/// Une ligne du journal : une commande que le monde a reçue, l'instant exact où il l'a reçue, et ce
/// qu'il a répondu. Une commande refusée y figure aussi.
template <class Command, class Response>
struct BasicJournalEntry {
  core::Instant instant{};
  Command command{};
  Response response{};

  friend bool operator==(const BasicJournalEntry&, const BasicJournalEntry&) = default;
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
template <class World, class Command>
  requires DrivableWorld<World, Command>
class BasicSimulation {
 public:
  using Setup = SetupOf<World>;
  using Response = ResponseOf<World, Command>;
  using JournalEntry = BasicJournalEntry<Command, Response>;

  /// Crée le monde : mêmes arguments et mêmes erreurs que son constructeur.
  BasicSimulation(const Setup& setup, std::size_t thread_count,
                  metrics::Registry* registry = nullptr);

  /// Ni copiable ni déplaçable.
  BasicSimulation(const BasicSimulation&) = delete;
  BasicSimulation& operator=(const BasicSimulation&) = delete;
  BasicSimulation(BasicSimulation&&) = delete;
  BasicSimulation& operator=(BasicSimulation&&) = delete;
  ~BasicSimulation() = default;

  /// Confie une commande, à appliquer exactement à cet instant : après tous les pas qui commencent
  /// avant lui, avant tous ceux qui commencent à lui, mesure comprise. Toute date convient, même
  /// entre deux pas. Datée de now(), la commande est appliquée aussitôt ; plus tard, elle
  /// attend. À date égale, l'ordre est celui des appels. `command` peut être une entrée du journal
  /// de cette simulation.
  ///
  /// Lève std::invalid_argument, sans rien changer, si l'instant est avant now() : le passé
  /// ne se modifie pas. Une commande que le monde refuse n'est pas une erreur : elle est sans
  /// effet, sa réponse est notée au journal, et la simulation continue.
  ///
  /// Si execute lève, l'erreur sort d'ici ; le journal n'a pas de ligne pour cette commande. Datée
  /// de now(), elle est perdue ; appliquée par advance_to, elle attend encore, à la date now(), et
  /// une commande soumise ensuite à cette date attend derrière elle.
  void submit(core::Instant instant, const Command& command);

  /// Avance jusqu'à cet instant, en s'arrêtant à la date de chaque commande pour l'appliquer. Les
  /// commandes datées de `end` sont appliquées ; les pas qui commencent à `end` ne sont pas faits.
  /// Avancer en une ou en plusieurs fois donne donc le même résultat.
  ///
  /// Si end < now(), lève ce que lève le monde, std::invalid_argument, sans rien changer.
  void advance_to(core::Instant end);

  /// Le monde, en lecture seule.
  [[nodiscard]] const World& world() const noexcept;

  /// Les commandes appliquées, dans l'ordre où elles l'ont été ; celles qui attendent n'y sont pas.
  /// Référence valable tant que la simulation existe.
  [[nodiscard]] const std::vector<JournalEntry>& journal() const noexcept;

 private:
  World world_;
  std::vector<JournalEntry> journal_{};

  /// Commandes qui attendent leur date. À date égale, dans l'ordre des appels : une multimap insère
  /// après les éléments de même clé.
  std::multimap<core::Instant, Command> pending_{};
};

// --- Corps ---------------------------------------------------------------------------------------
// Squelette (T1.3) : les règles sont encore dans src/simulation.cpp.

template <class World, class Command>
  requires DrivableWorld<World, Command>
BasicSimulation<World, Command>::BasicSimulation(const Setup& setup, std::size_t thread_count,
                                                 metrics::Registry* registry)
    : world_{setup, thread_count, registry} {}

template <class World, class Command>
  requires DrivableWorld<World, Command>
void BasicSimulation<World, Command>::submit(core::Instant /*instant*/,
                                             const Command& /*command*/) {
  throw std::logic_error("BasicSimulation::submit : non implémenté");
}

template <class World, class Command>
  requires DrivableWorld<World, Command>
void BasicSimulation<World, Command>::advance_to(core::Instant /*end*/) {
  throw std::logic_error("BasicSimulation::advance_to : non implémenté");
}

template <class World, class Command>
  requires DrivableWorld<World, Command>
const World& BasicSimulation<World, Command>::world() const noexcept {
  return world_;
}

template <class World, class Command>
  requires DrivableWorld<World, Command>
const std::vector<typename BasicSimulation<World, Command>::JournalEntry>&
BasicSimulation<World, Command>::journal() const noexcept {
  return journal_;
}

}  // namespace alife::command
