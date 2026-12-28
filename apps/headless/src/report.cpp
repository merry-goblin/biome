// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <variant>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/headless/outputs.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/world/particles.hpp"
#include "formatting.hpp"

// rapport.md. Contrat : alife/headless/sorties.hpp. Mise en page pour Obsidian : un encadré
// (« callout ») pour le verdict, des tableaux ; lisible aussi comme un simple texte.

namespace alife::headless {

namespace {

std::string code(const std::string& name) {
  return "`" + name + "`";
}

/// « 3. `particules` » : le même critère d'un tableau à l'autre.
std::string criterion_title(const scenario::Scenario& scenario, std::size_t index) {
  return std::to_string(index + 1) + ". " + code(scenario.criteria[index].metric);
}

// --- Verdict ------------------------------------------------------------------------------------

std::string banner(const scenario::Summary& summary, std::size_t rejection_count) {
  const auto satisfied_count = std::ranges::count(summary.criteria, true, &scenario::CriterionSummary::passed);
  const std::string rejection = rejection_count == 0 ? "aucun" : std::to_string(rejection_count);
  return std::string{summary.passed ? "> [!success] Réussi\n" : "> [!failure] Échoué\n"} +
         "> Critères remplis : " + std::to_string(satisfied_count) + " sur " +
         std::to_string(summary.criteria.size()) + ". Événements refusés par le monde : " + rejection +
         ".\n";
}

// --- Critères -----------------------------------------------------------------------------------

std::string criteria_table(const scenario::Scenario& scenario, const scenario::Summary& summary,
                                 std::size_t seed_count) {
  std::string table =
      "## Critères\n\n"
      "| Critère | Exigence | Mesures jugées | Graines qui le remplissent | Part exigée | Verdict "
      "|\n|---|---|---|---|---|---|\n";
  for (std::size_t index = 0; index < scenario.criteria.size(); ++index) {
    const scenario::Criterion& criterion = scenario.criteria[index];
    table += "| " + criterion_title(scenario, index) + " | " + requirement(criterion) + " | " +
               when(criterion) + " | " + std::to_string(summary.criteria[index].passed_seeds) +
               " sur " + std::to_string(seed_count) + " | " + required_fraction(criterion) + " | " +
               (summary.criteria[index].passed ? "rempli" : "**non rempli**") + " |\n";
  }
  return table;
}

// --- Graines ------------------------------------------------------------------------------------

std::string cell(const scenario::Finding& finding) {
  const std::string sample =
      finding.worst ? to_text(finding.worst->value) + " à " + to_text(finding.worst->instant)
                   : "aucune mesure";
  return finding.passed ? sample : "**non** : " + sample;
}

/// Durée des fenêtres qui résument chaque série (metrics, Serie::fenetres) : les mesures, une par
/// période de mouvement, de 0 à la fin comprise, tiennent dans autant de fenêtres que le registre
/// en garde. Une période tant qu'il y a assez de fenêtres, puis le double, autant de fois qu'il
/// faut.
core::Step window_duration(const scenario::Scenario& scenario) {
  const std::int64_t period = scenario.setup.movement_period.microseconds();
  std::int64_t last = scenario.end.microseconds() / period;  // rang de la dernière fenêtre
  std::int64_t duration = period;
  while (last >= static_cast<std::int64_t>(metrics::Registry::default_max_windows)) {
    last /= 2;
    duration *= 2;
  }
  return core::Step{duration};
}

/// Ce que veut dire la date d'une pire valeur, s'il faut le préciser.
std::string times_note(const scenario::Scenario& scenario) {
  const core::Step duration = window_duration(scenario);
  if (duration == scenario.setup.movement_period) {
    return {};
  }
  const std::string duration_text = to_text(core::Instant{duration.microseconds()});
  return "Cette simulation est longue : ses mesures sont résumées par fenêtres de " + duration_text +
         ". La date donnée est alors celle du début de la fenêtre ; la valeur a été mesurée à "
         "cette "
         "date, ou dans les " +
         duration_text + " qui suivent. Un critère jugé à une seule date n'est pas concerné.\n\n";
}

std::string seeds_table(const scenario::Scenario& scenario,
                                std::span<const scenario::SeedResult> results) {
  std::string table =
      "## Graines\n\n"
      "Pour chaque critère, la valeur mesurée la plus défavorable, et sa date. « **non** » : cette "
      "graine ne remplit pas le critère.\n\n" +
      times_note(scenario) + "| Graine |";
  std::string separator_row = "|---|";
  for (std::size_t index = 0; index < scenario.criteria.size(); ++index) {
    table += " " + criterion_title(scenario, index) + " |";
    separator_row += "---|";
  }
  table += " Refus | Hash final |\n" + separator_row + "---|---|\n";
  for (const scenario::SeedResult& result : results) {
    table += "| " + std::to_string(result.seed) + " |";
    for (const scenario::Finding& finding : result.findings) {
      table += " " + cell(finding) + " |";
    }
    table += " " + std::to_string(result.rejections.size()) + " | " +
               code(format_hash(result.hash)) + " |\n";
  }
  return table;
}

// --- Événements refusés -------------------------------------------------------------------------

std::string pair_text(core::Vec2<float> vector) {
  return "(" + to_text(vector.x) + " ; " + to_text(vector.y) + ")";
}

/// Une commande, telle que l'écrit un scénario.
struct CommandText {
  std::string operator()(const command::AddParticle& addition) const {
    return "ajouter une particule en " + pair_text(addition.position) + ", vitesse " +
           pair_text(addition.velocity) + ", " + to_text(addition.energy.value()) + " J";
  }
  std::string operator()(const command::RemoveParticle& removal) const {
    return "retirer la particule " + std::to_string(removal.id.value);
  }
  std::string operator()(const command::SetParameter& change) const {
    return "donner à " + code(name_of(change.parameter)) + " la valeur " + to_text(change.value);
  }

