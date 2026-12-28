// SPDX-License-Identifier: MIT
// Séries en mémoire (tranche T0.10) : fenêtres exactes (C2), conformes à leur définition (C3),
// valeurs particulières (C4), mesures refusées (C5). Valeurs attendues : tables F, V et E de la
// fiche de tranche, section 1, dans la notation de la table F.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/time.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "metrics_helpers.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::metrics::DefinitionSerie;
using alife::metrics::Fenetre;
using alife::metrics::Mesure;
using alife::metrics::Registre;
using alife::metrics::Serie;

using Textes = std::vector<std::string>;

DefinitionSerie de_periode(std::int64_t periode) {
  return {.nom = "essai", .unite = "1", .description = "essai", .periode = Pas{periode}};
}

}  // namespace

// --- C2 : séries exactes ------------------------------------------------------------------------

TEST_CASE("C2 T10 - table F etape par etape", "[metrics][series][C2]") {
  SECTION("neuf mesures") {
    Serie serie{de_periode(10), 4};
    CHECK(fenetres_de(serie).empty());
    CHECK(derniere_de(serie) == "rien");
    // Mesure les valeurs suivantes de la table, jusqu'à en avoir reçu `nombre`.
    std::size_t recues = 0;
    const auto mesurer_jusqu_a = [&](std::size_t nombre) {
      for (; recues < nombre; ++recues) {
        const double valeur = mesures_table_f[recues];
        serie.mesurer(Instant{10 * static_cast<std::int64_t>(recues)}, valeur);
        CHECK(derniere_de(serie) == texte(valeur) + " a " + std::to_string(10 * recues));
      }
    };
    mesurer_jusqu_a(4);
    CHECK(fenetres_de(serie) == Textes{"[0, 10[ 1 ; 5 ; 5 ; 5", "[10, 20[ 1 ; 3 ; 3 ; 3",
                                       "[20, 30[ 1 ; 8 ; 8 ; 8", "[30, 40[ 1 ; 8 ; 8 ; 8"});
    mesurer_jusqu_a(5);
    CHECK(fenetres_de(serie) ==
          Textes{"[0, 20[ 2 ; 8 ; 3 ; 5", "[20, 40[ 2 ; 16 ; 8 ; 8", "[40, 60[ 1 ; 1 ; 1 ; 1"});
    mesurer_jusqu_a(8);
    CHECK(fenetres_de(serie) == Textes{"[0, 20[ 2 ; 8 ; 3 ; 5", "[20, 40[ 2 ; 16 ; 8 ; 8",
                                       "[40, 60[ 2 ; 10 ; 1 ; 9", "[60, 80[ 2 ; 9 ; 2 ; 7"});
    mesurer_jusqu_a(9);
    CHECK(fenetres_de(serie) ==
          Textes{"[0, 40[ 4 ; 24 ; 3 ; 8", "[40, 80[ 4 ; 19 ; 1 ; 9", "[80, 120[ 1 ; 4 ; 4 ; 4"});
    REQUIRE(serie.fenetres().size() == 3);
    CHECK(serie.fenetres()[0].moyenne() == 6.0);
    CHECK(serie.fenetres()[1].moyenne() == 4.75);
    CHECK(serie.fenetres()[2].moyenne() == 4.0);
  }
  SECTION("mesures manquantes et double fusion") {
    Serie serie{de_periode(10), 3};
    serie.mesurer(Instant{30}, 2.0);
    serie.mesurer(Instant{50}, 6.0);
    serie.mesurer(Instant{60}, -4.0);
    CHECK(fenetres_de(serie) ==
          Textes{"[30, 40[ 1 ; 2 ; 2 ; 2", "[50, 60[ 1 ; 6 ; 6 ; 6", "[60, 70[ 1 ; -4 ; -4 ; -4"});
    serie.mesurer(Instant{200}, 10.0);
    CHECK(fenetres_de(serie) == Textes{"[0, 40[ 1 ; 2 ; 2 ; 2", "[40, 80[ 2 ; 2 ; -4 ; 6",
                                       "[200, 240[ 1 ; 10 ; 10 ; 10"});
  }
  SECTION("bornes du temps") {
    constexpr std::int64_t dernier_instant = (std::numeric_limits<std::int64_t>::max)();
    Serie courte{de_periode(1), 1};
    courte.mesurer(Instant{0}, 1.0);
    courte.mesurer(Instant{dernier_instant}, 3.0);
    CHECK(fenetres_de(courte) == Textes{"[0, 9223372036854775807[ 2 ; 4 ; 1 ; 3"});

    constexpr std::int64_t moitie = std::int64_t{1} << 62U;
    Serie immense{de_periode(moitie), 2};
    immense.mesurer(Instant{0}, 1.0);
    immense.mesurer(Instant{moitie}, 3.0);
    CHECK(fenetres_de(immense) ==
          Textes{"[0, 4611686018427387904[ 1 ; 1 ; 1 ; 1",
                 "[4611686018427387904, 9223372036854775807[ 1 ; 3 ; 3 ; 3"});
  }
}

