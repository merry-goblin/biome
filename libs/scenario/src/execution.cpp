// SPDX-License-Identifier: MIT
#include "alife/scenario/execution.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "alife/command/simulation.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/world/particules.hpp"

// Contrat : alife/scenario/execution.hpp, et fiche T0.12, section 1 (tables J et E).

namespace alife::scenario {

namespace {

// --- Juger --------------------------------------------------------------------------------------

/// Un NaN ne remplit aucune condition : toute comparaison avec lui est fausse.
bool remplit(const Critere& critere, double x) {
  switch (critere.condition) {
    case Condition::AuMoins:
      return x >= critere.valeur;
    case Condition::AuPlus:
      return x <= critere.valeur;
    case Condition::ConstantA:
      break;
  }
  return std::abs(x - critere.valeur) <= critere.tolerance_relative * std::abs(critere.valeur);
}

/// Vrai si x est strictement plus défavorable que y : à égalité, le premier vu reste le pire.
bool pire_que(const Critere& critere, double x, double y) {
  if (std::isnan(x) || std::isnan(y)) {
    return !std::isnan(y);
  }
  switch (critere.condition) {
    case Condition::AuMoins:
      return x < y;
    case Condition::AuPlus:
      return x > y;
    case Condition::ConstantA:
      break;
  }
  return std::abs(x - critere.valeur) > std::abs(y - critere.valeur);
}

// --- Exécuter -----------------------------------------------------------------------------------

constexpr core::Pas une_microseconde{1};

/// La série que juge chaque critère.
std::vector<const metrics::Serie*> series_jugees(const Scenario& scenario,
                                                 const metrics::Registre& registre) {
  std::vector<const metrics::Serie*> series;
  for (const Critere& critere : scenario.criteres) {
    const metrics::Serie* const serie = registre.serie(critere.metrique);
    if (serie == nullptr) {
      throw std::invalid_argument("executer_graine : ce monde ne mesure pas « " + critere.metrique +
                                  " »");
    }
    series.push_back(serie);
  }
  return series;
}

/// Juge la mesure de cette date, qui vient d'être faite. Une fenêtre de la série pourrait en
/// résumer plusieurs : seule la dernière mesure est encore entière.
Constat juger_la_derniere(const Critere& critere, const metrics::Serie& serie, core::Instant date) {
  const std::optional<metrics::Mesure> derniere = serie.derniere();
  if (!derniere || derniere->instant != date) {
    return juger(critere, {});
  }
  const std::array seule{metrics::Fenetre{.debut = date,
                                          .fin = date + une_microseconde,
                                          .nombre = 1,
                                          .somme = derniere->valeur,
                                          .minimum = derniere->valeur,
                                          .maximum = derniere->valeur}};
  return juger(critere, seule);
}

std::vector<command::Entree> refus_de(const command::Simulation& simulation) {
  std::vector<command::Entree> refus;
  for (const command::Entree& entree : simulation.journal()) {
    if (entree.reponse.refus != world::Refus::Aucun) {
      refus.push_back(entree);
    }
  }
  return refus;
}

}  // namespace

Constat juger(const Critere& critere, std::span<const metrics::Fenetre> fenetres) {
  Constat constat{.reussi = !fenetres.empty()};
  for (const metrics::Fenetre& fenetre : fenetres) {
    for (const double x : {fenetre.minimum, fenetre.maximum}) {
      constat.reussi = constat.reussi && remplit(critere, x);
      if (!constat.pire || pire_que(critere, x, constat.pire->valeur)) {
        constat.pire = metrics::Mesure{fenetre.debut, x};
      }
    }
  }
  return constat;
}

ResultatGraine executer_graine(const Scenario& scenario, std::uint64_t graine,
                               std::size_t nb_threads, metrics::Registre& registre) {
  world::Depart depart = scenario.depart;
  depart.graine = graine;
  command::Simulation simulation{depart, nb_threads, &registre};
  const std::vector<const metrics::Serie*> series = series_jugees(scenario, registre);
  for (const Evenement& evenement : scenario.evenements) {
    simulation.soumettre(evenement.date, evenement.commande);
  }

  ResultatGraine resultat{.graine = graine};
  resultat.constats.resize(scenario.criteres.size());
  const auto juger_a = [&](core::Instant date) {
    for (std::size_t rang = 0; rang < scenario.criteres.size(); ++rang) {
      if (scenario.criteres[rang].date == date) {
        resultat.constats[rang] = juger_la_derniere(scenario.criteres[rang], *series[rang], date);
      }
    }
  };

  // Une mesure se fait dans le pas qui commence à sa date : elle existe une microseconde plus tard.
  std::set<core::Instant> dates;
  for (const Critere& critere : scenario.criteres) {
    if (critere.date && *critere.date < scenario.fin) {
      dates.insert(*critere.date);
    }
  }
  for (const core::Instant date : dates) {
    simulation.avancer_jusqua(date + une_microseconde);
    juger_a(date);
  }

  // Le hash d'abord : à la microseconde suivante, le monde a déjà commencé le pas d'après.
  simulation.avancer_jusqua(scenario.fin);
  resultat.hash = simulation.monde().hash();
  resultat.refus = refus_de(simulation);
  simulation.avancer_jusqua(scenario.fin + une_microseconde);
  juger_a(scenario.fin);
  for (std::size_t rang = 0; rang < scenario.criteres.size(); ++rang) {
    if (!scenario.criteres[rang].date) {
      resultat.constats[rang] = juger(scenario.criteres[rang], series[rang]->fenetres());
    }
  }
  return resultat;
}

Bilan dresser_bilan(const Scenario& scenario, std::span<const ResultatGraine> resultats) {
  if (resultats.empty()) {
    throw std::invalid_argument("dresser_bilan : aucun résultat");
  }
  Bilan bilan{.criteres = std::vector<BilanCritere>(scenario.criteres.size()), .reussi = true};
  for (const ResultatGraine& resultat : resultats) {
    if (resultat.constats.size() != scenario.criteres.size()) {
      throw std::invalid_argument("dresser_bilan : la graine " + std::to_string(resultat.graine) +
                                  " n'a pas un constat par critère");
    }
    for (std::size_t rang = 0; rang < bilan.criteres.size(); ++rang) {
      bilan.criteres[rang].graines_reussies += resultat.constats[rang].reussi ? 1U : 0U;
    }
    bilan.reussi = bilan.reussi && resultat.refus.empty();
  }
  for (std::size_t rang = 0; rang < bilan.criteres.size(); ++rang) {
    BilanCritere& critere = bilan.criteres[rang];
    // Diviser, ne pas multiplier : 0,07 * 100 dépasse 7 en double.
    const double part =
        static_cast<double>(critere.graines_reussies) / static_cast<double>(resultats.size());
    critere.reussi = part >= scenario.criteres[rang].proportion_graines_min;
    bilan.reussi = bilan.reussi && critere.reussi;
  }
  return bilan;
}

}  // namespace alife::scenario
