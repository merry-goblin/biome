// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique viewer (tranche T1.2) : comparaisons avec tolérance, petit
// monde d'essai, affichage par Catch2. Aucune horloge ici : les tests donnent la leur.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/viewer/disks.hpp"
#include "alife/world/particles.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests, comme dans
// headless_helpers.hpp : avant l'implémentation, un appel de la brique peut toujours lever.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace alife::viewer::tests {

using Micros = std::chrono::microseconds;

inline bool is_near(double actual, double expected, double tolerance) {
  return std::abs(actual - expected) <= tolerance;
}

inline bool is_near(core::Vec2<double> actual, core::Vec2<double> expected, double tolerance) {
  return is_near(actual.x, expected.x, tolerance) && is_near(actual.y, expected.y, tolerance);
}

inline core::Vec2<double> widened(core::Vec2<float> v) {
  return {static_cast<double>(v.x), static_cast<double>(v.y)};
}

/// Soixante particules agitées, qui se touchent souvent : chaque pas change l'état. Mouvement
/// toutes les 10 ms, échange toutes les 20 ms.
inline world::Setup small_world(std::uint64_t seed) {
  return {.seed = seed,
          .space = spatial::Space{{8.0F, 6.0F}, spatial::Topology::Torus},
          .particle_count = 60,
          .total_energy = core::Energy{300.0},
          .max_initial_energy = core::Energy{4.0}};
}

inline std::string to_text(core::Vec2<double> v) {
  return "(" + std::to_string(v.x) + " ; " + std::to_string(v.y) + ")";
}

inline std::string to_text(const Color& color) {
  return "(" + std::to_string(color.red) + ", " + std::to_string(color.green) + ", " +
         std::to_string(color.blue) + ")";
}

inline std::string to_text(const Disk& disk) {
  return "disque en " + to_text(widened(disk.center)) + ", rayon " + std::to_string(disk.radius) +
         ", couleur " + to_text(disk.color);
}

}  // namespace alife::viewer::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::viewer::Color> {
  static std::string convert(const alife::viewer::Color& color) {
    return alife::viewer::tests::to_text(color);
  }
};

template <>
struct StringMaker<alife::viewer::Disk> {
  static std::string convert(const alife::viewer::Disk& disk) {
    return alife::viewer::tests::to_text(disk);
  }
};

template <>
struct StringMaker<alife::core::Vec2<double>> {
  static std::string convert(const alife::core::Vec2<double>& v) {
    return alife::viewer::tests::to_text(v);
  }
};

template <>
struct StringMaker<alife::core::Vec2<float>> {
  static std::string convert(const alife::core::Vec2<float>& v) {
    return alife::viewer::tests::to_text(alife::viewer::tests::widened(v));
  }
};

}  // namespace Catch
