// SPDX-License-Identifier: MIT
// Reports de la tranche T0.7 (tranche T0.9) : hash de longues suites (C18) ; hash d'un NaN en
// simple précision, durée juste sous une demi-microseconde, année gigantesque au dernier instant
// (C19). Valeurs attendues : critères C18 et C19 de la fiche T0.9, section 1.
//
// Tous ces tests passent dès la porte : le code éprouvé est celui de T0.7.

#include <bit>
#include <cstdint>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/calendrier.hpp"
#include "alife/core/hachage.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "outils_temps.hpp"

namespace {

using alife::core::Calendrier;
using alife::core::Date;
using alife::core::DureeNeuronale;
using alife::core::HacheurEtat;
using alife::core::Instant;
using alife::core::Pas;
using alife::core::Saison;
using alife::core::vers_pas;
using alife::core::tests::entier_max;
using alife::core::tests::inconnu_du_compilateur;

}  // namespace

// --- C18 : hash de plus de cinquante valeurs ----------------------------------------------------

TEST_CASE("C18 T09 - hash de longues suites", "[core][hachage][C18]") {
  HacheurEtat zeros;
  for (int rang = 0; rang < 1000; ++rang) {
    zeros.ajouter(0);
  }
  CHECK(zeros.valeur() == 0xAD16'AEEC'D1F9'9A3FU);

  HacheurEtat entiers;
  for (int nombre = 0; nombre < 100'000; ++nombre) {
    entiers.ajouter(nombre);
  }
  CHECK(entiers.valeur() == 0x7907'E351'9F69'59F6U);
}

// --- C19 : trois petits trous -------------------------------------------------------------------

TEST_CASE("C19 T09 - hash d un NaN en simple precision", "[core][hachage][C19]") {
  HacheurEtat hacheur;
  hacheur.ajouter(std::bit_cast<float>(std::uint32_t{0x7FC0'0000U}));
  CHECK(hacheur.valeur() == 0x736B'FDD1'84DE'E596U);
}

TEST_CASE("C19 T09 - secondes vers pas juste sous une demie", "[core][temps][C19]") {
  // 0,0001245 * 1 000 000 est un peu inférieur à 124,5 en double.
  CHECK(vers_pas(DureeNeuronale{inconnu_du_compilateur(0.0001245)}) == Pas{124});
}

TEST_CASE("C19 T09 - annee gigantesque au dernier instant", "[core][calendrier][C19]") {
  const Calendrier calendrier{Pas{240'000'000}, std::int64_t{1} << 40};
  const Date date = calendrier.date(Instant{entier_max});
  CHECK(date.jour == 38'430'716'820);
  CHECK(date.annee == 0);
  CHECK(date.jour_de_l_annee == 38'430'716'820);
  CHECK(date.saison == Saison::Printemps);
  CHECK(date.fraction_du_jour == 54'775'807.0 / 240'000'000.0);
}
