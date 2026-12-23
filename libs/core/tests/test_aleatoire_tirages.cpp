// SPDX-License-Identifier: MIT
// Valeurs des tirages (tranche T0.6, table D) : uniformes (C7), entier borné (C8), Bernoulli (C9),
// normale (C10), exponentielle (C11), Poisson (C12).
//
// Au bit près : uniforme, uniformef, entier, bernoulli. Avec tolérance : normale, exponentielle.
// Les formules sont celles de la fiche, appliquées par le test aux mots d'un flux identique.

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/aleatoire.hpp"
#include "outils_aleatoire.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::FluxAleatoire;
using alife::core::tests::Arguments;
using alife::core::tests::base;
using alife::core::tests::gen_champ;
using alife::core::tests::gen_coordonnee;
using alife::core::tests::gen_decimal;
using alife::core::tests::mots_de_base;
using alife::core::tests::ouvrir;
using alife::core::tests::sauter;
using alife::core::tests::texte;
using alife::core::tests::tirer_arguments;
using alife::core::tests::uniforme_formule;
using alife::core::tests::v_max;
using alife::core::tests::v_zero;

constexpr double double_max = std::numeric_limits<double>::max();

/// Deux flux identiques, avancés de 0 à 3 mots : l'un sert aux tirages, l'autre donne les mots.
struct Jumeaux {
  FluxAleatoire tirages;
  FluxAleatoire mots;
};

Jumeaux tirer_jumeaux() {
  const Arguments a = tirer_arguments(100);
  const auto depart = static_cast<std::uint32_t>(*rc::gen::inRange(0, 4).as("départ"));
  Jumeaux jumeaux{ouvrir(a), ouvrir(a)};
  sauter(jumeaux.tirages, depart);
  sauter(jumeaux.mots, depart);
  return jumeaux;
}

/// Zéro sans signe négatif.
bool est_zero_positif(double x) {
  return x == 0.0 && !std::signbit(x);
}

}  // namespace

// --- C7 : uniformes -----------------------------------------------------------------------------

TEST_CASE("C7 aleatoire - uniformes - suites exactes", "[core][aleatoire][C7]") {
  FluxAleatoire flux = ouvrir(base);

  SECTION("C7 uniforme, table E") {
    constexpr std::array<double, 6> attendus{0x1.44380d1439f78p-4, 0x1.4f7dee444f95fp-1,
                                             0x1.d31696e48be07p-1, 0x1.9383dd199ef20p-5,
                                             0x1.27e2920e365e4p-3, 0x1.68445fdb60be0p-4};
    for (const double attendu : attendus) {
      CHECK(flux.uniforme() == attendu);
    }
  }

  SECTION("C7 uniformef, table E") {
    constexpr std::array<float, 4> attendus{0x1.0e7de4p-2F, 0x1.4438p-4F, 0x1.3e57d8p-3F,
                                            0x1.4f7deep-1F};
    for (const float attendu : attendus) {
      CHECK(flux.uniformef() == attendu);
    }
  }
}

TEST_CASE("C7 aleatoire - uniformes - valeurs extremes", "[core][aleatoire][C7]") {
  SECTION("C7 mots nuls : exactement 0") {
    FluxAleatoire flux = ouvrir(v_zero);
    CHECK(est_zero_positif(flux.uniforme()));
    CHECK(flux.uniformef() == 0.0F);
  }

  SECTION("C7 mots maximaux : le plus grand nombre inférieur à 1") {
    FluxAleatoire flux = ouvrir(v_max);
    const double u = flux.uniforme();
    CHECK(u == 1.0 - 0x1p-53);
    CHECK(u < 1.0);
    const float uf = flux.uniformef();
    CHECK(uf == 1.0F - 0x1p-24F);
    CHECK(uf < 1.0F);
  }
}

TEST_CASE("C7 aleatoire - propriete - formules des uniformes", "[core][aleatoire][C7]") {
  rc::prop("C7 uniforme = ((m2 × 2^32 + m1) >> 11) × 2^-53", [] {
    Jumeaux j = tirer_jumeaux();
    for (int i = 0; i < 10; ++i) {
      RC_ASSERT(j.tirages.uniforme() == uniforme_formule(j.mots));
    }
  });

  rc::prop("C7 uniformef = (m1 >> 8) × 2^-24", [] {
    Jumeaux j = tirer_jumeaux();
    for (int i = 0; i < 10; ++i) {
      RC_ASSERT(j.tirages.uniformef() == static_cast<float>(j.mots.mot() >> 8U) * 0x1p-24F);
    }
  });
}

