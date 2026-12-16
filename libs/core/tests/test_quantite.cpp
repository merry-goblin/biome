// SPDX-License-Identifier: MIT
// Grandeurs typées (tranche T0.4, interface Q) : valeurs exactes (C10), temps neuronal et
// écologique et facteur K (C13), transparence et conversions de durées sur le domaine des
// grandeurs (C14), constantes de compilation (C15).

#include <cmath>
#include <limits>
#include <stdexcept>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/quantite.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::DureeEcologique;
using alife::core::DureeNeuronale;
using alife::core::Energie;
using alife::core::FacteurK;
using alife::core::Puissance;
using alife::core::Quantite;
using alife::core::vers_ecologique;
using alife::core::vers_neuronale;
using alife::core::tests::epsilon;
using alife::core::tests::gen_duree;
using alife::core::tests::gen_duree_non_nulle;
using alife::core::tests::gen_k;
using alife::core::tests::gen_valeur;
using alife::core::tests::gen_valeur_non_nulle;
using alife::core::tests::texte;
namespace unite = alife::core::unite;

/// Égalité exacte des valeurs, avec les deux nombres dans le journal de RapidCheck en cas
/// d'échec.
template <class T>
void exiger_egal(T obtenu, T attendu) {
  RC_LOG() << "obtenu " << texte(obtenu) << ", attendu " << texte(attendu) << '\n';
  RC_ASSERT(obtenu == attendu);
}

}  // namespace

// --- C10 : valeurs exactes ----------------------------------------------------------------------

// Passe dès la porte : constructeur, valeur() et comparaisons par défaut sont déjà écrits.
TEMPLATE_TEST_CASE("C10 grandeurs - valeur par defaut valeur et comparaisons",
                   "[core][quantite][C10]", float, double) {
  using T = TestType;
  using Q = Quantite<unite::Joule, T>;

  SECTION("C10 grandeur par défaut nulle") {
    const Q q;
    CHECK(q.valeur() == T{0});
    CHECK(Q{}.valeur() == T{0});
  }

  SECTION("C10 valeur() rend le nombre donné") {
    CHECK(Q{static_cast<T>(2.5)}.valeur() == static_cast<T>(2.5));
    CHECK(Q{-T{3}}.valeur() == -T{3});
    CHECK(Energie{2.5}.valeur() == 2.5);
  }

  SECTION("C10 comparaisons") {
    const Q un{T{1}};
    const Q deux{T{2}};
    const Q moins_un{-T{1}};
    CHECK(un == Q{T{1}});
    CHECK_FALSE(un == deux);
    CHECK(un != deux);
    CHECK_FALSE(un != Q{T{1}});
    CHECK(un < deux);
    CHECK_FALSE(deux < un);
    CHECK(moins_un < un);
    CHECK(un <= deux);
    CHECK(un <= Q{T{1}});
    CHECK_FALSE(deux <= un);
    CHECK(deux > un);
    CHECK_FALSE(un > deux);
    CHECK(deux >= un);
    CHECK(deux >= Q{T{2}});
    CHECK_FALSE(un >= deux);
  }
}

