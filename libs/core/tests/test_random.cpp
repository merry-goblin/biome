// SPDX-License-Identifier: MIT
// Aléatoire à compteur (tranche T0.6, interface A) : vecteurs publiés vus par Random (C1),
// répartition des champs (C2), limites (C3), suite des mots (C4), fin du flux (C5), consommation
// (C13), copie, déplacement et typage (C16), usages figés (C17), paramètres invalides (C19).
//
// Toutes les valeurs hexadécimales viennent de la fiche de tranche, section 1, tables V et E.

#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/entity_id.hpp"
#include "alife/core/philox.hpp"
#include "alife/core/random.hpp"
#include "random_helpers.hpp"
#include "test_helpers.hpp"

namespace {

using alife::core::EntityId;
using alife::core::philox4x32_10;
using alife::core::PhiloxBlock;
using alife::core::PhiloxKey;
using alife::core::Random;
using alife::core::RandomStream;
using alife::core::StepNumber;
using alife::core::Usage;
using alife::core::tests::Arguments;
using alife::core::tests::base;
using alife::core::tests::base_words;
using alife::core::tests::counter_formula;
using alife::core::tests::draw_arguments;
using alife::core::tests::draw_snapshot;
using alife::core::tests::key_formula;
using alife::core::tests::last_block;
using alife::core::tests::last_block_words;
using alife::core::tests::open_stream;
using alife::core::tests::read_block;
using alife::core::tests::skip;
using alife::core::tests::Snapshot;
using alife::core::tests::v_max;
using alife::core::tests::v_zero;

constexpr double infinity = std::numeric_limits<double>::infinity();
constexpr double quiet_nan = std::numeric_limits<double>::quiet_NaN();

/// Un tirage dont le nombre de mots pris est fixe, avec des paramètres valides.
struct DrawMethod {
  const char* name;
  void (*draw)(RandomStream&);
  std::uint32_t words;
};

/// Table D, colonne « Mots pris ». Les entiers choisis ne rejettent aucun mot du flux de base
/// (6 : table E ; 1 et 2^31 : jamais de rejet).
constexpr std::array<DrawMethod, 16> draws{{
    {"word", [](RandomStream& f) { static_cast<void>(f.word()); }, 1},
    {"uniform", [](RandomStream& f) { static_cast<void>(f.uniform()); }, 2},
    {"uniformf", [](RandomStream& f) { static_cast<void>(f.uniformf()); }, 1},
    {"uniform_int(1)", [](RandomStream& f) { static_cast<void>(f.uniform_int(1)); }, 1},
    {"uniform_int(6)", [](RandomStream& f) { static_cast<void>(f.uniform_int(6)); }, 1},
    {"uniform_int(2^31)", [](RandomStream& f) { static_cast<void>(f.uniform_int(0x80000000U)); },
     1},
    {"bernoulli(0,3)", [](RandomStream& f) { static_cast<void>(f.bernoulli(0.3)); }, 2},
    {"bernoulli(0)", [](RandomStream& f) { static_cast<void>(f.bernoulli(0.0)); }, 2},
    {"bernoulli(1)", [](RandomStream& f) { static_cast<void>(f.bernoulli(1.0)); }, 2},
    {"normal(0, 1)", [](RandomStream& f) { static_cast<void>(f.normal(0.0, 1.0)); }, 4},
    {"normal(5, 0)", [](RandomStream& f) { static_cast<void>(f.normal(5.0, 0.0)); }, 4},
    {"exponential(1)", [](RandomStream& f) { static_cast<void>(f.exponential(1.0)); }, 2},
    {"exponential(1e6)", [](RandomStream& f) { static_cast<void>(f.exponential(1e6)); }, 2},
    {"poisson(3)", [](RandomStream& f) { static_cast<void>(f.poisson(3.0)); }, 2},
    {"poisson(0)", [](RandomStream& f) { static_cast<void>(f.poisson(0.0)); }, 2},
    {"poisson(10)", [](RandomStream& f) { static_cast<void>(f.poisson(10.0)); }, 2},
}};

/// Tout tirage valide lève std::overflow_error, à chaque appel.
void check_exhausted(RandomStream& stream) {
  for (int repeat = 0; repeat < 2; ++repeat) {
    for (const DrawMethod& draw_method : draws) {
      CAPTURE(repeat, draw_method.name);
      CHECK_THROWS_AS(draw_method.draw(stream), std::overflow_error);
    }
  }
}

}  // namespace