// --- C8 : entier borné --------------------------------------------------------------------------

namespace {

template <std::size_t N>
void verifier_suite(std::uint32_t borne, const std::array<std::uint32_t, N>& attendus) {
  FluxAleatoire flux = ouvrir(base);
  std::array<std::uint32_t, N> obtenus{};
  for (std::uint32_t& obtenu : obtenus) {
    obtenu = flux.entier(borne);
  }
  CHECK(obtenus == attendus);
}

/// Table D, `entier` : p = m1 × borne sur 64 bits ; rejet si p mod 2^32 < 2^32 mod borne ; sinon
/// p >> 32. Au-delà de 200 rejets de suite (probabilité inférieure à 2^-200), le test échoue au
/// lieu de tourner sans fin.
std::uint32_t entier_formule(FluxAleatoire& mots, std::uint32_t borne) {
  constexpr std::uint64_t deux_32 = std::uint64_t{1} << 32U;
  bool accepte = false;
  std::uint64_t p = 0;
  for (int essai = 0; essai < 200 && !accepte; ++essai) {
    p = std::uint64_t{mots.mot()} * borne;
    accepte = p % deux_32 >= deux_32 % borne;
  }
  RC_ASSERT(accepte);
  return static_cast<std::uint32_t>(p / deux_32);
}

/// Bornes petites, puissances de deux, proches de 2^31, proches de 2^32, quelconques.
rc::Gen<std::uint32_t> gen_borne() {
  return rc::gen::resize(
      100, rc::gen::apply(
               [](int famille, int exposant, int ecart, std::uint64_t quelconque) -> std::uint32_t {
                 const auto e = static_cast<std::uint32_t>(ecart);  // de 0 à 1000
                 switch (famille) {
                   case 0:
                     return 1U + e;
                   case 1:
                     return std::uint32_t{1} << static_cast<unsigned>(exposant);
                   case 2:
                     return 0x80000000U + e;
                   case 3:
                     return 0x80000000U - e;
                   case 4:
                     return 0xFFFFFFFFU - e;
                   default:
                     return static_cast<std::uint32_t>(quelconque);
                 }
               },
               rc::gen::inRange(0, 6), rc::gen::inRange(0, 32), rc::gen::inRange(0, 1001),
               gen_champ(32, 1)));
}

}  // namespace

TEST_CASE("C8 aleatoire - entier - suites exactes", "[core][aleatoire][C8]") {
  SECTION("C8 borne 6") {
    verifier_suite<12>(6, {1, 0, 0, 3, 1, 5, 4, 0, 4, 0, 4, 0});
  }
  SECTION("C8 borne 1000") {
    verifier_suite<12>(1000, {264, 79, 155, 655, 273, 912, 800, 49, 776, 144, 711, 87});
  }
  SECTION("C8 borne 2^31") {
    verifier_suite<4>(0x80000000U, {567262419U, 169984104U, 333807040U, 1407155089U});
  }
  SECTION("C8 borne 2^31 + 1, cinq mots rejetés") {
    verifier_suite<7>(0x80000001U, {169984104U, 1407155089U, 1959110073U, 1719388387U, 1667622010U,
                                    310257952U, 188883710U});
  }
  SECTION("C8 borne 2^32 - 1") {
    verifier_suite<4>(0xFFFFFFFFU, {1134524837U, 339968208U, 667614079U, 2814310177U});
  }
  SECTION("C8 borne 2^31 + 1 : les sept tirages prennent douze mots") {
    FluxAleatoire flux = ouvrir(base);
    FluxAleatoire mots = ouvrir(base);
    for (int i = 0; i < 7; ++i) {
      static_cast<void>(flux.entier(0x80000001U));
    }
    sauter(mots, 12);
    CHECK(flux.mot() == mots.mot());
  }
}

