// SPDX-License-Identifier: MIT
// Contexte::sommer (tranche T0.9, C8) : résultat égal, au bit près, à la formule du contrat,
// recalculée ici ; types acceptés et refusés.

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <set>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/aleatoire.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/sched/lots.hpp"
#include "alife/sched/systeme.hpp"
#include "outils_sched.hpp"

namespace {

using namespace alife::sched::tests;
using alife::core::Aleatoire;
using alife::core::Energie;
using alife::core::FluxAleatoire;
using alife::core::Vec3;
using alife::sched::Contexte;
using alife::sched::Decoupage;
using alife::sched::Lot;

constexpr double depart = 1234.5678;

/// Dix mille nombres des deux signes, de valeur absolue inférieure à 2^k, k de -20 à 20. La seconde
/// moitié contient les opposés de la première, dans un autre ordre : la somme exacte est nulle, et
/// il ne reste que le départ et les arrondis, qui dépendent de l'ordre des additions.
std::vector<double> nombres_meles() {
  constexpr std::size_t moitie = 5000;
  FluxAleatoire flux = Aleatoire{809}.flux_monde(Usage::Essai, NumeroPas{0});
  std::vector<double> nombres(2 * moitie);
  for (std::size_t rang = 0; rang < moitie; ++rang) {
    const int exposant = static_cast<int>(flux.entier(41)) - 20;
    nombres[rang] = std::ldexp(2.0 * flux.uniforme() - 1.0, exposant);
    nombres[moitie + rang * 7 % moitie] = -nombres[rang];
  }
  return nombres;
}

double partiel(const std::vector<double>& nombres, std::size_t debut, std::size_t fin) {
  double somme = 0.0;
  for (std::size_t rang = debut; rang < fin; ++rang) {
    somme += nombres[rang];
  }
  return somme;
}

/// Contrat de sommer : ((depart + partiel du lot 0) + partiel du lot 1) + …
double formule(const std::vector<double>& nombres, std::size_t taille) {
  double somme = depart;
  for (std::size_t debut = 0; debut < nombres.size(); debut += taille) {
    somme = somme + partiel(nombres, debut, (std::min)(debut + taille, nombres.size()));
  }
  return somme;
}

std::uint64_t bits(double nombre) {
  return std::bit_cast<std::uint64_t>(nombre);
}

}  // namespace