// --- C1 : vecteurs publiés, par l'interface Random ----------------------------------------------

TEST_CASE("C1 aleatoire - vecteurs publies par les flux", "[core][random][C1]") {
  SECTION("C1 V1 : flux du monde, tous les champs nuls") {
    RandomStream stream = Random{0}.world_stream(static_cast<Usage>(0), StepNumber{0}, 0);
    CHECK(read_block(stream) == PhiloxBlock{0x6627E8D5U, 0xE169C58DU, 0xBC57AC4CU, 0x9B00DBD8U});
  }

  SECTION("C1 V2 : tous les champs à leur maximum") {
    RandomStream stream =
        Random{0xFFFFFFFFFFFFFFFFULL}.stream(EntityId{0xFFFFFFFFFFULL}, static_cast<Usage>(255),
                                             StepNumber{0xFFFFFFFFFFFFULL}, 0xFFFFFFFFU);
    CHECK(read_block(stream) == PhiloxBlock{0x408F276DU, 0x41C83B0EU, 0xA20BC7C6U, 0x6D5451FDU});
  }

  SECTION("C1 V3 : chiffres de pi") {
    RandomStream stream =
        Random{0x299F31D0A4093822ULL}.stream(EntityId{0x7073441319ULL}, static_cast<Usage>(3),
                                             StepNumber{0x8A2E85A308D3ULL}, 0x243F6A88U);
    CHECK(read_block(stream) == PhiloxBlock{0xD16CFE09U, 0x94FDCCEBU, 0x5001E420U, 0x24126EA1U});
  }
}

// --- C2 : répartition des champs ----------------------------------------------------------------

