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

#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/vecteur.hpp"

namespace {

using namespace alife::core;  // NOLINT(google-build-using-namespace) : recherche des opérateurs

using L = Longueur;
using E = Energie;
using P = Puissance;
using Tn = DureeNeuronale;
using Te = DureeEcologique;
using x = double;
using Lf = Quantite<unite::Metre, float>;
using xf = float;

// --- Noms (messages des échecs) -----------------------------------------------------------------

template <class U>
constexpr const char* nom() {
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
constexpr bool est_grandeur = !std::is_arithmetic_v<U>;

// --- Opérations (expressions requires) ----------------------------------------------------------

template <class A, class B>
concept addition = requires(A a, B b) { a + b; };
template <class A, class B>
concept soustraction = requires(A a, B b) { a - b; };
template <class A, class B>
concept ajout = requires(A& a, B b) { a += b; };
template <class A, class B>
concept retrait = requires(A& a, B b) { a -= b; };
template <class A, class B>
concept egalite = requires(A a, B b) { a == b; };
template <class A, class B>
concept inferieur = requires(A a, B b) { a < b; };
template <class A, class B>
concept produit = requires(A a, B b) { a* b; };
template <class A, class B>
concept quotient = requires(A a, B b) { a / b; };
template <class A, class B>
concept multiplication_composee = requires(A& a, B b) { a *= b; };
template <class A, class B>
concept division_composee = requires(A& a, B b) { a /= b; };
template <class A>
concept oppose = requires(A a) { -a; };

template <class D, class K>
concept vers_ecologique_valide = requires(D d, K k) { vers_ecologique(d, k); };
template <class D, class K>
concept vers_neuronale_valide = requires(D d, K k) { vers_neuronale(d, k); };

template <class A, class B>
concept produit_scalaire_valide = requires(A a, B b) { produit_scalaire(a, b); };
template <class A, class B>
concept produit_vectoriel_valide = requires(A a, B b) { produit_vectoriel(a, b); };
template <class A, class B>
concept distance_valide = requires(A a, B b) { distance(a, b); };

// --- Parcours des paires ------------------------------------------------------------------------

template <class... Types>
struct Liste {};

/// {L, E, P, Tn, Te, x} de la table T.
using Ensemble = Liste<L, E, P, Tn, Te, x>;

/// Appelle f.template operator()<Premier, B>() pour chaque type B de la liste.
template <class Premier, class... Seconds, class F>
void pour_chaque_second(Liste<Seconds...> /*liste*/, F& f) {
  (f.template operator()<Premier, Seconds>(), ...);
}

/// Appelle f.template operator()<A, B>() pour chaque paire (A, B) de la liste. Sans lambda
/// imbriquée qui développerait le paquet de la fonction englobante (mal pris en charge par MSVC).
template <class... Types, class F>
void pour_chaque_paire(Liste<Types...> liste, F f) {
  (pour_chaque_second<Types>(liste, f), ...);
}

/// Appelle f.template operator()<A>() pour chaque type de la liste.
template <class... Types, class F>
void pour_chaque(Liste<Types...> /*liste*/, F f) {
  (f.template operator()<Types>(), ...);
}

/// Grandeurs de la fiche : L, E, P, Tn, Te et Lf.
using Grandeurs = Liste<L, E, P, Tn, Te, Lf>;

}  // namespace

// --- T1 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T1 addition soustraction et comparaisons", "[core][typage][C11]") {
  SECTION("C11 T1 : toute paire de {L, E, P, Tn, Te, x} dont un élément est une grandeur") {
    pour_chaque_paire(Ensemble{}, []<class A, class B>() {
      if constexpr (est_grandeur<A> || est_grandeur<B>) {
        constexpr bool attendu = std::is_same_v<A, B>;
        constexpr bool plus = addition<A, B>;
        constexpr bool moins = soustraction<A, B>;
        constexpr bool plus_egal = ajout<A, B>;
        constexpr bool moins_egal = retrait<A, B>;
        constexpr bool egal = egalite<A, B>;
        constexpr bool inf = inferieur<A, B>;
        INFO("a : " << nom<A>() << ", b : " << nom<B>());
        CHECK(plus == attendu);
        CHECK(moins == attendu);
        CHECK(plus_egal == attendu);
        CHECK(moins_egal == attendu);
        CHECK(egal == attendu);
        CHECK(inf == attendu);
        if constexpr (attendu) {
          constexpr bool type_somme = std::is_same_v<decltype(A{} + B{}), A>;
          constexpr bool type_difference = std::is_same_v<decltype(A{} - B{}), A>;
          CHECK(type_somme);
          CHECK(type_difference);
        }
      }
    });
  }

