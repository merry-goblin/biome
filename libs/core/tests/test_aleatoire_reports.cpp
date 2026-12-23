// SPDX-License-Identifier: MIT
// Reports de la tranche T0.6, sur l'aléatoire à compteur (tranche T0.7) : échec d'entier() après
// des rejets qui franchissent un bloc (C18), poisson() comparé à sa formule (C19), précisions de
// contrat de flux() (C20).
//
// Tous ces tests passent dès la porte : le code éprouvé est celui de T0.6.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "outils_aleatoire.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::Aleatoire;
using alife::core::FluxAleatoire;
using alife::core::IdEntite;
using alife::core::NumeroPas;
using alife::core::Usage;
using alife::core::tests::Arguments;
using alife::core::tests::base;
using alife::core::tests::inconnu_du_compilateur;
using alife::core::tests::ouvrir;
using alife::core::tests::Releve;
using alife::core::tests::sauter;
using alife::core::tests::texte;
using alife::core::tests::tirer_arguments;
using alife::core::tests::tirer_releve;
using alife::core::tests::v_max;

/// Contrat de poisson(), écrit en double, dans l'ordre du contrat.
std::uint32_t poisson_formule(double u, double moyenne) {
  double p = std::exp(-moyenne);
  double f = p;
  std::uint32_t x = 0;
  while (u >= f) {
    x = x + 1U;
    p = p * (moyenne / static_cast<double>(x));
    if (f + p == f) {
      return x;
    }
    f = f + p;
  }
  return x;
}

/// Uniforme de ce flux, puis tirage de Poisson du même flux : le flux est rouvert à chaque fois.
double uniforme_du_flux(const Arguments& a) {
  FluxAleatoire flux = ouvrir(a);
  return flux.uniforme();
}

std::uint32_t poisson_du_flux(const Arguments& a, double moyenne) {
  FluxAleatoire flux = ouvrir(a);
  return flux.poisson(moyenne);
}

}  // namespace

// --- C18 : entier() échoue après des rejets qui franchissent un bloc ----------------------------