TEST_CASE("C2 aleatoire - vecteurs maison", "[core][random][C2]") {
  struct TestVector {
    const char* name{};
    Arguments arguments{};
    PhiloxBlock counter{};
    PhiloxBlock block{};
  };
  constexpr Usage test_usage = Usage::Test;
  constexpr std::uint64_t one = 1;
  constexpr std::array<TestVector, 15> test_vectors{{
      {"V-a",
       {1, 1, test_usage, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF000000U},
       {0x439F79A6U, 0x144380D1U, 0x27CAFB80U, 0xA7BEF722U}},
      {"V-b",
       {1 + (one << 32U), 1, test_usage, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF000000U},
       {0x921B7EE6U, 0x0E3CFC79U, 0x89752CD2U, 0x136F1846U}},
      {"V-c",
       {1 + (one << 63U), 1, test_usage, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF000000U},
       {0xB1B89D09U, 0x07382970U, 0xB8EB89F5U, 0x9E0AA196U}},
      {"V-d",
       {1, 2, test_usage, 0, 0},
       {0U, 0U, 0x00020000U, 0xFF000000U},
       {0x64B1247DU, 0xEA21123EU, 0x0047076EU, 0x42637089U}},
      {"V-e",
       {1, 1 + (one << 16U), test_usage, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF000001U},
       {0x8DFD2547U, 0x53B88552U, 0xD5B511BDU, 0x7EA9C1A1U}},
      {"V-f",
       {1, 1 + (one << 39U), test_usage, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF800000U},
       {0xD8900F84U, 0xB2FA0B16U, 0xA59A102AU, 0xDD2C130FU}},
      {"V-g",
       {1, 1, static_cast<Usage>(254), 0, 0},
       {0U, 0U, 0x00010000U, 0xFE000000U},
       {0x1F5CC725U, 0xAD9084A8U, 0xA7332DD8U, 0x15358808U}},
      {"V-h",
       {1, 1, test_usage, 1, 0},
       {0U, 1U, 0x00010000U, 0xFF000000U},
       {0x733D9142U, 0x5203564FU, 0xA5CB7378U, 0xE60F594FU}},
      {"V-i",
       {1, 1, test_usage, one << 32U, 0},
       {0U, 0U, 0x00010001U, 0xFF000000U},
       {0x4623AD9EU, 0x1F39EE2FU, 0xED86320AU, 0xFF262156U}},
      {"V-j",
       {1, 1, test_usage, one << 47U, 0},
       {0U, 0U, 0x00018000U, 0xFF000000U},
       {0xAE9E4E60U, 0xCAA7BD69U, 0x68140BBDU, 0xBB8739DDU}},
      {"V-k",
       {1, 1, test_usage, 0, 1},
       {1U, 0U, 0x00010000U, 0xFF000000U},
       {0x45F03892U, 0xE98B4B72U, 0xCCF791C6U, 0x0C9C1EE8U}},
      {"V-l",
       {1, 1, test_usage, 0, 0xFFFFFFFFU},
       {0xFFFFFFFFU, 0U, 0x00010000U, 0xFF000000U},
       {0x0C7BF0A2U, 0x1A119353U, 0x0C29E13FU, 0xF541F931U}},
      {"V-n",
       {0x0123456789ABCDEFULL, 0x123456789AULL, static_cast<Usage>(2), 0xFEDCBA987654ULL,
        0x89ABCDEFU},
       {0x89ABCDEFU, 0xBA987654U, 0x789AFEDCU, 0x02123456U},
       {0x33D9DA5EU, 0xD35ABAA5U, 0x391E7258U, 0x039356DAU}},
      {"V-max",
       v_max,
       {0x9DEDE39BU, 0x05576FF7U, 0x5B78DAA5U, 0xFFE21A4DU},
       {0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU}},
      {"V-zéro", v_zero, {0x969BD4E4U, 0x22788428U, 0x1448825FU, 0xFF1DBBA9U}, {0U, 0U, 0U, 0U}},
  }};

  for (const TestVector& test_vector : test_vectors) {
    DYNAMIC_SECTION("C2 " << test_vector.name) {
      CHECK(philox4x32_10(test_vector.counter, key_formula(test_vector.arguments.seed)) ==
            test_vector.block);
      CHECK(counter_formula(test_vector.arguments) == test_vector.counter);
      RandomStream stream = open_stream(test_vector.arguments);
      CHECK(read_block(stream) == test_vector.block);
    }
  }

  SECTION("C2 V-m : flux du monde") {
    const PhiloxBlock block{0x5DC67DBFU, 0x5B8E4922U, 0x7CBF52A1U, 0x7E4A029DU};
    CHECK(philox4x32_10({0U, 0U, 0U, 0xFF000000U}, {1U, 0U}) == block);
    RandomStream stream = Random{1}.world_stream(Usage::Test, StepNumber{0}, 0);
    CHECK(read_block(stream) == block);
  }

  SECTION("C2 bloc qui suit V-zéro") {
    RandomStream stream = open_stream(v_zero);
    CHECK(read_block(stream) == PhiloxBlock{0U, 0U, 0U, 0U});
    CHECK(read_block(stream) == PhiloxBlock{0x36E4D6BFU, 0x867D370AU, 0xB6DCB596U, 0xA2938C9DU});
  }
}

TEST_CASE("C2 aleatoire - propriete - repartition des champs", "[core][random][C2]") {
  rc::prop("C2 flux d'une entité : bloc Philox du compteur et de la clé de la table B", [] {
    const Arguments a = draw_arguments(0);
    RandomStream stream = open_stream(a);
    RC_ASSERT(read_block(stream) == philox4x32_10(counter_formula(a), key_formula(a.seed)));
  });

  rc::prop("C2 flux du monde : même compteur, champ entité nul", [] {
    Arguments a = draw_arguments(0);
    a.entity = 0;
    RandomStream stream = Random{a.seed}.world_stream(a.usage, StepNumber{a.step}, a.block);
    RC_ASSERT(read_block(stream) == philox4x32_10(counter_formula(a), key_formula(a.seed)));
  });
}