TEST_CASE("C8 T09 - somme egale a sa formule au bit pres", "[sched][sommes][C8]") {
  const std::vector<double> nombres = nombres_meles();
  constexpr std::array<std::size_t, 5> tailles{1, 7, 64, 1000, 20'000};
  for (const std::size_t nb_threads : nombres_de_threads) {
    INFO(nb_threads << " threads");
    std::array<double, tailles.size()> sommes{};
    std::array<Energie, tailles.size()> energies{};
    dans_une_phase(nb_threads, [&](const Contexte& contexte) {
      for (std::size_t essai = 0; essai < tailles.size(); ++essai) {
        const Decoupage lots{nombres.size(), tailles[essai]};
        sommes[essai] = contexte.sommer(
            lots, depart, [&](const Lot& lot) { return partiel(nombres, lot.debut, lot.fin); });
        energies[essai] = contexte.sommer(lots, Energie{depart}, [&](const Lot& lot) {
          return Energie{partiel(nombres, lot.debut, lot.fin)};
        });
      }
    });
    std::set<std::uint64_t> differentes;
    for (std::size_t essai = 0; essai < tailles.size(); ++essai) {
      INFO("lots de " << tailles[essai]);
      const double attendue = formule(nombres, tailles[essai]);
      CHECK(bits(sommes[essai]) == bits(attendue));
      CHECK(bits(energies[essai].valeur()) == bits(attendue));
      differentes.insert(bits(sommes[essai]));
    }
    // Contre-épreuve : chaque taille de lot donne une autre somme, sinon l'égalité ne prouverait
    // rien.
    CHECK(differentes.size() == tailles.size());
  }
}

TEST_CASE("C8 T09 - partiels reunis dans l ordre des lots", "[sched][sommes][C8]") {
  // Autant de lots que de threads, qui finissent toujours dans l'ordre inverse : chacun attend la
  // fin du suivant.
  const std::vector<double> nombres = nombres_meles();
  for (const std::size_t n : {2U, 8U, 16U}) {
    INFO(n << " threads");
    const std::size_t taille = nombres.size() / n;
    Echeance echeance;
    std::vector<std::atomic<bool>> finis(n + 1);
    finis[n] = true;
    double somme = 0.0;
    dans_une_phase(n, [&](const Contexte& contexte) {
      somme = contexte.sommer(Decoupage{nombres.size(), taille}, depart, [&](const Lot& lot) {
        const double resultat = partiel(nombres, lot.debut, lot.fin);
        echeance.attendre([&] { return finis[lot.numero + 1].load(); });
        finis[lot.numero] = true;
        return resultat;
      });
    });
    REQUIRE_FALSE(echeance.depassee());
    CHECK(bits(somme) == bits(formule(nombres, taille)));
  }
}

TEST_CASE("C8 T09 - somme sans aucun element", "[sched][sommes][C8]") {
  for (const std::size_t nb_threads : nombres_de_threads) {
    INFO(nb_threads << " threads");
    double somme = 1.0;
    int appels = 0;
    dans_une_phase(nb_threads, [&](const Contexte& contexte) {
      somme = contexte.sommer(Decoupage{0, 8}, -0.0, [&](const Lot&) {
        ++appels;
        return 1.0;
      });
    });
    CHECK(bits(somme) == bits(-0.0));  // le départ lui-même, et non 0 + départ
    CHECK(appels == 0);
  }
}

// --- Typage -------------------------------------------------------------------------------------

namespace {

/// Vrai si sommer accepte ce type de départ avec ce type de partiels, et rend le type du départ.
template <class Depart, class Partiel>
concept sommable = requires(const Contexte& contexte, const Decoupage& lots, Depart valeur,
                            Partiel (*calcul)(const Lot&)) {
  { contexte.sommer(lots, valeur, calcul) } -> std::same_as<Depart>;
};

/// Vrai si pour_chaque_lot accepte cette action.
template <class Action>
concept boucle_acceptee =
    requires(const Contexte& contexte, const Decoupage& lots, const Action& action) {
      contexte.pour_chaque_lot(lots, action);
    };

/// Nombre additionnable et copiable, avec ou sans valeur par défaut ; rien d'autre ne change.
template <bool AvecDefaut>
struct Nombre {
  Nombre()
    requires AvecDefaut
  = default;
  explicit Nombre(double nombre) : valeur{nombre} {}
  Nombre operator+(const Nombre& autre) const { return Nombre{valeur + autre.valeur}; }

  double valeur{};
};

struct ActionConstante {
  void operator()(const Lot& /*lot*/) const {}
};
struct ActionModifiable {  // comme une lambda mutable : plusieurs threads la modifieraient
  void operator()(const Lot& /*lot*/) {}
};

}  // namespace

// Passe dès la porte.
TEST_CASE("C8 T09 - types de sommes acceptes et refuses", "[sched][sommes][C8]") {
  STATIC_REQUIRE(sommable<double, double>);
  STATIC_REQUIRE(sommable<std::uint64_t, std::uint64_t>);
  STATIC_REQUIRE(sommable<Energie, Energie>);
  STATIC_REQUIRE(sommable<Vec3<double>, Vec3<double>>);
  STATIC_REQUIRE(sommable<Nombre<true>, Nombre<true>>);

  STATIC_REQUIRE_FALSE(sommable<int, double>);
  STATIC_REQUIRE_FALSE(sommable<double, float>);
  STATIC_REQUIRE_FALSE(sommable<bool, bool>);
  STATIC_REQUIRE_FALSE(sommable<short, short>);
  STATIC_REQUIRE_FALSE(sommable<std::uint8_t, std::uint8_t>);
  STATIC_REQUIRE_FALSE(sommable<Nombre<false>, Nombre<false>>);

  STATIC_REQUIRE(boucle_acceptee<ActionConstante>);
  STATIC_REQUIRE_FALSE(boucle_acceptee<ActionModifiable>);
}
