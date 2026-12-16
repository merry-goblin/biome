// SPDX-License-Identifier: MIT
// Identifiants d'entités (tranche T0.4, interface I) : comparaison constante (C15), attribution
// (C16), sauvegarde et restauration (C17), épuisement (C18), copie et déplacement (C19).

#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/identifiant.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::GenerateurIds;
using alife::core::IdEntite;
using Etat = alife::core::GenerateurIds::Etat;

constexpr std::uint64_t maximum = std::numeric_limits<std::uint64_t>::max();  // 2^64 - 1

}  // namespace

// --- C15 : comparaison d'identifiants dans une constante ----------------------------------------

// Passe dès la porte : comparaisons par défaut.
TEST_CASE("C15 identifiants - comparaison constante", "[core][identifiant][C15]") {
  constexpr bool egaux = IdEntite{3} == IdEntite{3};
  constexpr bool differents = IdEntite{1} != IdEntite{2};
  constexpr bool inferieur = IdEntite{1} < IdEntite{2};
  constexpr bool pas_inferieur = IdEntite{2} < IdEntite{1};
  CHECK(egaux);
  CHECK(differents);
  CHECK(inferieur);
  CHECK_FALSE(pas_inferieur);
}

// --- C16 : attribution --------------------------------------------------------------------------

// Passe dès la porte : ne dépend que des déclarations et des comparaisons par défaut.
TEST_CASE("C16 IdEntite - valeur nulle par defaut et ordre des valeurs",
          "[core][identifiant][C16]") {
  SECTION("C16 IdEntite{} vaut 0") {
    const IdEntite id;
    CHECK(id.valeur == 0U);
    CHECK(IdEntite{}.valeur == 0U);
    CHECK(IdEntite{} == IdEntite{0});
  }

  SECTION("C16 l'ordre des identifiants est celui de leurs valeurs : cas limites") {
    CHECK(IdEntite{0} < IdEntite{1});
    CHECK(IdEntite{1} < IdEntite{2});
    CHECK(IdEntite{maximum - 1} < IdEntite{maximum});
    CHECK(IdEntite{maximum} > IdEntite{1});
    CHECK(IdEntite{7} <= IdEntite{7});
    CHECK(IdEntite{7} >= IdEntite{7});
  }

  rc::prop("C16 l'ordre des identifiants est celui de leurs valeurs", [] {
    const auto a = *rc::gen::arbitrary<std::uint64_t>();
    const auto b = *rc::gen::arbitrary<std::uint64_t>();
    RC_ASSERT((IdEntite{a} < IdEntite{b}) == (a < b));
    RC_ASSERT((IdEntite{a} == IdEntite{b}) == (a == b));
    RC_ASSERT((IdEntite{a} > IdEntite{b}) == (a > b));
  });
}

// Passe dès la porte : les membres des squelettes autres que suivant() sont neutres.
TEST_CASE("C16 generateur neuf - etat nul", "[core][identifiant][C16]") {
  const GenerateurIds generateur;
  CHECK(generateur.etat() == Etat{0});
  CHECK(Etat{}.dernier == 0U);
}

TEST_CASE("C16 attribution consecutive 1 2 3 sans jamais 0", "[core][identifiant][C16]") {
  GenerateurIds generateur;
  for (std::uint64_t n = 1; n <= 1000; ++n) {
    const IdEntite id = generateur.suivant();
    REQUIRE(id != IdEntite{});
    REQUIRE(id == IdEntite{n});
    REQUIRE(generateur.etat() == Etat{n});
  }
}

// --- C17 : sauvegarde et restauration -----------------------------------------------------------

TEST_CASE("C17 sauvegarde et restauration", "[core][identifiant][C17]") {
  SECTION("C17 le générateur restauré continue la suite de l'original") {
    GenerateurIds original;
    for (int i = 0; i < 5; ++i) {
      static_cast<void>(original.suivant());
    }
    GenerateurIds restaure{original.etat()};
    CHECK(restaure.etat() == Etat{5});
    CHECK(restaure.suivant() == IdEntite{6});
    CHECK(original.suivant() == IdEntite{6});
    for (std::uint64_t n = 7; n <= 20; ++n) {
      const IdEntite de_l_original = original.suivant();
      const IdEntite du_restaure = restaure.suivant();
      CHECK(de_l_original == IdEntite{n});
      CHECK(du_restaure == IdEntite{n});
    }
  }

  SECTION("C17 restaurer l'état d'un générateur neuf redonne 1") {
    GenerateurIds restaure{Etat{0}};
    CHECK(restaure.etat() == Etat{0});
    CHECK(restaure.suivant() == IdEntite{1});
  }

  SECTION("C17 toute valeur d'Etat est un état valide") {
    const std::uint64_t dernier = 123456789012345ULL;
    GenerateurIds restaure{Etat{dernier}};
    CHECK(restaure.etat() == Etat{dernier});
    CHECK(restaure.suivant() == IdEntite{dernier + 1});
    CHECK(restaure.etat() == Etat{dernier + 1});
  }
}

