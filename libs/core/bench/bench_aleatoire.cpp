// SPDX-License-Identifier: MIT
// Coût de l'aléatoire à compteur (tranche T0.8, interface B, C17), en nombre d'instructions.
// Nombre fixe d'itérations, aucune horloge : la macro BENCHMARK de Catch2, qui règle ses itérations
// sur le temps, n'est pas employée. Après chaque zone, la moyenne des tirages est vérifiée : sans
// cela, le compilateur pourrait supprimer un calcul dont le résultat ne sert pas. Graine fixe, donc
// tirages fixes ; tolérances d'au moins neuf écarts-types.

#include <cstdint>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "zone_mesuree.hpp"

namespace {

using alife::core::Aleatoire;
using alife::core::FluxAleatoire;
using alife::core::IdEntite;
using alife::core::NumeroPas;
using alife::core::Usage;

constexpr std::uint64_t graine = 20261209;
constexpr int tirages = 100000;
constexpr double nombre = tirages;
constexpr double deux_puissance_32 = 4294967296.0;

FluxAleatoire un_flux() {
  return Aleatoire{graine}.flux(IdEntite{1}, Usage::Essai, NumeroPas{0});
}

/// Moyenne d'une somme de mots, ramenée à [0, 1).
double moyenne_des_mots(std::uint64_t somme) {
  return static_cast<double>(somme) / nombre / deux_puissance_32;
}

}  // namespace

TEST_CASE("100000 tirages mot", "[core][aleatoire][C17]") {
  FluxAleatoire flux = un_flux();
  std::uint64_t somme = 0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < tirages; ++i) {
    somme += flux.mot();
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  const double moyenne = moyenne_des_mots(somme);
  CHECK(moyenne > 0.49);
  CHECK(moyenne < 0.51);
}

TEST_CASE("100000 tirages uniforme", "[core][aleatoire][C17]") {
  FluxAleatoire flux = un_flux();
  double somme = 0.0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < tirages; ++i) {
    somme += flux.uniforme();
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  CHECK(somme / nombre > 0.49);
  CHECK(somme / nombre < 0.51);
}

TEST_CASE("100000 tirages normale", "[core][aleatoire][C17]") {
  FluxAleatoire flux = un_flux();
  double somme = 0.0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < tirages; ++i) {
    somme += flux.normale(10.0, 1.0);
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  CHECK(somme / nombre > 9.95);
  CHECK(somme / nombre < 10.05);
}

TEST_CASE("100000 tirages entier", "[core][aleatoire][C17]") {
  FluxAleatoire flux = un_flux();
  std::uint64_t somme = 0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < tirages; ++i) {
    somme += flux.entier(6);
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  CHECK(static_cast<double>(somme) / nombre > 2.45);
  CHECK(static_cast<double>(somme) / nombre < 2.55);
}

TEST_CASE("100000 flux ouverts puis un mot", "[core][aleatoire][C17]") {
  const Aleatoire aleatoire{graine};
  std::uint64_t somme = 0;
  CACHEGRIND_START_INSTRUMENTATION;
  for (std::uint64_t entite = 1; entite <= static_cast<std::uint64_t>(tirages); ++entite) {
    somme += aleatoire.flux(IdEntite{entite}, Usage::Essai, NumeroPas{0}).mot();
  }
  CACHEGRIND_STOP_INSTRUMENTATION;
  const double moyenne = moyenne_des_mots(somme);
  CHECK(moyenne > 0.49);
  CHECK(moyenne < 0.51);
}
