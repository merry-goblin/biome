// SPDX-License-Identifier: MIT
// Hacheur d'état (tranche T0.7, interface H) : construction (C12), un seul bit (C13), ordre,
// longueur et frontières (C14), types et bits (C15).
//
// Les valeurs attendues viennent de la fiche de tranche, section 1, table H ; les huit sorties de
// SplitMix64 sont publiées (fiche « SplitMix64 et hacheur 64 bits », question 1). La construction
// est recalculée par le test, sur des mots de 64 bits, d'après le contrat.

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <ostream>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/hashing.hpp"

namespace {

using alife::core::StateHasher;

constexpr std::uint64_t splitmix_gamma = 0x9E37'79B9'7F4A'7C15U;

// --- Construction recalculée (fiche, section 1, « Choix de l'interface H ») ---------------------

/// Mélange de SplitMix64.
std::uint64_t mix_formula(std::uint64_t z) {
  z = (z ^ (z >> 30U)) * 0xBF58'476D'1CE4'E5B9U;
  z = (z ^ (z >> 27U)) * 0x94D0'49BB'1331'11EBU;
  return z ^ (z >> 31U);
}

/// Hash attendu d'une suite de mots.
std::uint64_t hash_formula(const std::vector<std::uint64_t>& words) {
  std::uint64_t h = 0;
  for (const std::uint64_t word : words) {
    h = mix_formula(h + splitmix_gamma + word);
  }
  return mix_formula(h + splitmix_gamma + std::uint64_t{words.size()});
}

/// Mot d'un entier signé de cette largeur (8 à 64 bits), donné par ses bits : extension du signe,
/// écrite sans aucune conversion signée.
std::uint64_t signed_word(std::uint64_t raw, unsigned width) {
  const std::uint64_t mask = ~std::uint64_t{0} >> (64U - width);
  const std::uint64_t bits = raw & mask;
  const bool negative = (bits >> (width - 1U)) != 0U;
  return negative ? (bits | ~mask) : bits;
}

// --- Suites hachées -----------------------------------------------------------------------------

/// Hash d'une suite d'au moins une valeur, de types quelconques, par le hacheur testé.
template <class... Types>
std::uint64_t hash_of(Types... values) {
  StateHasher hasher;
  (hasher.add(values), ...);
  return hasher.value();
}

/// Hash d'une suite de mots de 64 bits, par le hacheur testé.
std::uint64_t hash_of_words(const std::vector<std::uint64_t>& words) {
  StateHasher hasher;
  for (const std::uint64_t word : words) {
    hasher.add(word);
  }
  return hasher.value();
}

/// `double` et `float` donnés par leurs bits.
double double_from(std::uint64_t bits) {
  return std::bit_cast<double>(bits);
}

float float_from(std::uint32_t bits) {
  return std::bit_cast<float>(bits);
}

// Les deux NaN de la table H.
constexpr std::uint64_t positive_nan_bits = 0x7FF8'0000'0000'0000U;
constexpr std::uint64_t negative_nan_bits = 0xFFF8'0000'0000'0000U;

// --- Valeurs mêlées (fiche, section 1, « Invariants ») ------------------------------------------

/// Valeur de l'un des types acceptés, donnée par ses bits de poids faible.
struct Value {
  int kind{};  ///< 0 : bool ; 1 à 4 : signés de 8 à 64 bits ; 5 à 8 : non signés ; 9 et 10 : float
               ///< et double
  std::uint64_t raw{};
};

constexpr int kind_count = 11;

/// Pour RapidCheck : affichage d'un contre-exemple.
void showValue(const Value& value, std::ostream& stream) {  // NOLINT(readability-identifier-naming)
  constexpr std::array<const char*, kind_count> names{"bool", "i8",  "i16", "i32",   "i64",   "u8",
                                                      "u16",  "u32", "u64", "float", "double"};
  stream << names[static_cast<std::size_t>(value.kind)] << " de bits " << value.raw;
}

/// Mots remarquables (nul, tous les bits, bit de signe en 8, 32 et 64 bits) et mots quelconques,
/// petits aussi bien que grands, ou proches de 2^64.
rc::Gen<std::uint64_t> gen_word() {
  return rc::gen::resize(100, rc::gen::apply(
                                  [](int choice, int width, std::uint64_t raw) -> std::uint64_t {
                                    constexpr std::uint64_t all = ~std::uint64_t{0};
                                    const std::uint64_t smaller =
                                        raw & (all >> static_cast<unsigned>(64 - width));
                                    switch (choice) {
                                      case 0:
                                        return 0U;
                                      case 1:
                                        return all;
                                      case 2:
                                        return std::uint64_t{1} << 63U;
                                      case 3:
                                        return std::uint64_t{1} << 31U;
                                      case 4:
                                        return std::uint64_t{1} << 7U;
                                      case 5:
                                      case 6:
                                        return ~smaller;
                                      default:
                                        return smaller;
                                    }
                                  },
                                  rc::gen::inRange(0, 16), rc::gen::inRange(1, 65),
                                  rc::gen::arbitrary<std::uint64_t>()));
}

/// Bits d'un flottant sans NaN : un NaN devient fini par effacement du bit de poids fort de
/// l'exposant (les seuls NaN testés sont ceux de la table H).
std::uint32_t float_bits(std::uint64_t raw) {
  const auto bits = static_cast<std::uint32_t>(raw & 0xFFFF'FFFFU);
  const bool is_nan = (bits & 0x7FFF'FFFFU) > 0x7F80'0000U;
  return is_nan ? (bits & 0xBFFF'FFFFU) : bits;
}

std::uint64_t double_bits(std::uint64_t raw) {
  const bool is_nan = (raw & 0x7FFF'FFFF'FFFF'FFFFU) > 0x7FF0'0000'0000'0000U;
  return is_nan ? (raw & 0xBFFF'FFFF'FFFF'FFFFU) : raw;
}

/// Ajoute la valeur au hacheur testé, dans son type.
void add_value(StateHasher& hasher, const Value& value) {
  const std::uint64_t raw = value.raw;
  const auto bits8 = static_cast<std::uint8_t>(raw & 0xFFU);
  const auto bits16 = static_cast<std::uint16_t>(raw & 0xFFFFU);
  const auto bits32 = static_cast<std::uint32_t>(raw & 0xFFFF'FFFFU);
  switch (value.kind) {
    case 0:
      hasher.add((raw & 1U) != 0U);
      break;
    case 1:
      hasher.add(std::bit_cast<std::int8_t>(bits8));
      break;
    case 2:
      hasher.add(std::bit_cast<std::int16_t>(bits16));
      break;
    case 3:
      hasher.add(std::bit_cast<std::int32_t>(bits32));
      break;
    case 4:
      hasher.add(std::bit_cast<std::int64_t>(raw));
      break;
    case 5:
      hasher.add(bits8);
      break;
    case 6:
      hasher.add(bits16);
      break;
    case 7:
      hasher.add(bits32);
      break;
    case 8:
      hasher.add(raw);
      break;
    case 9:
      hasher.add(float_from(float_bits(raw)));
      break;
    default:
      hasher.add(double_from(double_bits(raw)));
      break;
  }
}

/// Mot de 64 bits que le contrat attribue à cette valeur.
std::uint64_t word_formula(const Value& value) {
  switch (value.kind) {
    case 0:
      return value.raw & 1U;
    case 1:
      return signed_word(value.raw, 8);
    case 2:
      return signed_word(value.raw, 16);
    case 3:
      return signed_word(value.raw, 32);
    case 4:
      return value.raw;
    case 5:
      return value.raw & 0xFFU;
    case 6:
      return value.raw & 0xFFFFU;
    case 7:
      return value.raw & 0xFFFF'FFFFU;
    case 8:
      return value.raw;
    case 9:
      return std::uint64_t{float_bits(value.raw)};
    default:
      return double_bits(value.raw);
  }
}

std::vector<std::uint64_t> words_formula(const std::vector<Value>& values) {
  std::vector<std::uint64_t> words;
  words.reserve(values.size());
  for (const Value& value : values) {
    words.push_back(word_formula(value));
  }
  return words;
}

std::uint64_t hash_of_values(const std::vector<Value>& values) {
  StateHasher hasher;
  for (const Value& value : values) {
    add_value(hasher, value);
  }
  return hasher.value();
}

rc::Gen<Value> gen_mixed_value() {
  return rc::gen::resize(
      100, rc::gen::apply([](int kind, std::uint64_t raw) { return Value{kind, raw}; },
                          rc::gen::inRange(0, kind_count), gen_word()));
}

/// Entier de `minimum` à `maximum`, tout l'intervalle dès le premier cas.
rc::Gen<int> gen_index(int minimum, int maximum) {
  return rc::gen::resize(100, rc::gen::inRange(minimum, maximum + 1));
}

/// Longueur de `minimum` à `maximum`, puis suite de cette longueur.
template <class T>
std::vector<T> draw_sequence(int minimum, int maximum, const rc::Gen<T>& gen) {
  const int length = *gen_index(minimum, maximum).as("longueur");
  return *rc::gen::container<std::vector<T>>(static_cast<std::size_t>(length), gen).as("suite");
}

/// Deux rangs différents d'une suite d'au moins deux valeurs.
std::pair<std::size_t, std::size_t> draw_two_indices(std::size_t size) {
  const auto n = static_cast<int>(size);
  const int first = *gen_index(0, n - 1).as("premier rang");
  const int offset = *gen_index(1, n - 1).as("écart");
  return {static_cast<std::size_t>(first), static_cast<std::size_t>((first + offset) % n)};
}

}  // namespace

// --- C12 : construction -------------------------------------------------------------------------

TEST_CASE("C12 T07 - sorties publiees de SplitMix64", "[core][hashing][C12]") {
  struct Row {
    std::uint64_t word;
    std::uint64_t output;
  };
  constexpr std::array<Row, 8> table{{
      {0x0965'D25F'376C'8410U, 6'457'827'717'110'365'317U},
      {0xC89F'563B'ED78'0116U, 3'203'168'211'198'807'973U},
      {0x7FFF'541F'82EB'9E12U, 9'817'491'932'198'370'423U},
      {0x60D4'9936'E3CE'7CB3U, 4'593'380'528'125'082'431U},
      {0x8ADF'C4CD'5F8A'70B9U, 16'408'922'859'458'223'821U},
      {0xED08'57AE'2ACE'C6D7U, 1'985'237'415'132'408'290U},
      {0x2C88'84EA'7881'F0DDU, 2'979'275'885'539'914'483U},
      {0x09C7'9AFF'73DF'4C27U, 13'511'426'838'097'143'398U},
  }};
  for (const Row& row : table) {
    CAPTURE(row.word);
    CHECK(hash_of(row.word) == row.output);
  }
}

TEST_CASE("C12 T07 - vecteurs maison", "[core][hashing][C12]") {
  SECTION("C12 suites d'entiers") {
    CHECK(StateHasher{}.value() == 0xE220'A839'7B1D'CDAFU);
    CHECK(hash_of(0) == 0x2A98'F501'AF37'E97FU);
    CHECK(hash_of(0, 0) == 0x9328'BE5E'FF96'922FU);
    CHECK(hash_of(0, 0, 0, 0, 0, 0, 0) == 0xB5FF'02FE'C26E'25C7U);
    CHECK(hash_of(1) == 0x86D6'FD95'3217'AE03U);
    CHECK(hash_of(true) == 0x86D6'FD95'3217'AE03U);
    CHECK(hash_of(1, 2) == 0x8BC4'4036'4068'FD88U);
    CHECK(hash_of(2, 1) == 0xA6AC'6A00'E3F5'01CCU);
    CHECK(hash_of(1, 2, 3) == 0xC392'F828'7629'21E5U);
    CHECK(hash_of(1'234'567) == 0x71AF'1D06'89CC'A354U);
  }

  SECTION("C12 bornes des types entiers") {
    constexpr std::uint64_t minus_one = 0x6863'1D79'EEAD'940DU;
    CHECK(hash_of(std::int8_t{-1}) == minus_one);
    CHECK(hash_of(std::int16_t{-1}) == minus_one);
    CHECK(hash_of(std::int32_t{-1}) == minus_one);
    CHECK(hash_of(std::int64_t{-1}) == minus_one);
    CHECK(hash_of(std::uint8_t{255}) == 0x53B5'AA07'7E9A'E6BDU);
    CHECK(hash_of(std::uint32_t{0xFFFF'FFFFU}) == 0x3336'FA28'8CD3'53A9U);
    CHECK(hash_of((std::numeric_limits<std::int64_t>::min)()) == 0x86F5'205C'BB1E'CA52U);
    CHECK(hash_of(std::uint64_t{0x61C8'8646'80B5'83EBU}) == 0x910A'2DEC'8902'5CC1U);
  }

  SECTION("C12 flottants") {
    CHECK(hash_of(1.0) == 0x2B0C'FCD4'C718'A206U);
    CHECK(hash_of(1.0F) == 0x6A58'5FF5'F491'7992U);
    CHECK(hash_of(-0.0) == 0x86F5'205C'BB1E'CA52U);
    CHECK(hash_of(-0.0F) == 0x7CCC'3D12'EF7F'FA71U);
    CHECK(hash_of(std::numeric_limits<double>::infinity()) == 0x8604'8B29'F75F'45E3U);
    CHECK(hash_of(double_from(positive_nan_bits)) == 0x4B5F'58E5'D600'E318U);
    CHECK(hash_of(double_from(negative_nan_bits)) == 0xAC33'DF6E'4059'BA1AU);
  }

  SECTION("C12 types mêlés") {
    CHECK(hash_of(std::int16_t{3}, std::int64_t{-2}, std::uint32_t{0xFFFF'FFFFU}, 0.5F, -2.5,
                  true) == 0xCAF4'F51D'5461'908EU);
  }
}

TEST_CASE("C12 T07 - lecture et copie", "[core][hashing][C12]") {
  constexpr std::uint64_t hash_1 = 0x86D6'FD95'3217'AE03U;
  constexpr std::uint64_t hash_1_2 = 0x8BC4'4036'4068'FD88U;
  constexpr std::uint64_t hash_1_2_3 = 0xC392'F828'7629'21E5U;

  SECTION("C12 lire le hash ne change pas la suite") {
    StateHasher hasher;
    CHECK(hasher.value() == 0xE220'A839'7B1D'CDAFU);
    hasher.add(1);
    CHECK(hasher.value() == hash_1);
    CHECK(hasher.value() == hash_1);
    hasher.add(2);
    CHECK(hasher.value() == hash_1_2);
    hasher.add(3);
    CHECK(hasher.value() == hash_1_2_3);
    CHECK(hasher.value() == hash_1_2_3);
  }

  SECTION("C12 une copie et l'original continuent chacun de leur côté") {
    StateHasher original;
    original.add(1);
    StateHasher copy{original};
    original.add(2);
    CHECK(original.value() == hash_1_2);
    CHECK(copy.value() == hash_1);
    copy.add(2);
    copy.add(3);
    CHECK(original.value() == hash_1_2);
    CHECK(copy.value() == hash_1_2_3);

    copy = original;
    original.add(3);
    CHECK(copy.value() == hash_1_2);
    CHECK(original.value() == hash_1_2_3);
  }

  SECTION("C12 deux hacheurs employés en alternance ne se mêlent pas") {
    StateHasher a;
    StateHasher b;
    a.add(1);
    b.add(2);
    a.add(2);
    b.add(1);
    CHECK(a.value() == hash_1_2);
    CHECK(b.value() == 0xA6AC'6A00'E3F5'01CCU);
  }
}

TEST_CASE("C12 T07 - propriete - construction recalculee", "[core][hashing][C12]") {
  // Le mélange du test est d'abord contrôlé sur les sorties publiées : la k-ième sortie de
  // SplitMix64 vaut mix_formula(graine + k × gamma).
  constexpr std::array<std::uint64_t, 5> outputs_a{
      6'457'827'717'110'365'317U, 3'203'168'211'198'807'973U, 9'817'491'932'198'370'423U,
      4'593'380'528'125'082'431U, 16'408'922'859'458'223'821U};
  constexpr std::array<std::uint64_t, 3> outputs_b{
      1'985'237'415'132'408'290U, 2'979'275'885'539'914'483U, 13'511'426'838'097'143'398U};
  std::uint64_t state = 1'234'567U;
  for (const std::uint64_t output : outputs_a) {
    state += splitmix_gamma;
    REQUIRE(mix_formula(state) == output);
  }
  state = 1'477'776'061'723'855'037U;
  for (const std::uint64_t output : outputs_b) {
    state += splitmix_gamma;
    REQUIRE(mix_formula(state) == output);
  }

  rc::prop("C12 hash d'une suite de 0 à 50 valeurs mêlées = construction de la fiche", [] {
    const std::vector<Value> values = draw_sequence(0, 50, gen_mixed_value());
    RC_ASSERT(hash_of_values(values) == hash_formula(words_formula(values)));
  });

  rc::prop("C12 de même en lisant le hash après chaque ajout", [] {
    const std::vector<Value> values = draw_sequence(0, 50, gen_mixed_value());
    StateHasher hasher;
    std::vector<std::uint64_t> words;
    RC_ASSERT(hasher.value() == hash_formula(words));
    for (const Value& value : values) {
      add_value(hasher, value);
      words.push_back(word_formula(value));
      RC_ASSERT(hasher.value() == hash_formula(words));
    }
  });
}

// --- C13 : un seul bit --------------------------------------------------------------------------

namespace {

/// Nombre de bits (parmi 64 × longueur) dont l'inversion laisse le hash inchangé.
std::size_t swaps_without_effect(std::vector<std::uint64_t> words) {
  const std::uint64_t reference = hash_of_words(words);
  std::size_t anomalies = 0;
  for (std::uint64_t& word : words) {
    for (unsigned index = 0; index < 64U; ++index) {
      const std::uint64_t bit = std::uint64_t{1} << index;
      word ^= bit;
      anomalies += hash_of_words(words) == reference ? 1U : 0U;
      word ^= bit;
    }
  }
  return anomalies;
}

}  // namespace

TEST_CASE("C13 T07 - un seul bit - suites de 1 a 24 mots", "[core][hashing][C13]") {
  SECTION("C13 mots nuls") {
    for (std::size_t length = 1; length <= 24; ++length) {
      CAPTURE(length);
      CHECK(swaps_without_effect(std::vector<std::uint64_t>(length, 0U)) == 0U);
    }
  }

  SECTION("C13 mots quelconques") {
    // Suite fixe : mots 1, 1 + g, 1 + 2g… avec g = gamma.
    std::vector<std::uint64_t> words;
    for (std::size_t length = 1; length <= 24; ++length) {
      CAPTURE(length);
      words.push_back(words.empty() ? 1U : words.back() + splitmix_gamma);
      CHECK(swaps_without_effect(words) == 0U);
    }
  }
}

TEST_CASE("C13 T07 - propriete - une seule valeur differente", "[core][hashing][C13]") {
  rc::prop("C13 inverser n'importe quel bit d'une suite de 1 à 24 mots change le hash",
           [] { RC_ASSERT(swaps_without_effect(draw_sequence(1, 24, gen_word())) == 0U); });

  rc::prop("C13 remplacer une seule valeur par une autre change le hash", [] {
    std::vector<Value> values = draw_sequence(1, 24, gen_mixed_value());
    const std::uint64_t reference = hash_of_values(values);
    const auto index =
        static_cast<std::size_t>(*gen_index(0, static_cast<int>(values.size()) - 1).as("rang"));
    const std::uint64_t old_word = word_formula(values[index]);
    Value other = *gen_mixed_value().as("autre valeur");
    if (word_formula(other) == old_word) {  // même mot, donc même hash : on en prend un voisin
      other = Value{8, old_word ^ 1U};
    }
    values[index] = other;
    RC_ASSERT(hash_of_values(values) != reference);
  });
}

// --- C14 : ordre, longueur, frontières ----------------------------------------------------------

TEST_CASE("C14 T07 - ordre longueur et frontieres", "[core][hashing][C14]") {
  SECTION("C14 l'ordre compte") {
    CHECK(hash_of(1, 2) != hash_of(2, 1));
    CHECK(hash_of(0, 1) != hash_of(1, 0));
    CHECK(hash_of(1.0, -1.0) != hash_of(-1.0, 1.0));
  }

  SECTION("C14 suites de 0 à 1 000 zéros, toutes différentes") {
    StateHasher hasher;
    std::vector<std::uint64_t> hashes{hasher.value()};
    for (int i = 0; i < 1000; ++i) {
      hasher.add(0);
      hashes.push_back(hasher.value());
    }
    std::sort(hashes.begin(), hashes.end());
    const auto end = std::unique(hashes.begin(), hashes.end());
    CHECK(end - hashes.begin() == 1001);
  }

  SECTION("C14 la suite vide et une valeur qui laisse l'état nul") {
    CHECK(StateHasher{}.value() != hash_of(std::uint64_t{0x61C8'8646'80B5'83EBU}));
  }

  SECTION("C14 deux entiers de 32 bits et l'entier de 64 bits qui les réunit") {
    constexpr std::uint32_t low = 0x89AB'CDEFU;
    constexpr std::uint32_t high = 0x0123'4567U;
    constexpr std::uint64_t combined = 0x0123'4567'89AB'CDEFU;
    CHECK(hash_of(low, high) != hash_of(combined));
    CHECK(hash_of(high, low) != hash_of(combined));
    CHECK(hash_of(std::uint32_t{1}, std::uint32_t{0}) != hash_of(std::uint64_t{1}));
    CHECK(hash_of(std::uint32_t{0}, std::uint32_t{0}) != hash_of(std::uint64_t{0}));
  }

  SECTION("C14 [1, 2] [3] et [1] [2, 3], avec la taille avant les éléments") {
    CHECK(hash_of(2, 1, 2, 1, 3) != hash_of(1, 1, 2, 2, 3));
  }

  SECTION("C14 les mêmes listes sans les tailles : même hash, d'où la règle") {
    StateHasher first;
    for (const int element : std::vector<int>{1, 2}) {
      first.add(element);
    }
    for (const int element : std::vector<int>{3}) {
      first.add(element);
    }
    StateHasher second;
    for (const int element : std::vector<int>{1}) {
      second.add(element);
    }
    for (const int element : std::vector<int>{2, 3}) {
      second.add(element);
    }
    CHECK(first.value() == second.value());
    CHECK(first.value() == 0xC392'F828'7629'21E5U);  // table H : 1, 2, 3
  }
}

TEST_CASE("C14 T07 - propriete - ordre et frontieres", "[core][hashing][C14]") {
  // Seulement presque sûr (une exception sur 2^64) ; la graine étant fixe, le résultat est
  // toujours le même.
  rc::prop("C14 échanger deux valeurs différentes change le hash", [] {
    std::vector<Value> values = draw_sequence(2, 24, gen_mixed_value());
    const auto [i, j] = draw_two_indices(values.size());
    if (word_formula(values[i]) == word_formula(values[j])) {  // les rendre différentes
      values[j] = Value{8, word_formula(values[i]) ^ 1U};
    }
    const std::uint64_t reference = hash_of_values(values);
    std::swap(values[i], values[j]);
    RC_ASSERT(hash_of_values(values) != reference);
  });

  rc::prop("C14 deux entiers de 32 bits et l'entier de 64 bits qui les réunit", [] {
    const std::uint64_t combined = *gen_word().as("entier de 64 bits");
    const auto low = static_cast<std::uint32_t>(combined & 0xFFFF'FFFFU);
    const auto high = static_cast<std::uint32_t>(combined >> 32U);
    RC_ASSERT(hash_of(low, high) != hash_of(combined));
    RC_ASSERT(hash_of(high, low) != hash_of(combined));
  });
}

// --- C15 : types et bits ------------------------------------------------------------------------

namespace {

template <class... Types>
struct List {};

/// Tous les types entiers du contrat. `long` : 32 bits sous Windows, 64 sous Linux.
using Integers = List<std::int8_t, std::int16_t, std::int32_t, std::int64_t, long, long long,
                      std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t, unsigned long,
                      unsigned long long, std::size_t>;

/// Hash de cette valeur dans le type T.
template <class T, class Number>
std::uint64_t hash_as(Number number) {
  return hash_of(static_cast<T>(number));
}

/// Nombre de types de la liste qui peuvent représenter ce nombre.
template <class... Types, class Number>
int possible_types(List<Types...> /*types*/, Number number) {
  return ((std::in_range<Types>(number) ? 1 : 0) + ...);
}

/// Parmi eux, nombre de types qui donnent ce hash.
template <class... Types, class Number>
int matching_types(List<Types...> /*types*/, Number number, std::uint64_t expected) {
  return ((std::in_range<Types>(number) && hash_as<Types>(number) == expected ? 1 : 0) + ...);
}

}  // namespace

TEST_CASE("C15 T07 - meme entier et meme hash dans tous les types", "[core][hashing][C15]") {
  struct Row {
    std::int64_t number;
    std::uint64_t hash;  // table H
    int types;           // types capables de représenter le nombre
  };
  // Dernière colonne : -1 dans les 6 types signés ; 255 dans tous sauf int8 ; 1 234 567 dans tous
  // sauf ceux de 8 et 16 bits.
  constexpr std::array<Row, 5> table{{
      {-1, 0x6863'1D79'EEAD'940DU, 6},
      {0, 0x2A98'F501'AF37'E97FU, 13},
      {1, 0x86D6'FD95'3217'AE03U, 13},
      {255, 0x53B5'AA07'7E9A'E6BDU, 12},
      {1'234'567, 0x71AF'1D06'89CC'A354U, 9},
  }};
  for (const Row& row : table) {
    CAPTURE(row.number);
    CHECK(possible_types(Integers{}, row.number) == row.types);
    CHECK(matching_types(Integers{}, row.number, row.hash) == row.types);
  }

  SECTION("C15 2^32 - 1, sur 32 bits non signés et sur 64 bits") {
    constexpr std::uint64_t expected = 0x3336'FA28'8CD3'53A9U;
    CHECK(hash_of(std::uint32_t{0xFFFF'FFFFU}) == expected);
    CHECK(hash_of(std::int64_t{0xFFFF'FFFF}) == expected);
    CHECK(hash_of(std::uint64_t{0xFFFF'FFFFU}) == expected);
  }

  SECTION("C15 vrai vaut 1, faux vaut 0") {
    CHECK(hash_of(true) == 0x86D6'FD95'3217'AE03U);
    CHECK(hash_of(false) == 0x2A98'F501'AF37'E97FU);
  }
}

TEST_CASE("C15 T07 - bits bruts", "[core][hashing][C15]") {
  SECTION("C15 -1 et 255, sur 8 bits, diffèrent") {
    CHECK(hash_of(std::int8_t{-1}) != hash_of(std::uint8_t{255}));
  }

  SECTION("C15 -0 et +0 diffèrent") {
    CHECK(hash_of(-0.0) != hash_of(0.0));
    CHECK(hash_of(-0.0F) != hash_of(0.0F));
    CHECK(hash_of(0.0) == 0x2A98'F501'AF37'E97FU);  // mêmes bits que l'entier 0
    CHECK(hash_of(0.0F) == 0x2A98'F501'AF37'E97FU);
  }

  SECTION("C15 deux NaN de bits différents diffèrent") {
    CHECK(hash_of(double_from(positive_nan_bits)) != hash_of(double_from(negative_nan_bits)));
  }

  SECTION("C15 1 en float et 1 en double diffèrent") {
    CHECK(hash_of(1.0F) != hash_of(1.0));
  }
}

TEST_CASE("C15 T07 - propriete - types entiers", "[core][hashing][C15]") {
  rc::prop("C15 un entier signé : même hash dans tous les types qui le contiennent", [] {
    const unsigned width = 8U << static_cast<unsigned>(*gen_index(0, 3).as("log2 des octets"));
    const std::uint64_t word = signed_word(*gen_word().as("bits"), width);
    const auto number = std::bit_cast<std::int64_t>(word);
    const int possible = possible_types(Integers{}, number);
    RC_LOG() << "nombre " << number << ", types " << possible << '\n';
    RC_ASSERT(possible >= 2);  // au moins int64_t et long long
    RC_ASSERT(matching_types(Integers{}, number, hash_formula({word})) == possible);
  });

  rc::prop("C15 un entier non signé : même hash dans tous les types qui le contiennent", [] {
    const unsigned width = 8U << static_cast<unsigned>(*gen_index(0, 3).as("log2 des octets"));
    const std::uint64_t number = *gen_word().as("bits") & (~std::uint64_t{0} >> (64U - width));
    const int possible = possible_types(Integers{}, number);
    RC_LOG() << "nombre " << number << ", types " << possible << '\n';
    RC_ASSERT(possible >= 3);  // au moins uint64_t, unsigned long long et size_t
    RC_ASSERT(matching_types(Integers{}, number, hash_formula({number})) == possible);
  });
}

TEST_CASE("C15 T07 - propriete - signe de deux double", "[core][hashing][C15]") {
  rc::prop("C15 changer le signe de deux double d'une suite change le hash", [] {
    std::vector<std::uint64_t> sequence = draw_sequence(2, 24, gen_word());
    for (std::uint64_t& bits : sequence) {
      bits = double_bits(bits);
    }
    const auto [i, j] = draw_two_indices(sequence.size());
    const auto compute_hash = [&sequence] {
      StateHasher hasher;
      for (const std::uint64_t bits : sequence) {
        hasher.add(double_from(bits));
      }
      return hasher.value();
    };
    const std::uint64_t reference = compute_hash();
    constexpr std::uint64_t sign_bit = std::uint64_t{1} << 63U;
    sequence[i] ^= sign_bit;
    sequence[j] ^= sign_bit;
    RC_ASSERT(compute_hash() != reference);
  });
}