TEST_CASE("C2 T10 - reglage par defaut et ordre des additions", "[metrics][series][C2]") {
  SECTION("4096 fenetres par serie si rien n est demande") {
    Registre registre;
    Serie& serie = registre.ajouter_serie(de_periode(1));
    for (std::int64_t instant = 0; instant < 4096; ++instant) {
      serie.mesurer(Instant{instant}, 1.0);
    }
    CHECK(serie.fenetres().size() == 4096);
    serie.mesurer(Instant{4096}, 1.0);
    CHECK(serie.fenetres().size() == 2049);
  }
  SECTION("une fusion additionne la somme de gauche et celle de droite") {
    // Sommes exactes, à la suite, ou deux par deux : les trois derniers chiffres diffèrent.
    Serie serie{de_periode(1), 2};
    std::int64_t instant = 0;
    for (const double valeur : {0.1, 0.3, 0.7, 0.6, 1.0}) {
      serie.mesurer(Instant{instant++}, valeur);
    }
    CHECK(fenetres_de(serie) ==
          Textes{"[0, 4[ 4 ; 1.6999999999999997 ; 0.1 ; 0.7", "[4, 8[ 1 ; 1 ; 1 ; 1"});
  }
}

// --- C3 : fenêtres conformes à leur définition --------------------------------------------------

namespace {

/// Définition des fenêtres (Serie::fenetres), appliquée à la liste complète des mesures : la plus
/// petite durée période × 2^k qui donne au plus C fenêtres non vides.
std::vector<Fenetre> calcul_direct(const std::vector<Mesure>& mesures, std::int64_t periode,
                                   std::size_t fenetres_max) {
  for (std::int64_t duree = periode;; duree *= 2) {
    std::vector<Fenetre> fenetres;
    for (const Mesure& mesure : mesures) {
      const std::int64_t debut = mesure.instant.microsecondes() / duree * duree;
      if (fenetres.empty() || fenetres.back().debut != Instant{debut}) {
        fenetres.push_back({.debut = Instant{debut},
                            .fin = Instant{debut + duree},
                            .minimum = mesure.valeur,
                            .maximum = mesure.valeur});
      }
      Fenetre& fenetre = fenetres.back();
      ++fenetre.nombre;
      fenetre.somme += mesure.valeur;
      fenetre.minimum = (std::min)(fenetre.minimum, mesure.valeur);
      fenetre.maximum = (std::max)(fenetre.maximum, mesure.valeur);
    }
    if (fenetres.size() <= fenetres_max) {
      return fenetres;
    }
  }
}

/// Périodes jusqu'à la mesure suivante : une le plus souvent, sinon 2, 12 ou 40.
rc::Gen<std::int64_t> gen_ecart() {
  return rc::gen::resize(100, rc::gen::map(rc::gen::inRange(0, 24), [](int choix) {
                           constexpr std::array<std::int64_t, 4> ecarts{1, 2, 12, 40};
                           return choix < 4 ? ecarts[static_cast<std::size_t>(choix)] : 1;
                         }));
}

}  // namespace