TEMPLATE_TEST_CASE("C10 grandeurs - operations sur des valeurs exactes", "[core][quantite][C10]",
                   float, double) {
  using T = TestType;
  using Q = Quantite<unite::Joule, T>;

  SECTION("C10 somme, différence, opposé") {
    CHECK(Q{static_cast<T>(1.5)} + Q{static_cast<T>(2.25)} == Q{static_cast<T>(3.75)});
    CHECK(Q{static_cast<T>(3.75)} - Q{static_cast<T>(1.5)} == Q{static_cast<T>(2.25)});
    CHECK(-Q{T{2}} == Q{-T{2}});
  }

  SECTION("C10 produit et division par un nombre, rapport de deux grandeurs") {
    CHECK(Q{static_cast<T>(1.5)} * T{2} == Q{T{3}});
    CHECK(T{2} * Q{static_cast<T>(1.5)} == Q{T{3}});
    CHECK(Q{T{3}} / T{2} == Q{static_cast<T>(1.5)});
    CHECK(Q{T{6}} / Q{T{3}} == T{2});
    CHECK(Energie{6} / Energie{3} == 2.0);
  }

  SECTION("C10 opérations composées") {
    Q q{static_cast<T>(1.5)};
    const Q& r1 = (q += Q{static_cast<T>(2.25)});
    CHECK(&r1 == &q);
    CHECK(q == Q{static_cast<T>(3.75)});
    const Q& r2 = (q -= Q{static_cast<T>(0.75)});
    CHECK(&r2 == &q);
    CHECK(q == Q{T{3}});
    const Q& r3 = (q *= T{2});
    CHECK(&r3 == &q);
    CHECK(q == Q{T{6}});
    const Q& r4 = (q /= T{4});
    CHECK(&r4 == &q);
    CHECK(q == Q{static_cast<T>(1.5)});
  }
}

TEST_CASE("C10 grandeurs - operations entre unites", "[core][quantite][C10]") {
  CHECK(Energie{6} / DureeEcologique{2} == Puissance{3});
  CHECK(Puissance{3} * DureeEcologique{2} == Energie{6});
  CHECK(DureeEcologique{2} * Puissance{3} == Energie{6});
  CHECK(Energie{6} / Puissance{3} == DureeEcologique{2});
}

// --- C13 : temps neuronal et écologique, facteur K ----------------------------------------------

// Passe dès la porte : le constructeur des squelettes conserve la valeur sans la vérifier.
TEST_CASE("C13 FacteurK - valeurs acceptees", "[core][quantite][C13]") {
  CHECK(FacteurK{360}.valeur() == 360.0);

  const double plus_petit = std::numeric_limits<double>::denorm_min();
  const double plus_grand = std::numeric_limits<double>::max();
  CHECK_NOTHROW(FacteurK{plus_petit});
  CHECK_NOTHROW(FacteurK{plus_grand});
  CHECK(FacteurK{plus_petit}.valeur() == plus_petit);
  CHECK(FacteurK{plus_grand}.valeur() == plus_grand);
}

TEST_CASE("C13 FacteurK - valeurs refusees", "[core][quantite][C13]") {
  const double infini = std::numeric_limits<double>::infinity();
  const double valeurs[] = {0.0,
                            -0.0,
                            -1.0,
                            infini,
                            -infini,
                            std::numeric_limits<double>::quiet_NaN(),
                            -std::numeric_limits<double>::denorm_min()};
  for (const double valeur : valeurs) {
    INFO("K = " << texte(valeur));
    CHECK_THROWS_AS(FacteurK{valeur}, std::invalid_argument);
  }
}

TEST_CASE("C13 temps neuronal et ecologique - conversions exactes avec K = 360",
          "[core][quantite][C13]") {
  const FacteurK k{360};
  CHECK(vers_ecologique(DureeNeuronale{240}, k) == DureeEcologique{86400});
  CHECK(vers_ecologique(DureeNeuronale{1}, k) == DureeEcologique{360});
  CHECK(vers_neuronale(DureeEcologique{86400}, k) == DureeNeuronale{240});
}

// --- C14 : transparence, conversions de durées --------------------------------------------------

