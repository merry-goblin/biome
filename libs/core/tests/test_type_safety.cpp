// SPDX-License-Identifier: MIT
// Typage (tranche T0.4, critère C11, table T). Chaque ligne de la table est vérifiée par une
// expression requires ou un trait standard, évalué à la compilation ; la constante obtenue est
// contrôlée à l'exécution (CHECK) : un manquement fait échouer un test nommé, sans empêcher la
// compilation des autres. Les essais de compilation réels sont dans non_compilation/ (C12).
//
// Les ensembles de types de la fiche sont parcourus en entier : toute paire de
// {L, E, P, Tn, Te, x} dont au moins un élément est une grandeur.

#include <cstdint>
#include <type_traits>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"

namespace {

using namespace alife::core;  // NOLINT(google-build-using-namespace) : recherche des opérateurs

using L = Length;
using E = Energy;
using P = Power;
using Tn = NeuralDuration;
using Te = EcologicalDuration;
using x = double;
using Lf = Quantity<unit::Meter, float>;
using xf = float;

// --- Noms (messages des échecs) -----------------------------------------------------------------

template <class U>
constexpr const char* name() {
  if constexpr (std::is_same_v<U, L>) {
    return "L";
  } else if constexpr (std::is_same_v<U, E>) {
    return "E";
  } else if constexpr (std::is_same_v<U, P>) {
    return "P";
  } else if constexpr (std::is_same_v<U, Tn>) {
    return "Tn";
  } else if constexpr (std::is_same_v<U, Te>) {
    return "Te";
  } else if constexpr (std::is_same_v<U, x>) {
    return "x";
  } else if constexpr (std::is_same_v<U, Lf>) {
    return "Lf";
  } else if constexpr (std::is_same_v<U, xf>) {
    return "xf";
  } else if constexpr (std::is_same_v<U, Vec2<float>>) {
    return "Vec2<float>";
  } else if constexpr (std::is_same_v<U, Vec2<double>>) {
    return "Vec2<double>";
  } else if constexpr (std::is_same_v<U, Vec3<float>>) {
    return "Vec3<float>";
  } else if constexpr (std::is_same_v<U, Vec3<double>>) {
    return "Vec3<double>";
  } else {
    return "?";
  }
}

template <class U>
constexpr bool is_quantity = !std::is_arithmetic_v<U>;

// --- Opérations (expressions requires) ----------------------------------------------------------

template <class A, class B>
concept addition = requires(A a, B b) { a + b; };
template <class A, class B>
concept subtraction = requires(A a, B b) { a - b; };
template <class A, class B>
concept add_assign = requires(A& a, B b) { a += b; };
template <class A, class B>
concept subtract_assign = requires(A& a, B b) { a -= b; };
template <class A, class B>
concept equality = requires(A a, B b) { a == b; };
template <class A, class B>
concept less_than = requires(A a, B b) { a < b; };
template <class A, class B>
concept product = requires(A a, B b) { a* b; };
template <class A, class B>
concept quotient = requires(A a, B b) { a / b; };
template <class A, class B>
concept compound_multiplication = requires(A& a, B b) { a *= b; };
template <class A, class B>
concept compound_division = requires(A& a, B b) { a /= b; };
template <class A>
concept opposite = requires(A a) { -a; };

template <class D, class K>
concept to_ecological_valid = requires(D d, K k) { to_ecological(d, k); };
template <class D, class K>
concept to_neural_valid = requires(D d, K k) { to_neural(d, k); };

template <class A, class B>
concept dot_valid = requires(A a, B b) { dot(a, b); };
template <class A, class B>
concept cross_valid = requires(A a, B b) { cross(a, b); };
template <class A, class B>
concept distance_valid = requires(A a, B b) { distance(a, b); };

// --- Parcours des paires ------------------------------------------------------------------------

template <class... Types>
struct List {};

/// {L, E, P, Tn, Te, x} de la table T.
using AllTypes = List<L, E, P, Tn, Te, x>;

/// Appelle f.template operator()<First, B>() pour chaque type B de la liste.
template <class First, class... SecondTypes, class F>
void for_each_second(List<SecondTypes...> /*list*/, F& f) {
  (f.template operator()<First, SecondTypes>(), ...);
}

/// Appelle f.template operator()<A, B>() pour chaque paire (A, B) de la liste. Sans lambda
/// imbriquée qui développerait le paquet de la fonction englobante (mal pris en charge par MSVC).
template <class... Types, class F>
void for_each_pair(List<Types...> list, F f) {
  (for_each_second<Types>(list, f), ...);
}

/// Appelle f.template operator()<A>() pour chaque type de la liste.
template <class... Types, class F>
void for_each(List<Types...> /*list*/, F f) {
  (f.template operator()<Types>(), ...);
}

/// Grandeurs de la fiche : L, E, P, Tn, Te et Lf.
using Quantities = List<L, E, P, Tn, Te, Lf>;

}  // namespace