  SECTION("C11 T1 : L avec Lf, dans les deux ordres, invalide ; Lf avec Lf valide") {
    constexpr bool l_lf[] = {addition<L, Lf>, soustraction<L, Lf>, ajout<L, Lf>,
                             retrait<L, Lf>,  egalite<L, Lf>,      inferieur<L, Lf>};
    constexpr bool lf_l[] = {addition<Lf, L>, soustraction<Lf, L>, ajout<Lf, L>,
                             retrait<Lf, L>,  egalite<Lf, L>,      inferieur<Lf, L>};
    for (const bool valide : l_lf) {
      CHECK_FALSE(valide);
    }
    for (const bool valide : lf_l) {
      CHECK_FALSE(valide);
    }
    constexpr bool lf_lf[] = {addition<Lf, Lf>, soustraction<Lf, Lf>, ajout<Lf, Lf>,
                              retrait<Lf, Lf>,  egalite<Lf, Lf>,      inferieur<Lf, Lf>};
    for (const bool valide : lf_lf) {
      CHECK(valide);
    }
    constexpr bool type_somme = std::is_same_v<decltype(Lf{} + Lf{}), Lf>;
    CHECK(type_somme);
  }
}

// --- T2 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T2 oppose", "[core][typage][C11]") {
  pour_chaque(Grandeurs{}, []<class A>() {
    constexpr bool valide = oppose<A>;
    INFO("a : " << nom<A>());
    CHECK(valide);
    if constexpr (valide) {
      constexpr bool meme_type = std::is_same_v<decltype(-A{}), A>;
      CHECK(meme_type);
    }
  });
}

// --- T3 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T3 produit", "[core][typage][C11]") {
  SECTION("C11 T3 : toute paire de {L, E, P, Tn, Te, x} dont un élément est une grandeur") {
    pour_chaque_paire(Ensemble{}, []<class A, class B>() {
      if constexpr (est_grandeur<A> || est_grandeur<B>) {
        constexpr bool par_nombre = est_grandeur<A> && std::is_same_v<B, x>;
        constexpr bool nombre_par = std::is_same_v<A, x> && est_grandeur<B>;
        constexpr bool puissance_duree = std::is_same_v<A, P> && std::is_same_v<B, Te>;
        constexpr bool duree_puissance = std::is_same_v<A, Te> && std::is_same_v<B, P>;
        constexpr bool attendu = par_nombre || nombre_par || puissance_duree || duree_puissance;
        constexpr bool valide = produit<A, B>;
        INFO("a : " << nom<A>() << ", b : " << nom<B>());
        CHECK(valide == attendu);
        if constexpr (valide && attendu) {
          using Resultat = decltype(std::declval<A>() * std::declval<B>());
          if constexpr (par_nombre) {
            CHECK(std::is_same_v<Resultat, A>);
          } else if constexpr (nombre_par) {
            CHECK(std::is_same_v<Resultat, B>);
          } else {
            CHECK(std::is_same_v<Resultat, E>);
          }
        }
      }
    });
  }

  SECTION("C11 T3 : invalides en particulier P × Tn, Tn × P, E × E, L × L, E × Te") {
    CHECK_FALSE(produit<P, Tn>);
    CHECK_FALSE(produit<Tn, P>);
    CHECK_FALSE(produit<E, E>);
    CHECK_FALSE(produit<L, L>);
    CHECK_FALSE(produit<E, Te>);
  }

  SECTION("C11 T3 : Lf × xf et xf × Lf de type Lf") {
    CHECK(produit<Lf, xf>);
    CHECK(produit<xf, Lf>);
    CHECK(std::is_same_v<decltype(Lf{} * xf{}), Lf>);
    CHECK(std::is_same_v<decltype(xf{} * Lf{}), Lf>);
  }
}