TEST_CASE("C8 aleatoire - entier - borne 1 et mots extremes", "[core][aleatoire][C8]") {
  SECTION("C8 borne 1 : toujours 0, un mot par tirage") {
    FluxAleatoire flux = ouvrir(base);
    for (std::size_t rang = 0; rang + 1 < mots_de_base.size(); rang += 2) {
      CAPTURE(rang);
      CHECK(flux.entier(1) == 0U);
      CHECK(flux.mot() == mots_de_base[rang + 1]);
    }
  }

  SECTION("C8 mots nuls, borne 6 : quatre rejets, puis 1 et 3") {
    FluxAleatoire flux = ouvrir(v_zero);
    CHECK(flux.entier(6) == 1U);
    CHECK(flux.entier(6) == 3U);
    CHECK(flux.mot() == 0xB6DCB596U);  // troisième mot du bloc qui suit V-zéro
  }

  SECTION("C8 mots maximaux : borne - 1") {
    for (const std::uint32_t borne : {1U, 6U, 1000U, 0xFFFFFFFFU}) {
      CAPTURE(borne);
      FluxAleatoire flux = ouvrir(v_max);
      CHECK(flux.entier(borne) == borne - 1U);
    }
  }
}

TEST_CASE("C8 aleatoire - propriete - definition de l entier borne", "[core][aleatoire][C8]") {
  rc::prop("C8 résultat inférieur à la borne et égal à la définition, rejets compris", [] {
    Jumeaux j = tirer_jumeaux();
    const std::uint32_t borne = *gen_borne().as("borne");
    for (int i = 0; i < 10; ++i) {
      const std::uint32_t attendu = entier_formule(j.mots, borne);
      const std::uint32_t obtenu = j.tirages.entier(borne);
      RC_ASSERT(obtenu < borne);
      RC_ASSERT(obtenu == attendu);
    }
    RC_ASSERT(j.tirages.mot() == j.mots.mot());
  });
}

// --- C9 : Bernoulli -----------------------------------------------------------------------------

TEST_CASE("C9 aleatoire - bernoulli - probabilites 0 et 1", "[core][aleatoire][C9]") {
  constexpr int nombre = 10000;

  SECTION("C9 probabilité 0 ou -0 : jamais vrai") {
    FluxAleatoire flux = ouvrir(base);
    int vrais = 0;
    for (int i = 0; i < nombre; ++i) {
      vrais += flux.bernoulli(0.0) ? 1 : 0;
      vrais += flux.bernoulli(-0.0) ? 1 : 0;
    }
    CHECK(vrais == 0);
    FluxAleatoire nul = ouvrir(v_zero);
    CHECK_FALSE(nul.bernoulli(0.0));
    CHECK_FALSE(nul.bernoulli(-0.0));
  }

  SECTION("C9 probabilité 1 : toujours vrai") {
    FluxAleatoire flux = ouvrir(base);
    int vrais = 0;
    for (int i = 0; i < nombre; ++i) {
      vrais += flux.bernoulli(1.0) ? 1 : 0;
    }
    CHECK(vrais == nombre);
    FluxAleatoire maximal = ouvrir(v_max);
    CHECK(maximal.bernoulli(1.0));
  }

  SECTION("C9 au plus près de 0 et de 1") {
    FluxAleatoire nul = ouvrir(v_zero);
    CHECK(nul.bernoulli(std::numeric_limits<double>::denorm_min()));
    FluxAleatoire maximal = ouvrir(v_max);
    CHECK_FALSE(maximal.bernoulli(1.0 - 0x1p-53));
  }
}

TEST_CASE("C9 aleatoire - propriete - bernoulli compare un uniforme", "[core][aleatoire][C9]") {
  rc::prop("C9 bernoulli(q) = (uniforme < q)", [] {
    Jumeaux j = tirer_jumeaux();
    for (int i = 0; i < 10; ++i) {
      // q = k × 2^-53, k de 0 à 2^53 : tout l'intervalle [0, 1], bornes comprises.
      const std::uint64_t k = *gen_champ(53, 0).as("k");
      const bool complement = *rc::gen::arbitrary<bool>().as("complément à 1");
      const double proche_de_zero = static_cast<double>(k) * 0x1p-53;
      const double q = complement ? 1.0 - proche_de_zero : proche_de_zero;
      const double u = uniforme_formule(j.mots);
      RC_LOG() << "q = " << texte(q) << ", u = " << texte(u) << '\n';
      RC_ASSERT(j.tirages.bernoulli(q) == (u < q));
    }
  });

  rc::prop("C9 la comparaison est stricte : faux pour q = u, vrai pour le double suivant", [] {
    Jumeaux j = tirer_jumeaux();
    RC_ASSERT_FALSE(j.tirages.bernoulli(uniforme_formule(j.mots)));
    RC_ASSERT(j.tirages.bernoulli(std::nextafter(uniforme_formule(j.mots), 2.0)));
  });
}