TEMPLATE_TEST_CASE("C14 grandeurs - transparence des operations de meme unite",
                   "[core][quantite][C14]", float, double) {
  using T = TestType;
  using Q = Quantite<unite::Metre, T>;

  rc::prop("C14 a + b", [] {
    const T a = *gen_valeur<T>();
    const T b = *gen_valeur<T>();
    exiger_egal((Q{a} + Q{b}).valeur(), a + b);
  });
  rc::prop("C14 a - b", [] {
    const T a = *gen_valeur<T>();
    const T b = *gen_valeur<T>();
    exiger_egal((Q{a} - Q{b}).valeur(), a - b);
  });
  rc::prop("C14 -q", [] {
    const T a = *gen_valeur<T>();
    exiger_egal((-Q{a}).valeur(), -a);
  });
  rc::prop("C14 q * k et k * q", [] {
    const T a = *gen_valeur<T>();
    const T k = *gen_valeur<T>();
    exiger_egal((Q{a} * k).valeur(), a * k);
    exiger_egal((k * Q{a}).valeur(), k * a);
  });
  rc::prop("C14 q / k", [] {
    const T a = *gen_valeur<T>();
    const T k = *gen_valeur_non_nulle<T>();
    exiger_egal((Q{a} / k).valeur(), a / k);
  });
  rc::prop("C14 rapport a / b", [] {
    const T a = *gen_valeur<T>();
    const T b = *gen_valeur_non_nulle<T>();
    exiger_egal(Q{a} / Q{b}, a / b);
  });
  rc::prop("C14 opérations composées", [] {
    const T a = *gen_valeur<T>();
    const T b = *gen_valeur<T>();
    const T k = *gen_valeur_non_nulle<T>();
    Q q{a};
    q += Q{b};
    exiger_egal(q.valeur(), a + b);
    q = Q{a};
    q -= Q{b};
    exiger_egal(q.valeur(), a - b);
    q = Q{a};
    q *= k;
    exiger_egal(q.valeur(), a * k);
    q = Q{a};
    q /= k;
    exiger_egal(q.valeur(), a / k);
  });
}

TEST_CASE("C14 grandeurs - transparence entre unites et des conversions de durees",
          "[core][quantite][C14]") {
  rc::prop("C14 énergie / durée écologique", [] {
    const double e = *gen_valeur<double>();
    const double t = *gen_duree_non_nulle<double>();
    exiger_egal((Energie{e} / DureeEcologique{t}).valeur(), e / t);
  });
  rc::prop("C14 puissance × durée écologique, dans les deux ordres", [] {
    const double p = *gen_valeur<double>();
    const double t = *gen_duree<double>();
    exiger_egal((Puissance{p} * DureeEcologique{t}).valeur(), p * t);
    exiger_egal((DureeEcologique{t} * Puissance{p}).valeur(), t * p);
  });
  rc::prop("C14 énergie / puissance", [] {
    const double e = *gen_valeur<double>();
    const double p = *gen_valeur_non_nulle<double>();
    exiger_egal((Energie{e} / Puissance{p}).valeur(), e / p);
  });
  rc::prop("C14 vers_ecologique : d × K", [] {
    const double d = *gen_duree<double>();
    const double k = *gen_k();
    exiger_egal(vers_ecologique(DureeNeuronale{d}, FacteurK{k}).valeur(), d * k);
  });
  rc::prop("C14 vers_neuronale : d ÷ K", [] {
    const double d = *gen_duree<double>();
    const double k = *gen_k();
    exiger_egal(vers_neuronale(DureeEcologique{d}, FacteurK{k}).valeur(), d / k);
  });
}

TEST_CASE("C14 conversions de durees - croissance et aller-retour", "[core][quantite][C14]") {
  rc::prop("C14 vers_ecologique est croissante", [] {
    const double d1 = *gen_duree<double>();
    const double d2 = *gen_duree<double>();
    const FacteurK k{*gen_k()};
    const double petite = d1 < d2 ? d1 : d2;
    const double grande = d1 < d2 ? d2 : d1;
    RC_ASSERT(vers_ecologique(DureeNeuronale{petite}, k) <=
              vers_ecologique(DureeNeuronale{grande}, k));
  });
  rc::prop("C14 vers_neuronale est croissante", [] {
    const double d1 = *gen_duree<double>();
    const double d2 = *gen_duree<double>();
    const FacteurK k{*gen_k()};
    const double petite = d1 < d2 ? d1 : d2;
    const double grande = d1 < d2 ? d2 : d1;
    RC_ASSERT(vers_neuronale(DureeEcologique{petite}, k) <=
              vers_neuronale(DureeEcologique{grande}, k));
  });
  rc::prop("C14 aller-retour par K, à 2ε × d près", [] {
    const double d = *gen_duree<double>();
    const FacteurK k{*gen_k()};
    const double retour = vers_neuronale(vers_ecologique(DureeNeuronale{d}, k), k).valeur();
    RC_LOG() << "d = " << texte(d) << ", retour = " << texte(retour) << '\n';
    RC_ASSERT(std::abs(retour - d) <= 2.0 * epsilon<double> * d);
  });
}