// --- T4 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T4 division", "[core][typage][C11]") {
  SECTION("C11 T4 : toute paire de {L, E, P, Tn, Te, x} dont un élément est une grandeur") {
    pour_chaque_paire(Ensemble{}, []<class A, class B>() {
      if constexpr (est_grandeur<A> || est_grandeur<B>) {
        constexpr bool par_nombre = est_grandeur<A> && std::is_same_v<B, x>;
        constexpr bool rapport = est_grandeur<A> && std::is_same_v<A, B>;
        constexpr bool energie_duree = std::is_same_v<A, E> && std::is_same_v<B, Te>;
        constexpr bool energie_puissance = std::is_same_v<A, E> && std::is_same_v<B, P>;
        constexpr bool attendu = par_nombre || rapport || energie_duree || energie_puissance;
        constexpr bool valide = quotient<A, B>;
        INFO("a : " << nom<A>() << ", b : " << nom<B>());
        CHECK(valide == attendu);
        if constexpr (valide && attendu) {
          using Resultat = decltype(std::declval<A>() / std::declval<B>());
          if constexpr (par_nombre) {
            CHECK(std::is_same_v<Resultat, A>);
          } else if constexpr (rapport) {
            CHECK(std::is_same_v<Resultat, double>);
          } else if constexpr (energie_duree) {
            CHECK(std::is_same_v<Resultat, P>);
          } else {
            CHECK(std::is_same_v<Resultat, Te>);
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

TEST_CASE("C11 typage - T5 multiplication et division composees", "[core][typage][C11]") {
  pour_chaque(Grandeurs{}, []<class A>() {
    using Nombre = typename A::valeur_type;
    constexpr bool fois_nombre = multiplication_composee<A, Nombre>;
    constexpr bool divise_nombre = division_composee<A, Nombre>;
    constexpr bool fois_grandeur = multiplication_composee<A, A>;
    constexpr bool divise_grandeur = division_composee<A, A>;
    INFO("a : " << nom<A>() << ", nombre : " << nom<Nombre>());
    CHECK(fois_nombre);
    CHECK(divise_nombre);
    CHECK_FALSE(fois_grandeur);
    CHECK_FALSE(divise_grandeur);
  });
}

// --- T6 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T6 conversions", "[core][typage][C11]") {
  SECTION(
      "C11 T6 : construction explicite depuis un nombre de son T, aucune conversion implicite") {
    pour_chaque(Grandeurs{}, []<class A>() {
      using Nombre = typename A::valeur_type;
      INFO("grandeur : " << nom<A>());
      CHECK(std::is_constructible_v<A, Nombre>);
      CHECK_FALSE(std::is_convertible_v<Nombre, A>);
      CHECK_FALSE(std::is_convertible_v<double, A>);
      CHECK_FALSE(std::is_convertible_v<float, A>);
      CHECK_FALSE(std::is_convertible_v<int, A>);
      CHECK_FALSE(std::is_convertible_v<A, double>);
      CHECK_FALSE(std::is_convertible_v<A, float>);
      CHECK_FALSE(std::is_convertible_v<A, Nombre>);
    });
  }

  SECTION("C11 T6 : aucune construction depuis une grandeur d'une autre unité ou d'un autre T") {
    pour_chaque_paire(Grandeurs{}, []<class A, class B>() {
      if constexpr (!std::is_same_v<A, B>) {
        INFO("construire " << nom<A>() << " depuis " << nom<B>());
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

TEST_CASE("C11 typage - T7 temps neuronal et ecologique", "[core][typage][C11]") {
  CHECK(vers_ecologique_valide<Tn, FacteurK>);
  CHECK(vers_neuronale_valide<Te, FacteurK>);
  CHECK(std::is_same_v<decltype(vers_ecologique(Tn{}, std::declval<FacteurK>())), Te>);
  CHECK(std::is_same_v<decltype(vers_neuronale(Te{}, std::declval<FacteurK>())), Tn>);
  CHECK_FALSE(vers_ecologique_valide<Te, FacteurK>);
  CHECK_FALSE(vers_neuronale_valide<Tn, FacteurK>);
  CHECK_FALSE(vers_ecologique_valide<Tn, double>);
  CHECK_FALSE(vers_neuronale_valide<Te, double>);
  CHECK_FALSE(std::is_convertible_v<double, FacteurK>);
}

// --- T8 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T8 vecteurs", "[core][typage][C11]") {
  using Vecteurs = Liste<Vec2<float>, Vec2<double>, Vec3<float>, Vec3<double>>;

  SECTION("C11 T8 : opérations entre Vec2 et Vec3 ou entre précisions invalides") {
    pour_chaque_paire(Vecteurs{}, []<class A, class B>() {
      constexpr bool attendu = std::is_same_v<A, B>;
      INFO("a : " << nom<A>() << ", b : " << nom<B>());
      CHECK(addition<A, B> == attendu);
      CHECK(soustraction<A, B> == attendu);
      CHECK(produit_scalaire_valide<A, B> == attendu);
      CHECK(produit_vectoriel_valide<A, B> == attendu);
      CHECK(distance_valide<A, B> == attendu);
    });
  }

  SECTION("C11 T8 : aucune conversion implicite entre Vec2 et Vec3, ni entre précisions") {
    pour_chaque_paire(Vecteurs{}, []<class A, class B>() {
      if constexpr (!std::is_same_v<A, B>) {
        INFO("de " << nom<A>() << " vers " << nom<B>());
        CHECK_FALSE(std::is_convertible_v<A, B>);
      }
    });
  }

  SECTION("C11 T8 : le produit de deux vecteurs est invalide") {
    pour_chaque_paire(Vecteurs{}, []<class A, class B>() {
      INFO("a : " << nom<A>() << ", b : " << nom<B>());
      CHECK_FALSE(produit<A, B>);
    });
  }
}

// --- T9 -----------------------------------------------------------------------------------------

TEST_CASE("C11 typage - T9 identifiants", "[core][typage][C11]") {
  CHECK_FALSE(addition<IdEntite, int>);
  CHECK_FALSE(addition<IdEntite, std::uint64_t>);
  CHECK_FALSE(addition<IdEntite, IdEntite>);
  CHECK_FALSE(egalite<IdEntite, int>);
  CHECK_FALSE(egalite<IdEntite, std::uint64_t>);
  CHECK_FALSE(inferieur<IdEntite, int>);
  CHECK_FALSE(std::is_convertible_v<int, IdEntite>);
  CHECK_FALSE(std::is_convertible_v<std::uint64_t, IdEntite>);
  CHECK_FALSE(std::is_convertible_v<IdEntite, std::uint64_t>);
  CHECK(egalite<IdEntite, IdEntite>);
  CHECK(inferieur<IdEntite, IdEntite>);
}

// --- T10 ----------------------------------------------------------------------------------------

namespace {

template <class V>
void verifier_noexcept_vecteur() {
  using T = decltype(V{}.x);
  INFO("vecteur : " << nom<V>());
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
  CHECK(noexcept(produit_scalaire(std::declval<V>(), std::declval<V>())));
  CHECK(noexcept(produit_vectoriel(std::declval<V>(), std::declval<V>())));
  CHECK(noexcept(norme_carree(std::declval<V>())));
  CHECK(noexcept(norme(std::declval<V>())));
  CHECK(noexcept(distance_carree(std::declval<V>(), std::declval<V>())));
  CHECK(noexcept(distance(std::declval<V>(), std::declval<V>())));
  CHECK(noexcept(normalise(std::declval<V>())));
  CHECK(noexcept(rotation_z(std::declval<V>(), std::declval<T>())));
  if constexpr (std::is_same_v<V, Vec2<T>>) {
    CHECK(noexcept(en_3d(std::declval<V>())));
    CHECK(noexcept(en_3d(std::declval<V>(), std::declval<T>())));
  } else {
    CHECK(noexcept(horizontal(std::declval<V>())));
  }
}

template <class Q>
void verifier_noexcept_grandeur() {
  using T = typename Q::valeur_type;
  INFO("grandeur : " << nom<Q>());
  CHECK(std::is_nothrow_default_constructible_v<Q>);
  CHECK(std::is_nothrow_constructible_v<Q, T>);
  CHECK(noexcept(std::declval<const Q&>().valeur()));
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

TEST_CASE("C11 typage - T10 noexcept", "[core][typage][C11]") {
  SECTION("C11 T10 : opérations des vecteurs") {
    verifier_noexcept_vecteur<Vec2<float>>();
    verifier_noexcept_vecteur<Vec2<double>>();
    verifier_noexcept_vecteur<Vec3<float>>();
    verifier_noexcept_vecteur<Vec3<double>>();
  }

  SECTION("C11 T10 : opérations des grandeurs") {
    pour_chaque(Grandeurs{}, []<class A>() { verifier_noexcept_grandeur<A>(); });
  }

  SECTION("C11 T10 : opérations entre unités, conversions de durées, FacteurK") {
    CHECK(noexcept(std::declval<E>() / std::declval<Te>()));
    CHECK(noexcept(std::declval<P>() * std::declval<Te>()));
    CHECK(noexcept(std::declval<Te>() * std::declval<P>()));
    CHECK(noexcept(std::declval<E>() / std::declval<P>()));
    CHECK(noexcept(vers_ecologique(std::declval<Tn>(), std::declval<FacteurK>())));
    CHECK(noexcept(vers_neuronale(std::declval<Te>(), std::declval<FacteurK>())));
    CHECK(noexcept(std::declval<const FacteurK&>().valeur()));
    CHECK_FALSE(std::is_nothrow_constructible_v<FacteurK, double>);
  }

  SECTION("C11 T10 : GenerateurIds") {
    CHECK(noexcept(std::declval<const GenerateurIds&>().etat()));
    CHECK(std::is_nothrow_move_constructible_v<GenerateurIds>);
    CHECK(std::is_nothrow_move_assignable_v<GenerateurIds>);
    CHECK_FALSE(noexcept(std::declval<GenerateurIds&>().suivant()));
  }
}