// --- T1 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T1 addition soustraction et comparaisons", "[core][type_safety][C11]") {
  SECTION("C11 T1 : toute paire de {L, E, P, Tn, Te, x} dont un élément est une grandeur") {
    for_each_pair(AllTypes{}, []<class A, class B>() {
      if constexpr (is_quantity<A> || is_quantity<B>) {
        constexpr bool expected = std::is_same_v<A, B>;
        constexpr bool has_plus = addition<A, B>;
        constexpr bool has_minus = subtraction<A, B>;
        constexpr bool has_plus_equal = add_assign<A, B>;
        constexpr bool has_minus_equal = subtract_assign<A, B>;
        constexpr bool has_equality = equality<A, B>;
        constexpr bool has_less = less_than<A, B>;
        INFO("a : " << name<A>() << ", b : " << name<B>());
        CHECK(has_plus == expected);
        CHECK(has_minus == expected);
        CHECK(has_plus_equal == expected);
        CHECK(has_minus_equal == expected);
        CHECK(has_equality == expected);
        CHECK(has_less == expected);
        if constexpr (expected) {
          constexpr bool sum_type_matches = std::is_same_v<decltype(A{} + B{}), A>;
          constexpr bool difference_type_matches = std::is_same_v<decltype(A{} - B{}), A>;
          CHECK(sum_type_matches);
          CHECK(difference_type_matches);
        }
      }
    });
  }

  SECTION("C11 T1 : L avec Lf, dans les deux ordres, invalide ; Lf avec Lf valide") {
    constexpr bool l_lf[] = {addition<L, Lf>,        subtraction<L, Lf>, add_assign<L, Lf>,
                             subtract_assign<L, Lf>, equality<L, Lf>,    less_than<L, Lf>};
    constexpr bool lf_l[] = {addition<Lf, L>,        subtraction<Lf, L>, add_assign<Lf, L>,
                             subtract_assign<Lf, L>, equality<Lf, L>,    less_than<Lf, L>};
    for (const bool valid : l_lf) {
      CHECK_FALSE(valid);
    }
    for (const bool valid : lf_l) {
      CHECK_FALSE(valid);
    }
    constexpr bool lf_lf[] = {addition<Lf, Lf>,        subtraction<Lf, Lf>, add_assign<Lf, Lf>,
                              subtract_assign<Lf, Lf>, equality<Lf, Lf>,    less_than<Lf, Lf>};
    for (const bool valid : lf_lf) {
      CHECK(valid);
    }
    constexpr bool sum_type_matches = std::is_same_v<decltype(Lf{} + Lf{}), Lf>;
    CHECK(sum_type_matches);
  }
}

// --- T2 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T2 oppose", "[core][type_safety][C11]") {
  for_each(Quantities{}, []<class A>() {
    constexpr bool valid = opposite<A>;
    INFO("a : " << name<A>());
    CHECK(valid);
    if constexpr (valid) {
      constexpr bool same_type = std::is_same_v<decltype(-A{}), A>;
      CHECK(same_type);
    }
  });
}

