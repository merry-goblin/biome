// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique scenario (tranche T0.12) : texte de départ de la table F,
// fautes d'une lecture en clair, contenu d'un Scenario en clair, type exact d'une erreur, dossiers.

#include <array>
#include <charconv>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <typeinfo>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/command/commands.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests, par précaution, comme
// dans metrics_helpers.hpp : avant l'implémentation, tout appel de la brique lève une erreur.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace alife::scenario::tests {

using core::Energy;
using core::EntityId;
using core::Instant;
using core::Step;
using spatial::Space;
using spatial::Topology;

using Lines = std::vector<std::string>;

// --- Nombres en texte ---------------------------------------------------------------------------

/// Nombre écrit avec assez de chiffres pour être relu au bit près : « -0 » n'est pas « 0 ». Tous
/// les NaN s'écrivent « nan ».
template <class Number>
std::string to_text(Number number) {
  if constexpr (std::floating_point<Number>) {
    if (std::isnan(number)) {
      return "nan";
    }
  }
  std::array<char, 40> buffer{};
  const auto end = std::to_chars(buffer.data(), buffer.data() + buffer.size(), number);
  return {buffer.data(), end.ptr};
}

// --- Texte de départ de la table F --------------------------------------------------------------

/// Une ligne à remplacer, comptée depuis 1. Remplacée par rien, elle reste, vide.
struct Replacement {
  std::size_t line{};
  std::string new_line{};
};

/// Le texte de départ de la table F, où ces lignes sont remplacées.
inline std::string scenario_with(const std::vector<Replacement>& replacements) {
  std::array<std::string, 25> lines{
      "[scenario]",
      "name = \"essai\"",
      "duration_s = 1",
      "seeds = [1, 2, 3]",
      "",
      "[world]",
      "type = \"particles\"",
      "size_m = [8, 8]",
      "total_energy_j = 100",
      "",
      "[initial_population]",
      "count = 20",
      "max_energy_j = 4",
      "",
      "[[events]]",
      "time_s = 0.5",
      "type = \"remove_particle\"",
      "particle = 3",
      "",
      "[[criteria]]",
      "metric = \"total_energy\"",
      "condition = \"equal_to\"",
      "value = 100",
      "relative_tolerance = 1e-12",
      "",
  };
  for (const Replacement& item : replacements) {
    lines.at(item.line - 1) = item.new_line;
  }
  std::string contents;
  for (const std::string& line : lines) {
    contents += line + '\n';
  }
  return contents;
}

/// Pour les messages d'échec.
inline std::string describe_replacements(const std::vector<Replacement>& replacements) {
  std::string list;
  for (const Replacement& item : replacements) {
    list += "ligne " + std::to_string(item.line) + " : <" + item.new_line + "> ";
  }
  return list;
}

// --- Fautes d'une lecture -----------------------------------------------------------------------

/// Une faute, sans son texte libre : « ligne clé », ou « ligne TOML mal formé ».
inline std::string digest(const Error& error) {
  const std::size_t end = error.message.find(" : ");
  const bool well_formed = end != std::string::npos && end + 3 < error.message.size();
  return std::to_string(error.line) + " " +
         (well_formed ? error.message.substr(0, end)
                      : "(sans \" : \" suivi d'un texte) " + error.message);
}

/// Toutes les fautes d'un appel, dans leur ordre ; vide s'il a réussi.
template <class Call>
std::vector<Error> errors_from(const Call& call) {
  try {
    static_cast<void>(call());
  } catch (const ScenarioRejected& rejection) {
    return rejection.errors();
  } catch (const std::exception& error) {
    return {{{}, 0, std::string{"erreur d'un autre type : "} + error.what()}};
  }
  return {};
}

/// Les fautes d'un texte, résumées ; chacune doit citer le fichier `path`.
inline Lines errors_in(std::string_view contents,
                       const std::filesystem::path& path = "essai.toml") {
  Lines errors;
  for (const Error& item : errors_from([&] { return parse_scenario(contents, path); })) {
    errors.push_back(digest(item) + (item.file == path ? "" : " (fichier mal cite)"));
  }
  return errors;
}

// --- Contenu d'un scénario ----------------------------------------------------------------------

inline std::string to_text(const command::Command& command) {
  if (const auto* const addition = std::get_if<command::AddParticle>(&command)) {
    return "ajouter en (" + to_text(addition->position.x) + " ; " + to_text(addition->position.y) +
           "), vitesse (" + to_text(addition->velocity.x) + " ; " + to_text(addition->velocity.y) +
           "), " + to_text(addition->energy.value()) + " J";
  }
  if (const auto* const removal = std::get_if<command::RemoveParticle>(&command)) {
    return "retirer " + to_text(removal->id.value);
  }
  const auto& change = std::get<command::SetParameter>(command);
  constexpr std::array<const char*, 4> names{"MaxSpeed", "Agitation", "ExchangeRange",
                                             "ExchangeFraction"};
  return std::string{names.at(static_cast<std::size_t>(change.parameter))} + " = " +
         to_text(change.value);
}

inline std::string to_text(const Criterion& criterion) {
  constexpr std::array<const char*, 3> names{"at_least", "at_most", "equal_to"};
  return criterion.metric + " " + names.at(static_cast<std::size_t>(criterion.condition)) + " " +
         to_text(criterion.value) + ", tolerance " + to_text(criterion.relative_tolerance) + ", " +
         (criterion.time ? "a " + to_text(criterion.time->microseconds()) + " us" : "toujours") +
         ", proportion " + to_text(criterion.min_seed_fraction);
}

