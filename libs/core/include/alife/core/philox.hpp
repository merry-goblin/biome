// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <cstdint>

// Générateur Philox4x32-10 (tranche T0.6, ADR-0024) : la fonction de base, sans aucune notion de
// graine, d'entité ou d'usage. Les modèles ne l'appellent pas : ils passent par Aleatoire
// (alife/core/aleatoire.hpp), qui garantit que deux tirages différents n'emploient pas les mêmes
// entrées. En-tête séparé pour pouvoir vérifier les vecteurs publiés mot à mot.
//
// Source : J. K. Salmon et al., « Parallel random numbers: as easy as 1, 2, 3 », SC11, 2011, et
// code de référence Random123 ; définition et vecteurs vérifiés dans la fiche
// « conception/08 Références/Philox et distributions aléatoires.md », questions 1 et 2.

namespace alife::core {

/// Quatre mots de 32 bits, d'indice croissant : le compteur (entrée) ou le bloc tiré (sortie).
using PhiloxBlock = std::array<std::uint32_t, 4>;

/// Clé : deux mots de 32 bits, d'indice croissant.
using PhiloxKey = std::array<std::uint32_t, 2>;

/// Bloc Philox4x32-10 de ce compteur et de cette clé. Fonction pure, en calcul entier seulement :
/// même résultat sur toutes les plateformes, en Debug comme en Release. À clé fixée, c'est une
/// bijection : deux compteurs différents donnent deux blocs différents.
///
/// Dix tours. Un tour calcule, à partir des anciens mots (mulhi et mullo : 32 bits hauts et bas du
/// produit sur 64 bits) :
///   c0' = mulhi(0xCD9E8D57, c2) ^ c1 ^ k0     c1' = mullo(0xCD9E8D57, c2)
///   c2' = mulhi(0xD2511F53, c0) ^ c3 ^ k1     c3' = mullo(0xD2511F53, c0)
/// Le premier tour emploie la clé telle quelle ; avant chacun des neuf suivants,
/// k0 += 0x9E3779B9 et k1 += 0xBB67AE85 (modulo 2^32). Pas de permutation finale.
[[nodiscard]] constexpr PhiloxBlock philox4x32_10(PhiloxBlock counter, PhiloxKey key) noexcept;

// --- Corps --------------------------------------------------------------------------------------

constexpr PhiloxBlock philox4x32_10(PhiloxBlock counter, PhiloxKey key) noexcept {
  // Constantes et tours : Salmon et al. 2011 et Random123 (fiche, question 1).
  constexpr std::uint64_t multiplier_0 = 0xD2511F53U;
  constexpr std::uint64_t multiplier_1 = 0xCD9E8D57U;
  constexpr std::uint32_t increment_0 = 0x9E3779B9U;
  constexpr std::uint32_t increment_1 = 0xBB67AE85U;
  constexpr int rounds = 10;

  for (int round = 0; round < rounds; ++round) {
    if (round > 0) {
      key[0] += increment_0;
      key[1] += increment_1;
    }
    const std::uint64_t product_0 = multiplier_0 * counter[0];
    const std::uint64_t product_1 = multiplier_1 * counter[2];
    counter = {static_cast<std::uint32_t>(product_1 >> 32U) ^ counter[1] ^ key[0],
                static_cast<std::uint32_t>(product_1),
                static_cast<std::uint32_t>(product_0 >> 32U) ^ counter[3] ^ key[1],
                static_cast<std::uint32_t>(product_0)};
  }
  return counter;
}

}  // namespace alife::core
