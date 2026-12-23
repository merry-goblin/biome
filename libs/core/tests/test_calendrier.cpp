// SPDX-License-Identifier: MIT
// Calendrier (tranche T0.7, interface C) : temps écologique (C6), réglages (C7), dates (C8 et C9),
// début d'un jour (C10), facteurs de compression (C11).
//
// Les valeurs attendues viennent de la fiche de tranche, section 1, tables E, J et F.

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/calendrier.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "outils_temps.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::Calendrier;
using alife::core::Date;
using alife::core::DureeEcologique;
using alife::core::FacteurAnnuel;
using alife::core::FacteurK;
using alife::core::Instant;
using alife::core::Pas;
using alife::core::Saison;
using alife::core::vers_duree;
using alife::core::vers_ecologique;
using alife::core::vers_neuronale;
using alife::core::vers_pas;
using alife::core::tests::calendrier_de;
using alife::core::tests::entier_max;
using alife::core::tests::entier_min;
using alife::core::tests::gen_entier;
using alife::core::tests::inconnu_du_compilateur;
using alife::core::tests::jour_max;
using alife::core::tests::Reglages;
using alife::core::tests::texte;
using alife::core::tests::tirer_reglages;

}  // namespace

// --- C6 : temps écologique ----------------------------------------------------------------------

