// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "alife/command/simulation.hpp"
#include "alife/metrics/series.hpp"
#include "alife/scenario/scenario.hpp"

// Exécuter un scénario avec une graine, juger ses critères, faire le bilan de toutes les graines
// (tranche T0.12, ADR-0051). Aucun fichier, aucun affichage, aucune date réelle : c'est l'affaire
// de l'application (apps/headless), qui lance aussi plusieurs graines à la fois.

namespace alife::metrics {
class Registry;
}  // namespace alife::metrics

namespace alife::scenario {

/// Ce que donne un critère pour une graine.
struct Finding {
  bool passed{false};

  /// La valeur mesurée la plus défavorable, datée du début de sa fenêtre ; absente s'il n'y a eu
  /// aucune mesure. La plus défavorable : la plus petite pour AuMoins, la plus grande pour AuPlus,
  /// la plus éloignée de `valeur` pour ConstantA ; un NaN l'est plus que toute autre. À égalité, la
  /// première dans l'ordre des fenêtres, et le minimum d'une fenêtre avant son maximum.
  std::optional<metrics::Sample> worst{};
};

/// Juge ces fenêtres d'une série. Réussi s'il y en a au moins une et si le minimum et le maximum de
/// chacune remplissent la condition : c'est exactement dire que chaque mesure la remplit, même
/// quand une fenêtre en résume plusieurs. Un NaN ne remplit aucune condition, un critère sans
/// mesure échoue. Ne regarde ni `metrique`, ni `date`, ni `proportion_graines_min`.
[[nodiscard]] Finding evaluate(const Criterion& criterion, std::span<const metrics::Window> windows);

/// Ce que donne une graine.
struct SeedResult {
  std::uint64_t seed{};
  std::uint64_t hash{};                  ///< du monde à l'instant `fin` (world, hash)
  std::vector<Finding> findings{};       ///< un par critère, dans l'ordre du scénario
  std::vector<command::JournalEntry> rejections{};  ///< événements refusés par le monde, dans leur ordre
};

/// Simule ce scénario avec cette graine, et juge ses critères.
///   1. Une command::Simulation du départ, avec cette graine ; tous les événements y sont soumis
///      d'avance, dans l'ordre du scénario : à date égale, cet ordre est gardé.
///   2. Elle avance jusqu'à `fin`, événements datés de `fin` compris. Le hash se lit là : il est
///      celui d'une Simulation avancée d'un seul coup, quels que soient les critères.
///   3. Elle avance d'une microseconde de plus, pour que la mesure de l'instant `fin` se fasse :
///      elle décrit l'état dont on vient de lire le hash. Ce que font ensuite les autres systèmes
///      à cet instant n'est ni lu ni mesuré.
///   4. Un critère daté juge la mesure de sa date, seule ; les autres, toutes les mesures.
///
/// `registre` : neuf, un par graine ; l'appelant l'exporte ensuite. `nb_threads` : threads de cette
/// simulation (sched::Ordonnanceur) ; ne change aucun résultat. Des appels simultanés sont
/// indépendants, chacun avec son registre.
///
/// Lève ce que lève command::Simulation ; std::invalid_argument si une métrique n'existe pas.
[[nodiscard]] SeedResult run_seed(const Scenario& scenario, std::uint64_t seed,
                                             std::size_t thread_count, metrics::Registry& registry);

/// Bilan d'un critère sur toutes les graines.
struct CriterionSummary {
  std::size_t passed_seeds{0};
  bool passed{false};  ///< assez de graines (Critere::proportion_graines_min)
};

struct Summary {
  std::vector<CriterionSummary> criteria{};  ///< dans l'ordre du scénario

  /// Verdict du scénario : tous les critères sont remplis, et aucun événement n'a été refusé, pour
  /// aucune graine.
  bool passed{false};
};

/// `resultats` : un par graine du scénario. Lève std::invalid_argument si la liste est vide, ou si
/// un résultat n'a pas un constat par critère.
[[nodiscard]] Summary summarize(const Scenario& scenario,
                                  std::span<const SeedResult> results);

}  // namespace alife::scenario
