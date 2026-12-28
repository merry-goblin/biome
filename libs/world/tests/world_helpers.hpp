// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique world (tranche T0.11) : type exact d'une erreur, copie de
// l'état d'un monde, premier écart entre deux états, au bit près et en clair, affichage.

#include <array>
#include <bit>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"

namespace alife::world::tests {

using core::Energy;
using core::EntityId;
using core::Instant;
using core::Step;
using core::Vec2;
using core::Vec3;
using spatial::Space;
using spatial::Topology;

inline constexpr double infinity = std::numeric_limits<double>::infinity();
inline constexpr double quiet_nan = std::numeric_limits<double>::quiet_NaN();
inline constexpr float infinity_f = std::numeric_limits<float>::infinity();
inline constexpr float quiet_nan_f = std::numeric_limits<float>::quiet_NaN();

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
    return typeid(error) == typeid(std::invalid_argument) ? Error::InvalidArgument : Error::Other;
  }
  return Error::None;
}

// --- État d'un monde ----------------------------------------------------------------------------

/// Copie de tout ce qui se lit d'un monde.
struct State {
  Instant instant{};
  Energy reserve{};  ///< énergie du réservoir
  Parameters settings{};
  std::vector<Particle> present{};
};

inline State state_of(const ParticleWorld& world) {
  const auto views = world.particles();
  return {world.now(), world.reservoir(), world.parameters(), {views.begin(), views.end()}};
}

/// Nombre écrit avec assez de chiffres pour que deux valeurs différentes s'écrivent différemment :
/// « -0 » n'est pas « 0 ».
template <class Number>
std::string to_text(Number number) {
  if constexpr (std::floating_point<Number>) {
    std::array<char, 40> buffer{};
    const auto end = std::to_chars(buffer.data(), buffer.data() + buffer.size(), number);
    return {buffer.data(), end.ptr};
  } else {
    return std::to_string(number);
  }
}

/// Retient le premier écart entre deux suites de nombres, comparés par leurs bits.
class FirstDifference {
 public:
  template <class Number>
  void compare(const char* name, Number actual, Number expected) {
    if (text_.empty() && !same_bits(actual, expected)) {
      text_ = std::string{name} + " : " + to_text(actual) + " au lieu de " + to_text(expected);
    }
  }

  void compare(const char* name, Vec3<float> actual, Vec3<float> expected) {
    const std::string start{name};
    compare((start + " x").c_str(), actual.x, expected.x);
    compare((start + " y").c_str(), actual.y, expected.y);
    compare((start + " z").c_str(), actual.z, expected.z);
  }

  [[nodiscard]] bool found() const { return !text_.empty(); }
  [[nodiscard]] const std::string& text() const { return text_; }

 private:
  template <class Number>
  static bool same_bits(Number a, Number b) {
    if constexpr (std::same_as<Number, double>) {
      return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
    } else if constexpr (std::same_as<Number, float>) {
      return std::bit_cast<std::uint32_t>(a) == std::bit_cast<std::uint32_t>(b);
    } else {
      return a == b;
    }
  }

  std::string text_{};
};

/// Premier écart entre deux états, au bit près ; vide s'ils sont identiques.
inline std::string difference(const State& actual, const State& expected) {
  FirstDifference first_difference;
  first_difference.compare("instant", actual.instant.microseconds(),
                           expected.instant.microseconds());
  first_difference.compare("vitesse_max", actual.settings.max_speed, expected.settings.max_speed);
  first_difference.compare("agitation", actual.settings.agitation, expected.settings.agitation);
  first_difference.compare("portee_echange", actual.settings.exchange_range,
                           expected.settings.exchange_range);
  first_difference.compare("part_echangee", actual.settings.exchange_fraction,
                           expected.settings.exchange_fraction);
  first_difference.compare("nombre de particules", actual.present.size(), expected.present.size());
  for (std::size_t index = 0; index < expected.present.size() && !first_difference.found();
       ++index) {
    const Particle& item = actual.present[index];
    const Particle& other = expected.present[index];
    first_difference.compare("identifiant", item.id.value, other.id.value);
    first_difference.compare("position", item.position, other.position);
    first_difference.compare("vitesse", item.velocity, other.velocity);
    first_difference.compare("energie", item.energy.value(), other.energy.value());
    if (first_difference.found()) {
      return "particule " + to_text(other.id.value) + ", " + first_difference.text();
    }
  }
  first_difference.compare("reservoir", actual.reserve.value(), expected.reserve.value());
  return first_difference.text();
}

/// Vide si deux mondes ont le même hash ; sinon, ce qui diffère en premier.
template <class World, class OtherWorld>
std::string hash_difference(const World& actual, const OtherWorld& expected) {
  if (actual.hash() == expected.hash()) {
    return {};
  }
  const std::string first_difference = difference(state_of(actual), state_of(expected));
  return first_difference.empty()
             ? "etats egaux, hash differents : dernier identifiant ou calcul du hash"
             : first_difference;
}

// --- Tirages du test ----------------------------------------------------------------------------

/// Nombres tirés par le test lui-même, dans l'usage Essai : aucun lien avec ceux du monde.
class Draws {
 public:
  explicit Draws(std::uint64_t seed)
      : stream_{core::Random{seed}.world_stream(core::Usage::Test, core::StepNumber{0})} {}

  /// Point de l'espace, jamais sur le côté.
  Vec2<float> point(const Space& space) {
    const float x = stream_.uniformf() * space.size().x;
    const float y = stream_.uniformf() * space.size().y;
    return {x, y};
  }

  /// Vitesse dont chaque composante est entre -limite et limite.
  Vec2<float> velocity(float limit) {
    const float x = limit * (2.0F * stream_.uniformf() - 1.0F);
    const float y = limit * (2.0F * stream_.uniformf() - 1.0F);
    return {x, y};
  }

  Energy energy(double maximum) { return Energy{maximum * stream_.uniform()}; }

  /// Entier de 0 à borne - 1.
  std::size_t index(std::size_t bound) {
    return stream_.uniform_int(static_cast<std::uint32_t>(bound));
  }

 private:
  core::RandomStream stream_;
};

}  // namespace alife::world::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::world::tests::Error> {
  static std::string convert(alife::world::tests::Error error) {
    switch (error) {
      case alife::world::tests::Error::None:
        return "aucune erreur";
      case alife::world::tests::Error::InvalidArgument:
        return "std::invalid_argument";
      case alife::world::tests::Error::Other:
        break;
    }
    return "une erreur d'un autre type";
  }
};

template <>
struct StringMaker<alife::world::Response> {
  static std::string convert(const alife::world::Response& response) {
    static constexpr std::array<const char*, 7> names{
        "acceptee",        "PositionHorsDuMonde",  "VitesseInvalide",
        "EnergieInvalide", "ReservoirInsuffisant", "ParticuleInconnue",
        "ValeurInvalide"};
    const auto index = static_cast<std::size_t>(response.rejection);
    return std::string{index < names.size() ? names[index] : "refus inconnu"} + ", particule " +
           std::to_string(response.entity.value);
  }
};

template <>
struct StringMaker<alife::core::Energy> {
  static std::string convert(const alife::core::Energy& energy) {
    return alife::world::tests::to_text(energy.value()) + " J";
  }
};

}  // namespace Catch