TEST_CASE("C2 aleatoire - propriete - un champ change et le bloc change", "[core][random][C2]") {
  // Un seul bit d'un seul champ est inversé : un champ tronqué laisserait le bloc identique.
  // Entité, usage, pas, bloc : certain (bijection). Graine : presque sûr (fiche).
  rc::prop("C2 inverser un bit d'un champ change le bloc tiré", [] {
    const Arguments a = draw_arguments(0);
    Arguments other = a;
    const int field = *rc::gen::inRange(0, 5).as("champ");
    constexpr std::array<int, 5> widths{64, 40, 8, 48, 32};
    const int index = *rc::gen::inRange(0, widths[static_cast<std::size_t>(field)]).as("bit");
    const std::uint64_t bit = std::uint64_t{1} << static_cast<unsigned>(index);
    switch (field) {
      case 0:
        other.seed ^= bit;
        break;
      case 1:
        other.entity ^= bit;
        if (other.entity == 0U) {  // 0 n'est pas une entité : on prend une voisine
          other.entity = a.entity == 1U ? 2U : 1U;
        }
        break;
      case 2:
        other.usage = static_cast<Usage>(
            static_cast<std::uint8_t>(static_cast<std::uint64_t>(a.usage) ^ bit));
        break;
      case 3:
        other.step ^= bit;
        break;
      default:
        other.block ^= static_cast<std::uint32_t>(bit);
        break;
    }
    RandomStream stream = open_stream(a);
    RandomStream other_stream = open_stream(other);
    RC_ASSERT(read_block(stream) != read_block(other_stream));
  });
}

// --- C3 : limites -------------------------------------------------------------------------------

// Passe dès la porte : constantes de l'en-tête.
TEST_CASE("C3 aleatoire - limites publiees", "[core][random][C3]") {
  CHECK(Random::max_entity == EntityId{1099511627775ULL});     // 2^40 - 1
  CHECK(Random::max_step_number.value == 281474976710655ULL);  // 2^48 - 1
  CHECK(RandomStream::max_poisson_mean == 10.0);               // table D
}

TEST_CASE("C3 aleatoire - valeurs acceptees et refusees", "[core][random][C3]") {
  const Random random{1};
  constexpr std::uint64_t max_entity = 0xFFFFFFFFFFULL;
  constexpr std::uint64_t max_step_number = 0xFFFFFFFFFFFFULL;
  constexpr std::uint64_t maximum = 0xFFFFFFFFFFFFFFFFULL;

  SECTION("C3 les plus grandes valeurs sont acceptées") {
    CHECK_NOTHROW(random.stream(EntityId{max_entity}, Usage::Test, StepNumber{0}));
    CHECK_NOTHROW(random.stream(EntityId{1}, Usage::Test, StepNumber{max_step_number}));
    CHECK_NOTHROW(random.stream(EntityId{max_entity}, Usage::Test, StepNumber{max_step_number}));
    CHECK_NOTHROW(random.world_stream(Usage::Test, StepNumber{max_step_number}));
  }

  SECTION("C3 entité trop grande") {
    for (const std::uint64_t entity :
         {max_entity + 1, max_entity + 2, std::uint64_t{1} << 63U, maximum}) {
      CAPTURE(entity);
      CHECK_THROWS_AS(random.stream(EntityId{entity}, Usage::Test, StepNumber{0}),
                      std::out_of_range);
    }
  }

  SECTION("C3 numéro de pas trop grand") {
    for (const std::uint64_t step :
         {max_step_number + 1, max_step_number + 2, std::uint64_t{1} << 63U, maximum}) {
      CAPTURE(step);
      CHECK_THROWS_AS(random.stream(EntityId{1}, Usage::Test, StepNumber{step}), std::out_of_range);
      CHECK_THROWS_AS(random.world_stream(Usage::Test, StepNumber{step}), std::out_of_range);
    }
  }

  SECTION("C3 entité 0, « aucune entité »") {
    CHECK_THROWS_AS(random.stream(EntityId{0}, Usage::Test, StepNumber{0}), std::invalid_argument);
    CHECK_THROWS_AS(random.stream(EntityId{}, Usage::Climate, StepNumber{1}, 5),
                    std::invalid_argument);
  }
}