// --- T3 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T3 produit", "[core][type_safety][C11]") {
  SECTION("C11 T3 : toute paire de {L, E, P, Tn, Te, x} dont un élément est une grandeur") {
    for_each_pair(AllTypes{}, []<class A, class B>() {
      if constexpr (is_quantity<A> || is_quantity<B>) {
        constexpr bool by_number = is_quantity<A> && std::is_same_v<B, x>;
        constexpr bool number_by = std::is_same_v<A, x> && is_quantity<B>;
        constexpr bool power_duration = std::is_same_v<A, P> && std::is_same_v<B, Te>;
        constexpr bool duration_power = std::is_same_v<A, Te> && std::is_same_v<B, P>;
        constexpr bool expected = by_number || number_by || power_duration || duration_power;
        constexpr bool valid = product<A, B>;
        INFO("a : " << name<A>() << ", b : " << name<B>());
        CHECK(valid == expected);
        if constexpr (valid && expected) {
          using Result = decltype(std::declval<A>() * std::declval<B>());
          if constexpr (by_number) {
            CHECK(std::is_same_v<Result, A>);
          } else if constexpr (number_by) {
            CHECK(std::is_same_v<Result, B>);
          } else {
            CHECK(std::is_same_v<Result, E>);
          }
        }
      }
    });
  }

  SECTION("C11 T3 : invalides en particulier P × Tn, Tn × P, E × E, L × L, E × Te") {
    CHECK_FALSE(product<P, Tn>);
    CHECK_FALSE(product<Tn, P>);
    CHECK_FALSE(product<E, E>);
    CHECK_FALSE(product<L, L>);
    CHECK_FALSE(product<E, Te>);
  }

  SECTION("C11 T3 : Lf × xf et xf × Lf de type Lf") {
    CHECK(product<Lf, xf>);
    CHECK(product<xf, Lf>);
    CHECK(std::is_same_v<decltype(Lf{} * xf{}), Lf>);
    CHECK(std::is_same_v<decltype(xf{} * Lf{}), Lf>);
  }
}

// --- T4 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T4 division", "[core][type_safety][C11]") {
  SECTION("C11 T4 : toute paire de {L, E, P, Tn, Te, x} dont un élément est une grandeur") {
    for_each_pair(AllTypes{}, []<class A, class B>() {
      if constexpr (is_quantity<A> || is_quantity<B>) {
        constexpr bool by_number = is_quantity<A> && std::is_same_v<B, x>;
        constexpr bool ratio = is_quantity<A> && std::is_same_v<A, B>;
        constexpr bool energy_duration = std::is_same_v<A, E> && std::is_same_v<B, Te>;
        constexpr bool energy_power = std::is_same_v<A, E> && std::is_same_v<B, P>;
        constexpr bool expected = by_number || ratio || energy_duration || energy_power;
        constexpr bool valid = quotient<A, B>;
        INFO("a : " << name<A>() << ", b : " << name<B>());
        CHECK(valid == expected);
        if constexpr (valid && expected) {
          using Result = decltype(std::declval<A>() / std::declval<B>());
          if constexpr (by_number) {
            CHECK(std::is_same_v<Result, A>);
          } else if constexpr (ratio) {
            CHECK(std::is_same_v<Result, double>);
          } else if constexpr (energy_duration) {
            CHECK(std::is_same_v<Result, P>);
          } else {
            CHECK(std::is_same_v<Result, Te>);
          }
        }
      }
    });
  }

  SECTION("C11 T4 : invalides en particulier x ÷ grandeur, E ÷ Tn, L ÷ Te, P ÷ Te") {
    CHECK_FALSE(quotient<x, L>);
    CHECK_FALSE(quotient<x, E>);
    CHECK_FALSE(quotient<E, Tn>);
    CHECK_FALSE(quotient<L, Te>);
    CHECK_FALSE(quotient<P, Te>);
  }

  SECTION("C11 T4 : Lf ÷ Lf de type float, Lf ÷ xf de type Lf") {
    CHECK(quotient<Lf, Lf>);
    CHECK(quotient<Lf, xf>);
    CHECK(std::is_same_v<decltype(Lf{} / Lf{}), float>);
    CHECK(std::is_same_v<decltype(Lf{} / xf{}), Lf>);
  }
}

// --- T5 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T5 multiplication et division composees", "[core][type_safety][C11]") {
  for_each(Quantities{}, []<class A>() {
    using Number = typename A::value_type;
    constexpr bool times_number = compound_multiplication<A, Number>;
    constexpr bool over_number = compound_division<A, Number>;
    constexpr bool times_quantity = compound_multiplication<A, A>;
    constexpr bool over_quantity = compound_division<A, A>;
    INFO("a : " << name<A>() << ", nombre : " << name<Number>());
    CHECK(times_number);
    CHECK(over_number);
    CHECK_FALSE(times_quantity);
    CHECK_FALSE(over_quantity);
  });
}

