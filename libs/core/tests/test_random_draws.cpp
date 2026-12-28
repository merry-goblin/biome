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

#include "alife/core/random.hpp"
#include "random_helpers.hpp"
#include "test_helpers.hpp"

namespace {

using alife::core::RandomStream;
using alife::core::tests::Arguments;
using alife::core::tests::base;
using alife::core::tests::base_words;
using alife::core::tests::draw_arguments;
using alife::core::tests::gen_coordinate;
using alife::core::tests::gen_decimal;
using alife::core::tests::gen_field;
using alife::core::tests::open_stream;
using alife::core::tests::skip;
using alife::core::tests::to_text;
using alife::core::tests::uniform_formula;
using alife::core::tests::v_max;
using alife::core::tests::v_zero;

constexpr double max_double = std::numeric_limits<double>::max();

/// Deux flux identiques, avancés de 0 à 3 mots : l'un sert aux tirages, l'autre donne les mots.
struct Twins {
  RandomStream draws;
  RandomStream words;
};

Twins draw_twins() {
  const Arguments a = draw_arguments(100);
  const auto start = static_cast<std::uint32_t>(*rc::gen::inRange(0, 4).as("départ"));
  Twins twins{open_stream(a), open_stream(a)};
  skip(twins.draws, start);
  skip(twins.words, start);
  return twins;
}

/// Zéro sans signe négatif.
bool is_positive_zero(double x) {
  return x == 0.0 && !std::signbit(x);
}

}  // namespace

// --- C7 : uniformes -----------------------------------------------------------------------------

TEST_CASE("C7 aleatoire - uniformes - suites exactes", "[core][aleatoire][C7]") {
  RandomStream stream = open_stream(base);

  SECTION("C7 uniforme, table E") {
    constexpr std::array<double, 6> expected_values{0x1.44380d1439f78p-4, 0x1.4f7dee444f95fp-1,
                                                    0x1.d31696e48be07p-1, 0x1.9383dd199ef20p-5,
                                                    0x1.27e2920e365e4p-3, 0x1.68445fdb60be0p-4};
    for (const double expected : expected_values) {
      CHECK(stream.uniform() == expected);
    }
  }

  SECTION("C7 uniformef, table E") {
    constexpr std::array<float, 4> expected_values{0x1.0e7de4p-2F, 0x1.4438p-4F, 0x1.3e57d8p-3F,
                                                   0x1.4f7deep-1F};
    for (const float expected : expected_values) {
      CHECK(stream.uniformf() == expected);
    }
  }
}

TEST_CASE("C7 aleatoire - uniformes - valeurs extremes", "[core][aleatoire][C7]") {
  SECTION("C7 mots nuls : exactement 0") {
    RandomStream stream = open_stream(v_zero);
    CHECK(is_positive_zero(stream.uniform()));
    CHECK(stream.uniformf() == 0.0F);
  }

  SECTION("C7 mots maximaux : le plus grand nombre inférieur à 1") {
    RandomStream stream = open_stream(v_max);
    const double u = stream.uniform();
    CHECK(u == 1.0 - 0x1p-53);
    CHECK(u < 1.0);
    const float uf = stream.uniformf();
    CHECK(uf == 1.0F - 0x1p-24F);
    CHECK(uf < 1.0F);
  }
}

TEST_CASE("C7 aleatoire - propriete - formules des uniformes", "[core][aleatoire][C7]") {
  rc::prop("C7 uniforme = ((m2 × 2^32 + m1) >> 11) × 2^-53", [] {
    Twins j = draw_twins();
    for (int i = 0; i < 10; ++i) {
      RC_ASSERT(j.draws.uniform() == uniform_formula(j.words));
    }
  });

  rc::prop("C7 uniformef = (m1 >> 8) × 2^-24", [] {
    Twins j = draw_twins();
    for (int i = 0; i < 10; ++i) {
      RC_ASSERT(j.draws.uniformf() == static_cast<float>(j.words.word() >> 8U) * 0x1p-24F);
    }
  });
}

// --- C8 : entier borné --------------------------------------------------------------------------