TEST_CASE("C17 propriete - toute suite d operations donne 1 2 3 sans doublon ni trou",
          "[core][identifiant][C17]") {
  // Opérations : 0 attribution ; 1 sauvegarde puis restauration dans un nouveau générateur qui
  // remplace le précédent ; 2 déplacement (construction) vers un nouveau générateur qui remplace
  // le précédent ; 3 déplacement (affectation) vers un nouveau générateur qui remplace le
  // précédent.
  rc::prop("C17 suite générée d'attributions, de restaurations et de déplacements", [] {
    const auto operations = *rc::gen::container<std::vector<int>>(rc::gen::inRange(0, 4));
    auto courant = std::make_unique<GenerateurIds>();
    std::uint64_t attendu = 0;
    for (const int operation : operations) {
      switch (operation) {
        case 0: {
          ++attendu;
          const IdEntite id = courant->suivant();
          RC_LOG() << "attribution : " << id.valeur << ", attendu " << attendu << '\n';
          RC_ASSERT(id == IdEntite{attendu});
          break;
        }
        case 1: {
          auto restaure = std::make_unique<GenerateurIds>(courant->etat());
          courant = std::move(restaure);
          break;
        }
        case 2: {
          auto destination = std::make_unique<GenerateurIds>(std::move(*courant));
          courant = std::move(destination);
          break;
        }
        default: {
          auto destination = std::make_unique<GenerateurIds>();
          *destination = std::move(*courant);
          courant = std::move(destination);
          break;
        }
      }
    }
    // Une dernière attribution : la suite continue sans trou.
    RC_ASSERT(courant->suivant() == IdEntite{attendu + 1});
  });
}

// --- C18 : épuisement ---------------------------------------------------------------------------

TEST_CASE("C18 epuisement", "[core][identifiant][C18]") {
  SECTION("C18 restauré à 2^64 - 2 : donne 2^64 - 1, puis lève sans changer l'état") {
    GenerateurIds generateur{Etat{maximum - 1}};
    CHECK(generateur.suivant() == IdEntite{maximum});
    CHECK(generateur.etat() == Etat{maximum});
    CHECK_THROWS_AS(generateur.suivant(), std::overflow_error);
    CHECK(generateur.etat() == Etat{maximum});
    CHECK_THROWS_AS(generateur.suivant(), std::overflow_error);
    CHECK(generateur.etat() == Etat{maximum});
  }

  SECTION("C18 restauré à 2^64 - 1 : lève dès le premier appel") {
    GenerateurIds generateur{Etat{maximum}};
    CHECK_THROWS_AS(generateur.suivant(), std::overflow_error);
    CHECK(generateur.etat() == Etat{maximum});
  }
}

// --- C19 : copie et déplacement -----------------------------------------------------------------

// Passe dès la porte : ne dépend que des déclarations.
TEST_CASE("C19 copie interdite et deplacement sans exception", "[core][identifiant][C19]") {
  CHECK_FALSE(std::is_copy_constructible_v<GenerateurIds>);
  CHECK_FALSE(std::is_copy_assignable_v<GenerateurIds>);
  CHECK(std::is_move_constructible_v<GenerateurIds>);
  CHECK(std::is_move_assignable_v<GenerateurIds>);
  CHECK(std::is_nothrow_move_constructible_v<GenerateurIds>);
  CHECK(std::is_nothrow_move_assignable_v<GenerateurIds>);
}

TEST_CASE("C19 deplacement - la destination continue et la source est epuisee",
          "[core][identifiant][C19]") {
  SECTION("C19 construction par déplacement") {
    GenerateurIds source;
    static_cast<void>(source.suivant());
    static_cast<void>(source.suivant());
    GenerateurIds destination{std::move(source)};
    CHECK(destination.etat() == Etat{2});
    CHECK(destination.suivant() == IdEntite{3});
    // NOLINTBEGIN(bugprone-use-after-move) : l'état de la source déplacée fait partie du contrat.
    CHECK(source.etat() == Etat{maximum});
    CHECK_THROWS_AS(source.suivant(), std::overflow_error);
    CHECK(source.etat() == Etat{maximum});
    // NOLINTEND(bugprone-use-after-move)
  }

  SECTION("C19 affectation par déplacement") {
    GenerateurIds source;
    for (int i = 0; i < 4; ++i) {
      static_cast<void>(source.suivant());
    }
    GenerateurIds destination;
    static_cast<void>(destination.suivant());
    destination = std::move(source);
    CHECK(destination.etat() == Etat{4});
    CHECK(destination.suivant() == IdEntite{5});
    // NOLINTBEGIN(bugprone-use-after-move) : l'état de la source déplacée fait partie du contrat.
    CHECK(source.etat() == Etat{maximum});
    CHECK_THROWS_AS(source.suivant(), std::overflow_error);
    CHECK(source.etat() == Etat{maximum});
    // NOLINTEND(bugprone-use-after-move)
  }
}