// --- C15 : constantes de compilation (grandeurs) ------------------------------------------------

TEMPLATE_TEST_CASE("C15 grandeurs - constantes de compilation", "[core][quantite][C15]", float,
                   double) {
  using T = TestType;
  using Q = Quantite<unite::Joule, T>;

  constexpr Q a{static_cast<T>(1.5)};
  constexpr Q b{static_cast<T>(2.25)};
  constexpr T valeur = a.valeur();
  constexpr Q nulle{};
  constexpr Q somme = a + b;
  constexpr Q difference = b - a;
  constexpr Q oppose = -a;
  constexpr Q produit_droite = a * T{2};
  constexpr Q produit_gauche = T{2} * a;
  constexpr Q quotient = b / T{3};
  constexpr T rapport = Q{T{6}} / Q{T{3}};
  constexpr Q ajout = [] {
    Q q{static_cast<T>(1.5)};
    q += Q{static_cast<T>(2.25)};
    return q;
  }();
  constexpr Q retrait = [] {
    Q q{static_cast<T>(3.75)};
    q -= Q{static_cast<T>(0.75)};
    return q;
  }();
  constexpr Q multiplication = [] {
    Q q{T{3}};
    q *= T{2};
    return q;
  }();
  constexpr Q division = [] {
    Q q{T{6}};
    q /= T{4};
    return q;
  }();

  CHECK(valeur == static_cast<T>(1.5));
  CHECK(nulle.valeur() == T{0});
  CHECK(somme == Q{static_cast<T>(3.75)});
  CHECK(difference == Q{static_cast<T>(0.75)});
  CHECK(oppose == Q{-static_cast<T>(1.5)});
  CHECK(produit_droite == Q{T{3}});
  CHECK(produit_gauche == Q{T{3}});
  CHECK(quotient == Q{static_cast<T>(0.75)});
  CHECK(rapport == T{2});
  CHECK(ajout == Q{static_cast<T>(3.75)});
  CHECK(retrait == Q{T{3}});
  CHECK(multiplication == Q{T{6}});
  CHECK(division == Q{static_cast<T>(1.5)});
}

TEST_CASE("C15 grandeurs entre unites et conversions de durees - constantes de compilation",
          "[core][quantite][C15]") {
  constexpr Puissance puissance = Energie{6} / DureeEcologique{2};
  constexpr Energie energie_pt = Puissance{3} * DureeEcologique{2};
  constexpr Energie energie_tp = DureeEcologique{2} * Puissance{3};
  constexpr DureeEcologique duree = Energie{6} / Puissance{3};
  constexpr FacteurK k{360};
  constexpr DureeEcologique ecologique = vers_ecologique(DureeNeuronale{240}, k);
  constexpr DureeNeuronale neuronale = vers_neuronale(DureeEcologique{86400}, k);

  CHECK(puissance == Puissance{3});
  CHECK(energie_pt == Energie{6});
  CHECK(energie_tp == Energie{6});
  CHECK(duree == DureeEcologique{2});
  CHECK(ecologique == DureeEcologique{86400});
  CHECK(neuronale == DureeNeuronale{240});
}

// Passe dès la porte : le constructeur des squelettes conserve la valeur.
TEST_CASE("C15 FacteurK - constante de compilation", "[core][quantite][C15]") {
  constexpr FacteurK k{360};
  constexpr double valeur = k.valeur();
  CHECK(valeur == 360.0);
}