namespace {

template <std::size_t N>
void check_sequence(std::uint32_t bound, const std::array<std::uint32_t, N>& expected_values) {
  RandomStream stream = open_stream(base);
  std::array<std::uint32_t, N> actual_values{};
  for (std::uint32_t& actual : actual_values) {
    actual = stream.uniform_int(bound);
  }
  CHECK(actual_values == expected_values);
}

/// Table D, `entier` : p = m1 × borne sur 64 bits ; rejet si p mod 2^32 < 2^32 mod borne ; sinon
/// p >> 32. Au-delà de 200 rejets de suite (probabilité inférieure à 2^-200), le test échoue au
/// lieu de tourner sans fin.
std::uint32_t uniform_int_formula(RandomStream& words, std::uint32_t bound) {
  constexpr std::uint64_t two_pow_32 = std::uint64_t{1} << 32U;
  bool accepted = false;
  std::uint64_t p = 0;
  for (int trial = 0; trial < 200 && !accepted; ++trial) {
    p = std::uint64_t{words.word()} * bound;
    accepted = p % two_pow_32 >= two_pow_32 % bound;
  }
  RC_ASSERT(accepted);
  return static_cast<std::uint32_t>(p / two_pow_32);
}

/// Bornes petites, puissances de deux, proches de 2^31, proches de 2^32, quelconques.
rc::Gen<std::uint32_t> gen_bound() {
  return rc::gen::resize(
      100, rc::gen::apply(
               [](int family, int exponent, int offset, std::uint64_t any_value) -> std::uint32_t {
                 const auto e = static_cast<std::uint32_t>(offset);  // de 0 à 1000
                 switch (family) {
                   case 0:
                     return 1U + e;
                   case 1:
                     return std::uint32_t{1} << static_cast<unsigned>(exponent);
                   case 2:
                     return 0x80000000U + e;
                   case 3:
                     return 0x80000000U - e;
                   case 4:
                     return 0xFFFFFFFFU - e;
                   default:
                     return static_cast<std::uint32_t>(any_value);
                 }
               },
               rc::gen::inRange(0, 6), rc::gen::inRange(0, 32), rc::gen::inRange(0, 1001),
               gen_field(32, 1)));
}

}  // namespace

TEST_CASE("C8 aleatoire - entier - suites exactes", "[core][aleatoire][C8]") {
  SECTION("C8 borne 6") {
    check_sequence<12>(6, {1, 0, 0, 3, 1, 5, 4, 0, 4, 0, 4, 0});
  }
  SECTION("C8 borne 1000") {
    check_sequence<12>(1000, {264, 79, 155, 655, 273, 912, 800, 49, 776, 144, 711, 87});
  }
  SECTION("C8 borne 2^31") {
    check_sequence<4>(0x80000000U, {567262419U, 169984104U, 333807040U, 1407155089U});
  }
  SECTION("C8 borne 2^31 + 1, cinq mots rejetés") {
    check_sequence<7>(0x80000001U, {169984104U, 1407155089U, 1959110073U, 1719388387U, 1667622010U,
                                    310257952U, 188883710U});
  }
  SECTION("C8 borne 2^32 - 1") {
    check_sequence<4>(0xFFFFFFFFU, {1134524837U, 339968208U, 667614079U, 2814310177U});
  }
  SECTION("C8 borne 2^31 + 1 : les sept tirages prennent douze mots") {
    RandomStream stream = open_stream(base);
    RandomStream words = open_stream(base);
    for (int i = 0; i < 7; ++i) {
      static_cast<void>(stream.uniform_int(0x80000001U));
    }
    skip(words, 12);
    CHECK(stream.word() == words.word());
  }
}

