// SPDX-License-Identifier: MIT
// Temps de simulation (tranche T0.7, interface T) : valeurs acceptées et refusées (C1), avancer
// (C2), instants et numéros de pas (C3), microsecondes vers secondes (C4), secondes vers pas (C5).
//
// Les valeurs attendues viennent de la fiche de tranche, section 1, tables E, P et S.

#include <array>
#include <bit>
#include <cstdint>
#include <limits>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "outils_temps.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::Aleatoire;
using alife::core::debut_pas;
using alife::core::DureeNeuronale;
using alife::core::IdEntite;
using alife::core::Instant;
using alife::core::numero_pas;
using alife::core::NumeroPas;
using alife::core::Pas;
using alife::core::Usage;
using alife::core::vers_duree;
using alife::core::vers_pas;
using alife::core::tests::entier_max;
using alife::core::tests::entier_min;
using alife::core::tests::gen_entier;
using alife::core::tests::inconnu_du_compilateur;
using alife::core::tests::texte;

}  // namespace

// --- C1 : valeurs du temps ----------------------------------------------------------------------

// Passe dès la porte : constructeurs des squelettes (sans contrôle) et comparaisons définitives.
TEST_CASE("C1 T07 - valeurs acceptees et ordre", "[core][temps][C1]") {
  SECTION("C1 instants") {
    CHECK(Instant{}.microsecondes() == 0);
    CHECK(Instant{} == Instant{0});
    for (const std::int64_t n : {std::int64_t{0}, std::int64_t{1}, entier_max}) {
      CAPTURE(n);
      CHECK(Instant{n}.microsecondes() == n);
    }
  }

  SECTION("C1 pas") {
    for (const std::int64_t n : {std::int64_t{1}, std::int64_t{2}, entier_max}) {
      CAPTURE(n);
      CHECK(Pas{n}.microsecondes() == n);
    }
  }

  SECTION("C1 l'ordre est celui des nombres") {
    constexpr std::array<std::int64_t, 5> croissants{1, 2, 250, entier_max - 1, entier_max};
    for (const std::int64_t a : croissants) {
      for (const std::int64_t b : croissants) {
        CAPTURE(a, b);
        CHECK((Instant{a} == Instant{b}) == (a == b));
        CHECK((Instant{a} != Instant{b}) == (a != b));
        CHECK((Instant{a} < Instant{b}) == (a < b));
        CHECK((Instant{a} <= Instant{b}) == (a <= b));
        CHECK((Instant{a} > Instant{b}) == (a > b));
        CHECK((Instant{a} >= Instant{b}) == (a >= b));
        CHECK((Pas{a} == Pas{b}) == (a == b));
        CHECK((Pas{a} != Pas{b}) == (a != b));
        CHECK((Pas{a} < Pas{b}) == (a < b));
        CHECK((Pas{a} <= Pas{b}) == (a <= b));
        CHECK((Pas{a} > Pas{b}) == (a > b));
        CHECK((Pas{a} >= Pas{b}) == (a >= b));
      }
    }
    CHECK(Instant{} < Instant{1});
  }

  SECTION("C1 emploi dans une variable constexpr") {
    constexpr Instant debut;
    constexpr Instant dernier{entier_max};
    constexpr Pas periode{10'000};
    constexpr std::int64_t microsecondes = periode.microsecondes();
    CHECK(debut.microsecondes() == 0);
    CHECK(dernier.microsecondes() == entier_max);
    CHECK(microsecondes == 10'000);
  }
}

TEST_CASE("C1 T07 - valeurs refusees", "[core][temps][C1]") {
  SECTION("C1 un pas nul ou négatif") {
    for (const std::int64_t n : {std::int64_t{0}, std::int64_t{-1}, entier_min}) {
      CAPTURE(n);
      CHECK_THROWS_AS(Pas{inconnu_du_compilateur(n)}, std::invalid_argument);
    }
  }

  SECTION("C1 un instant négatif") {
    for (const std::int64_t n : {std::int64_t{-1}, entier_min}) {
      CAPTURE(n);
      CHECK_THROWS_AS(Instant{inconnu_du_compilateur(n)}, std::invalid_argument);
    }
  }
}

// --- C2 : avancer -------------------------------------------------------------------------------

TEST_CASE("C2 T07 - instant plus pas", "[core][temps][C2]") {
  SECTION("C2 sommes, jusqu'au dernier instant compris") {
    CHECK(Instant{5} + Pas{7} == Instant{12});
    CHECK(Instant{} + Pas{1} == Instant{1});
    CHECK(Instant{entier_max - 1} + Pas{1} == Instant{entier_max});
    CHECK(Instant{} + Pas{entier_max} == Instant{entier_max});
  }

  SECTION("C2 une microseconde de trop, ou beaucoup plus") {
    CHECK_THROWS_AS(Instant{entier_max} + Pas{1}, std::overflow_error);
    CHECK_THROWS_AS(Instant{entier_max - 1} + Pas{2}, std::overflow_error);
    CHECK_THROWS_AS(Instant{1} + Pas{entier_max}, std::overflow_error);
    CHECK_THROWS_AS(Instant{entier_max} + Pas{entier_max}, std::overflow_error);
  }
}

// --- C3 : instants et numéros de pas ------------------------------------------------------------

TEST_CASE("C3 T07 - numero de pas - table P", "[core][temps][C3]") {
  struct Ligne {
    std::int64_t instant;
    std::int64_t periode;
    std::uint64_t numero;
  };
  constexpr std::array<Ligne, 12> table{{
      {0, 250, 0U},
      {249, 250, 0U},
      {250, 250, 1U},
      {251, 250, 1U},
      {9'999, 10'000, 0U},
      {10'000, 10'000, 1U},
      {5'759'999'999, 250, 23'039'999U},
      {5'760'000'000, 250, 23'040'000U},
      {entier_max, 1, 9'223'372'036'854'775'807U},
      {entier_max, 250, 36'893'488'147'419'103U},
      {entier_max - 1, entier_max, 0U},
      {entier_max, entier_max, 1U},
  }};
  for (const Ligne& ligne : table) {
    CAPTURE(ligne.instant, ligne.periode);
    CHECK(numero_pas(Instant{ligne.instant}, Pas{ligne.periode}) == NumeroPas{ligne.numero});
  }
}

TEST_CASE("C3 T07 - debut d un pas - table P", "[core][temps][C3]") {
  struct Ligne {
    std::uint64_t numero;
    std::int64_t periode;
    std::int64_t instant;
  };

  SECTION("C3 débuts de pas, jusqu'au plus grand numéro accepté") {
    constexpr std::array<Ligne, 9> table{{
        {0U, 250, 0},
        {1U, 250, 250},
        {23'040'000U, 250, 5'760'000'000},
        {36'893'488'147'419'103U, 250, 9'223'372'036'854'775'750},
        {922'337'203'685'477U, 10'000, 9'223'372'036'854'770'000},
        {0U, entier_max, 0},
        {1U, entier_max, entier_max},
        {0U, 1, 0},
        {9'223'372'036'854'775'807U, 1, entier_max},
    }};
    for (const Ligne& ligne : table) {
      CAPTURE(ligne.numero, ligne.periode);
      CHECK(debut_pas(NumeroPas{ligne.numero}, Pas{ligne.periode}) == Instant{ligne.instant});
    }
  }

  SECTION("C3 numéros refusés : le suivant, 2^64 - 1, et un produit qui reviendrait à 0") {
    struct Refus {
      std::uint64_t numero;
      std::int64_t periode;
    };
    constexpr std::uint64_t numero_max = 0xFFFF'FFFF'FFFF'FFFFU;
    constexpr std::array<Refus, 9> refus{{
        {36'893'488'147'419'104U, 250},
        {922'337'203'685'478U, 10'000},
        {2U, entier_max},
        {0x8000'0000'0000'0000U, 1},
        {0x8000'0000'0000'0000U, 2},
        {numero_max, 1},
        {numero_max, 2},
        {numero_max, 250},
        {numero_max, entier_max},
    }};
    for (const Refus& cas : refus) {
      CAPTURE(cas.numero, cas.periode);
      CHECK_THROWS_AS(debut_pas(NumeroPas{cas.numero}, Pas{cas.periode}), std::overflow_error);
    }
  }
}

TEST_CASE("C3 T07 - numero au dela du maximum des flux", "[core][temps][C3]") {
  const Aleatoire aleatoire{1};
  constexpr Pas periode{250};
  // 2^48 - 1 et 2^48 pas de 250 µs.
  constexpr Instant dernier_accepte{70'368'744'177'663'750};
  constexpr Instant premier_refuse{70'368'744'177'664'000};

  const NumeroPas accepte = numero_pas(dernier_accepte, periode);
  CHECK(accepte == Aleatoire::pas_max);
  CHECK_NOTHROW(aleatoire.flux(IdEntite{1}, Usage::Essai, accepte));

  for (const Instant instant : {premier_refuse, Instant{entier_max}}) {
    CAPTURE(instant);
    const NumeroPas refuse = numero_pas(instant, periode);
    CHECK(refuse.valeur == static_cast<std::uint64_t>(instant.microsecondes()) / 250U);
    CHECK_THROWS_AS(aleatoire.flux(IdEntite{1}, Usage::Essai, refuse), std::out_of_range);
  }
}

TEST_CASE("C3 T07 - propriete - pas en cours", "[core][temps][C3]") {
  rc::prop("C3 le pas en cours commence au plus à l'instant, et dure jusqu'après lui", [] {
    const Instant instant{*gen_entier(0, entier_max).as("instant")};
    const Pas periode{*gen_entier(1, entier_max).as("période")};
    const Instant debut = debut_pas(numero_pas(instant, periode), periode);
    RC_ASSERT(debut <= instant);
    RC_ASSERT(instant.microsecondes() - debut.microsecondes() < periode.microsecondes());
  });
}

TEST_CASE("C3 T07 - propriete - debut puis numero de pas", "[core][temps][C3]") {
  rc::prop("C3 numero_pas(debut_pas(n, p), p) = n, et l'instant précédent est au pas n - 1", [] {
    const std::int64_t p = *gen_entier(1, entier_max).as("période");
    const std::int64_t n = *gen_entier(0, entier_max / p).as("numéro");
    const Pas periode{p};
    const NumeroPas numero{static_cast<std::uint64_t>(n)};
    const Instant debut = debut_pas(numero, periode);
    RC_ASSERT(debut.microsecondes() == n * p);
    RC_ASSERT(numero_pas(debut, periode) == numero);
    if (n > 0) {  // aucun instant ne précède le pas 0
      const Instant precedent{debut.microsecondes() - 1};
      RC_ASSERT(numero_pas(precedent, periode) == NumeroPas{numero.valeur - 1U});
    }
  });

  rc::prop("C3 le premier numéro dont le début n'est pas représentable est refusé", [] {
    const std::int64_t p = *gen_entier(1, entier_max).as("période");
    const NumeroPas numero{static_cast<std::uint64_t>(entier_max / p) + 1U};
    RC_ASSERT_THROWS_AS(static_cast<void>(debut_pas(numero, Pas{p})), std::overflow_error);
  });
}

// --- C4 : du temps aux secondes -----------------------------------------------------------------

TEST_CASE("C4 T07 - microsecondes vers secondes - table S", "[core][temps][C4]") {
  struct Ligne {
    std::int64_t microsecondes;
    double secondes;
  };
  constexpr std::array<Ligne, 8> table{{
      {1, 0x1.0c6f7a0b5ed8dp-20},
      {5, 0x1.4f8b588e368f1p-18},
      {250, 0x1.0624dd2f1a9fcp-12},
      {10'000, 0.01},
      {239'999'999, 0x1.dfffffde7210cp+7},
      {240'000'000, 240.0},
      {4'294'967'296'000'000, 4294967296.0},
      {entier_max, 0x1.0c6f7a0b5ed8dp+43},
  }};
  for (const Ligne& ligne : table) {
    const double du_pas = vers_duree(Pas{ligne.microsecondes}).valeur();
    const double de_l_instant = vers_duree(Instant{ligne.microsecondes}).valeur();
    INFO(ligne.microsecondes << " µs : pas " << texte(du_pas) << ", instant " << texte(de_l_instant)
                             << ", attendu " << texte(ligne.secondes));
    CHECK(du_pas == ligne.secondes);
    CHECK(de_l_instant == ligne.secondes);
  }
  CHECK(vers_duree(Instant{}).valeur() == 0.0);
}

TEST_CASE("C4 T07 - propriete - une seule division", "[core][temps][C4]") {
  rc::prop("C4 durée = (nombre converti en double) / 1 000 000, exactement", [] {
    const std::int64_t n = *gen_entier(1, entier_max).as("microsecondes");
    const double attendu = static_cast<double>(n) / 1'000'000.0;
    const double du_pas = vers_duree(Pas{n}).valeur();
    const double de_l_instant = vers_duree(Instant{n}).valeur();
    RC_LOG() << "attendu " << texte(attendu) << ", pas " << texte(du_pas) << ", instant "
             << texte(de_l_instant) << '\n';
    RC_ASSERT(du_pas == attendu);
    RC_ASSERT(de_l_instant == attendu);
  });
}

// --- C5 : des secondes au pas -------------------------------------------------------------------

TEST_CASE("C5 T07 - secondes vers pas - table S", "[core][temps][C5]") {
  struct Ligne {
    double secondes;
    std::int64_t microsecondes;
  };
  constexpr std::array<Ligne, 9> table{{
      {0.00025, 250},
      {0.0003, 300},
      {0.01, 10'000},
      {1.4e-6, 1},
      {1.5e-6, 2},
      {2.5e-6, 3},
      {5e-7, 1},
      {0x1.0c6f7a0b5ed8ep+32, 4'503'599'627'370'497},
      {0x1.0c6f7a0b5ed8cp+43, 9'223'372'036'854'773'760},
  }};
  for (const Ligne& ligne : table) {
    INFO("secondes : " << texte(ligne.secondes));
    CHECK(vers_pas(DureeNeuronale{ligne.secondes}) == Pas{ligne.microsecondes});
  }
}

TEST_CASE("C5 T07 - secondes refusees - table S", "[core][temps][C5]") {
  constexpr double infini_positif = std::numeric_limits<double>::infinity();
  constexpr auto nan_positif = std::bit_cast<double>(std::uint64_t{0x7FF8'0000'0000'0000U});
  constexpr auto nan_negatif = std::bit_cast<double>(std::uint64_t{0xFFF8'0000'0000'0000U});
  constexpr double double_max = (std::numeric_limits<double>::max)();

  SECTION("C5 durées sans valeur en microsecondes") {
    for (const double secondes : {0.0, -0.0, -1.0, 1e-9, 0x1.0c6f7a0b5ed8cp-21, nan_positif,
                                  nan_negatif, infini_positif, -infini_positif}) {
      CAPTURE(secondes);
      CHECK_THROWS_AS(vers_pas(DureeNeuronale{secondes}), std::invalid_argument);
    }
  }

  SECTION("C5 durées trop longues") {
    for (const double secondes : {0x1.0c6f7a0b5ed8dp+43, 1e13, 1e305, double_max}) {
      CAPTURE(secondes);
      CHECK_THROWS_AS(vers_pas(DureeNeuronale{secondes}), std::overflow_error);
    }
  }
}

TEST_CASE("C5 T07 - aller retour exact", "[core][temps][C5]") {
  constexpr std::int64_t limite = 4'294'967'296'000'000;  // 2^32 s
  for (const std::int64_t n : {std::int64_t{1}, std::int64_t{250}, std::int64_t{239'999'999},
                               std::int64_t{5'760'000'000}, limite - 1, limite}) {
    CAPTURE(n);
    CHECK(vers_pas(vers_duree(Pas{n})) == Pas{n});
  }
}

TEST_CASE("C5 T07 - propriete - aller retour exact", "[core][temps][C5]") {
  rc::prop("C5 vers_pas(vers_duree(p)) = p, jusqu'à 2^32 secondes", [] {
    const Pas pas{*gen_entier(1, 4'294'967'296'000'000).as("microsecondes")};
    RC_ASSERT(vers_pas(vers_duree(pas)) == pas);
  });
}
