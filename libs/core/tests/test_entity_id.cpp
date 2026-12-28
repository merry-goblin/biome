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

#include "alife/core/entity_id.hpp"
#include "test_helpers.hpp"

namespace {

using alife::core::EntityId;
using alife::core::IdGenerator;
using State = alife::core::IdGenerator::State;

constexpr std::uint64_t maximum = std::numeric_limits<std::uint64_t>::max();  // 2^64 - 1

}  // namespace

// --- C15 : comparaison d'identifiants dans une constante ----------------------------------------

// Passe dès la porte : comparaisons par défaut.
TEST_CASE("C15 identifiants - comparaison constante", "[core][identifiant][C15]") {
  constexpr bool equal = EntityId{3} == EntityId{3};
  constexpr bool different = EntityId{1} != EntityId{2};
  constexpr bool less_than = EntityId{1} < EntityId{2};
  constexpr bool not_less_than = EntityId{2} < EntityId{1};
  CHECK(equal);
  CHECK(different);
  CHECK(less_than);
  CHECK_FALSE(not_less_than);
}

// --- C16 : attribution --------------------------------------------------------------------------

// Passe dès la porte : ne dépend que des déclarations et des comparaisons par défaut.
TEST_CASE("C16 IdEntite - valeur nulle par defaut et ordre des valeurs",
          "[core][identifiant][C16]") {
  SECTION("C16 IdEntite{} vaut 0") {
    const EntityId id;
    CHECK(id.value == 0U);
    CHECK(EntityId{}.value == 0U);
    CHECK(EntityId{} == EntityId{0});
  }

  SECTION("C16 l'ordre des identifiants est celui de leurs valeurs : cas limites") {
    CHECK(EntityId{0} < EntityId{1});
    CHECK(EntityId{1} < EntityId{2});
    CHECK(EntityId{maximum - 1} < EntityId{maximum});
    CHECK(EntityId{maximum} > EntityId{1});
    CHECK(EntityId{7} <= EntityId{7});
    CHECK(EntityId{7} >= EntityId{7});
  }

  rc::prop("C16 l'ordre des identifiants est celui de leurs valeurs", [] {
    const auto a = *rc::gen::arbitrary<std::uint64_t>();
    const auto b = *rc::gen::arbitrary<std::uint64_t>();
    RC_ASSERT((EntityId{a} < EntityId{b}) == (a < b));
    RC_ASSERT((EntityId{a} == EntityId{b}) == (a == b));
    RC_ASSERT((EntityId{a} > EntityId{b}) == (a > b));
  });
}

// Passe dès la porte : les membres des squelettes autres que suivant() sont neutres.
TEST_CASE("C16 generateur neuf - etat nul", "[core][identifiant][C16]") {
  const IdGenerator generator;
  CHECK(generator.state() == State{0});
  CHECK(State{}.last == 0U);
}

TEST_CASE("C16 attribution consecutive 1 2 3 sans jamais 0", "[core][identifiant][C16]") {
  IdGenerator generator;
  for (std::uint64_t n = 1; n <= 1000; ++n) {
    const EntityId id = generator.next();
    REQUIRE(id != EntityId{});
    REQUIRE(id == EntityId{n});
    REQUIRE(generator.state() == State{n});
  }
}

// --- C17 : sauvegarde et restauration -----------------------------------------------------------