TEST_CASE("C3 T10 - propriete - fenetres du calcul direct", "[metrics][series][C3]") {
  rc::prop("C3 après chaque mesure, les fenêtres sont celles du calcul sur la liste complète", [] {
    const auto fenetres_max =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(1, 10)).as("C, nombre de fenêtres");
    const auto periode = *rc::gen::resize(100, rc::gen::inRange<std::int64_t>(1, 6)).as("période");
    const auto premier =
        *rc::gen::resize(100, rc::gen::inRange<std::int64_t>(0, 21)).as("rang de la première");
    const auto nombre =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 81)).as("nombre de mesures");
    const auto ecarts =
        *rc::gen::container<std::vector<std::int64_t>>(nombre, gen_ecart()).as("écarts");
    const auto valeurs = *rc::gen::container<std::vector<int>>(
                              nombre, rc::gen::resize(100, rc::gen::inRange(-1000, 1001)))
                              .as("valeurs");

    Serie serie{de_periode(periode), fenetres_max};
    std::vector<Mesure> mesures;
    std::int64_t rang = premier;
    RC_ASSERT(serie.fenetres().empty());
    for (std::size_t numero = 0; numero < nombre; ++numero) {
      mesures.push_back({Instant{rang * periode}, static_cast<double>(valeurs[numero])});
      rang += ecarts[numero];
      serie.mesurer(mesures.back().instant, mesures.back().valeur);

      Textes attendues;
      for (const Fenetre& fenetre : calcul_direct(mesures, periode, fenetres_max)) {
        attendues.push_back(texte(fenetre));
      }
      RC_ASSERT(fenetres_de(serie) == attendues);
    }
  });
}

// --- C4 : valeurs particulières -----------------------------------------------------------------

namespace {

/// « somme ; moyenne ; minimum ; maximum », dans l'ordre des colonnes de la table V.
std::string resume(const Fenetre& fenetre) {
  return texte(fenetre.somme) + " ; " + texte(fenetre.moyenne()) + " ; " + texte(fenetre.minimum) +
         " ; " + texte(fenetre.maximum);
}

/// Mesure finie dont le double dépasse le plus grand nombre possible.
constexpr double geante = 1.7e308;

}  // namespace

TEST_CASE("C4 T10 - table V", "[metrics][series][C4]") {
  struct Ligne {
    std::vector<double> mesures;
    std::string attendu;  ///< voir resume
  };
  const std::string tout_nan = "nan ; nan ; nan ; nan";
  const std::string tout_zero = "0 ; 0 ; 0 ; 0";  // -0 s'écrirait « -0 »
  const std::vector<Ligne> table{
      {{2.0, nan_positif, 4.0}, tout_nan},
      {{nan_negatif(), 4.0}, tout_nan},
      {{4.0, nan_positif}, tout_nan},
      {{2.0, infini}, "inf ; inf ; 2 ; inf"},
      {{-infini, infini}, "nan ; nan ; -inf ; inf"},
      {{-0.0}, tout_zero},
      {{-0.0, 0.0}, tout_zero},
      {{0.0, -0.0}, tout_zero},
      {{0.1, 0.1, 0.1}, texte(0.1 + 0.1 + 0.1) + " ; 0.1 ; 0.1 ; 0.1"},
      // La somme déborde : la moyenne est la borne du même côté.
      {{geante, geante}, "inf ; 1.7e+308 ; 1.7e+308 ; 1.7e+308"},
      {{-geante, -geante}, "-inf ; -1.7e+308 ; -1.7e+308 ; -1.7e+308"},
  };
  for (const Ligne& ligne : table) {
    Serie serie{de_periode(1), 1};
    std::int64_t instant = 0;
    for (const double valeur : ligne.mesures) {
      INFO("mesure a " << instant << " : " << texte(valeur));
      REQUIRE(erreur_de([&] { serie.mesurer(Instant{instant}, valeur); }) == Erreur::Aucune);
      // La dernière mesure, telle que reçue ; -0 y est aussi devenu 0.
      const std::string recue = valeur == 0.0 ? "0" : texte(valeur);
      CHECK(derniere_de(serie) == recue + " a " + std::to_string(instant));
      ++instant;
    }
    REQUIRE(serie.fenetres().size() == 1);
    CHECK(resume(serie.fenetres().front()) == ligne.attendu);
  }

  // Débordements opposés : deux sommes infinies de signes contraires, réunies par une fusion.
  Serie serie{de_periode(1), 2};
  std::int64_t instant = 0;
  for (const double valeur : {geante, geante, -geante, -geante}) {
    serie.mesurer(Instant{instant++}, valeur);
  }
  CHECK(fenetres_de(serie) ==
        Textes{"[0, 2[ 2 ; inf ; 1.7e+308 ; 1.7e+308", "[2, 4[ 2 ; -inf ; -1.7e+308 ; -1.7e+308"});
  serie.mesurer(Instant{4}, 0.0);
  CHECK(fenetres_de(serie) ==
        Textes{"[0, 4[ 4 ; nan ; -1.7e+308 ; 1.7e+308", "[4, 8[ 1 ; 0 ; 0 ; 0"});
  CHECK(resume(serie.fenetres().front()) == "nan ; nan ; -1.7e+308 ; 1.7e+308");
}