TEST_CASE("C8 aleatoire - entier - borne 1 et mots extremes", "[core][aleatoire][C8]") {
  SECTION("C8 borne 1 : toujours 0, un mot par tirage") {
    RandomStream stream = open_stream(base);
    for (std::size_t index = 0; index + 1 < base_words.size(); index += 2) {
      CAPTURE(index);
      CHECK(stream.uniform_int(1) == 0U);
      CHECK(stream.word() == base_words[index + 1]);
    }
  }

  SECTION("C8 mots nuls, borne 6 : quatre rejets, puis 1 et 3") {
    RandomStream stream = open_stream(v_zero);
    CHECK(stream.uniform_int(6) == 1U);
    CHECK(stream.uniform_int(6) == 3U);
    CHECK(stream.word() == 0xB6DCB596U);  // troisième mot du bloc qui suit V-zéro
  }

  SECTION("C8 mots maximaux : borne - 1") {
    for (const std::uint32_t bound : {1U, 6U, 1000U, 0xFFFFFFFFU}) {
      CAPTURE(bound);
      RandomStream stream = open_stream(v_max);
      CHECK(stream.uniform_int(bound) == bound - 1U);
    }
  }
}

TEST_CASE("C8 aleatoire - propriete - definition de l entier borne", "[core][aleatoire][C8]") {
  rc::prop("C8 résultat inférieur à la borne et égal à la définition, rejets compris", [] {
    Twins j = draw_twins();
    const std::uint32_t bound = *gen_bound().as("borne");
    for (int i = 0; i < 10; ++i) {
      const std::uint32_t expected = uniform_int_formula(j.words, bound);
      const std::uint32_t actual = j.draws.uniform_int(bound);
      RC_ASSERT(actual < bound);
      RC_ASSERT(actual == expected);
    }
    RC_ASSERT(j.draws.word() == j.words.word());
  });
}

// --- C9 : Bernoulli -----------------------------------------------------------------------------

TEST_CASE("C9 aleatoire - bernoulli - probabilites 0 et 1", "[core][aleatoire][C9]") {
  constexpr int count = 10000;

  SECTION("C9 probabilité 0 ou -0 : jamais vrai") {
    RandomStream stream = open_stream(base);
    int true_count = 0;
    for (int i = 0; i < count; ++i) {
      true_count += stream.bernoulli(0.0) ? 1 : 0;
      true_count += stream.bernoulli(-0.0) ? 1 : 0;
    }
    CHECK(true_count == 0);
    RandomStream zero_stream = open_stream(v_zero);
    CHECK_FALSE(zero_stream.bernoulli(0.0));
    CHECK_FALSE(zero_stream.bernoulli(-0.0));
  }

  SECTION("C9 probabilité 1 : toujours vrai") {
    RandomStream stream = open_stream(base);
    int true_count = 0;
    for (int i = 0; i < count; ++i) {
      true_count += stream.bernoulli(1.0) ? 1 : 0;
    }
    CHECK(true_count == count);
    RandomStream max_stream = open_stream(v_max);
    CHECK(max_stream.bernoulli(1.0));
  }

  SECTION("C9 au plus près de 0 et de 1") {
    RandomStream zero_stream = open_stream(v_zero);
    CHECK(zero_stream.bernoulli(std::numeric_limits<double>::denorm_min()));
    RandomStream max_stream = open_stream(v_max);
    CHECK_FALSE(max_stream.bernoulli(1.0 - 0x1p-53));
  }
}

TEST_CASE("C9 aleatoire - propriete - bernoulli compare un uniforme", "[core][aleatoire][C9]") {
  rc::prop("C9 bernoulli(q) = (uniforme < q)", [] {
    Twins j = draw_twins();
    for (int i = 0; i < 10; ++i) {
      // q = k × 2^-53, k de 0 à 2^53 : tout l'intervalle [0, 1], bornes comprises.
      const std::uint64_t k = *gen_field(53, 0).as("k");
      const bool complement = *rc::gen::arbitrary<bool>().as("complément à 1");
      const double near_zero = static_cast<double>(k) * 0x1p-53;
      const double q = complement ? 1.0 - near_zero : near_zero;
      const double u = uniform_formula(j.words);
      RC_LOG() << "q = " << to_text(q) << ", u = " << to_text(u) << '\n';
      RC_ASSERT(j.draws.bernoulli(q) == (u < q));
    }
  });

  rc::prop("C9 la comparaison est stricte : faux pour q = u, vrai pour le double suivant", [] {
    Twins j = draw_twins();
    RC_ASSERT_FALSE(j.draws.bernoulli(uniform_formula(j.words)));
    RC_ASSERT(j.draws.bernoulli(std::nextafter(uniform_formula(j.words), 2.0)));
  });
}