// --- C4 : suite des mots ------------------------------------------------------------------------

TEST_CASE("C4 aleatoire - blocs successifs du flux de base", "[core][random][C4]") {
  RandomStream stream = open_stream(base);
  std::array<std::uint32_t, 12> words{};
  for (std::uint32_t& word : words) {
    word = stream.word();
  }
  CHECK(words == base_words);

  SECTION("C4 le premier bloc vaut 0 par défaut") {
    RandomStream by_default = Random{1}.stream(EntityId{1}, Usage::Test, StepNumber{0});
    CHECK(by_default.word() == base_words[0]);
    RandomStream world = Random{1}.world_stream(Usage::Test, StepNumber{0});
    CHECK(world.word() == 0x5DC67DBFU);  // V-m
  }
}

TEST_CASE("C4 aleatoire - propriete - acces direct a un bloc", "[core][random][C4]") {
  rc::prop("C4 le flux ouvert au bloc b est la suite du flux ouvert au bloc 0", [] {
    Arguments a = draw_arguments(0);
    const auto b = static_cast<std::uint32_t>(*rc::gen::inRange(0, 101).as("b"));
    a.block = 0;
    RandomStream from_zero = open_stream(a);
    skip(from_zero, 4U * b);
    a.block = b;
    RandomStream direct = open_stream(a);
    for (int i = 0; i < 10; ++i) {
      RC_ASSERT(direct.word() == from_zero.word());
    }
  });
}

TEST_CASE("C4 aleatoire - propriete - memes arguments et memes tirages", "[core][random][C4]") {
  rc::prop("C4 deux flux, deux sources de même graine, une source copiée", [] {
    const Arguments a = draw_arguments(100);
    const Random source{a.seed};
    const Random twin{a.seed};
    const Random copy{source};
    Random assigned{a.seed ^ 1U};
    assigned = source;
    const auto open_from = [&a](const Random& random) {
      return random.stream(EntityId{a.entity}, a.usage, StepNumber{a.step}, a.block);
    };
    RandomStream f1 = open_from(source);
    RandomStream f2 = open_from(source);
    RandomStream f3 = open_from(twin);
    RandomStream f4 = open_from(copy);
    RandomStream f5 = open_from(assigned);
    for (int i = 0; i < 3; ++i) {
      const Snapshot expected = draw_snapshot(f1);
      RC_ASSERT(draw_snapshot(f2) == expected);
      RC_ASSERT(draw_snapshot(f3) == expected);
      RC_ASSERT(draw_snapshot(f4) == expected);
      RC_ASSERT(draw_snapshot(f5) == expected);
    }
  });
}

// --- C5 : fin du flux ---------------------------------------------------------------------------

