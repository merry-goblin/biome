// SPDX-License-Identifier: MIT
#include "alife/headless/command_line.hpp"

#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <ostream>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "alife/headless/outputs.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "arguments.hpp"
#include "campaign.hpp"
#include "formatting.hpp"
#include "messages.hpp"
#include "result_directory.hpp"

// Contrat : alife/headless/command_line.hpp, et fiche T0.12, section 1. Chaque étape est dans son
// fichier ; ici, leur enchaînement.

namespace alife::headless {

namespace {

/// « 2026-12-25 14:03:12 UTC ». Le seul endroit où le programme lit la date réelle.
std::string now() {
  const auto seconds = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
  const auto midnight = std::chrono::floor<std::chrono::days>(seconds);
  const std::chrono::year_month_day day{midnight};
  const std::chrono::hh_mm_ss time_of_day{seconds - midnight};
  const auto two_digits = [](auto number) {
    return (number < 10 ? "0" : "") + std::to_string(number);
  };
  return std::to_string(static_cast<int>(day.year())) + "-" +
         two_digits(static_cast<unsigned>(day.month())) + "-" +
         two_digits(static_cast<unsigned>(day.day())) + " " +
         two_digits(time_of_day.hours().count()) + ":" + two_digits(time_of_day.minutes().count()) +
         ":" + two_digits(time_of_day.seconds().count()) + " UTC";
}

/// Ce qui s'affiche : une ligne par critère, le dossier, le verdict.
std::string console_text(const scenario::Scenario& scenario,
                         const std::vector<scenario::SeedResult>& results,
                         const scenario::Summary& summary, const std::filesystem::path& directory) {
  std::string lines;
  for (std::size_t index = 0; index < scenario.criteria.size(); ++index) {
    const scenario::Criterion& criterion = scenario.criteria[index];
    const scenario::CriterionSummary& criterion_summary = summary.criteria[index];
    lines += std::string{criterion_summary.passed ? "rempli      " : "NON REMPLI  "} +
             criterion.metric + ", " + requirement(criterion) + ", " + when(criterion) +
             " ; graines : " + std::to_string(criterion_summary.passed_seeds) + " sur " +
             std::to_string(results.size()) + ", part exigée " + required_fraction(criterion) +
             "\n";
  }
  std::size_t rejection_count = 0;
  for (const scenario::SeedResult& result : results) {
    rejection_count += result.rejections.size();
  }
  lines += "Résultats : " + to_utf8(directory);
  if (rejection_count > 0) {
    lines += " (événements refusés par le monde : " + std::to_string(rejection_count) +
             ", voir report.md)";
  }
  return lines + "\nVERDICT " + (summary.passed ? "reussi" : "echoue") + "\n";
}

int execute(std::span<const char* const> arguments, std::ostream& output, std::ostream& errors) {
  const Request request = parse_arguments(arguments);
  if (request.help) {
    output << help_text();
    return code_passed;
  }
  const scenario::Scenario scenario = scenario::read_scenario(request.scenario);
  ResultDirectory directory{request.output, scenario.name, request.replace};

  scenario::Summary summary;
  std::string console;
  try {
    const std::vector<scenario::SeedResult> results = run_all_seeds(
        scenario, directory.staging(), request.parallel_seeds, request.threads_per_seed);
    directory.write_file("report.md", report_text(scenario, results, now()));
    directory.write_file("verdict.toml", verdict_text(scenario, results));  // en dernier
    summary = summarize(scenario, results);
    console = console_text(scenario, results, summary, directory.final_path());
  } catch (const DirectoryChanged&) {
    directory.leave_in_place();
    throw;
  } catch (const std::exception& error) {
    throw std::runtime_error(explain(error) + directory.discard());
  }

  const std::string old = quote(directory.old());
  directory.publish();
  // Le résultat est en place : le code est celui du verdict, quoi qu'il arrive ensuite.
  output << console << std::flush;
  try {
    const std::string warning_text = directory.erase_old();
    if (!warning_text.empty()) {
      errors << "biome-headless : avertissement : " << warning_text << '\n';
    }
  } catch (const std::exception&) {
    errors << "biome-headless : avertissement : le nouveau résultat est en place, mais l'ancien, "
           << old << ", n'est peut-être pas effacé en entier\n";
  }
  return summary.passed ? code_passed : code_failed;
}

}  // namespace

int run_command_line(std::span<const char* const> arguments, std::ostream& output,
                     std::ostream& errors) {
  try {
    return execute(arguments, output, errors);
  } catch (const scenario::ScenarioRejected& rejection) {
    errors << rejection.what() << '\n';
    return code_rejected;
  } catch (const RequestRejected& rejection) {
    errors << "biome-headless : " << rejection.what() << '\n';
    return code_rejected;
  } catch (const std::exception& error) {
    try {
      errors << "biome-headless : " << explain(error) << '\n';
    } catch (const std::exception&) {
      errors << "biome-headless : mémoire épuisée\n";  // jusque dans l'écriture du message
    }
    return code_error;
  }
}

}  // namespace alife::headless
