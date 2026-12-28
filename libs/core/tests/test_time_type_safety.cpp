// SPDX-License-Identifier: MIT
// Typage du temps, du calendrier et du hacheur (tranche T0.7, critère C16, table T). Même méthode
// que test_typage.cpp : chaque ligne est vérifiée par une expression requires ou un trait standard,
// et la constante obtenue est contrôlée à l'exécution. Les essais de compilation réels sont dans
// non_compilation/ (C17).
//
// Tous ces tests passent dès la porte : ils ne dépendent que des déclarations.

#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/random.hpp"
#include "alife/core/calendar.hpp"
#include "alife/core/hashing.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"

namespace {

using namespace alife::core;  // NOLINT(google-build-using-namespace) : recherche des opérateurs

// --- Opérations (expressions requires) ----------------------------------------------------------

template <class A, class B>
concept addition = requires(A a, B b) { a + b; };
template <class A, class B>
concept subtraction = requires(A a, B b) { a - b; };
template <class A, class B>
concept product = requires(A a, B b) { a* b; };
template <class A, class B>
concept quotient = requires(A a, B b) { a / b; };
template <class A, class B>
concept modulo = requires(A a, B b) { a % b; };
template <class A, class B>
concept add_assign = requires(A& a, B b) { a += b; };
template <class A, class B>
concept subtract_assign = requires(A& a, B b) { a -= b; };
template <class A, class B>
concept equality = requires(A a, B b) { a == b; };
template <class A, class B>
concept less_than = requires(A a, B b) { a < b; };

template <class A, class B>
concept step_number_valid = requires(A a, B b) { step_number(a, b); };
template <class A, class B>
concept step_start_valid = requires(A a, B b) { step_start(a, b); };
template <class A>
concept to_duration_valid = requires(A a) { to_duration(a); };
template <class A>
concept to_step_valid = requires(A a) { to_step(a); };
template <class D, class K>
concept to_ecological_valid = requires(D d, K k) { to_ecological(d, k); };
template <class D, class K>
concept to_neural_valid = requires(D d, K k) { to_neural(d, k); };

template <class N>
concept stream_valid =
    requires(const Random& source, N number) { source.stream(EntityId{1}, Usage::Test, number); };
template <class N>
concept world_stream_valid =
    requires(const Random& source, N number) { source.world_stream(Usage::Test, number); };

template <class A>
concept date_valid = requires(const Calendar& c, A a) { c.date(a); };

template <class T>
concept add_valid = requires(StateHasher& hasher, T value) { hasher.add(value); };

// --- Listes de types ----------------------------------------------------------------------------

template <class... Types>
struct List {};

template <class U>
constexpr const char* name() {
  if constexpr (std::is_same_v<U, Instant>) {
    return "Instant";
  } else if constexpr (std::is_same_v<U, Step>) {
    return "Pas";
  } else if constexpr (std::is_same_v<U, StepNumber>) {
    return "NumeroPas";
  } else if constexpr (std::is_same_v<U, NeuralDuration>) {
    return "DureeNeuronale";
  } else if constexpr (std::is_same_v<U, std::int64_t>) {
    return "int64_t";
  } else if constexpr (std::is_same_v<U, std::uint64_t>) {
    return "uint64_t";
  } else if constexpr (std::is_same_v<U, int>) {
    return "int";
  } else if constexpr (std::is_same_v<U, double>) {
    return "double";
  } else {
    return "?";
  }
}

template <class First, class... SecondTypes, class F>
void for_each_second(List<SecondTypes...> /*liste*/, F& f) {
  (f.template operator()<First, SecondTypes>(), ...);
}

/// Appelle f.template operator()<A, B>() pour chaque paire (A, B) de la liste.
template <class... Types, class F>
void for_each_pair(List<Types...> list, F f) {
  (for_each_second<Types>(list, f), ...);
}

/// Appelle f.template operator()<A>() pour chaque type de la liste.
template <class... Types, class F>
void for_each(List<Types...> /*liste*/, F f) {
  (f.template operator()<Types>(), ...);
}

/// Types qu'on pourrait confondre : les deux du temps, le rang, la durée en secondes, des nombres.
using AllTypes =
    List<Instant, Step, StepNumber, NeuralDuration, std::int64_t, std::uint64_t, int, double>;

template <class U>
constexpr bool is_time = std::is_same_v<U, Instant> || std::is_same_v<U, Step>;

}  // namespace

