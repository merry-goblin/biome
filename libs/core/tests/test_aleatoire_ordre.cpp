// SPDX-License-Identifier: MIT
// Indépendance à l'ordre (tranche T0.6, critère C6) : un tirage ne dépend ni de l'ordre des
// entités, ni de l'entrelacement des flux, ni du nombre de threads. Le dernier cas est aussi à
// passer sous ThreadSanitizer (preset tsan).

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <thread>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "outils_aleatoire.hpp"

namespace {

using alife::core::Aleatoire;
using alife::core::FluxAleatoire;
using alife::core::IdEntite;
using alife::core::NumeroPas;
using alife::core::Usage;
using alife::core::tests::nombre_de_sortes;
using alife::core::tests::Releve;
using alife::core::tests::tirer_releve;
using alife::core::tests::tirer_sorte;

constexpr std::size_t nombre_entites = 1000;
constexpr std::uint64_t graine = 20261222;

/// Flux de l'entité de rang i (identifiant i + 1), au pas 7.
FluxAleatoire flux_de(const Aleatoire& aleatoire, std::size_t i) {
  return aleatoire.flux(IdEntite{std::uint64_t{i} + 1U}, Usage::Essai, NumeroPas{7});
}

/// Référence : entités dans l'ordre croissant, flux vidés un par un, un seul thread.
std::vector<Releve> reference(const Aleatoire& aleatoire) {
  std::vector<Releve> releves(nombre_entites);
  for (std::size_t i = 0; i < nombre_entites; ++i) {
    FluxAleatoire flux = flux_de(aleatoire, i);
    releves[i] = tirer_releve(flux);
  }
  return releves;
}

std::size_t nombre_de_differences(const std::vector<Releve>& a, const std::vector<Releve>& b) {
  REQUIRE(a.size() == nombre_entites);
  REQUIRE(b.size() == nombre_entites);
  std::size_t differences = 0;
  for (std::size_t i = 0; i < nombre_entites; ++i) {
    if (!(a[i] == b[i])) {
      ++differences;
    }
  }
  return differences;
}

/// Permutation des rangs par l'algorithme de Fisher-Yates ; mélange fixe, tiré d'un générateur
/// congruentiel écrit ici (qualité sans importance).
std::vector<std::size_t> rangs_melanges() {
  std::vector<std::size_t> rangs(nombre_entites);
  for (std::size_t i = 0; i < nombre_entites; ++i) {
    rangs[i] = i;
  }
  std::uint64_t etat = 12345;
  for (std::size_t i = nombre_entites - 1; i > 0; --i) {
    etat = etat * 6364136223846793005ULL + 1442695040888963407ULL;
    const auto j = static_cast<std::size_t>((etat >> 33U) % (std::uint64_t{i} + 1U));
    std::swap(rangs[i], rangs[j]);
  }
  return rangs;
}

}  // namespace

TEST_CASE("C6 aleatoire - ordre des entites sans effet", "[core][aleatoire][C6]") {
  const Aleatoire aleatoire{graine};
  const std::vector<Releve> attendus = reference(aleatoire);

  // Les relevés distinguent bien les entités (sinon la comparaison ne prouverait rien).
  std::size_t voisins_egaux = 0;
  for (std::size_t i = 1; i < nombre_entites; ++i) {
    if (attendus[i] == attendus[i - 1]) {
      ++voisins_egaux;
    }
  }
  CHECK(voisins_egaux == 0U);

  std::vector<Releve> obtenus(nombre_entites);
  std::size_t hors_de_leur_place = 0;
  const std::vector<std::size_t> rangs = rangs_melanges();
  for (std::size_t k = 0; k < nombre_entites; ++k) {
    const std::size_t i = rangs[k];
    if (i != k) {
      ++hors_de_leur_place;
    }
    FluxAleatoire flux = flux_de(aleatoire, i);
    obtenus[i] = tirer_releve(flux);
  }
  CHECK(hors_de_leur_place > 900U);
  CHECK(nombre_de_differences(obtenus, attendus) == 0U);
}

TEST_CASE("C6 aleatoire - flux lus en alternance", "[core][aleatoire][C6]") {
  const Aleatoire aleatoire{graine};
  const std::vector<Releve> attendus = reference(aleatoire);

  std::vector<FluxAleatoire> flux;
  flux.reserve(nombre_entites);
  for (std::size_t i = 0; i < nombre_entites; ++i) {
    flux.push_back(flux_de(aleatoire, i));
  }
  std::vector<Releve> obtenus(nombre_entites);
  for (int sorte = 0; sorte < nombre_de_sortes; ++sorte) {
    for (std::size_t i = 0; i < nombre_entites; ++i) {
      tirer_sorte(flux[i], sorte, obtenus[i]);
    }
  }
  CHECK(nombre_de_differences(obtenus, attendus) == 0U);
}

TEST_CASE("C6 aleatoire - quatre threads partagent la meme source", "[core][aleatoire][C6]") {
  constexpr std::size_t nombre_threads = 4;
  const Aleatoire aleatoire{graine};
  const std::vector<Releve> attendus = reference(aleatoire);

  std::vector<Releve> obtenus(nombre_entites);
  std::array<std::exception_ptr, nombre_threads> erreurs{};
  {
    std::vector<std::thread> threads;
    threads.reserve(nombre_threads);
    for (std::size_t t = 0; t < nombre_threads; ++t) {
      // Chaque thread n'écrit que les relevés de ses propres entités (rang modulo 4).
      threads.emplace_back([&aleatoire, &obtenus, &erreurs, t] {
        try {
          for (std::size_t i = t; i < nombre_entites; i += nombre_threads) {
            FluxAleatoire flux = flux_de(aleatoire, i);
            obtenus[i] = tirer_releve(flux);
          }
        } catch (...) {
          erreurs[t] = std::current_exception();
        }
      });
    }
    for (std::thread& thread : threads) {
      thread.join();
    }
  }
  for (const std::exception_ptr& erreur : erreurs) {
    if (erreur) {
      std::rethrow_exception(erreur);
    }
  }
  CHECK(nombre_de_differences(obtenus, attendus) == 0U);
}
