// SPDX-License-Identifier: MIT
#pragma once

#include <bit>
#include <concepts>
#include <cstdint>

// Hacheur d'état (tranche T0.7). Contrat complet : fiche de tranche
// « conception/07 Tranches/T0.7 - Temps, calendrier, hash.md », section 1.
//
// Résume un état de simulation en un nombre de 64 bits, pour vérifier que deux exécutions sont
// identiques au bit près (ADR-0025).
//
//   HacheurEtat hacheur;
//   hacheur.ajouter(particules.size());       // taille avant les éléments
//   for (const Particule& p : particules) {   // ordre fixe : par identifiant
//     hacheur.ajouter(p.id.valeur);
//     hacheur.ajouter(p.position.x);
//   }
//   const std::uint64_t hash = hacheur.valeur();
//
// Règles d'emploi, que core ne peut pas vérifier :
//   1. ajouter la taille d'une liste avant ses éléments : sans elle, les listes [1, 2] [3] et
//      [1] [2, 3] donnent le même hash ;
//   2. parcourir l'état dans un ordre fixe (par identifiant), jamais celui d'un conteneur non
//      ordonné ;
//   3. un hacheur n'est employé que par un thread : l'ordre des ajouts fait partie du résultat.
//
// Source du mélange : SplitMix64, S. Vigna, 2015 (domaine public), constantes de D. Stafford
// (variante 13) ; vérifié dans la fiche
// « conception/08 Références/SplitMix64 et hacheur 64 bits.md », questions 1 à 5.

namespace alife::core {

/// Types acceptés par HacheurEtat::ajouter : entiers d'au plus 64 bits, signés ou non (bool
/// compris), float et double. Tout autre type ne compile pas : long double et structures (octets
/// de remplissage indéterminés), pointeurs (adresses, différentes à chaque exécution),
/// énumérations, et types de core (Instant, IdEntite, Vec3, Quantite…), dont l'appelant passe les
/// champs un à un.
template <class T>
concept Hachable = (std::integral<T> && sizeof(T) <= sizeof(std::uint64_t)) ||
                   std::same_as<T, float> || std::same_as<T, double>;

/// Hash de 64 bits d'une suite de valeurs. Mêmes valeurs (au bit près pour les flottants), de mêmes
/// types, dans le même ordre : même hash, sur toutes les plateformes. Copiable.
///
/// Garanti : deux suites de même longueur et de mêmes types, rang par rang, qui ne diffèrent que
/// par une valeur ont des hash différents ; un seul bit changé suffit. Seulement probable
/// (exception : une fois sur 2^64) : deux suites de même longueur et de mêmes types qui diffèrent
/// par plusieurs valeurs (deux valeurs échangées, par exemple), ou deux suites de longueurs
/// différentes, ont des hash différents. Entre types différents, le hash peut être le même : voir
/// ajouter. Aucune protection contre une collision fabriquée exprès.
///
/// Construction, figée : la changer change tous les hash de référence (T0.13). Calcul sur 64 bits
/// non signés, modulo 2^64, avec g = 0x9E3779B97F4A7C15 :
///   melange(z) : z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9
///                z = (z ^ (z >> 27)) * 0x94D049BB133111EB
///                résultat : z ^ (z >> 31)
///   départ     : h = 0, n = 0
///   ajout de m : h = melange(h + g + m), n = n + 1
///   valeur     : melange(h + g + n)
class HacheurEtat {
 public:
  /// Ajoute une valeur, convertie en un mot m de 64 bits (une valeur, un mot, jamais de tassage) :
  ///   - entier signé : extension du signe (-1 donne FFFFFFFFFFFFFFFF) ;
  ///   - entier non signé, bool : complété par des zéros ;
  ///   - double : ses 64 bits ; float : ses 32 bits, complétés par des zéros.
  /// Bits bruts, sans normalisation : -0 et +0 diffèrent, deux NaN de bits différents aussi.
  ///
  /// Seul le mot entre dans le hash, pas le type : l'entier 5 donne le même mot en 32 et en 64
  /// bits ; -1 signé et 2^64 - 1 non signé donnent aussi le même mot. En revanche, 1 en float et 1
  /// en double donnent deux mots différents.
  ///
  /// char et wchar_t : au-delà de l'ASCII, la valeur d'un caractère peut dépendre de la plateforme
  /// (signe de char ; taille et signe de wchar_t), donc le hash aussi. Du texte s'ajoute en octets
  /// non signés (unsigned char), après sa taille.
  template <Hachable T>
  void ajouter(T donnee) noexcept;

  /// Hash des valeurs ajoutées jusqu'ici. Lisible à tout moment ; ne change pas l'état : on peut
  /// continuer à ajouter ensuite.
  [[nodiscard]] std::uint64_t valeur() const noexcept;

 private:
  /// Ajoute un mot m de 64 bits, déjà converti. Le mélange reste ainsi dans src/hachage.cpp : il ne
  /// fait pas partie de l'interface.
  void ajouter_mot(std::uint64_t mot) noexcept;

  std::uint64_t etat_{};    ///< h
  std::uint64_t nombre_{};  ///< n : nombre de valeurs ajoutées
};

// --- Corps ---------------------------------------------------------------------------------------

// Conversion en mot : fiche « SplitMix64 et hacheur 64 bits », questions 4 (entiers) et 5
// (flottants). Elle est injective pour chaque type, ce que demande la garantie « un seul bit
// changé suffit ».
template <Hachable T>
void HacheurEtat::ajouter(T donnee) noexcept {
  if constexpr (std::same_as<T, double>) {
    ajouter_mot(std::bit_cast<std::uint64_t>(donnee));
  } else if constexpr (std::same_as<T, float>) {
    ajouter_mot(std::uint64_t{std::bit_cast<std::uint32_t>(donnee)});
  } else if constexpr (std::signed_integral<T>) {
    // En deux temps : l'extension du signe est explicite (avertissement C4826 de MSVC).
    ajouter_mot(static_cast<std::uint64_t>(static_cast<std::int64_t>(donnee)));
  } else {
    ajouter_mot(static_cast<std::uint64_t>(donnee));
  }
}

}  // namespace alife::core