// --- C10 : normale ------------------------------------------------------------------------------

TEST_CASE("C10 aleatoire - propriete - formule de la normale", "[core][aleatoire][C10]") {
  rc::prop("C10 écart à la formule d'au plus 1e-13 × (|m| + 9 s)", [] {
    Twins j = draw_twins();
    // Nulles, ou de valeur absolue entre 1,001e-3 et 999,9 ; bornes 1000 ajoutées.
    const bool at_bounds = *rc::gen::inRange(0, 10).as("bornes si 0") == 0;
    const double m = at_bounds ? -1000.0 : *gen_coordinate<double>().as("m");
    const double s = at_bounds ? 1000.0 : std::abs(*gen_coordinate<double>().as("s"));
    for (int i = 0; i < 10; ++i) {
      const double u1 = uniform_formula(j.words);
      const double u2 = uniform_formula(j.words);
      const double z =
          std::sqrt(-2.0 * std::log(1.0 - u1)) * std::cos((2.0 * std::numbers::pi) * u2);
      const double expected = m + s * z;
      const double actual = j.draws.normal(m, s);
      RC_LOG() << "obtenu " << to_text(actual) << ", attendu " << to_text(expected) << '\n';
      RC_ASSERT(std::abs(actual - expected) <= 1e-13 * (std::abs(m) + 9.0 * s));
    }
  });

  rc::prop("C10 écart-type nul : exactement la moyenne", [] {
    Twins j = draw_twins();
    const double m = *gen_coordinate<double>().as("m");
    RC_ASSERT(j.draws.normal(m, 0.0) == m);
    RC_ASSERT(j.draws.normal(m, -0.0) == m);
  });
}

TEST_CASE("C10 aleatoire - normale - valeurs extremes", "[core][aleatoire][C10]") {
  SECTION("C10 mots nuls : exactement 0, sans signe négatif") {
    RandomStream stream = open_stream(v_zero);
    CHECK(is_positive_zero(stream.normal(0.0, 1.0)));
  }

  SECTION("C10 mots maximaux : 8,57 écarts-types") {
    RandomStream stream = open_stream(v_max);
    const double z = stream.normal(0.0, 1.0);
    CAPTURE(z);
    CHECK(std::abs(z - 8.571674348652905) <= 1e-12);
  }

  SECTION("C10 moyenne et écart-type au plus grand nombre fini : jamais NaN") {
    RandomStream stream = open_stream(base);
    int valid_count = 0;
    constexpr int count = 10000;
    for (int i = 0; i < count; ++i) {
      valid_count += std::isnan(stream.normal(max_double, max_double)) ? 0 : 1;
      valid_count += std::isnan(stream.normal(-max_double, max_double)) ? 0 : 1;
      valid_count += std::isnan(stream.normal(0.0, max_double)) ? 0 : 1;
    }
    CHECK(valid_count == 3 * count);
    RandomStream max_stream = open_stream(v_max);
    CHECK_FALSE(std::isnan(max_stream.normal(max_double, max_double)));
    RandomStream opposite = open_stream(v_max);
    CHECK_FALSE(std::isnan(opposite.normal(-max_double, max_double)));
    RandomStream zero_stream = open_stream(v_zero);
    CHECK_FALSE(std::isnan(zero_stream.normal(max_double, max_double)));
  }
}

// --- C11 : exponentielle ------------------------------------------------------------------------

TEST_CASE("C11 aleatoire - propriete - formule de l exponentielle", "[core][aleatoire][C11]") {
  rc::prop("C11 écart relatif à la formule d'au plus 1e-13, résultat positif ou nul", [] {
    Twins j = draw_twins();
    const int bound = *rc::gen::inRange(0, 20).as("bornes si 0 ou 1");
    // De 1,001e-6 à 9,999e5 ; bornes 1e-6 et 1e6 ajoutées.
    const double drawn = *gen_decimal<double>(-9, 2, false, false).as("taux tiré");
    const double rate = bound == 0 ? 1e-6 : (bound == 1 ? 1e6 : drawn);
    for (int i = 0; i < 10; ++i) {
      const double expected = (0.0 - std::log(1.0 - uniform_formula(j.words))) / rate;
      const double actual = j.draws.exponential(rate);
      RC_LOG() << "obtenu " << to_text(actual) << ", attendu " << to_text(expected) << '\n';
      RC_ASSERT(std::abs(actual - expected) <= 1e-13 * expected);
      RC_ASSERT(actual >= 0.0);
    }
  });
}

