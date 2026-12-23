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

#include "alife/core/aleatoire.hpp"
#include "alife/core/calendrier.hpp"
#include "alife/core/hachage.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"

namespace {

using namespace alife::core;  // NOLINT(google-build-using-namespace) : recherche des opérateurs

// --- Opérations (expressions requires) ----------------------------------------------------------

template <class A, class B>
concept addition = requires(A a, B b) { a + b; };
template <class A, class B>
concept soustraction = requires(A a, B b) { a - b; };
template <class A, class B>
concept produit = requires(A a, B b) { a* b; };
template <class A, class B>
concept quotient = requires(A a, B b) { a / b; };
template <class A, class B>
concept reste = requires(A a, B b) { a % b; };
template <class A, class B>
concept ajout = requires(A& a, B b) { a += b; };
template <class A, class B>
concept retrait = requires(A& a, B b) { a -= b; };
template <class A, class B>
concept egalite = requires(A a, B b) { a == b; };
template <class A, class B>
concept inferieur = requires(A a, B b) { a < b; };

template <class A, class B>
concept numero_pas_valide = requires(A a, B b) { numero_pas(a, b); };
template <class A, class B>
concept debut_pas_valide = requires(A a, B b) { debut_pas(a, b); };
template <class A>
concept vers_duree_valide = requires(A a) { vers_duree(a); };
template <class A>
concept vers_pas_valide = requires(A a) { vers_pas(a); };
template <class D, class K>
concept vers_ecologique_valide = requires(D d, K k) { vers_ecologique(d, k); };
template <class D, class K>
concept vers_neuronale_valide = requires(D d, K k) { vers_neuronale(d, k); };

template <class N>
concept flux_valide =
    requires(const Aleatoire& source, N numero) { source.flux(IdEntite{1}, Usage::Essai, numero); };
template <class N>
concept flux_monde_valide =
    requires(const Aleatoire& source, N numero) { source.flux_monde(Usage::Essai, numero); };

template <class A>
concept date_valide = requires(const Calendrier& c, A a) { c.date(a); };

template <class T>
concept ajouter_valide = requires(HacheurEtat& hacheur, T valeur) { hacheur.ajouter(valeur); };

// --- Listes de types ----------------------------------------------------------------------------

template <class... Types>
struct Liste {};

template <class U>
constexpr const char* nom() {
  if constexpr (std::is_same_v<U, Instant>) {
    return "Instant";
  } else if constexpr (std::is_same_v<U, Pas>) {
    return "Pas";
  } else if constexpr (std::is_same_v<U, NumeroPas>) {
    return "NumeroPas";
  } else if constexpr (std::is_same_v<U, DureeNeuronale>) {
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

template <class Premier, class... Seconds, class F>
void pour_chaque_second(Liste<Seconds...> /*liste*/, F& f) {
  (f.template operator()<Premier, Seconds>(), ...);
}

/// Appelle f.template operator()<A, B>() pour chaque paire (A, B) de la liste.
template <class... Types, class F>
void pour_chaque_paire(Liste<Types...> liste, F f) {
  (pour_chaque_second<Types>(liste, f), ...);
}

/// Appelle f.template operator()<A>() pour chaque type de la liste.
template <class... Types, class F>
void pour_chaque(Liste<Types...> /*liste*/, F f) {
  (f.template operator()<Types>(), ...);
}

/// Types qu'on pourrait confondre : les deux du temps, le rang, la durée en secondes, des nombres.
using Ensemble =
    Liste<Instant, Pas, NumeroPas, DureeNeuronale, std::int64_t, std::uint64_t, int, double>;

template <class U>
constexpr bool est_du_temps = std::is_same_v<U, Instant> || std::is_same_v<U, Pas>;

}  // namespace

// --- Somme, autres opérations -------------------------------------------------------------------

TEST_CASE("C16 T07 - operations sur le temps", "[core][temps][C16]") {
  SECTION("C16 toute paire dont un élément est un Instant ou un Pas") {
    pour_chaque_paire(Ensemble{}, []<class A, class B>() {
      if constexpr (est_du_temps<A> || est_du_temps<B>) {
        constexpr bool somme = std::is_same_v<A, Instant> && std::is_same_v<B, Pas>;
        constexpr bool meme_type = std::is_same_v<A, B>;
        INFO("a : " << nom<A>() << ", b : " << nom<B>());
        CHECK(addition<A, B> == somme);
        CHECK_FALSE(soustraction<A, B>);
        CHECK_FALSE(produit<A, B>);
        CHECK_FALSE(quotient<A, B>);
        CHECK_FALSE(reste<A, B>);
        CHECK_FALSE(ajout<A, B>);
        CHECK_FALSE(retrait<A, B>);
        CHECK(egalite<A, B> == meme_type);
        CHECK(inferieur<A, B> == meme_type);
      }
    });
  }

  SECTION("C16 instant + pas est un instant") {
    CHECK(std::is_same_v<decltype(std::declval<Instant>() + std::declval<Pas>()), Instant>);
  }

  SECTION("C16 un numéro de pas ne se compare pas à un nombre") {
    CHECK(egalite<NumeroPas, NumeroPas>);
    CHECK(inferieur<NumeroPas, NumeroPas>);
    CHECK_FALSE(egalite<NumeroPas, std::uint64_t>);
    CHECK_FALSE(egalite<NumeroPas, int>);
    CHECK_FALSE(inferieur<NumeroPas, std::uint64_t>);
  }
}

// --- Construction -------------------------------------------------------------------------------

TEST_CASE("C16 T07 - constructions et conversions du temps", "[core][temps][C16]") {
  SECTION("C16 explicite depuis un entier, jamais implicite") {
    CHECK(std::is_constructible_v<Instant, std::int64_t>);
    CHECK(std::is_constructible_v<Instant, int>);
    CHECK(std::is_constructible_v<Pas, std::int64_t>);
    CHECK(std::is_constructible_v<Pas, int>);
    pour_chaque(Liste<std::int64_t, std::uint64_t, int, double>{}, []<class N>() {
      INFO("nombre : " << nom<N>());
      CHECK_FALSE(std::is_convertible_v<N, Instant>);
      CHECK_FALSE(std::is_convertible_v<N, Pas>);
      CHECK_FALSE(std::is_convertible_v<Instant, N>);
      CHECK_FALSE(std::is_convertible_v<Pas, N>);
      CHECK_FALSE(std::is_constructible_v<N, Instant>);
      CHECK_FALSE(std::is_constructible_v<N, Pas>);
    });
  }

  SECTION("C16 un instant a une valeur par défaut, un pas n'en a pas") {
    CHECK(std::is_default_constructible_v<Instant>);
    CHECK_FALSE(std::is_default_constructible_v<Pas>);
  }

  SECTION("C16 aucune construction entre Instant, Pas, NumeroPas et DureeNeuronale") {
    pour_chaque_paire(Liste<Instant, Pas, NumeroPas, DureeNeuronale>{}, []<class A, class B>() {
      if constexpr (!std::is_same_v<A, B>) {
        INFO("construire " << nom<A>() << " depuis " << nom<B>());
        CHECK_FALSE(std::is_constructible_v<A, B>);
        CHECK_FALSE(std::is_convertible_v<B, A>);
      }
    });
  }
}

// --- Fonctions du temps, aléatoire --------------------------------------------------------------

TEST_CASE("C16 T07 - fonctions du temps", "[core][temps][C16]") {
  SECTION("C16 numero_pas") {
    pour_chaque_paire(Ensemble{}, []<class A, class B>() {
      constexpr bool attendu = std::is_same_v<A, Instant> && std::is_same_v<B, Pas>;
      INFO("a : " << nom<A>() << ", b : " << nom<B>());
      CHECK(numero_pas_valide<A, B> == attendu);
    });
    CHECK(std::is_same_v<decltype(numero_pas(std::declval<Instant>(), std::declval<Pas>())),
                         NumeroPas>);
  }

  SECTION("C16 debut_pas") {
    pour_chaque_paire(Ensemble{}, []<class A, class B>() {
      constexpr bool attendu = std::is_same_v<A, NumeroPas> && std::is_same_v<B, Pas>;
      INFO("a : " << nom<A>() << ", b : " << nom<B>());
      CHECK(debut_pas_valide<A, B> == attendu);
    });
    CHECK(std::is_same_v<decltype(debut_pas(std::declval<NumeroPas>(), std::declval<Pas>())),
                         Instant>);
  }

  SECTION("C16 vers_duree et vers_pas") {
    pour_chaque(Ensemble{}, []<class A>() {
      INFO("argument : " << nom<A>());
      CHECK(vers_duree_valide<A> == est_du_temps<A>);
      constexpr bool est_duree = std::is_same_v<A, DureeNeuronale>;
      CHECK(vers_pas_valide<A> == est_duree);
    });
    CHECK_FALSE(vers_pas_valide<DureeEcologique>);
    CHECK_FALSE(vers_duree_valide<DureeEcologique>);
    CHECK(std::is_same_v<decltype(vers_duree(std::declval<Pas>())), DureeNeuronale>);
    CHECK(std::is_same_v<decltype(vers_duree(std::declval<Instant>())), DureeNeuronale>);
    CHECK(std::is_same_v<decltype(vers_pas(std::declval<DureeNeuronale>())), Pas>);
  }

  SECTION("C16 un flux aléatoire s'ouvre avec un numéro de pas, rien d'autre") {
    pour_chaque(Ensemble{}, []<class A>() {
      constexpr bool attendu = std::is_same_v<A, NumeroPas>;
      INFO("argument : " << nom<A>());
      CHECK(flux_valide<A> == attendu);
      CHECK(flux_monde_valide<A> == attendu);
    });
  }
}

// --- Calendrier et facteurs ---------------------------------------------------------------------

TEST_CASE("C16 T07 - calendrier et facteurs", "[core][calendrier][C16]") {
  SECTION("C16 date d'un instant, rien d'autre") {
    pour_chaque(Ensemble{}, []<class A>() {
      constexpr bool attendu = std::is_same_v<A, Instant>;
      INFO("argument : " << nom<A>());
      CHECK(date_valide<A> == attendu);
    });
    CHECK(std::is_same_v<decltype(std::declval<const Calendrier&>().date(std::declval<Instant>())),
                         Date>);
  }

  SECTION("C16 construction d'un calendrier") {
    CHECK(std::is_default_constructible_v<Calendrier>);
    CHECK(std::is_constructible_v<Calendrier, Pas, std::int64_t>);
    CHECK(std::is_constructible_v<Calendrier, Pas, int>);
    CHECK(std::is_copy_constructible_v<Calendrier>);
    CHECK_FALSE(std::is_constructible_v<Calendrier, std::int64_t, std::int64_t>);
    CHECK_FALSE(std::is_constructible_v<Calendrier, int, int>);
    CHECK_FALSE(std::is_constructible_v<Calendrier, Pas>);
    CHECK_FALSE(std::is_constructible_v<Calendrier, std::int64_t>);
    CHECK_FALSE(std::is_convertible_v<Pas, Calendrier>);
  }

  SECTION("C16 le facteur K et le facteur annuel ne se confondent pas") {
    CHECK(vers_ecologique_valide<DureeNeuronale, FacteurK>);
    CHECK(vers_neuronale_valide<DureeEcologique, FacteurK>);
    CHECK_FALSE(vers_ecologique_valide<DureeNeuronale, FacteurAnnuel>);
    CHECK_FALSE(vers_neuronale_valide<DureeEcologique, FacteurAnnuel>);
    CHECK_FALSE(std::is_constructible_v<FacteurK, FacteurAnnuel>);
    CHECK_FALSE(std::is_constructible_v<FacteurAnnuel, FacteurK>);
    CHECK_FALSE(std::is_convertible_v<FacteurAnnuel, FacteurK>);
    CHECK_FALSE(std::is_convertible_v<FacteurK, FacteurAnnuel>);
    CHECK(std::is_same_v<decltype(std::declval<const Calendrier&>().facteur_k()), FacteurK>);
    CHECK(std::is_same_v<decltype(std::declval<const Calendrier&>().facteur_annuel()),
                         FacteurAnnuel>);
  }

  SECTION("C16 facteur annuel et nombre : conversion explicite seulement") {
    CHECK(std::is_constructible_v<FacteurAnnuel, double>);
    CHECK_FALSE(std::is_convertible_v<double, FacteurAnnuel>);
    CHECK_FALSE(std::is_convertible_v<FacteurAnnuel, double>);
  }
}

// --- Hacheur ------------------------------------------------------------------------------------

namespace {

struct Structure {
  std::int32_t a{};
};

enum Enumeration : std::uint8_t { valeur_a = 0 };

}  // namespace

TEST_CASE("C16 T07 - types acceptes par le hacheur", "[core][hachage][C16]") {
  SECTION("C16 acceptés") {
    CHECK(ajouter_valide<bool>);
    CHECK(ajouter_valide<std::int8_t>);
    CHECK(ajouter_valide<std::int16_t>);
    CHECK(ajouter_valide<std::int32_t>);
    CHECK(ajouter_valide<std::int64_t>);
    CHECK(ajouter_valide<std::uint8_t>);
    CHECK(ajouter_valide<std::uint16_t>);
    CHECK(ajouter_valide<std::uint32_t>);
    CHECK(ajouter_valide<std::uint64_t>);
    CHECK(ajouter_valide<long>);
    CHECK(ajouter_valide<unsigned long>);
    CHECK(ajouter_valide<long long>);
    CHECK(ajouter_valide<unsigned long long>);
    CHECK(ajouter_valide<std::size_t>);
    CHECK(ajouter_valide<float>);
    CHECK(ajouter_valide<double>);
  }

  SECTION("C16 refusés : octets indéterminés, adresses, énumérations, conteneurs") {
    CHECK_FALSE(ajouter_valide<long double>);
    CHECK_FALSE(ajouter_valide<const int*>);
    CHECK_FALSE(ajouter_valide<const char*>);
    CHECK_FALSE(ajouter_valide<void*>);
    CHECK_FALSE(ajouter_valide<std::nullptr_t>);
    CHECK_FALSE(ajouter_valide<Saison>);
    CHECK_FALSE(ajouter_valide<Usage>);
    CHECK_FALSE(ajouter_valide<Enumeration>);
    CHECK_FALSE(ajouter_valide<Structure>);
    CHECK_FALSE(ajouter_valide<std::string>);
    CHECK_FALSE(ajouter_valide<std::vector<int>>);
  }

  SECTION("C16 refusés : types de core") {
    CHECK_FALSE(ajouter_valide<IdEntite>);
    CHECK_FALSE(ajouter_valide<Instant>);
    CHECK_FALSE(ajouter_valide<Pas>);
    CHECK_FALSE(ajouter_valide<NumeroPas>);
    CHECK_FALSE(ajouter_valide<Date>);
    CHECK_FALSE(ajouter_valide<Vec3<float>>);
    CHECK_FALSE(ajouter_valide<Energie>);
  }

  SECTION("C16 un hacheur se copie") {
    CHECK(std::is_default_constructible_v<HacheurEtat>);
    CHECK(std::is_copy_constructible_v<HacheurEtat>);
    CHECK(std::is_copy_assignable_v<HacheurEtat>);
  }
}

// --- noexcept -----------------------------------------------------------------------------------

TEST_CASE("C16 T07 - noexcept", "[core][temps][C16]") {
  // Expressions non évaluées : seules les déclarations comptent.
  SECTION("C16 n'échouent jamais") {
    CHECK(noexcept(numero_pas(std::declval<Instant>(), std::declval<Pas>())));
    CHECK(noexcept(vers_duree(std::declval<Pas>())));
    CHECK(noexcept(vers_duree(std::declval<Instant>())));
    CHECK(noexcept(std::declval<const Calendrier&>().date(std::declval<Instant>())));
    CHECK(noexcept(std::declval<HacheurEtat&>().ajouter(std::declval<std::int32_t>())));
    CHECK(noexcept(std::declval<HacheurEtat&>().ajouter(std::declval<double>())));
    CHECK(noexcept(std::declval<const HacheurEtat&>().valeur()));
    CHECK(std::is_same_v<decltype(std::declval<const HacheurEtat&>().valeur()), std::uint64_t>);
  }

  SECTION("C16 peuvent lever une exception") {
    CHECK_FALSE(noexcept(std::declval<Instant>() + std::declval<Pas>()));
    CHECK_FALSE(noexcept(debut_pas(std::declval<NumeroPas>(), std::declval<Pas>())));
    CHECK_FALSE(noexcept(vers_pas(std::declval<DureeNeuronale>())));
    CHECK_FALSE(
        noexcept(std::declval<const Calendrier&>().debut_jour(std::declval<std::int64_t>())));
    CHECK_FALSE(std::is_nothrow_constructible_v<Pas, std::int64_t>);
  }
}