TEST_CASE("C5 aleatoire - fin du flux", "[core][random][C5]") {
  RandomStream stream = open_stream(last_block);

  SECTION("C5 quatre mots, puis une erreur à chaque appel") {
    CHECK(read_block(stream) == last_block_words);
    check_exhausted(stream);
  }

  SECTION("C5 l'avant-dernier bloc est suivi du dernier, puis de l'erreur") {
    Arguments a = last_block;
    a.block -= 1U;
    RandomStream next_to_last = open_stream(a);
    skip(next_to_last, 4);
    CHECK(read_block(next_to_last) == last_block_words);
    check_exhausted(next_to_last);
  }

  SECTION("C5 après un mot : normal lève sans avancer") {
    skip(stream, 1);
    CHECK_THROWS_AS(stream.normal(0.0, 1.0), std::overflow_error);
    CHECK_THROWS_AS(stream.normal(0.0, 1.0), std::overflow_error);
    CHECK(stream.word() == 0x1A119353U);
  }

  SECTION("C5 après trois mots : les tirages de deux mots lèvent sans avancer") {
    skip(stream, 3);
    CHECK_THROWS_AS(stream.uniform(), std::overflow_error);
    CHECK_THROWS_AS(stream.bernoulli(0.0), std::overflow_error);
    CHECK_THROWS_AS(stream.bernoulli(1.0), std::overflow_error);
    CHECK_THROWS_AS(stream.exponential(1.0), std::overflow_error);
    CHECK_THROWS_AS(stream.poisson(0.0), std::overflow_error);
    CHECK_THROWS_AS(stream.poisson(3.0), std::overflow_error);
    CHECK_THROWS_AS(stream.normal(0.0, 1.0), std::overflow_error);
    CHECK(stream.word() == 0xF541F931U);
    CHECK_THROWS_AS(stream.word(), std::overflow_error);
  }

  SECTION("C5 uniform_int : le dernier mot est rejeté, la position revient avant lui") {
    CHECK(stream.uniform_int(0x80000001U) == 218679721U);
    CHECK(stream.uniform_int(0x80000001U) == 102035615U);
    CHECK_THROWS_AS(stream.uniform_int(0x80000001U), std::overflow_error);
    CHECK_THROWS_AS(stream.uniform_int(0x80000001U), std::overflow_error);
    CHECK(stream.word() == 0xF541F931U);
  }
}

// --- C13 : consommation -------------------------------------------------------------------------

TEST_CASE("C13 aleatoire - nombre de mots pris par tirage", "[core][random][C13]") {
  for (const DrawMethod& draw_method : draws) {
    DYNAMIC_SECTION("C13 " << draw_method.name) {
      for (std::uint32_t start = 0; start < 4; ++start) {
        CAPTURE(start);
        RandomStream stream = open_stream(base);
        skip(stream, start);
        draw_method.draw(stream);
        CHECK(stream.word() == base_words[std::size_t{start} + draw_method.words]);
      }
    }
  }

  SECTION("C13 uniform_int avec rejets (table E : mots 0, 2, 4, 7 et 10 rejetés)") {
    // Départ à 0 : mots 0 et 1 ; à 1 : mot 1 ; à 2 : mots 2 et 3 ; à 3 : mot 3.
    constexpr std::array<std::uint32_t, 4> taken{2, 1, 2, 1};
    for (std::uint32_t start = 0; start < 4; ++start) {
      CAPTURE(start);
      RandomStream stream = open_stream(base);
      skip(stream, start);
      static_cast<void>(stream.uniform_int(0x80000001U));
      CHECK(stream.word() == base_words[std::size_t{start} + taken[start]]);
    }
  }
}

// --- C16 : copie, déplacement, typage -----------------------------------------------------------

namespace {

template <class Entity, class U, class Step>
concept stream_accepted = requires(const Random& random, Entity entity, U usage, Step step) {
  { random.stream(entity, usage, step) } -> std::same_as<RandomStream>;
};

template <class U, class Step>
concept world_stream_accepted = requires(const Random& random, U usage, Step step) {
  { random.world_stream(usage, step) } -> std::same_as<RandomStream>;
};

}  // namespace

