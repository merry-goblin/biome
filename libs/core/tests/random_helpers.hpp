// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de l'aléatoire à compteur (tranche T0.6) : valeurs de la fiche
// (section 1, tables V et E), formules des tables B et D calculées par le test, générateurs
// RapidCheck du domaine de la fiche (« Invariants »).
//
// Aucun <random> ni horloge : RapidCheck tire avec la graine fixe du projet (RC_PARAMS, posée par
// alife_add_brick), et les graines des flux sont écrites dans les tests.

#include <array>
#include <cstddef>
#include <cstdint>

#include <rapidcheck/catch.h>

#include "alife/core/random.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/philox.hpp"

namespace alife::core::tests {

// --- Flux de la fiche ---------------------------------------------------------------------------

/// Arguments d'un flux d'entité.
struct Arguments {
  std::uint64_t seed{};
  std::uint64_t entity{};
  Usage usage{};
  std::uint64_t step{};
  std::uint32_t block{};
};

/// Flux d'une entité ouvert avec ces arguments.
inline RandomStream open_stream(const Arguments& a) {
  const Random random{a.seed};
  return random.stream(EntityId{a.entity}, a.usage, StepNumber{a.step}, a.block);
}

/// Table V, ligne V-a : flux de base.
inline constexpr Arguments base{1, 1, Usage::Test, 0, 0};

/// Table V, ligne V-l : flux de base, ouvert à son dernier bloc (2^32 - 1).
inline constexpr Arguments last_block{1, 1, Usage::Test, 0, 0xFFFFFFFFU};

/// Table V, V-max : les quatre premiers mots valent 2^32 - 1.
inline constexpr Arguments v_max{159, 0xE21A4D5B78ULL, Usage::Test, 0xDAA505576FF7ULL,
                                 0x9DEDE39BU};

/// Table V, V-zéro : les quatre premiers mots sont nuls.
inline constexpr Arguments v_zero{209, 0x1DBBA91448ULL, Usage::Test, 0x825F22788428ULL,
                                  0x969BD4E4U};

/// Mots 0 à 11 du flux de base : V-a (bloc 0), V-k (bloc 1), table E (bloc 2). Tous différents.
inline constexpr std::array<std::uint32_t, 12> base_words{
    0x439F79A6U, 0x144380D1U, 0x27CAFB80U, 0xA7BEF722U, 0x45F03892U, 0xE98B4B72U,
    0xCCF791C6U, 0x0C9C1EE8U, 0xC6CBC8F4U, 0x24FC5241U, 0xB60BE283U, 0x168445FDU};

/// Mots du dernier bloc du flux de base (V-l).
inline constexpr PhiloxBlock last_block_words{0x0C7BF0A2U, 0x1A119353U, 0x0C29E13FU,
                                                 0xF541F931U};

/// Les quatre mots suivants du flux.
inline PhiloxBlock read_block(RandomStream& stream) {
  PhiloxBlock block{};
  for (std::uint32_t& word : block) {
    word = stream.word();
  }
  return block;
}

/// Passe `nombre` mots du flux.
inline void skip(RandomStream& stream, std::uint32_t count) {
  for (std::uint32_t i = 0; i < count; ++i) {
    static_cast<void>(stream.word());
  }
}

// --- Formules des tables B et D -----------------------------------------------------------------

/// Table B : clé d'une graine.
inline PhiloxKey key_formula(std::uint64_t seed) {
  return {static_cast<std::uint32_t>(seed & 0xFFFFFFFFULL),
          static_cast<std::uint32_t>(seed >> 32U)};
}

/// Table B : compteur, écrit octet de champ par octet de champ, comme les colonnes de la table.
inline PhiloxBlock counter_formula(const Arguments& a) {
  const auto bits = [](std::uint64_t field, unsigned first, unsigned count) {
    return static_cast<std::uint32_t>((field >> first) & ((std::uint64_t{1} << count) - 1U));
  };
  const auto usage = static_cast<std::uint32_t>(a.usage);
  return {a.block, (bits(a.step, 24, 8) << 24U) | (bits(a.step, 16, 8) << 16U) | bits(a.step, 0, 16),
          (bits(a.entity, 8, 8) << 24U) | (bits(a.entity, 0, 8) << 16U) | bits(a.step, 32, 16),
          (usage << 24U) | (bits(a.entity, 32, 8) << 16U) | bits(a.entity, 16, 16)};
}

/// Table D, `uniforme` : m1 est le premier mot pris, de poids faible.
inline double uniform_formula(std::uint32_t m1, std::uint32_t m2) {
  const std::uint64_t double_word = (std::uint64_t{m2} << 32U) | std::uint64_t{m1};
  return static_cast<double>(double_word >> 11U) * 0x1p-53;
}

/// Même formule, sur les deux mots suivants du flux.
inline double uniform_formula(RandomStream& stream) {
  const std::uint32_t m1 = stream.word();
  const std::uint32_t m2 = stream.word();
  return uniform_formula(m1, m2);
}

// --- Un tirage de chaque sorte ------------------------------------------------------------------

/// Résultats d'un tirage de chaque sorte. Comparaison exacte (==) ; un NaN diffère de tout.
struct Snapshot {
  std::uint32_t word{};
  double uniform{};
  float uniformf{};
  std::uint32_t uniform_int{};
  bool bernoulli{};
  double normal{};
  double exponential{};
  std::uint32_t poisson{};