TEST_CASE("C11 aleatoire - exponentielle - valeurs extremes", "[core][aleatoire][C11]") {
  SECTION("C11 mots nuls : exactement 0, sans signe négatif") {
    RandomStream stream = open_stream(v_zero);
    CHECK(is_positive_zero(stream.exponential(1.0)));
  }

  SECTION("C11 mots maximaux : 36,7") {
    RandomStream stream = open_stream(v_max);
    const double x = stream.exponential(1.0);
    CAPTURE(x);
    CHECK(std::abs(x - 36.7368005696771) <= 1e-11);
  }
}

// --- C12 : Poisson ------------------------------------------------------------------------------

TEST_CASE("C12 aleatoire - poisson - moyenne nulle", "[core][aleatoire][C12]") {
  constexpr int count = 10000;
  RandomStream stream = open_stream(base);
  int zero_count = 0;
  for (int i = 0; i < count; ++i) {
    zero_count += stream.poisson(0.0) == 0U ? 1 : 0;
    zero_count += stream.poisson(-0.0) == 0U ? 1 : 0;
  }
  CHECK(zero_count == 2 * count);
  RandomStream max_stream = open_stream(v_max);
  CHECK(max_stream.poisson(0.0) == 0U);
  CHECK(max_stream.poisson(-0.0) == 0U);
}

TEST_CASE("C12 aleatoire - poisson - mots nuls", "[core][aleatoire][C12]") {
  constexpr int count = 10000;
  int zero_count = 0;
  for (int k = 1; k <= count; ++k) {
    RandomStream stream = open_stream(v_zero);
    zero_count += stream.poisson(static_cast<double>(k) / 1000.0) == 0U ? 1 : 0;
  }
  CHECK(zero_count == count);
  RandomStream tiny = open_stream(v_zero);
  CHECK(tiny.poisson(1e-300) == 0U);
}

// Une boucle sans fin dans poisson() bloquerait ce test (délai de ctest) au lieu de le faire
// échouer par un message : c'est la seule façon de constater la terminaison.
TEST_CASE("C12 aleatoire - poisson - mots maximaux et terminaison", "[core][aleatoire][C12]") {
  SECTION("C12 dix mille moyennes de 0,001 à 10 : au plus 64") {
    constexpr int count = 10000;
    int matching = 0;
    for (int k = 1; k <= count; ++k) {
      RandomStream stream = open_stream(v_max);
      matching += stream.poisson(static_cast<double>(k) / 1000.0) <= 64U ? 1 : 0;
    }
    CHECK(matching == count);
  }

  SECTION("C12 moyennes minuscules et moyenne 0,015 : au plus 64") {
    for (const double mean : {1e-300, 1e-17, 0.015}) {
      CAPTURE(mean);
      RandomStream stream = open_stream(v_max);
      CHECK(stream.poisson(mean) <= 64U);
    }
  }

  SECTION("C12 petites moyennes : le rang atteint, et non une borne arbitraire") {
    // L'arrêt se fait dès que le terme suivant ne change plus la somme : pour une moyenne d'au
    // plus 0,1, le terme de rang 11 (0,1^11 / 11!, soit 2,5e-19) est déjà bien trop petit.
    int matching = 0;
    for (int k = 1; k <= 100; ++k) {
      RandomStream stream = open_stream(v_max);
      matching += stream.poisson(static_cast<double>(k) / 1000.0) <= 12U ? 1 : 0;
    }
    CHECK(matching == 100);
  }

  SECTION("C12 moyenne 10 : au moins 40") {
    RandomStream stream = open_stream(v_max);
    const std::uint32_t x = stream.poisson(10.0);
    CHECK(x >= 40U);
    CHECK(x <= 64U);
  }
}