// Passe dès la porte : ne dépend que des déclarations.
TEST_CASE("C16 aleatoire - copie interdite et typage", "[core][random][C16]") {
  SECTION("C16 un flux se déplace sans exception et ne se copie pas") {
    CHECK_FALSE(std::is_copy_constructible_v<RandomStream>);
    CHECK_FALSE(std::is_copy_assignable_v<RandomStream>);
    CHECK(std::is_nothrow_move_constructible_v<RandomStream>);
    CHECK(std::is_nothrow_move_assignable_v<RandomStream>);
  }

  SECTION("C16 une source se copie, et ne se construit pas par mégarde") {
    CHECK(std::is_copy_constructible_v<Random>);
    CHECK(std::is_copy_assignable_v<Random>);
    CHECK(std::is_nothrow_constructible_v<Random, std::uint64_t>);
    CHECK_FALSE(std::is_convertible_v<std::uint64_t, Random>);
  }

  SECTION("C16 stream refuse un entier nu à la place d'un argument") {
    CHECK(stream_accepted<EntityId, Usage, StepNumber>);
    CHECK_FALSE(stream_accepted<EntityId, Usage, std::uint64_t>);
    CHECK_FALSE(stream_accepted<EntityId, Usage, int>);
    CHECK_FALSE(stream_accepted<EntityId, std::uint8_t, StepNumber>);
    CHECK_FALSE(stream_accepted<EntityId, int, StepNumber>);
    CHECK_FALSE(stream_accepted<std::uint64_t, Usage, StepNumber>);
  }

  SECTION("C16 world_stream refuse un entier nu à la place d'un argument") {
    CHECK(world_stream_accepted<Usage, StepNumber>);
    CHECK_FALSE(world_stream_accepted<Usage, std::uint64_t>);
    CHECK_FALSE(world_stream_accepted<Usage, int>);
    CHECK_FALSE(world_stream_accepted<int, StepNumber>);
  }
}

TEST_CASE("C16 aleatoire - deplacement d un flux", "[core][random][C16]") {
  // Départ de 0 à 5 mots : début, milieu et fin d'un bloc, puis bloc suivant.
  for (std::uint32_t read = 0; read <= 5; ++read) {
    DYNAMIC_SECTION("C16 construction par déplacement après " << read << " mots") {
      RandomStream source = open_stream(base);
      skip(source, read);
      RandomStream destination{std::move(source)};
      // NOLINTNEXTLINE(bugprone-use-after-move) : l'état de la source fait partie du contrat.
      check_exhausted(source);
      for (std::size_t index = read; index < base_words.size(); ++index) {
        CAPTURE(index);
        CHECK(destination.word() == base_words[index]);
      }
    }

    DYNAMIC_SECTION("C16 affectation par déplacement après " << read << " mots") {
      RandomStream source = open_stream(base);
      skip(source, read);
      RandomStream destination = open_stream(v_max);
      skip(destination, 2);
      destination = std::move(source);
      // NOLINTNEXTLINE(bugprone-use-after-move) : l'état de la source fait partie du contrat.
      check_exhausted(source);
      for (std::size_t index = read; index < base_words.size(); ++index) {
        CAPTURE(index);
        CHECK(destination.word() == base_words[index]);
      }
    }
  }

  SECTION("C16 un flux épuisé reçoit la suite d'un autre") {
    RandomStream destination = open_stream(last_block);
    skip(destination, 4);
    destination = open_stream(base);
    CHECK(destination.word() == base_words[0]);
    CHECK(destination.word() == base_words[1]);
  }
}

// --- C17 : usages figés -------------------------------------------------------------------------

// Passe dès la porte : valeurs de l'en-tête. Un échec ici signale un usage renuméroté, ce qui
// changerait toutes les simulations.
TEST_CASE("C17 aleatoire - valeurs des usages", "[core][random][C17]") {
  CHECK(static_cast<int>(Usage::InitialPlacement) == 1);
  CHECK(static_cast<int>(Usage::Movement) == 2);
  CHECK(static_cast<int>(Usage::NeuralNoise) == 3);
  CHECK(static_cast<int>(Usage::Climate) == 4);
  CHECK(static_cast<int>(Usage::Test) == 255);
  CHECK(std::is_same_v<std::underlying_type_t<Usage>, std::uint8_t>);
}

// --- C19 : paramètres invalides -----------------------------------------------------------------

