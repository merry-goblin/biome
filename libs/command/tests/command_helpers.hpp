// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique command (tranche T0.11) : type exact d'une erreur, journal
// écrit en clair, commandes tirées au hasard, affichage.

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/random.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"

namespace alife::command::tests {

using core::Energy;
using core::EntityId;
using core::Instant;
using core::Step;
using core::Vec2;
using spatial::Space;
using spatial::Topology;
using world::Setup;
using world::Parameter;
using world::Rejection;

inline constexpr std::array<Topology, 2> both_topologies{Topology::Torus, Topology::Walls};

inline std::string name_of(Topology topology) {
  return topology == Topology::Torus ? "tore" : "murs";
}

// --- Erreurs ------------------------------------------------------------------------------------

/// Type exact d'une erreur : std::out_of_range et d'autres dérivent de std::logic_error, comme
/// std::invalid_argument, et CHECK_THROWS_AS accepte aussi les types dérivés.
enum class Error : std::uint8_t { None, InvalidArgument, Other };

template <class Call>
Error error_from(const Call& call) {
  try {
    call();
  } catch (const std::exception& error) {
    return typeid(error) == typeid(std::invalid_argument) ? Error::InvalidArgument
                                                           : Error::Other;
  }
  return Error::None;
}

// --- Journal en clair ---------------------------------------------------------------------------

template <class Number>
std::string to_text(Number count) {
  std::array<char, 40> buffer{};
  const auto end = std::to_chars(buffer.data(), buffer.data() + buffer.size(), count);
  return {buffer.data(), end.ptr};
}

inline std::string to_text(const Command& command) {
  if (const auto* const addition = std::get_if<AddParticle>(&command)) {
    const std::string text = "ajouter en (" + to_text(addition->position.x) + " ; " +
                              to_text(addition->position.y) + "), " + to_text(addition->energy.value()) +
                              " J";
    return addition->velocity == Vec2<float>{} ? text
                                           : text + ", vitesse (" + to_text(addition->velocity.x) +
                                                 " ; " + to_text(addition->velocity.y) + ")";
  }
  if (const auto* const removal = std::get_if<RemoveParticle>(&command)) {
    return "retirer " + to_text(removal->id.value);
  }
  const auto& change = std::get<SetParameter>(command);
  constexpr std::array<const char*, 4> names{"VitesseMax", "Agitation", "PorteeEchange",
                                            "PartEchangee"};
  return std::string{names.at(static_cast<std::size_t>(change.parameter))} + " = " +
         to_text(change.value);
}

inline std::string to_text(const world::Response& response) {
  constexpr std::array<const char*, 7> names{
      "acceptee",        "PositionHorsDuMonde",  "VitesseInvalide",
      "EnergieInvalide", "ReservoirInsuffisant", "ParticuleInconnue",
      "ValeurInvalide"};
  const std::string text = names.at(static_cast<std::size_t>(response.rejection));
  return response.entity == EntityId{} ? text
                                      : text + ", particule " + to_text(response.entity.value);
}

/// Une ligne du journal : « date : commande -> réponse ».
inline std::string to_text(const JournalEntry& entry) {
  return to_text(entry.instant.microseconds()) + " : " + to_text(entry.command) + " -> " +
         to_text(entry.response);
}

/// Première différence entre deux journaux ; vide s'ils sont égaux.
inline std::string difference(const std::vector<JournalEntry>& actual,
                              const std::vector<JournalEntry>& expected) {
  if (actual == expected) {
    return {};
  }
  const std::size_t common = std::min(actual.size(), expected.size());
  for (std::size_t index = 0; index < common; ++index) {
    if (actual[index] != expected[index]) {
      return "ligne " + to_text(index) + " : <" + to_text(actual[index]) + "> au lieu de <" +
             to_text(expected[index]) + ">";
    }
  }
  return to_text(actual.size()) + " lignes au lieu de " + to_text(expected.size());
}

inline std::size_t rejection_count(const std::vector<JournalEntry>& journal) {
  return static_cast<std::size_t>(
      std::count_if(journal.begin(), journal.end(),
                    [](const JournalEntry& entry) { return entry.response.rejection != Rejection::None; }));
}

// --- Commandes au hasard ------------------------------------------------------------------------

struct TimedCommand {
  Instant instant{};
  Command command{};
};

inline void submit_all(Simulation& simulation, const std::vector<TimedCommand>& commands) {
  for (const TimedCommand& timed : commands) {
    simulation.submit(timed.instant, timed.command);
  }
}

/// Départ des essais au hasard : cent particules qui se touchent souvent, et un réservoir de 120 J
/// environ, que les ajouts épuisent. Mouvement toutes les 10 ms, échange toutes les 15 ms.
inline Setup test_setup(std::uint64_t seed, Topology topology) {
  return {.seed = seed,
          .space = Space{{12.0F, 9.0F}, topology},
          .particle_count = 100,
          .total_energy = Energy{240.0},
          .max_initial_energy = Energy{2.4},
          .movement_period = Step{10'000},
          .exchange_period = Step{15'000}};
}

/// Commandes pour ce départ, tirées par le test : moitié d'ajouts, un quart de retraits, un quart
/// de réglages, dont certains seront refusés. Vingt dates possibles, de 0 à 225 001 us, donc
/// souvent les mêmes : au début d'un pas du mouvement, de l'échange ou des deux, ou de rien ; et
/// une microseconde après. Elles ne sont pas dans l'ordre du temps.
inline std::vector<TimedCommand> random_commands(std::uint64_t seed, std::size_t count) {
  core::RandomStream stream =
      core::Random{seed}.world_stream(core::Usage::Test, core::StepNumber{0});
  const auto between = [&](double minimum, double maximum) {
    return minimum + (maximum - minimum) * stream.uniform();
  };
  std::vector<TimedCommand> commands;
  while (commands.size() < count) {
    const std::int64_t time = std::int64_t{stream.uniform_int(10)} * 25'000;
    const Instant instant{time + std::int64_t{stream.uniform_int(2)}};
    const std::uint32_t kind = stream.uniform_int(4);
    if (kind < 2) {
      const auto x = static_cast<float>(between(-0.5, 12.5));
      const auto y = static_cast<float>(between(-0.5, 9.5));
      const auto vx = static_cast<float>(between(-3.0, 3.0));
      const auto vy = static_cast<float>(between(-3.0, 3.0));
      commands.push_back({instant, AddParticle{{x, y}, {vx, vy}, Energy{between(0.0, 14.0)}}});
    } else if (kind == 2) {
      commands.push_back({instant, RemoveParticle{EntityId{stream.uniform_int(130)}}});
    } else {
      constexpr std::array<double, 4> max_values{6.0, 1.1, 3.0, 1.1};
      const std::uint32_t index = stream.uniform_int(4);
      const double value = between(0.0, max_values.at(index));
      commands.push_back({instant, SetParameter{static_cast<Parameter>(index), value}});
    }
  }
  return commands;
}

}  // namespace alife::command::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::command::tests::Error> {
  static std::string convert(alife::command::tests::Error error) {
    switch (error) {
      case alife::command::tests::Error::None:
        return "aucune erreur";
      case alife::command::tests::Error::InvalidArgument:
        return "std::invalid_argument";
      case alife::command::tests::Error::Other:
        break;
    }
    return "une erreur d'un autre type";
  }
};

}  // namespace Catch
