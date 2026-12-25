// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <deque>
#include <string_view>

#include "alife/metrics/evenements.hpp"
#include "alife/metrics/serie.hpp"

// Registre : toutes les mesures d'une exécution (tranche T0.10, ADR-0049). Contrat complet : fiche
// de tranche « conception/07 Tranches/T0.10 - Séries, événements, export.md », section 1.
//
// Une exécution, un registre. metrics ne reçoit que des nombres, jamais l'état simulé : le registre
// ne peut rien y changer. Couper les métriques, c'est ne pas créer de registre et ne pas inscrire
// le système qui mesure.
//
// Règles d'emploi, que metrics ne peut pas vérifier :
//   1. un seul thread à la fois : mesurer et noter depuis la phase resoudre d'un système de sched,
//      ou entre deux avancements ; jamais depuis un lot. Un lot range son événement dans la case à
//      son numéro, et resoudre note les cases dans l'ordre. Les fichiers sont alors les mêmes quel
//      que soit le nombre de threads. Des registres différents sont indépendants ;
//   2. une mesure datée de t décrit l'état à l'instant t, avant les pas qui commencent à t : le
//      système qui mesure passe le premier (plus petite priorité). L'état de départ est ainsi
//      mesuré, et l'on voit ce que verrait une application arrêtée à t ;
//   3. un nombre issu d'une somme se calcule par Contexte::sommer, qui ne dépend pas des threads ;
//   4. ce qui mesure ne tire aucun nombre au hasard, n'attribue aucun identifiant et n'écrit rien
//      dans l'état simulé.

namespace alife::metrics {

/// Les séries et les événements d'une exécution, dans l'ordre où ils ont été ajoutés. Ni copiable
/// ni déplaçable. Les références rendues par ajouter_serie et ajouter_evenements restent valables
/// tant que le registre existe.
class Registre {
 public:
  /// Nombre de fenêtres par série, si rien n'est demandé : 48 octets chacune, donc 0,2 Mo par série
  /// et entre 2 048 et 4 096 points par courbe, quelle que soit la durée.
  static constexpr std::size_t fenetres_max_par_defaut = 4096;

  /// Registre vide, dont chaque série aura au plus `fenetres_max` fenêtres. Lève
  /// std::invalid_argument si fenetres_max vaut 0.
  explicit Registre(std::size_t fenetres_max = fenetres_max_par_defaut);

  Registre(const Registre&) = delete;
  Registre& operator=(const Registre&) = delete;
  Registre(Registre&&) = delete;
  Registre& operator=(Registre&&) = delete;
  ~Registre() = default;

  /// Ajoute une série vide. Permis à tout moment, même quand d'autres ont déjà des mesures. Lève
  /// std::invalid_argument, sans rien changer, si la définition est refusée (Serie::Serie) ou si
  /// une série de ce registre porte déjà ce nom.
  Serie& ajouter_serie(const DefinitionSerie& definition);

  /// Ajoute un type d'événements. Mêmes règles ; une série et un type d'événements peuvent porter
  /// le même nom.
  Evenements& ajouter_evenements(const DefinitionEvenements& definition);

  /// La série de ce nom, ou nullptr si aucune ne le porte : un scénario peut citer une métrique qui
  /// n'existe pas.
  [[nodiscard]] const Serie* serie(std::string_view nom) const noexcept;

  [[nodiscard]] const std::deque<Serie>& series() const noexcept;
  [[nodiscard]] const std::deque<Evenements>& evenements() const noexcept;

 private:
  std::size_t fenetres_max_;
  std::deque<Serie> series_{};  // deque : ajouter ne déplace pas les éléments
  std::deque<Evenements> evenements_{};
};

}  // namespace alife::metrics