TEST_CASE("C17 sauvegarde et restauration", "[core][identifiant][C17]") {
  SECTION("C17 le générateur restauré continue la suite de l'original") {
    IdGenerator original;
    for (int i = 0; i < 5; ++i) {
      static_cast<void>(original.next());
    }
    IdGenerator restored{original.state()};
    CHECK(restored.state() == State{5});
    CHECK(restored.next() == EntityId{6});
    CHECK(original.next() == EntityId{6});
    for (std::uint64_t n = 7; n <= 20; ++n) {
      const EntityId from_original = original.next();
      const EntityId from_restored = restored.next();
      CHECK(from_original == EntityId{n});
      CHECK(from_restored == EntityId{n});
    }
  }

  SECTION("C17 restaurer l'état d'un générateur neuf redonne 1") {
    IdGenerator restored{State{0}};
    CHECK(restored.state() == State{0});
    CHECK(restored.next() == EntityId{1});
  }

  SECTION("C17 toute valeur d'Etat est un état valide") {
    const std::uint64_t last = 123456789012345ULL;
    IdGenerator restored{State{last}};
    CHECK(restored.state() == State{last});
    CHECK(restored.next() == EntityId{last + 1});
    CHECK(restored.state() == State{last + 1});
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
    auto current = std::make_unique<IdGenerator>();
    std::uint64_t expected = 0;
    for (const int operation : operations) {
      switch (operation) {
        case 0: {
          ++expected;
          const EntityId id = current->next();
          RC_LOG() << "attribution : " << id.value << ", attendu " << expected << '\n';
          RC_ASSERT(id == EntityId{expected});
          break;
        }
        case 1: {
          auto restored = std::make_unique<IdGenerator>(current->state());
          current = std::move(restored);
          break;
        }
        case 2: {
          auto destination = std::make_unique<IdGenerator>(std::move(*current));
          current = std::move(destination);
          break;
        }
        default: {
          auto destination = std::make_unique<IdGenerator>();
          *destination = std::move(*current);
          current = std::move(destination);
          break;
        }
      }
    }
    // Une dernière attribution : la suite continue sans trou.
    RC_ASSERT(current->next() == EntityId{expected + 1});
  });
}

// --- C18 : épuisement ---------------------------------------------------------------------------

TEST_CASE("C18 epuisement", "[core][identifiant][C18]") {
  SECTION("C18 restauré à 2^64 - 2 : donne 2^64 - 1, puis lève sans changer l'état") {
    IdGenerator generator{State{maximum - 1}};
    CHECK(generator.next() == EntityId{maximum});
    CHECK(generator.state() == State{maximum});
    CHECK_THROWS_AS(generator.next(), std::overflow_error);
    CHECK(generator.state() == State{maximum});
    CHECK_THROWS_AS(generator.next(), std::overflow_error);
    CHECK(generator.state() == State{maximum});
  }

  SECTION("C18 restauré à 2^64 - 1 : lève dès le premier appel") {
    IdGenerator generator{State{maximum}};
    CHECK_THROWS_AS(generator.next(), std::overflow_error);
    CHECK(generator.state() == State{maximum});
  }
}

// --- C19 : copie et déplacement -----------------------------------------------------------------

// Passe dès la porte : ne dépend que des déclarations.
TEST_CASE("C19 copie interdite et deplacement sans exception", "[core][identifiant][C19]") {
  CHECK_FALSE(std::is_copy_constructible_v<IdGenerator>);
  CHECK_FALSE(std::is_copy_assignable_v<IdGenerator>);
  CHECK(std::is_move_constructible_v<IdGenerator>);
  CHECK(std::is_move_assignable_v<IdGenerator>);
  CHECK(std::is_nothrow_move_constructible_v<IdGenerator>);
  CHECK(std::is_nothrow_move_assignable_v<IdGenerator>);
}

TEST_CASE("C19 deplacement - la destination continue et la source est epuisee",
          "[core][identifiant][C19]") {
  SECTION("C19 construction par déplacement") {
    IdGenerator source;
    static_cast<void>(source.next());
    static_cast<void>(source.next());
    IdGenerator destination{std::move(source)};
    CHECK(destination.state() == State{2});
    CHECK(destination.next() == EntityId{3});
    // NOLINTBEGIN(bugprone-use-after-move) : l'état de la source déplacée fait partie du contrat.
    CHECK(source.state() == State{maximum});
    CHECK_THROWS_AS(source.next(), std::overflow_error);
    CHECK(source.state() == State{maximum});
    // NOLINTEND(bugprone-use-after-move)
  }

  SECTION("C19 affectation par déplacement") {
    IdGenerator source;
    for (int i = 0; i < 4; ++i) {
      static_cast<void>(source.next());
    }
    IdGenerator destination;
    static_cast<void>(destination.next());
    destination = std::move(source);
    CHECK(destination.state() == State{4});
    CHECK(destination.next() == EntityId{5});
    // NOLINTBEGIN(bugprone-use-after-move) : l'état de la source déplacée fait partie du contrat.
    CHECK(source.state() == State{maximum});
    CHECK_THROWS_AS(source.next(), std::overflow_error);
    CHECK(source.state() == State{maximum});
    // NOLINTEND(bugprone-use-after-move)
  }
}