/// Tous les champs d'un scénario, une information par ligne.
inline Lines describe(const Scenario& scenario) {
  const world::Setup& setup = scenario.setup;
  Lines lines{
      "nom " + scenario.name,
      "fin " + to_text(scenario.end.microseconds()) + " us",
      "depart " + to_text(scenario.start.microseconds()) + " us",
      "graine du depart " + to_text(setup.seed),
      "espace " + to_text(setup.space.size().x) + " x " + to_text(setup.space.size().y) +
          (setup.space.topology() == Topology::Torus ? " en tore" : " entre des murs"),
      "max_speed " + to_text(setup.parameters.max_speed),
      "agitation " + to_text(setup.parameters.agitation),
      "exchange_range " + to_text(setup.parameters.exchange_range),
      "exchange_fraction " + to_text(setup.parameters.exchange_fraction),
      "particle_count " + to_text(setup.particle_count),
      "total_energy " + to_text(setup.total_energy.value()),
      "max_initial_energy " + to_text(setup.max_initial_energy.value()),
      "movement_period " + to_text(setup.movement_period.microseconds()) + " us",
      "exchange_period " + to_text(setup.exchange_period.microseconds()) + " us",
  };
  for (const std::uint64_t seed : scenario.seeds) {
    lines.push_back("graine " + to_text(seed));
  }
  for (const Event& event : scenario.events) {
    lines.push_back("a " + to_text(event.time.microseconds()) + " us, " + to_text(event.command));
  }
  for (const Criterion& criterion : scenario.criteria) {
    lines.push_back("critere " + to_text(criterion));
  }
  return lines;
}

/// Ce que contient ce texte, ou ses fautes s'il est refusé.
inline Lines parsed_lines(std::string_view contents) {
  Lines lines;
  const std::vector<Error> errors = errors_from([&] {
    const Scenario parsed = parse_scenario(contents, "essai.toml");
    lines = describe(parsed);
    return 0;
  });
  for (const Error& item : errors) {
    lines.push_back("faute " + digest(item));
  }
  return lines;
}

// --- Autres erreurs -----------------------------------------------------------------------------

/// Type exact d'une erreur : std::out_of_range et d'autres dérivent de std::logic_error, comme
/// std::invalid_argument, et CHECK_THROWS_AS accepte aussi les types dérivés.
enum class Thrown : std::uint8_t { Nothing, InvalidArgument, Other };

template <class Call>
Thrown thrown_by(const Call& call) {
  try {
    static_cast<void>(call());
  } catch (const std::exception& error) {
    return typeid(error) == typeid(std::invalid_argument) ? Thrown::InvalidArgument : Thrown::Other;
  }
  return Thrown::Nothing;
}

// --- Dossiers -----------------------------------------------------------------------------------

/// Dossier neuf, à ce seul test, effacé avec tout son contenu à la fin, même après un échec. ctest
/// lance plusieurs tests à la fois : un seul obtient chaque nom. Une erreur fait passer au nom
/// suivant, comme un nom pris (voir metrics_helpers.hpp).
class TemporaryDirectory {
 public:
  TemporaryDirectory() : path_{create()} {}

  TemporaryDirectory(const TemporaryDirectory&) = delete;
  TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;
  TemporaryDirectory(TemporaryDirectory&&) = delete;
  TemporaryDirectory& operator=(TemporaryDirectory&&) = delete;

  ~TemporaryDirectory() {
    std::error_code ignored;
    std::filesystem::remove_all(path_, ignored);
  }

  [[nodiscard]] const std::filesystem::path& path() const { return path_; }

 private:
  static constexpr int max_attempts = 1000;

  static std::filesystem::path create() {
    const std::filesystem::path base = std::filesystem::temp_directory_path();
    std::error_code error;
    for (int number = 0; number < max_attempts; ++number) {
      std::filesystem::path trial = base / ("biome-scenario-" + std::to_string(number));
      if (std::filesystem::create_directory(trial, error)) {
        return trial;
      }
    }
    throw std::filesystem::filesystem_error{
        "aucun dossier temporaire : tous les noms biome-scenario-<n> sont pris ou refuses", base,
        error};
  }

  std::filesystem::path path_;
};

/// Change le dossier courant du programme ; revient à l'ancien à la fin, même après une erreur.
class WorkingDirectory {
 public:
  explicit WorkingDirectory(const std::filesystem::path& directory)
      : old_{std::filesystem::current_path()} {
    std::filesystem::current_path(directory);
  }
  WorkingDirectory(const WorkingDirectory&) = delete;
  WorkingDirectory& operator=(const WorkingDirectory&) = delete;
  WorkingDirectory(WorkingDirectory&&) = delete;
  WorkingDirectory& operator=(WorkingDirectory&&) = delete;
  ~WorkingDirectory() {
    std::error_code ignored;
    std::filesystem::current_path(old_, ignored);
  }

 private:
  std::filesystem::path old_;
};

/// Écrit ce fichier, et ses dossiers parents au besoin.
inline void write_file(const std::filesystem::path& file, std::string_view bytes) {
  std::filesystem::create_directories(file.parent_path());
  std::ofstream stream{file, std::ios::binary};
  stream << bytes;
}

}  // namespace alife::scenario::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::scenario::tests::Thrown> {
  static std::string convert(alife::scenario::tests::Thrown thrown) {
    switch (thrown) {
      case alife::scenario::tests::Thrown::Nothing:
        return "aucune erreur";
      case alife::scenario::tests::Thrown::InvalidArgument:
        return "std::invalid_argument";
      case alife::scenario::tests::Thrown::Other:
        break;
    }
    return "une erreur d'un autre type";
  }
};

}  // namespace Catch