// --- T6 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T6 conversions", "[core][type_safety][C11]") {
  SECTION(
      "C11 T6 : construction explicite depuis un nombre de son T, aucune conversion implicite") {
    for_each(Quantities{}, []<class A>() {
      using Number = typename A::value_type;
      INFO("grandeur : " << name<A>());
      CHECK(std::is_constructible_v<A, Number>);
      CHECK_FALSE(std::is_convertible_v<Number, A>);
      CHECK_FALSE(std::is_convertible_v<double, A>);
      CHECK_FALSE(std::is_convertible_v<float, A>);
      CHECK_FALSE(std::is_convertible_v<int, A>);
      CHECK_FALSE(std::is_convertible_v<A, double>);
      CHECK_FALSE(std::is_convertible_v<A, float>);
      CHECK_FALSE(std::is_convertible_v<A, Number>);
    });
  }

  SECTION("C11 T6 : aucune construction depuis une grandeur d'une autre unité ou d'un autre T") {
    for_each_pair(Quantities{}, []<class A, class B>() {
      if constexpr (!std::is_same_v<A, B>) {
        INFO("construire " << name<A>() << " depuis " << name<B>());
        CHECK_FALSE(std::is_constructible_v<A, B>);
        CHECK_FALSE(std::is_convertible_v<B, A>);
      }
    });
    CHECK_FALSE(std::is_constructible_v<Te, Tn>);
    CHECK_FALSE(std::is_constructible_v<L, Lf>);
    CHECK_FALSE(std::is_constructible_v<Lf, L>);
  }
}

// --- T7 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T7 temps neuronal et ecologique", "[core][type_safety][C11]") {
  CHECK(to_ecological_valid<Tn, KFactor>);
  CHECK(to_neural_valid<Te, KFactor>);
  CHECK(std::is_same_v<decltype(to_ecological(Tn{}, std::declval<KFactor>())), Te>);
  CHECK(std::is_same_v<decltype(to_neural(Te{}, std::declval<KFactor>())), Tn>);
  CHECK_FALSE(to_ecological_valid<Te, KFactor>);
  CHECK_FALSE(to_neural_valid<Tn, KFactor>);
  CHECK_FALSE(to_ecological_valid<Tn, double>);
  CHECK_FALSE(to_neural_valid<Te, double>);
  CHECK_FALSE(std::is_convertible_v<double, KFactor>);
}

// --- T8 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T8 vecteurs", "[core][type_safety][C11]") {
  using Vectors = List<Vec2<float>, Vec2<double>, Vec3<float>, Vec3<double>>;

  SECTION("C11 T8 : opérations entre Vec2 et Vec3 ou entre précisions invalides") {
    for_each_pair(Vectors{}, []<class A, class B>() {
      constexpr bool expected = std::is_same_v<A, B>;
      INFO("a : " << name<A>() << ", b : " << name<B>());
      CHECK(addition<A, B> == expected);
      CHECK(subtraction<A, B> == expected);
      CHECK(dot_valid<A, B> == expected);
      CHECK(cross_valid<A, B> == expected);
      CHECK(distance_valid<A, B> == expected);
    });
  }

  SECTION("C11 T8 : aucune conversion implicite entre Vec2 et Vec3, ni entre précisions") {
    for_each_pair(Vectors{}, []<class A, class B>() {
      if constexpr (!std::is_same_v<A, B>) {
        INFO("de " << name<A>() << " vers " << name<B>());
        CHECK_FALSE(std::is_convertible_v<A, B>);
      }
    });
  }

  SECTION("C11 T8 : le produit de deux vecteurs est invalide") {
    for_each_pair(Vectors{}, []<class A, class B>() {
      INFO("a : " << name<A>() << ", b : " << name<B>());
      CHECK_FALSE(product<A, B>);
    });
  }
}

// --- T9 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T9 identifiants", "[core][type_safety][C11]") {
  CHECK_FALSE(addition<EntityId, int>);
  CHECK_FALSE(addition<EntityId, std::uint64_t>);
  CHECK_FALSE(addition<EntityId, EntityId>);
  CHECK_FALSE(equality<EntityId, int>);
  CHECK_FALSE(equality<EntityId, std::uint64_t>);
  CHECK_FALSE(less_than<EntityId, int>);
  CHECK_FALSE(std::is_convertible_v<int, EntityId>);
  CHECK_FALSE(std::is_convertible_v<std::uint64_t, EntityId>);
  CHECK_FALSE(std::is_convertible_v<EntityId, std::uint64_t>);
  CHECK(equality<EntityId, EntityId>);
  CHECK(less_than<EntityId, EntityId>);
}

// --- T10 ----------------------------------------------------------------------------------------