// --- Somme, autres opérations -------------------------------------------------------------------

TEST_CASE("C16 T07 - operations sur le temps", "[core][temps][C16]") {
  SECTION("C16 toute paire dont un élément est un Instant ou un Pas") {
    for_each_pair(AllTypes{}, []<class A, class B>() {
      if constexpr (is_time<A> || is_time<B>) {
        constexpr bool sum = std::is_same_v<A, Instant> && std::is_same_v<B, Step>;
        constexpr bool same_type = std::is_same_v<A, B>;
        INFO("a : " << name<A>() << ", b : " << name<B>());
        CHECK(addition<A, B> == sum);
        CHECK_FALSE(subtraction<A, B>);
        CHECK_FALSE(product<A, B>);
        CHECK_FALSE(quotient<A, B>);
        CHECK_FALSE(modulo<A, B>);
        CHECK_FALSE(add_assign<A, B>);
        CHECK_FALSE(subtract_assign<A, B>);
        CHECK(equality<A, B> == same_type);
        CHECK(less_than<A, B> == same_type);
      }
    });
  }

  SECTION("C16 instant + pas est un instant") {
    CHECK(std::is_same_v<decltype(std::declval<Instant>() + std::declval<Step>()), Instant>);
  }

  SECTION("C16 un numéro de pas ne se compare pas à un nombre") {
    CHECK(equality<StepNumber, StepNumber>);
    CHECK(less_than<StepNumber, StepNumber>);
    CHECK_FALSE(equality<StepNumber, std::uint64_t>);
    CHECK_FALSE(equality<StepNumber, int>);
    CHECK_FALSE(less_than<StepNumber, std::uint64_t>);
  }
}

// --- Construction -------------------------------------------------------------------------------

TEST_CASE("C16 T07 - constructions et conversions du temps", "[core][temps][C16]") {
  SECTION("C16 explicite depuis un entier, jamais implicite") {
    CHECK(std::is_constructible_v<Instant, std::int64_t>);
    CHECK(std::is_constructible_v<Instant, int>);
    CHECK(std::is_constructible_v<Step, std::int64_t>);
    CHECK(std::is_constructible_v<Step, int>);
    for_each(List<std::int64_t, std::uint64_t, int, double>{}, []<class N>() {
      INFO("nombre : " << name<N>());
      CHECK_FALSE(std::is_convertible_v<N, Instant>);
      CHECK_FALSE(std::is_convertible_v<N, Step>);
      CHECK_FALSE(std::is_convertible_v<Instant, N>);
      CHECK_FALSE(std::is_convertible_v<Step, N>);
      CHECK_FALSE(std::is_constructible_v<N, Instant>);
      CHECK_FALSE(std::is_constructible_v<N, Step>);
    });
  }

  SECTION("C16 un instant a une valeur par défaut, un pas n'en a pas") {
    CHECK(std::is_default_constructible_v<Instant>);
    CHECK_FALSE(std::is_default_constructible_v<Step>);
  }

  SECTION("C16 aucune construction entre Instant, Pas, NumeroPas et DureeNeuronale") {
    for_each_pair(List<Instant, Step, StepNumber, NeuralDuration>{}, []<class A, class B>() {
      if constexpr (!std::is_same_v<A, B>) {
        INFO("construire " << name<A>() << " depuis " << name<B>());
        CHECK_FALSE(std::is_constructible_v<A, B>);
        CHECK_FALSE(std::is_convertible_v<B, A>);
      }
    });
  }
}

// --- Fonctions du temps, aléatoire --------------------------------------------------------------