TEST_CASE("C19 aleatoire - parametres invalides", "[core][random][C19]") {
  struct Call {
    const char* name;
    void (*draw)(RandomStream&);
  };
  constexpr std::array<Call, 26> calls{{
      {"uniform_int(0)", [](RandomStream& f) { static_cast<void>(f.uniform_int(0)); }},
      {"bernoulli(NaN)", [](RandomStream& f) { static_cast<void>(f.bernoulli(quiet_nan)); }},
      {"bernoulli(+inf)", [](RandomStream& f) { static_cast<void>(f.bernoulli(infinity)); }},
      {"bernoulli(-inf)", [](RandomStream& f) { static_cast<void>(f.bernoulli(-infinity)); }},
      {"bernoulli(-1e-300)", [](RandomStream& f) { static_cast<void>(f.bernoulli(-1e-300)); }},
      {"bernoulli(1 + 2^-52)",
       [](RandomStream& f) { static_cast<void>(f.bernoulli(1.0 + 0x1p-52)); }},
      {"normal(NaN, 1)", [](RandomStream& f) { static_cast<void>(f.normal(quiet_nan, 1.0)); }},
      {"normal(+inf, 1)", [](RandomStream& f) { static_cast<void>(f.normal(infinity, 1.0)); }},
      {"normal(-inf, 1)", [](RandomStream& f) { static_cast<void>(f.normal(-infinity, 1.0)); }},
      {"normal(0, NaN)", [](RandomStream& f) { static_cast<void>(f.normal(0.0, quiet_nan)); }},
      {"normal(0, +inf)", [](RandomStream& f) { static_cast<void>(f.normal(0.0, infinity)); }},
      {"normal(0, -inf)", [](RandomStream& f) { static_cast<void>(f.normal(0.0, -infinity)); }},
      {"normal(0, -1)", [](RandomStream& f) { static_cast<void>(f.normal(0.0, -1.0)); }},
      {"normal(0, -1e-300)", [](RandomStream& f) { static_cast<void>(f.normal(0.0, -1e-300)); }},
      {"exponential(NaN)", [](RandomStream& f) { static_cast<void>(f.exponential(quiet_nan)); }},
      {"exponential(+inf)", [](RandomStream& f) { static_cast<void>(f.exponential(infinity)); }},
      {"exponential(-inf)", [](RandomStream& f) { static_cast<void>(f.exponential(-infinity)); }},
      {"exponential(0)", [](RandomStream& f) { static_cast<void>(f.exponential(0.0)); }},
      {"exponential(-0)", [](RandomStream& f) { static_cast<void>(f.exponential(-0.0)); }},
      {"exponential(-1)", [](RandomStream& f) { static_cast<void>(f.exponential(-1.0)); }},
      {"poisson(NaN)", [](RandomStream& f) { static_cast<void>(f.poisson(quiet_nan)); }},
      {"poisson(+inf)", [](RandomStream& f) { static_cast<void>(f.poisson(infinity)); }},
      {"poisson(-inf)", [](RandomStream& f) { static_cast<void>(f.poisson(-infinity)); }},
      {"poisson(-1e-300)", [](RandomStream& f) { static_cast<void>(f.poisson(-1e-300)); }},
      {"poisson(double qui suit 10)",
       [](RandomStream& f) { static_cast<void>(f.poisson(std::nextafter(10.0, 11.0))); }},
      {"poisson(11)", [](RandomStream& f) { static_cast<void>(f.poisson(11.0)); }},
  }};

  for (const Call& call : calls) {
    DYNAMIC_SECTION("C19 " << call.name) {
      // Au milieu d'un bloc, puis juste avant un changement de bloc.
      for (const std::uint32_t read : {1U, 4U}) {
        CAPTURE(read);
        RandomStream stream = open_stream(base);
        skip(stream, read);
        CHECK_THROWS_AS(call.draw(stream), std::invalid_argument);
        CHECK(stream.word() == base_words[read]);
      }
      // Paramètre vérifié avant de prendre un mot : même erreur sur un flux épuisé.
      RandomStream exhausted = open_stream(last_block);
      skip(exhausted, 4);
      CHECK_THROWS_AS(call.draw(exhausted), std::invalid_argument);
    }
  }

  SECTION("C19 poisson(10) est accepté") {
    RandomStream stream = open_stream(base);
    CHECK_NOTHROW(stream.poisson(10.0));
  }
}