namespace {

template <class V>
void check_vector_noexcept() {
  using T = decltype(V{}.x);
  INFO("vecteur : " << name<V>());
  // Expressions non évaluées : seules les déclarations comptent.
  CHECK(noexcept(std::declval<V>() + std::declval<V>()));
  CHECK(noexcept(std::declval<V>() - std::declval<V>()));
  CHECK(noexcept(-std::declval<V>()));
  CHECK(noexcept(std::declval<V>() * std::declval<T>()));
  CHECK(noexcept(std::declval<T>() * std::declval<V>()));
  CHECK(noexcept(std::declval<V>() / std::declval<T>()));
  CHECK(noexcept(std::declval<V&>() += std::declval<V>()));
  CHECK(noexcept(std::declval<V&>() -= std::declval<V>()));
  CHECK(noexcept(std::declval<V&>() *= std::declval<T>()));
  CHECK(noexcept(std::declval<V&>() /= std::declval<T>()));
  CHECK(noexcept(dot(std::declval<V>(), std::declval<V>())));
  CHECK(noexcept(cross(std::declval<V>(), std::declval<V>())));
  CHECK(noexcept(squared_norm(std::declval<V>())));
  CHECK(noexcept(norm(std::declval<V>())));
  CHECK(noexcept(squared_distance(std::declval<V>(), std::declval<V>())));
  CHECK(noexcept(distance(std::declval<V>(), std::declval<V>())));
  CHECK(noexcept(normalized(std::declval<V>())));
  CHECK(noexcept(rotation_z(std::declval<V>(), std::declval<T>())));
  if constexpr (std::is_same_v<V, Vec2<T>>) {
    CHECK(noexcept(to_3d(std::declval<V>())));
    CHECK(noexcept(to_3d(std::declval<V>(), std::declval<T>())));
  } else {
    CHECK(noexcept(horizontal(std::declval<V>())));
  }
}

template <class Q>
void check_quantity_noexcept() {
  using T = typename Q::value_type;
  INFO("grandeur : " << name<Q>());
  CHECK(std::is_nothrow_default_constructible_v<Q>);
  CHECK(std::is_nothrow_constructible_v<Q, T>);
  CHECK(noexcept(std::declval<const Q&>().value()));
  CHECK(noexcept(std::declval<Q>() + std::declval<Q>()));
  CHECK(noexcept(std::declval<Q>() - std::declval<Q>()));
  CHECK(noexcept(-std::declval<Q>()));
  CHECK(noexcept(std::declval<Q>() * std::declval<T>()));
  CHECK(noexcept(std::declval<T>() * std::declval<Q>()));
  CHECK(noexcept(std::declval<Q>() / std::declval<T>()));
  CHECK(noexcept(std::declval<Q>() / std::declval<Q>()));
  CHECK(noexcept(std::declval<Q&>() += std::declval<Q>()));
  CHECK(noexcept(std::declval<Q&>() -= std::declval<Q>()));
  CHECK(noexcept(std::declval<Q&>() *= std::declval<T>()));
  CHECK(noexcept(std::declval<Q&>() /= std::declval<T>()));
}

}  // namespace

TEST_CASE("C11 typage - T10 noexcept", "[core][type_safety][C11]") {
  SECTION("C11 T10 : opérations des vecteurs") {
    check_vector_noexcept<Vec2<float>>();
    check_vector_noexcept<Vec2<double>>();
    check_vector_noexcept<Vec3<float>>();
    check_vector_noexcept<Vec3<double>>();
  }

  SECTION("C11 T10 : opérations des grandeurs") {
    for_each(Quantities{}, []<class A>() { check_quantity_noexcept<A>(); });
  }

  SECTION("C11 T10 : opérations entre unités, conversions de durées, KFactor") {
    CHECK(noexcept(std::declval<E>() / std::declval<Te>()));
    CHECK(noexcept(std::declval<P>() * std::declval<Te>()));
    CHECK(noexcept(std::declval<Te>() * std::declval<P>()));
    CHECK(noexcept(std::declval<E>() / std::declval<P>()));
    CHECK(noexcept(to_ecological(std::declval<Tn>(), std::declval<KFactor>())));
    CHECK(noexcept(to_neural(std::declval<Te>(), std::declval<KFactor>())));
    CHECK(noexcept(std::declval<const KFactor&>().value()));
    CHECK_FALSE(std::is_nothrow_constructible_v<KFactor, double>);
  }

  SECTION("C11 T10 : IdGenerator") {
    CHECK(noexcept(std::declval<const IdGenerator&>().state()));
    CHECK(std::is_nothrow_move_constructible_v<IdGenerator>);
    CHECK(std::is_nothrow_move_assignable_v<IdGenerator>);
    CHECK_FALSE(noexcept(std::declval<IdGenerator&>().next()));
  }
}