TEST_CASE("C16 T07 - fonctions du temps", "[core][temps][C16]") {
  SECTION("C16 numero_pas") {
    for_each_pair(AllTypes{}, []<class A, class B>() {
      constexpr bool expected = std::is_same_v<A, Instant> && std::is_same_v<B, Step>;
      INFO("a : " << name<A>() << ", b : " << name<B>());
      CHECK(step_number_valid<A, B> == expected);
    });
    CHECK(std::is_same_v<decltype(step_number(std::declval<Instant>(), std::declval<Step>())),
                         StepNumber>);
  }

  SECTION("C16 debut_pas") {
    for_each_pair(AllTypes{}, []<class A, class B>() {
      constexpr bool expected = std::is_same_v<A, StepNumber> && std::is_same_v<B, Step>;
      INFO("a : " << name<A>() << ", b : " << name<B>());
      CHECK(step_start_valid<A, B> == expected);
    });
    CHECK(std::is_same_v<decltype(step_start(std::declval<StepNumber>(), std::declval<Step>())),
                         Instant>);
  }

  SECTION("C16 vers_duree et vers_pas") {
    for_each(AllTypes{}, []<class A>() {
      INFO("argument : " << name<A>());
      CHECK(to_duration_valid<A> == is_time<A>);
      constexpr bool is_duration = std::is_same_v<A, NeuralDuration>;
      CHECK(to_step_valid<A> == is_duration);
    });
    CHECK_FALSE(to_step_valid<EcologicalDuration>);
    CHECK_FALSE(to_duration_valid<EcologicalDuration>);
    CHECK(std::is_same_v<decltype(to_duration(std::declval<Step>())), NeuralDuration>);
    CHECK(std::is_same_v<decltype(to_duration(std::declval<Instant>())), NeuralDuration>);
    CHECK(std::is_same_v<decltype(to_step(std::declval<NeuralDuration>())), Step>);
  }

  SECTION("C16 un flux aléatoire s'ouvre avec un numéro de pas, rien d'autre") {
    for_each(AllTypes{}, []<class A>() {
      constexpr bool expected = std::is_same_v<A, StepNumber>;
      INFO("argument : " << name<A>());
      CHECK(stream_valid<A> == expected);
      CHECK(world_stream_valid<A> == expected);
    });
  }
}

// --- Calendrier et facteurs ---------------------------------------------------------------------

TEST_CASE("C16 T07 - calendrier et facteurs", "[core][calendrier][C16]") {
  SECTION("C16 date d'un instant, rien d'autre") {
    for_each(AllTypes{}, []<class A>() {
      constexpr bool expected = std::is_same_v<A, Instant>;
      INFO("argument : " << name<A>());
      CHECK(date_valid<A> == expected);
    });
    CHECK(std::is_same_v<decltype(std::declval<const Calendar&>().date(std::declval<Instant>())),
                         Date>);
  }

  SECTION("C16 construction d'un calendrier") {
    CHECK(std::is_default_constructible_v<Calendar>);
    CHECK(std::is_constructible_v<Calendar, Step, std::int64_t>);
    CHECK(std::is_constructible_v<Calendar, Step, int>);
    CHECK(std::is_copy_constructible_v<Calendar>);
    CHECK_FALSE(std::is_constructible_v<Calendar, std::int64_t, std::int64_t>);
    CHECK_FALSE(std::is_constructible_v<Calendar, int, int>);
    CHECK_FALSE(std::is_constructible_v<Calendar, Step>);
    CHECK_FALSE(std::is_constructible_v<Calendar, std::int64_t>);
    CHECK_FALSE(std::is_convertible_v<Step, Calendar>);
  }

  SECTION("C16 le facteur K et le facteur annuel ne se confondent pas") {
    CHECK(to_ecological_valid<NeuralDuration, KFactor>);
    CHECK(to_neural_valid<EcologicalDuration, KFactor>);
    CHECK_FALSE(to_ecological_valid<NeuralDuration, AnnualFactor>);
    CHECK_FALSE(to_neural_valid<EcologicalDuration, AnnualFactor>);
    CHECK_FALSE(std::is_constructible_v<KFactor, AnnualFactor>);
    CHECK_FALSE(std::is_constructible_v<AnnualFactor, KFactor>);
    CHECK_FALSE(std::is_convertible_v<AnnualFactor, KFactor>);
    CHECK_FALSE(std::is_convertible_v<KFactor, AnnualFactor>);
    CHECK(std::is_same_v<decltype(std::declval<const Calendar&>().k_factor()), KFactor>);
    CHECK(std::is_same_v<decltype(std::declval<const Calendar&>().annual_factor()),
                         AnnualFactor>);
  }

  SECTION("C16 facteur annuel et nombre : conversion explicite seulement") {
    CHECK(std::is_constructible_v<AnnualFactor, double>);
    CHECK_FALSE(std::is_convertible_v<double, AnnualFactor>);
    CHECK_FALSE(std::is_convertible_v<AnnualFactor, double>);
  }
}

