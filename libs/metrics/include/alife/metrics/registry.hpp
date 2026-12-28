// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <deque>
#include <string_view>

#include "alife/metrics/events.hpp"
#include "alife/metrics/series.hpp"

// Registre : toutes les mesures d'une exécution (tranche T0.10, ADR-0049). Contrat complet : fiche
// de tranche « conception/07 Tranches/T0.10 - Séries, événements, export.md », section 1.
//
// Une exécution, un registre. metrics ne reçoit que des nombres, jamais l'état simulé : le registre
// ne peut rien y changer. Couper les métriques, c'est ne pas créer de registre et ne pas inscrire
// le système qui mesure.
//
// Règles d'emploi, que metrics ne peut pas vérifier :
//   1. un seul thread à la fois : mesurer et noter depuis la phase resolve d'un système de sched,
//      ou entre deux avancements ; jamais depuis un lot. Un lot range son événement dans la case à
//      son numéro, et resolve note les cases dans l'ordre. Les fichiers sont alors les mêmes quel
//      que soit le nombre de threads. Des registres différents sont indépendants ;
//   2. une mesure datée de t décrit l'état à l'instant t, avant les pas qui commencent à t : le
//      système qui mesure passe le premier (plus petite priorité). L'état de départ est ainsi
//      mesuré, et l'on voit ce que verrait une application arrêtée à t ;
//   3. un nombre issu d'une somme se calcule par Context::sum_chunks, qui ne dépend pas des
//      threads ;
//   4. ce qui mesure ne tire aucun nombre au hasard, n'attribue aucun identifiant et n'écrit rien
//      dans l'état simulé.

namespace alife::metrics {

/// Les séries et les événements d'une exécution, dans l'ordre où ils ont été ajoutés. Ni copiable
/// ni déplaçable. Les références rendues par add_series et add_event_log restent valables
/// tant que le registre existe.
class Registry {
 public:
  /// Nombre de fenêtres par série, si rien n'est demandé : 48 octets chacune, donc 0,2 Mo par série
  /// et entre 2 048 et 4 096 points par courbe, quelle que soit la durée.
  static constexpr std::size_t default_max_windows = 4096;

  /// Registre vide, dont chaque série aura au plus `max_windows` fenêtres. Lève
  /// std::invalid_argument si max_windows vaut 0.
  explicit Registry(std::size_t max_windows = default_max_windows);

  Registry(const Registry&) = delete;
  Registry& operator=(const Registry&) = delete;
  Registry(Registry&&) = delete;
  Registry& operator=(Registry&&) = delete;
  ~Registry() = default;

  /// Ajoute une série vide. Permis à tout moment, même quand d'autres ont déjà des mesures. Lève
  /// std::invalid_argument, sans rien changer, si la définition est refusée (Series::Series) ou si
  /// une série de ce registre porte déjà ce nom.
  Series& add_series(const SeriesDefinition& definition);

  /// Ajoute un type d'événements. Mêmes règles ; une série et un type d'événements peuvent porter
  /// le même nom.
  EventLog& add_event_log(const EventDefinition& definition);

  /// La série de ce nom, ou nullptr si aucune ne le porte : un scénario peut citer une métrique qui
  /// n'existe pas.
  [[nodiscard]] const Series* series(std::string_view name) const noexcept;

  [[nodiscard]] const std::deque<Series>& series_list() const noexcept;
  [[nodiscard]] const std::deque<EventLog>& event_logs() const noexcept;

 private:
  std::size_t max_windows_;
  std::deque<Series> series_{};  // deque : ajouter ne déplace pas les éléments
  std::deque<EventLog> event_logs_{};
};

}  // namespace alife::metrics