// --- C10 : normale ------------------------------------------------------------------------------

TEST_CASE("C10 aleatoire - propriete - formule de la normale", "[core][aleatoire][C10]") {
  rc::prop("C10 écart à la formule d'au plus 1e-13 × (|m| + 9 s)", [] {
    Jumeaux j = tirer_jumeaux();
    // Nulles, ou de valeur absolue entre 1,001e-3 et 999,9 ; bornes 1000 ajoutées.
    const bool aux_bornes = *rc::gen::inRange(0, 10).as("bornes si 0") == 0;
    const double m = aux_bornes ? -1000.0 : *gen_coordonnee<double>().as("m");
    const double s = aux_bornes ? 1000.0 : std::abs(*gen_coordonnee<double>().as("s"));
    for (int i = 0; i < 10; ++i) {
      const double u1 = uniforme_formule(j.mots);
      const double u2 = uniforme_formule(j.mots);
      const double z =
          std::sqrt(-2.0 * std::log(1.0 - u1)) * std::cos((2.0 * std::numbers::pi) * u2);
      const double attendu = m + s * z;
      const double obtenu = j.tirages.normale(m, s);
      RC_LOG() << "obtenu " << texte(obtenu) << ", attendu " << texte(attendu) << '\n';
      RC_ASSERT(std::abs(obtenu - attendu) <= 1e-13 * (std::abs(m) + 9.0 * s));
    }
  });

  rc::prop("C10 écart-type nul : exactement la moyenne", [] {
    Jumeaux j = tirer_jumeaux();
    const double m = *gen_coordonnee<double>().as("m");
    RC_ASSERT(j.tirages.normale(m, 0.0) == m);
    RC_ASSERT(j.tirages.normale(m, -0.0) == m);
  });
}

TEST_CASE("C10 aleatoire - normale - valeurs extremes", "[core][aleatoire][C10]") {
  SECTION("C10 mots nuls : exactement 0, sans signe négatif") {
    FluxAleatoire flux = ouvrir(v_zero);
    CHECK(est_zero_positif(flux.normale(0.0, 1.0)));
  }

  SECTION("C10 mots maximaux : 8,57 écarts-types") {
    FluxAleatoire flux = ouvrir(v_max);
    const double z = flux.normale(0.0, 1.0);
    CAPTURE(z);
    CHECK(std::abs(z - 8.571674348652905) <= 1e-12);
  }

  SECTION("C10 moyenne et écart-type au plus grand nombre fini : jamais NaN") {
    FluxAleatoire flux = ouvrir(base);
    int valides = 0;
    constexpr int nombre = 10000;
    for (int i = 0; i < nombre; ++i) {
      valides += std::isnan(flux.normale(double_max, double_max)) ? 0 : 1;
      valides += std::isnan(flux.normale(-double_max, double_max)) ? 0 : 1;
      valides += std::isnan(flux.normale(0.0, double_max)) ? 0 : 1;
    }
    CHECK(valides == 3 * nombre);
    FluxAleatoire maximal = ouvrir(v_max);
    CHECK_FALSE(std::isnan(maximal.normale(double_max, double_max)));
    FluxAleatoire oppose = ouvrir(v_max);
    CHECK_FALSE(std::isnan(oppose.normale(-double_max, double_max)));
    FluxAleatoire nul = ouvrir(v_zero);
    CHECK_FALSE(std::isnan(nul.normale(double_max, double_max)));
  }
}

// --- C11 : exponentielle ------------------------------------------------------------------------

TEST_CASE("C11 aleatoire - propriete - formule de l exponentielle", "[core][aleatoire][C11]") {
  rc::prop("C11 écart relatif à la formule d'au plus 1e-13, résultat positif ou nul", [] {
    Jumeaux j = tirer_jumeaux();
    const int borne = *rc::gen::inRange(0, 20).as("bornes si 0 ou 1");
    // De 1,001e-6 à 9,999e5 ; bornes 1e-6 et 1e6 ajoutées.
    const double tire = *gen_decimal<double>(-9, 2, false, false).as("taux tiré");
    const double taux = borne == 0 ? 1e-6 : (borne == 1 ? 1e6 : tire);
    for (int i = 0; i < 10; ++i) {
      const double attendu = (0.0 - std::log(1.0 - uniforme_formule(j.mots))) / taux;
      const double obtenu = j.tirages.exponentielle(taux);
      RC_LOG() << "obtenu " << texte(obtenu) << ", attendu " << texte(attendu) << '\n';
      RC_ASSERT(std::abs(obtenu - attendu) <= 1e-13 * attendu);
      RC_ASSERT(obtenu >= 0.0);
    }
  });
}

