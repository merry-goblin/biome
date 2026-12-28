// SPDX-License-Identifier: MIT
#include <cstddef>
#include <span>
#include <string>

#include "alife/headless/outputs.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "formatting.hpp"

// verdict.toml. Contrat : alife/headless/sorties.hpp, et fiche T0.12, section 1 (table V). Écrit à
// la main plutôt que par toml++, qui trie les clés et n'écrit pas les réels de la même façon d'une
// version à l'autre (fiche « TOML - lire un fichier avec tomlplusplus », section 5).

namespace alife::headless {

namespace {

/// Un réel pour TOML : « 100 » y serait un entier.
std::string real(double number) {
  std::string digits = to_text(number);
  if (digits.find_first_not_of("-0123456789") == std::string::npos) {
    digits += ".0";
  }
  return digits;
}

std::string boolean_text(bool flag) {
  return flag ? "true" : "false";
}

std::string name_of(scenario::Condition condition) {
  switch (condition) {
    case scenario::Condition::AtLeast:
      return "au_moins";
    case scenario::Condition::AtMost:
      return "au_plus";
    case scenario::Condition::EqualTo:
      break;
  }
  return "constant_a";
}

std::string criterion_block(const scenario::Criterion& criterion,
                            const scenario::CriterionSummary& summary) {
  std::string block = "\n[[criteres]]\nmetrique = \"" + criterion.metric + "\"\ncondition = \"" +
                      name_of(criterion.condition) + "\"\nvaleur = " + real(criterion.value) + "\n";
  if (criterion.condition == scenario::Condition::EqualTo) {
    block += "tolerance_relative = " + real(criterion.relative_tolerance) + "\n";
  }
  if (criterion.time) {
    block += "au_us = " + std::to_string(criterion.time->microseconds()) + "\n";
  }
  return block + "proportion_graines_min = " + real(criterion.min_seed_fraction) +
         "\ngraines_reussies = " + std::to_string(summary.passed_seeds) +
         "\nreussi = " + boolean_text(summary.passed) + "\n";
}

std::string seed_block(const scenario::SeedResult& result) {
  std::string passed_flags;
  std::string values;
  for (const scenario::Finding& finding : result.findings) {
    const char* const separator = passed_flags.empty() ? "" : ", ";
    passed_flags += separator + boolean_text(finding.passed);
    values += separator + (finding.worst ? real(finding.worst->value) : "nan");
  }
  return "\n[[graines]]\ngraine = " + std::to_string(result.seed) + "\nhash = \"" +
         format_hash(result.hash) + "\"\nrefus = " + std::to_string(result.rejections.size()) +
         "\nreussis = [" + passed_flags + "]\nvaleurs = [" + values + "]\n";
}

}  // namespace

std::string verdict_text(const scenario::Scenario& scenario,
                         std::span<const scenario::SeedResult> results) {
  const scenario::Summary summary = summarize(scenario, results);
  std::string contents = "scenario = \"" + scenario.name +
                         "\"\nreussi = " + boolean_text(summary.passed) +
                         "\nduree_us = " + std::to_string(scenario.end.microseconds()) + "\n";
  for (std::size_t index = 0; index < scenario.criteria.size(); ++index) {
    contents += criterion_block(scenario.criteria[index], summary.criteria[index]);
  }
  for (const scenario::SeedResult& result : results) {
    contents += seed_block(result);
  }
  return contents;
}

}  // namespace alife::headless