  friend bool operator==(const Snapshot&, const Snapshot&) = default;
};

inline constexpr int kind_count = 8;

/// Fait le tirage de rang `sorte` (0 à 7) et l'écrit dans le relevé. L'entier a une borne qui
/// rejette un mot sur deux : la consommation varie d'un flux à l'autre.
inline void draw_kind(RandomStream& stream, int kind, Snapshot& snapshot) {
  switch (kind) {
    case 0:
      snapshot.word = stream.word();
      break;
    case 1:
      snapshot.uniform = stream.uniform();
      break;
    case 2:
      snapshot.uniformf = stream.uniformf();
      break;
    case 3:
      snapshot.uniform_int = stream.uniform_int(0x80000001U);
      break;
    case 4:
      snapshot.bernoulli = stream.bernoulli(0.5);
      break;
    case 5:
      snapshot.normal = stream.normal(10.0, 2.0);
      break;
    case 6:
      snapshot.exponential = stream.exponential(0.5);
      break;
    default:
      snapshot.poisson = stream.poisson(4.0);
      break;
  }
}

/// Huit tirages successifs, un de chaque sorte.
inline Snapshot draw_snapshot(RandomStream& stream) {
  Snapshot snapshot;
  for (int kind = 0; kind < kind_count; ++kind) {
    draw_kind(stream, kind, snapshot);
  }
  return snapshot;
}

// --- Domaine des propriétés (fiche, section 1, « Invariants ») ----------------------------------

/// Entier de `minimum` à 2^bits - 1 : chaque borne une fois sur douze environ ; sinon un nombre
/// d'au plus L bits, L tiré de 1 à `bits` (petites valeurs aussi bien que grandes).
inline rc::Gen<std::uint64_t> gen_field(int bits, std::uint64_t minimum) {
  return rc::gen::resize(100, rc::gen::apply(
                                  [=](int choice, int width, std::uint64_t raw) -> std::uint64_t {
                                    constexpr std::uint64_t all_ones = ~std::uint64_t{0};
                                    if (choice == 0) {
                                      return minimum;
                                    }
                                    if (choice == 1) {
                                      return all_ones >> static_cast<unsigned>(64 - bits);
                                    }
                                    const std::uint64_t value =
                                        raw & (all_ones >> static_cast<unsigned>(64 - width));
                                    return value < minimum ? minimum : value;
                                  },
                                  rc::gen::inRange(0, 12), rc::gen::inRange(1, bits + 1),
                                  rc::gen::arbitrary<std::uint64_t>()));
}

/// Arguments quelconques du domaine de la fiche. `blocs_lus` : blocs que le test lira après le
/// premier ; le numéro de bloc est réduit d'autant pour ne pas atteindre la fin du flux.
inline Arguments draw_arguments(std::uint32_t blocks_read) {
  Arguments a;
  a.seed = *gen_field(64, 0).as("graine");
  a.entity = *gen_field(40, 1).as("entité");
  a.usage = static_cast<Usage>(static_cast<std::uint8_t>(*gen_field(8, 0).as("usage")));
  a.step = *gen_field(48, 0).as("pas");
  const auto block = static_cast<std::uint32_t>(*gen_field(32, 0).as("bloc"));
  const std::uint32_t max_block = 0xFFFFFFFFU - blocks_read;
  a.block = block < max_block ? block : max_block;
  return a;
}

}  // namespace alife::core::tests