TEST_CASE("C11 aleatoire - exponentielle - valeurs extremes", "[core][aleatoire][C11]") {
  SECTION("C11 mots nuls : exactement 0, sans signe négatif") {
    FluxAleatoire flux = ouvrir(v_zero);
    CHECK(est_zero_positif(flux.exponentielle(1.0)));
  }

  SECTION("C11 mots maximaux : 36,7") {
    FluxAleatoire flux = ouvrir(v_max);
    const double x = flux.exponentielle(1.0);
    CAPTURE(x);
    CHECK(std::abs(x - 36.7368005696771) <= 1e-11);
  }
}

// --- C12 : Poisson ------------------------------------------------------------------------------

TEST_CASE("C12 aleatoire - poisson - moyenne nulle", "[core][aleatoire][C12]") {
  constexpr int nombre = 10000;
  FluxAleatoire flux = ouvrir(base);
  int nuls = 0;
  for (int i = 0; i < nombre; ++i) {
    nuls += flux.poisson(0.0) == 0U ? 1 : 0;
    nuls += flux.poisson(-0.0) == 0U ? 1 : 0;
  }
  CHECK(nuls == 2 * nombre);
  FluxAleatoire maximal = ouvrir(v_max);
  CHECK(maximal.poisson(0.0) == 0U);
  CHECK(maximal.poisson(-0.0) == 0U);
}

TEST_CASE("C12 aleatoire - poisson - mots nuls", "[core][aleatoire][C12]") {
  constexpr int nombre = 10000;
  int nuls = 0;
  for (int k = 1; k <= nombre; ++k) {
    FluxAleatoire flux = ouvrir(v_zero);
    nuls += flux.poisson(static_cast<double>(k) / 1000.0) == 0U ? 1 : 0;
  }
  CHECK(nuls == nombre);
  FluxAleatoire minuscule = ouvrir(v_zero);
  CHECK(minuscule.poisson(1e-300) == 0U);
}

// Une boucle sans fin dans poisson() bloquerait ce test (délai de ctest) au lieu de le faire
// échouer par un message : c'est la seule façon de constater la terminaison.
TEST_CASE("C12 aleatoire - poisson - mots maximaux et terminaison", "[core][aleatoire][C12]") {
  SECTION("C12 dix mille moyennes de 0,001 à 10 : au plus 64") {
    constexpr int nombre = 10000;
    int conformes = 0;
    for (int k = 1; k <= nombre; ++k) {
      FluxAleatoire flux = ouvrir(v_max);
      conformes += flux.poisson(static_cast<double>(k) / 1000.0) <= 64U ? 1 : 0;
    }
    CHECK(conformes == nombre);
  }

  SECTION("C12 moyennes minuscules et moyenne 0,015 : au plus 64") {
    for (const double moyenne : {1e-300, 1e-17, 0.015}) {
      CAPTURE(moyenne);
      FluxAleatoire flux = ouvrir(v_max);
      CHECK(flux.poisson(moyenne) <= 64U);
    }
  }

  SECTION("C12 petites moyennes : le rang atteint, et non une borne arbitraire") {
    // L'arrêt se fait dès que le terme suivant ne change plus la somme : pour une moyenne d'au
    // plus 0,1, le terme de rang 11 (0,1^11 / 11!, soit 2,5e-19) est déjà bien trop petit.
    int conformes = 0;
    for (int k = 1; k <= 100; ++k) {
      FluxAleatoire flux = ouvrir(v_max);
      conformes += flux.poisson(static_cast<double>(k) / 1000.0) <= 12U ? 1 : 0;
    }
    CHECK(conformes == 100);
  }

  SECTION("C12 moyenne 10 : au moins 40") {
    FluxAleatoire flux = ouvrir(v_max);
    const std::uint32_t x = flux.poisson(10.0);
    CHECK(x >= 40U);
    CHECK(x <= 64U);
  }
}
