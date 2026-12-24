// SPDX-License-Identifier: MIT
// Coût propre de l'ordonnanceur (tranche T0.9, interface B, C17), en nombre d'instructions. Un seul
// thread : Cachegrind fait tourner les threads l'un après l'autre, et le compte varierait d'un
// passage à l'autre. Nombre fixe d'itérations, aucune horloge, préparation hors de la zone mesurée
// ; après la zone, le résultat est vérifié.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/temps.hpp"
#include "alife/sched/lots.hpp"
#include "alife/sched/ordonnanceur.hpp"
#include "alife/sched/systeme.hpp"
#include "zone_mesuree.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé, comme dans les tests de la brique :
// avant l'implémentation, une boucle par lots lève toujours une erreur.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace {

using alife::core::Instant;
using alife::core::Pas;
using alife::sched::Contexte;
using alife::sched::Decoupage;
using alife::sched::Lot;
using alife::sched::Ordonnanceur;
using alife::sched::Systeme;

/// Compte ses pas ; ajoute 1 à chacun de ses éléments, en un seul lot.
class Population final : public Systeme {
 public:
  explicit Population(std::size_t nombre) : elements_(nombre) {}

  void appliquer(const Contexte& contexte) override {
    ++pas_;
    contexte.pour_chaque_lot(Decoupage{elements_.size(), 10}, [&](const Lot& lot) {
      for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
        ++elements_[rang];
      }
    });
  }

  [[nodiscard]] std::uint64_t pas() const { return pas_; }

  /// Vrai si chaque élément a été servi une fois par pas.
  [[nodiscard]] bool tous_servis() const {
    return std::all_of(elements_.begin(), elements_.end(),
                       [&](std::uint64_t nombre) { return nombre == pas_; });
  }

 private:
  std::uint64_t pas_{};
  std::vector<std::uint64_t> elements_;
};

/// Une boucle de mille lots ; chacun écrit dans sa case.
class MilleLots final : public Systeme {
 public:
  static constexpr std::size_t nombre = 1000;

  void appliquer(const Contexte& contexte) override {
    contexte.pour_chaque_lot(Decoupage{nombre, 1}, [&](const Lot& lot) {
      cases_[lot.numero] += contexte.numero().valeur + lot.debut;
    });
  }

  [[nodiscard]] const std::array<std::uint64_t, nombre>& cases() const { return cases_; }

 private:
  std::array<std::uint64_t, nombre> cases_{};
};

}  // namespace

TEST_CASE("100000 instants de quatre systemes", "[sched][ordonnanceur][C17]") {
  // Deux populations vides : le cas d'une simulation sans animaux.
  Population rapide{0};
  Population moyenne{10};
  Population lente{0};
  Population tres_lente{10};
  Ordonnanceur ordonnanceur{1};
  ordonnanceur.ajouter({.nom = "rapide", .periode = Pas{10}, .priorite = 3}, rapide);
  ordonnanceur.ajouter({.nom = "moyenne", .periode = Pas{20}, .priorite = 2}, moyenne);
  ordonnanceur.ajouter({.nom = "lente", .periode = Pas{1000}, .priorite = 1}, lente);
  ordonnanceur.ajouter({.nom = "tres lente", .periode = Pas{5000}}, tres_lente);

  CACHEGRIND_START_INSTRUMENTATION;
  ordonnanceur.avancer_jusqua(Instant{1'000'000});
  CACHEGRIND_STOP_INSTRUMENTATION;

  CHECK(rapide.pas() == 100'000);
  CHECK(moyenne.pas() == 50'000);
  CHECK(lente.pas() == 1'000);
  CHECK(tres_lente.pas() == 200);
  CHECK(moyenne.tous_servis());
  CHECK(tres_lente.tous_servis());
}

TEST_CASE("1000 boucles de 1000 lots", "[sched][boucles][C17]") {
  MilleLots mille_lots;
  Ordonnanceur ordonnanceur{1};
  ordonnanceur.ajouter({.nom = "mille lots", .periode = Pas{10}}, mille_lots);

  CACHEGRIND_START_INSTRUMENTATION;
  ordonnanceur.avancer_jusqua(Instant{10'000});
  CACHEGRIND_STOP_INSTRUMENTATION;

  std::size_t justes = 0;
  for (std::size_t numero = 0; numero < MilleLots::nombre; ++numero) {
    // Somme des pas 0 à 999, plus mille fois le numéro du lot.
    justes += mille_lots.cases()[numero] == 499'500U + 1000U * numero ? 1U : 0U;
  }
  CHECK(justes == MilleLots::nombre);
}