TEST_CASE("C18 T07 - entier echoue apres des rejets sur deux blocs", "[core][aleatoire][C18]") {
  // Avant-dernier bloc, dernier mot : ce mot et les quatre du dernier bloc sont tous rejetés.
  FluxAleatoire flux = ouvrir({1, 1, Usage::Essai, 1, 0xFFFF'FFFEU});
  sauter(flux, 3);
  CHECK_THROWS_AS(flux.entier(0x8000'0001U), std::overflow_error);
  CHECK_THROWS_AS(flux.entier(0x8000'0001U), std::overflow_error);
  CHECK(flux.mot() == 0x9F43'7A8BU);
  CHECK(flux.mot() == 0xAEE5'CCE1U);
}

// --- C19 : poisson() suit sa formule ------------------------------------------------------------

TEST_CASE("C19 T07 - propriete - poisson pres d une bascule", "[core][aleatoire][C19]") {
  rc::prop("C19 poisson égale sa formule de part et d'autre de la moyenne où elle change", [] {
    constexpr double moyenne_max = FluxAleatoire::moyenne_poisson_max;
    const Arguments a = tirer_arguments(1);
    const double u = uniforme_du_flux(a);
    const std::uint32_t rang_max = poisson_formule(u, moyenne_max);
    RC_PRE(rang_max >= 1U);  // u < exp(-10) : aucune bascule, moins d'un cas sur 20 000
    const auto rang = static_cast<std::uint32_t>(
        *rc::gen::resize(100, rc::gen::inRange(1, static_cast<int>(rang_max) + 1)).as("rang"));

    // Dichotomie : la formule donne moins de `rang` à la moyenne basse, au moins `rang` à la haute.
    double basse = 0.0;
    double haute = moyenne_max;
    for (int tour = 0; tour < 100; ++tour) {
      const double milieu = basse + (haute - basse) / 2.0;
      if (poisson_formule(u, milieu) >= rang) {
        haute = milieu;
      } else {
        basse = milieu;
      }
    }
    const double avant = haute * (1.0 - 1e-10);
    const double apres = (std::min)(haute * (1.0 + 1e-10), moyenne_max);
    RC_LOG() << "u " << texte(u) << ", moyennes " << texte(avant) << " et " << texte(apres) << '\n';

    // Sans bascule entre les deux moyennes, le cas ne prouverait rien.
    RC_ASSERT(poisson_formule(u, avant) == rang - 1U);
    RC_ASSERT(poisson_formule(u, apres) == rang);
    RC_ASSERT(poisson_du_flux(a, avant) == rang - 1U);
    RC_ASSERT(poisson_du_flux(a, apres) == rang);
  });
}

TEST_CASE("C19 T07 - poisson avec les mots maximaux", "[core][aleatoire][C19]") {
  const double u = uniforme_du_flux(v_max);
  CHECK(u == 1.0 - 0x1p-53);
  constexpr int nombre = 10000;
  int conformes = 0;
  int premiere_anomalie = 0;
  for (int k = 1; k <= nombre; ++k) {
    const double moyenne = inconnu_du_compilateur(static_cast<double>(k) / 1000.0);
    if (poisson_du_flux(v_max, moyenne) == poisson_formule(u, moyenne)) {
      ++conformes;
    } else if (premiere_anomalie == 0) {
      premiere_anomalie = k;
    }
  }
  CAPTURE(premiere_anomalie);  // en millièmes ; 0 : aucune
  CHECK(conformes == nombre);
}

// --- C20 : précisions du contrat de flux() ------------------------------------------------------

TEST_CASE("C20 T07 - entite nulle et pas trop grand", "[core][aleatoire][C20]") {
  const Aleatoire aleatoire{1};
  constexpr NumeroPas trop_grand{std::uint64_t{1} << 48U};
  CHECK_THROWS_AS(aleatoire.flux(IdEntite{0}, Usage::Essai, trop_grand), std::invalid_argument);
  // Chaque erreur seule, pour comparaison.
  CHECK_THROWS_AS(aleatoire.flux(IdEntite{0}, Usage::Essai, NumeroPas{0}), std::invalid_argument);
  CHECK_THROWS_AS(aleatoire.flux(IdEntite{1}, Usage::Essai, trop_grand), std::out_of_range);
}

TEST_CASE("C20 T07 - flux valable apres la destruction de sa source", "[core][aleatoire][C20]") {
  // Source allouée puis libérée : ASan signalerait un flux qui la lirait encore.
  auto source = std::make_unique<Aleatoire>(base.graine);
  FluxAleatoire flux = source->flux(IdEntite{base.entite}, base.usage, NumeroPas{base.pas});
  FluxAleatoire monde = source->flux_monde(Usage::Essai, NumeroPas{0});

  const Aleatoire temoin{base.graine};
  FluxAleatoire flux_temoin = temoin.flux(IdEntite{base.entite}, base.usage, NumeroPas{base.pas});
  FluxAleatoire monde_temoin = temoin.flux_monde(Usage::Essai, NumeroPas{0});

  CHECK(flux.mot() == 0x439F'79A6U);  // table V de T0.6, V-a
  sauter(flux_temoin, 1);
  source.reset();
  CHECK(flux.mot() == 0x1443'80D1U);
  sauter(flux_temoin, 1);
  CHECK(monde.mot() == 0x5DC6'7DBFU);  // table V de T0.6, V-m
  sauter(monde_temoin, 1);

  int identiques = 0;
  for (int i = 0; i < 20; ++i) {
    const Releve attendu = tirer_releve(flux_temoin);
    const Releve attendu_monde = tirer_releve(monde_temoin);
    identiques += tirer_releve(flux) == attendu ? 1 : 0;
    identiques += tirer_releve(monde) == attendu_monde ? 1 : 0;
  }
  CHECK(identiques == 40);
}