TEST_CASE("C6 T07 - temps ecologique du calendrier par defaut", "[core][calendrier][C6]") {
  const Calendrier calendrier;
  const FacteurK k = calendrier.facteur_k();
  const double jour = vers_ecologique(vers_duree(calendrier.duree_jour()), k).valeur();
  INFO("un jour fait " << texte(jour) << " s écologiques");
  CHECK(jour == 86'400.0);
  CHECK(vers_pas(vers_neuronale(DureeEcologique{3'600.0}, k)) == Pas{10'000'000});
}

TEST_CASE("C6 T07 - propriete - un jour fait 86400 s ecologiques", "[core][calendrier][C6]") {
  rc::prop("C6 un jour dure 86 400 s écologiques, à 1e-15 près en relatif", [] {
    const Calendrier calendrier = calendrier_de(tirer_reglages());
    const double duree =
        vers_ecologique(vers_duree(calendrier.duree_jour()), calendrier.facteur_k()).valeur();
    RC_LOG() << "durée " << texte(duree) << '\n';
    RC_ASSERT(std::abs(duree - 86'400.0) <= 1e-15 * 86'400.0);
  });

  rc::prop("C6 86 400 s écologiques redonnent exactement la durée du jour", [] {
    const Reglages reglages = tirer_reglages();
    const Calendrier calendrier = calendrier_de(reglages);
    const Pas jour = vers_pas(vers_neuronale(DureeEcologique{86'400.0}, calendrier.facteur_k()));
    RC_ASSERT(jour == Pas{reglages.jour});
  });
}

// --- C7 : réglages ------------------------------------------------------------------------------

// Passe dès la porte : calendrier par défaut et accesseurs définitifs, constructeur sans contrôle.
TEST_CASE("C7 T07 - calendrier par defaut et reglages acceptes", "[core][calendrier][C7]") {
  SECTION("C7 par défaut : 4 minutes et 24 jours") {
    const Calendrier calendrier;
    CHECK(calendrier.duree_jour() == Pas{240'000'000});
    CHECK(calendrier.jours_par_an() == 24);
  }

  SECTION("C7 les accesseurs rendent les réglages donnés") {
    constexpr std::int64_t grande_annee = std::int64_t{1} << 62U;  // aucune limite dans le contrat
    for (const std::int64_t jour : {std::int64_t{1}, std::int64_t{180'000'000}, jour_max}) {
      for (const std::int64_t jours :
           {std::int64_t{4}, std::int64_t{364}, std::int64_t{368}, grande_annee}) {
        CAPTURE(jour, jours);
        const Calendrier calendrier{Pas{jour}, jours};
        CHECK(calendrier.duree_jour() == Pas{jour});
        CHECK(calendrier.jours_par_an() == jours);
      }
    }
  }
}

TEST_CASE("C7 T07 - reglages refuses", "[core][calendrier][C7]") {
  SECTION("C7 un jour de plus de 86 400 secondes") {
    for (const std::int64_t jour : {jour_max + 1, entier_max}) {
      CAPTURE(jour);
      CHECK_THROWS_AS((Calendrier{Pas{jour}, 24}), std::invalid_argument);
    }
  }

  SECTION("C7 un nombre de jours nul, négatif ou non multiple de 4") {
    constexpr std::array<std::int64_t, 10> refuses{-4, 0, 1,   2,          3,
                                                   5,  6, 365, entier_min, entier_max};
    for (const std::int64_t jours : refuses) {
      CAPTURE(jours);
      CHECK_THROWS_AS((Calendrier{Pas{240'000'000}, jours}), std::invalid_argument);
    }
  }
}

// --- C8 : bornes des jours, des saisons et des années -------------------------------------------

namespace {

/// Une ligne de la table J.
struct LigneDate {
  std::int64_t instant{};
  std::int64_t jour{};
  std::int64_t annee{};
  std::int64_t jour_de_l_annee{};
  Saison saison{};
  double fraction{};
};

void verifier_date(const Calendrier& calendrier, const LigneDate& ligne) {
  CAPTURE(ligne.instant, calendrier.duree_jour(), calendrier.jours_par_an());
  const Date obtenue = calendrier.date(Instant{ligne.instant});
  INFO("fraction " << texte(obtenue.fraction_du_jour) << ", attendue " << texte(ligne.fraction));
  CHECK(obtenue.jour == ligne.jour);
  CHECK(obtenue.annee == ligne.annee);
  CHECK(obtenue.jour_de_l_annee == ligne.jour_de_l_annee);
  CHECK(obtenue.saison == ligne.saison);
  CHECK(obtenue.fraction_du_jour == ligne.fraction);
}

}  // namespace

// Passe dès la porte : valeurs de l'en-tête.
TEST_CASE("C8 T07 - valeurs des saisons", "[core][calendrier][C8]") {
  CHECK(static_cast<int>(Saison::Printemps) == 0);
  CHECK(static_cast<int>(Saison::Ete) == 1);
  CHECK(static_cast<int>(Saison::Automne) == 2);
  CHECK(static_cast<int>(Saison::Hiver) == 3);
  CHECK(std::is_same_v<std::underlying_type_t<Saison>, std::uint8_t>);
}

TEST_CASE("C8 T07 - table des dates - calendrier par defaut", "[core][calendrier][C8]") {
  constexpr Saison printemps = Saison::Printemps;
  constexpr Saison ete = Saison::Ete;
  constexpr Saison automne = Saison::Automne;
  constexpr Saison hiver = Saison::Hiver;
  constexpr double derniere = 0x1.ffffffdc35673p-1;  // 239 999 999 / 240 000 000
  constexpr std::array<LigneDate, 17> table{{
      {0, 0, 0, 0, printemps, 0.0},
      {60'000'000, 0, 0, 0, printemps, 0.25},
      {120'000'000, 0, 0, 0, printemps, 0.5},
      {180'000'000, 0, 0, 0, printemps, 0.75},
      {239'999'999, 0, 0, 0, printemps, derniere},
      {240'000'000, 1, 0, 1, printemps, 0.0},
      {1'439'999'999, 5, 0, 5, printemps, derniere},
      {1'440'000'000, 6, 0, 6, ete, 0.0},
      {2'879'999'999, 11, 0, 11, ete, derniere},
      {2'880'000'000, 12, 0, 12, automne, 0.0},
      {4'319'999'999, 17, 0, 17, automne, derniere},
      {4'320'000'000, 18, 0, 18, hiver, 0.0},
      {5'759'999'999, 23, 0, 23, hiver, derniere},
      {5'760'000'000, 24, 1, 0, printemps, 0.0},
      {575'999'999'999, 2'399, 99, 23, hiver, derniere},
      {576'000'000'000, 2'400, 100, 0, printemps, 0.0},
      {entier_max, 38'430'716'820, 1'601'279'867, 12, automne, 0x1.d36b93853bccfp-3},
  }};
  const Calendrier calendrier;
  for (const LigneDate& ligne : table) {
    verifier_date(calendrier, ligne);
  }
}

TEST_CASE("C8 T07 - table des dates - autres calendriers", "[core][calendrier][C8]") {
  SECTION("C8 jour de 3 minutes, année de 364 jours") {
    constexpr double derniere = 0x1.ffffffd047344p-1;  // 179 999 999 / 180 000 000
    const Calendrier calendrier{Pas{180'000'000}, 364};
    verifier_date(calendrier, {16'379'999'999, 90, 0, 90, Saison::Printemps, derniere});
    verifier_date(calendrier, {16'380'000'000, 91, 0, 91, Saison::Ete, 0.0});
    verifier_date(calendrier, {65'519'999'999, 363, 0, 363, Saison::Hiver, derniere});
    verifier_date(calendrier, {65'520'000'000, 364, 1, 0, Saison::Printemps, 0.0});
  }

  SECTION("C8 jour de 7 secondes, année de 8 jours") {
    const Calendrier calendrier{Pas{7'000'000}, 8};
    verifier_date(calendrier, {1'234'567'890, 176, 22, 0, Saison::Printemps, 0x1.77a5478a20fa9p-2});
  }

  SECTION("C8 jour réel, année de 4 jours") {
    const Calendrier calendrier{Pas{86'400'000'000}, 4};
    verifier_date(calendrier, {345'599'999'999, 3, 0, 3, Saison::Hiver, 0x1.ffffffffe68c6p-1});
    verifier_date(calendrier, {345'600'000'000, 4, 1, 0, Saison::Printemps, 0.0});
  }

  SECTION("C8 jour d'une microseconde, année de 4 jours") {
    const Calendrier calendrier{Pas{1}, 4};
    verifier_date(calendrier,
                  {entier_max, entier_max, 2'305'843'009'213'693'951, 3, Saison::Hiver, 0.0});
  }
}

// --- C9 : dates quelconques ---------------------------------------------------------------------

namespace {

/// Instant quelconque ; une fois sur trois, le premier instant de son jour ; une fois sur trois,
/// le dernier (s'il est représentable).
Instant tirer_instant(const Reglages& reglages) {
  const std::int64_t quelconque = *gen_entier(0, entier_max).as("instant tiré");
  const std::int64_t minuit = quelconque - quelconque % reglages.jour;
  const int endroit = *rc::gen::resize(100, rc::gen::inRange(0, 3)).as("endroit du jour");
  if (endroit == 0) {
    return Instant{minuit};
  }
  if (endroit == 1 && minuit <= entier_max - (reglages.jour - 1)) {
    return Instant{minuit + (reglages.jour - 1)};
  }
  return Instant{quelconque};
}

}  // namespace

TEST_CASE("C9 T07 - propriete - dates quelconques", "[core][calendrier][C9]") {
  // Les produits ne sont calculés qu'après avoir vérifié qu'ils ne débordent pas.
  rc::prop("C9 jour, année, jour de l'année et saison sont cohérents avec l'instant", [] {
    const Reglages reglages = tirer_reglages();
    const Instant instant = tirer_instant(reglages);
    const Date date = calendrier_de(reglages).date(instant);
    const std::int64_t t = instant.microsecondes();
    RC_LOG() << "instant " << t << ", jour " << date.jour << ", année " << date.annee
             << ", jour de l'année " << date.jour_de_l_annee << '\n';

    RC_ASSERT(date.jour >= 0);
    RC_ASSERT(date.jour <= entier_max / reglages.jour);
    RC_ASSERT(date.jour * reglages.jour <= t);
    RC_ASSERT(t - date.jour * reglages.jour < reglages.jour);

    RC_ASSERT(date.jour_de_l_annee >= 0);
    RC_ASSERT(date.jour_de_l_annee < reglages.annee);
    RC_ASSERT(date.annee >= 0);
    RC_ASSERT(date.annee <= date.jour / reglages.annee);
    RC_ASSERT(date.jour_de_l_annee == date.jour - date.annee * reglages.annee);

    RC_ASSERT(static_cast<std::int64_t>(date.saison) == 4 * date.jour_de_l_annee / reglages.annee);
  });

  rc::prop("C9 fraction du jour = reste / jour, exactement, dans [0, 1)", [] {
    const Reglages reglages = tirer_reglages();
    const Instant instant = tirer_instant(reglages);
    const double fraction = calendrier_de(reglages).date(instant).fraction_du_jour;
    const double attendue = static_cast<double>(instant.microsecondes() % reglages.jour) /
                            static_cast<double>(reglages.jour);
    RC_LOG() << "fraction " << texte(fraction) << ", attendue " << texte(attendue) << '\n';
    RC_ASSERT(fraction == attendue);
    RC_ASSERT(fraction >= 0.0);
    RC_ASSERT(fraction < 1.0);
  });
}

TEST_CASE("C9 T07 - annee gigantesque sans debordement", "[core][calendrier][C9]") {
  // Année de 2^62 jours d'une microseconde : 4 × jour de l'année dépasserait 2^63.
  constexpr std::int64_t annee = std::int64_t{1} << 62U;
  const Calendrier calendrier{Pas{1}, annee};
  verifier_date(calendrier, {annee - 1, annee - 1, 0, annee - 1, Saison::Hiver, 0.0});
  verifier_date(calendrier, {annee, annee, 1, 0, Saison::Printemps, 0.0});
  verifier_date(calendrier, {entier_max, entier_max, 1, annee - 1, Saison::Hiver, 0.0});
}

// --- C10 : début d'un jour ----------------------------------------------------------------------

TEST_CASE("C10 T07 - debut d un jour - calendrier par defaut", "[core][calendrier][C10]") {
  const Calendrier calendrier;

  SECTION("C10 jours acceptés, jusqu'au dernier") {
    struct Ligne {
      std::int64_t jour;
      std::int64_t instant;
    };
    constexpr std::array<Ligne, 5> table{{
        {0, 0},
        {6, 1'440'000'000},
        {24, 5'760'000'000},
        {120, 28'800'000'000},
        {38'430'716'820, 9'223'372'036'800'000'000},
    }};
    for (const Ligne& ligne : table) {
      CAPTURE(ligne.jour);
      CHECK(calendrier.debut_jour(ligne.jour) == Instant{ligne.instant});
    }
  }

  SECTION("C10 jours trop lointains") {
    for (const std::int64_t numero : {std::int64_t{38'430'716'821}, entier_max}) {
      CAPTURE(numero);
      CHECK_THROWS_AS(calendrier.debut_jour(numero), std::overflow_error);
    }
  }

  SECTION("C10 jours négatifs") {
    for (const std::int64_t numero : {std::int64_t{-1}, entier_min}) {
      CAPTURE(numero);
      CHECK_THROWS_AS(calendrier.debut_jour(numero), std::invalid_argument);
    }
  }
}

TEST_CASE("C10 T07 - propriete - debut d un jour", "[core][calendrier][C10]") {
  rc::prop("C10 le jour j commence à minuit ; l'instant précédent est la fin du jour j - 1", [] {
    const Reglages reglages = tirer_reglages();
    const Calendrier calendrier = calendrier_de(reglages);
    const std::int64_t j = *gen_entier(0, entier_max / reglages.jour).as("jour");
    const Instant minuit = calendrier.debut_jour(j);
    RC_ASSERT(minuit.microsecondes() == j * reglages.jour);
    const Date premiere = calendrier.date(minuit);
    RC_ASSERT(premiere.jour == j);
    RC_ASSERT(premiere.fraction_du_jour == 0.0);
    if (j > 0) {  // aucun instant ne précède le jour 0
      const Date derniere = calendrier.date(Instant{minuit.microsecondes() - 1});
      RC_ASSERT(derniere.jour == j - 1);
      RC_ASSERT(derniere.fraction_du_jour ==
                static_cast<double>(reglages.jour - 1) / static_cast<double>(reglages.jour));
    }
  });

  rc::prop("C10 le premier jour dont le début n'est pas représentable est refusé", [] {
    Reglages reglages = tirer_reglages();
    if (reglages.jour == 1) {  // tous les jours d'une microseconde sont représentables
      reglages.jour = 2;
    }
    const Calendrier calendrier = calendrier_de(reglages);
    RC_ASSERT_THROWS_AS(static_cast<void>(calendrier.debut_jour(entier_max / reglages.jour + 1)),
                        std::overflow_error);
  });
}

// --- C11 : les deux facteurs --------------------------------------------------------------------

TEST_CASE("C11 T07 - table des facteurs", "[core][calendrier][C11]") {
  SECTION("C11 facteur K") {
    struct Ligne {
      std::int64_t jour;
      double k;
    };
    constexpr std::array<Ligne, 5> table{{
        {240'000'000, 360.0},
        {180'000'000, 480.0},
        {86'400'000'000, 1.0},
        {7'000'000, 0x1.81b6db6db6db7p+13},
        {123'456'789, 0x1.5deb855424aa1p+9},
    }};
    for (const Ligne& ligne : table) {
      const double k = Calendrier{Pas{ligne.jour}, 24}.facteur_k().valeur();
      INFO("jour " << ligne.jour << ", K " << texte(k) << ", attendu " << texte(ligne.k));
      CHECK(k == ligne.k);
    }
    CHECK(Calendrier{}.facteur_k().valeur() == 360.0);
  }

  SECTION("C11 facteur annuel") {
    struct Ligne {
      std::int64_t jours;
      double facteur;
    };
    constexpr std::array<Ligne, 5> table{{
        {24, 0x1.e6aaaaaaaaaabp+3},
        {4, 91.25},
        {12, 0x1.e6aaaaaaaaaabp+4},
        {100, 0x1.d333333333333p+1},
        {364, 0x1.00b40b40b40b4p+0},
    }};
    for (const Ligne& ligne : table) {
      const double facteur = Calendrier{Pas{240'000'000}, ligne.jours}.facteur_annuel().valeur();
      INFO("année de " << ligne.jours << " jours, facteur " << texte(facteur) << ", attendu "
                       << texte(ligne.facteur));
      CHECK(facteur == ligne.facteur);
    }
    CHECK(Calendrier{}.facteur_annuel().valeur() == 0x1.e6aaaaaaaaaabp+3);
  }
}

TEST_CASE("C11 T07 - propriete - une seule division", "[core][calendrier][C11]") {
  rc::prop("C11 K = 86 400 000 000 / jour, exactement", [] {
    const Reglages reglages = tirer_reglages();
    const double k = calendrier_de(reglages).facteur_k().valeur();
    RC_LOG() << "K " << texte(k) << '\n';
    RC_ASSERT(k == 86'400'000'000.0 / static_cast<double>(reglages.jour));
  });

  rc::prop("C11 facteur annuel = 365 / jours par an, exactement", [] {
    const Reglages reglages = tirer_reglages();
    const double facteur = calendrier_de(reglages).facteur_annuel().valeur();
    RC_LOG() << "facteur " << texte(facteur) << '\n';
    RC_ASSERT(facteur == 365.0 / static_cast<double>(reglages.annee));
  });
}

// Passe dès la porte : constructeur du squelette (sans contrôle), accesseur définitif.
TEST_CASE("C11 T07 - facteur annuel - valeurs acceptees", "[core][calendrier][C11]") {
  for (const double nombre : {1.0, 365.0 / 24.0, std::numeric_limits<double>::denorm_min(),
                              (std::numeric_limits<double>::max)()}) {
    CAPTURE(nombre);
    CHECK(FacteurAnnuel{nombre}.valeur() == nombre);
  }
  constexpr FacteurAnnuel constante{1.0};
  CHECK(constante.valeur() == 1.0);
}

TEST_CASE("C11 T07 - facteur annuel - valeurs refusees", "[core][calendrier][C11]") {
  constexpr double infini_positif = std::numeric_limits<double>::infinity();
  constexpr auto nan_positif = std::bit_cast<double>(std::uint64_t{0x7FF8'0000'0000'0000U});
  constexpr auto nan_negatif = std::bit_cast<double>(std::uint64_t{0xFFF8'0000'0000'0000U});
  for (const double nombre :
       {0.0, -0.0, -1.0, infini_positif, -infini_positif, nan_positif, nan_negatif}) {
    CAPTURE(nombre);
    CHECK_THROWS_AS(FacteurAnnuel{inconnu_du_compilateur(nombre)}, std::invalid_argument);
  }
}