TEST_CASE("C4 T10 - NaN limite a sa fenetre jusqu a la fusion", "[metrics][series][C4]") {
  Serie serie{de_periode(1), 2};
  serie.mesurer(Instant{0}, 1.0);
  serie.mesurer(Instant{1}, nan_positif);
  CHECK(fenetres_de(serie) == Textes{"[0, 1[ 1 ; 1 ; 1 ; 1", "[1, 2[ 1 ; nan ; nan ; nan"});
  serie.mesurer(Instant{2}, 3.0);
  CHECK(fenetres_de(serie) == Textes{"[0, 2[ 2 ; nan ; nan ; nan", "[2, 4[ 1 ; 3 ; 3 ; 3"});

  // NaN dans la fenêtre de gauche, cette fois : une fusion ne le perd pas non plus.
  Serie autre{de_periode(1), 2};
  autre.mesurer(Instant{0}, nan_positif);
  autre.mesurer(Instant{1}, 1.0);
  CHECK(fenetres_de(autre) == Textes{"[0, 1[ 1 ; nan ; nan ; nan", "[1, 2[ 1 ; 1 ; 1 ; 1"});
  autre.mesurer(Instant{2}, 3.0);
  CHECK(fenetres_de(autre) == Textes{"[0, 2[ 2 ; nan ; nan ; nan", "[2, 4[ 1 ; 3 ; 3 ; 3"});
}

// --- C5 : mesures refusées ----------------------------------------------------------------------

TEST_CASE("C5 T10 - mesures refusees sans rien changer", "[metrics][series][C5]") {
  Serie serie{de_periode(10), 4};
  const auto mesurer = [&](std::int64_t instant) {
    return erreur_de([&] { serie.mesurer(Instant{instant}, 99.0); });
  };
  CHECK(mesurer(5) == Erreur::ArgumentInvalide);
  CHECK(fenetres_de(serie).empty());
  CHECK(derniere_de(serie) == "rien");

  serie.mesurer(Instant{20}, 7.0);
  for (const std::int64_t refuse : {0, 10, 20, 25, 31}) {  // en retard, en double, hors période
    INFO("instant " << refuse);
    CHECK(mesurer(refuse) == Erreur::ArgumentInvalide);
    CHECK(fenetres_de(serie) == Textes{"[20, 30[ 1 ; 7 ; 7 ; 7"});
    CHECK(derniere_de(serie) == "7 a 20");
  }
  serie.mesurer(Instant{30}, 8.0);
  CHECK(fenetres_de(serie) == Textes{"[20, 30[ 1 ; 7 ; 7 ; 7", "[30, 40[ 1 ; 8 ; 8 ; 8"});
  CHECK(derniere_de(serie) == "8 a 30");

  // Fenêtres pleines : une mesure refusée ne doit ni les fusionner, ni préparer une fusion. Les
  // valeurs sont celles de la table F (1), qui reprend ensuite.
  Serie pleine{de_periode(10), 4};
  for (std::size_t rang = 0; rang < 4; ++rang) {
    pleine.mesurer(Instant{10 * static_cast<std::int64_t>(rang)}, mesures_table_f[rang]);
  }
  const Textes quatre = fenetres_de(pleine);
  CHECK(quatre.size() == 4);
  for (const std::int64_t refuse : {0, 5, 20, 30, 45, 1005}) {
    INFO("instant " << refuse);
    CHECK(erreur_de([&] { pleine.mesurer(Instant{refuse}, 99.0); }) == Erreur::ArgumentInvalide);
    CHECK(fenetres_de(pleine) == quatre);
    CHECK(derniere_de(pleine) == "8 a 30");
  }
  pleine.mesurer(Instant{40}, mesures_table_f[4]);
  CHECK(fenetres_de(pleine) ==
        Textes{"[0, 20[ 2 ; 8 ; 3 ; 5", "[20, 40[ 2 ; 16 ; 8 ; 8", "[40, 60[ 1 ; 1 ; 1 ; 1"});
}