// --- Hacheur ------------------------------------------------------------------------------------

namespace {

struct Structure {
  std::int32_t a{};
};

enum Enumeration : std::uint8_t { value_a = 0 };

}  // namespace

TEST_CASE("C16 T07 - types acceptes par le hacheur", "[core][hachage][C16]") {
  SECTION("C16 acceptés") {
    CHECK(add_valid<bool>);
    CHECK(add_valid<std::int8_t>);
    CHECK(add_valid<std::int16_t>);
    CHECK(add_valid<std::int32_t>);
    CHECK(add_valid<std::int64_t>);
    CHECK(add_valid<std::uint8_t>);
    CHECK(add_valid<std::uint16_t>);
    CHECK(add_valid<std::uint32_t>);
    CHECK(add_valid<std::uint64_t>);
    CHECK(add_valid<long>);
    CHECK(add_valid<unsigned long>);
    CHECK(add_valid<long long>);
    CHECK(add_valid<unsigned long long>);
    CHECK(add_valid<std::size_t>);
    CHECK(add_valid<float>);
    CHECK(add_valid<double>);
  }

  SECTION("C16 refusés : octets indéterminés, adresses, énumérations, conteneurs") {
    CHECK_FALSE(add_valid<long double>);
    CHECK_FALSE(add_valid<const int*>);
    CHECK_FALSE(add_valid<const char*>);
    CHECK_FALSE(add_valid<void*>);
    CHECK_FALSE(add_valid<std::nullptr_t>);
    CHECK_FALSE(add_valid<Season>);
    CHECK_FALSE(add_valid<Usage>);
    CHECK_FALSE(add_valid<Enumeration>);
    CHECK_FALSE(add_valid<Structure>);
    CHECK_FALSE(add_valid<std::string>);
    CHECK_FALSE(add_valid<std::vector<int>>);
  }

  SECTION("C16 refusés : types de core") {
    CHECK_FALSE(add_valid<EntityId>);
    CHECK_FALSE(add_valid<Instant>);
    CHECK_FALSE(add_valid<Step>);
    CHECK_FALSE(add_valid<StepNumber>);
    CHECK_FALSE(add_valid<Date>);
    CHECK_FALSE(add_valid<Vec3<float>>);
    CHECK_FALSE(add_valid<Energy>);
  }

  SECTION("C16 un hacheur se copie") {
    CHECK(std::is_default_constructible_v<StateHasher>);
    CHECK(std::is_copy_constructible_v<StateHasher>);
    CHECK(std::is_copy_assignable_v<StateHasher>);
  }
}

// --- noexcept -----------------------------------------------------------------------------------

TEST_CASE("C16 T07 - noexcept", "[core][temps][C16]") {
  // Expressions non évaluées : seules les déclarations comptent.
  SECTION("C16 n'échouent jamais") {
    CHECK(noexcept(step_number(std::declval<Instant>(), std::declval<Step>())));
    CHECK(noexcept(to_duration(std::declval<Step>())));
    CHECK(noexcept(to_duration(std::declval<Instant>())));
    CHECK(noexcept(std::declval<const Calendar&>().date(std::declval<Instant>())));
    CHECK(noexcept(std::declval<StateHasher&>().add(std::declval<std::int32_t>())));
    CHECK(noexcept(std::declval<StateHasher&>().add(std::declval<double>())));
    CHECK(noexcept(std::declval<const StateHasher&>().value()));
    CHECK(std::is_same_v<decltype(std::declval<const StateHasher&>().value()), std::uint64_t>);
  }

  SECTION("C16 peuvent lever une exception") {
    CHECK_FALSE(noexcept(std::declval<Instant>() + std::declval<Step>()));
    CHECK_FALSE(noexcept(step_start(std::declval<StepNumber>(), std::declval<Step>())));
    CHECK_FALSE(noexcept(to_step(std::declval<NeuralDuration>())));
    CHECK_FALSE(
        noexcept(std::declval<const Calendar&>().day_start(std::declval<std::int64_t>())));
    CHECK_FALSE(std::is_nothrow_constructible_v<Step, std::int64_t>);
  }
}