 private:
  static std::string name_of(world::Parameter parameter) {
    switch (parameter) {
      case world::Parameter::MaxSpeed:
        return "vitesse_max_m_s";
      case world::Parameter::Agitation:
        return "agitation";
      case world::Parameter::ExchangeRange:
        return "portee_echange_m";
      case world::Parameter::ExchangeFraction:
        break;
    }
    return "part_echangee";
  }
};

std::string why(world::Rejection rejection) {
  switch (rejection) {
    case world::Rejection::None:
      break;
    case world::Rejection::PositionOutsideWorld:
      return "position hors du monde";
    case world::Rejection::InvalidVelocity:
      return "vitesse qui n'est pas un nombre fini";
    case world::Rejection::InvalidEnergy:
      return "énergie négative, ou qui n'est pas un nombre fini";
    case world::Rejection::InsufficientReservoir:
      return "le réservoir contient moins que l'énergie demandée";
    case world::Rejection::UnknownParticle:
      return "particule jamais ajoutée, ou déjà retirée";
    case world::Rejection::InvalidValue:
      return "valeur hors des bornes de ce paramètre";
  }
  return "aucune raison donnée";
}

std::string rejections_table(std::span<const scenario::SeedResult> results) {
  std::string table =
      "\n## Événements refusés\n\n"
      "Un événement que le monde refuse fait échouer le scénario, même si tous ses critères sont "
      "remplis.\n\n| Graine | Date | Événement | Raison du refus |\n|---|---|---|---|\n";
  for (const scenario::SeedResult& result : results) {
    for (const command::JournalEntry& entry : result.rejections) {
      table += "| " + std::to_string(result.seed) + " | " + to_text(entry.instant) + " | " +
                 std::visit(CommandText{}, entry.command) + " | " + why(entry.response.rejection) +
                 " |\n";
    }
  }
  return table;
}

}  // namespace

std::string report_text(const scenario::Scenario& scenario,
                          std::span<const scenario::SeedResult> results,
                          std::string_view date) {
  const scenario::Summary summary = summarize(scenario, results);
  std::size_t rejection_count = 0;
  for (const scenario::SeedResult& result : results) {
    rejection_count += result.rejections.size();
  }
  return "# Rapport du scénario " + scenario.name + "\n\n" + banner(summary, rejection_count) +
         "\nDate : " + std::string{date} + "\n\nDurée simulée : " + to_text(scenario.end) +
         ". Graines : " + std::to_string(results.size()) + ".\n\n" +
         criteria_table(scenario, summary, results.size()) + "\n" +
         seeds_table(scenario, results) +
         (rejection_count == 0 ? std::string{} : rejections_table(results));
}

}  // namespace alife::headless
