// SPDX-License-Identifier: MIT
#include "alife/core/hachage.hpp"

#include <cstdint>

// Contrat : alife/core/hachage.hpp, et fiche T0.7, section 1 (interface H, table H).
//
// Source : mélange et incrément de SplitMix64, S. Vigna, 2015 (splitmix64.c, versé au domaine
// public), avec les constantes de D. Stafford (2011, variante 13). Construction de la suite et
// garanties : fiche « conception/08 Références/SplitMix64 et hacheur 64 bits.md », questions 1 à 3
// (construction B). Figée : la changer changerait tous les hash de référence.
//
// Calculs sur 64 bits non signés, modulo 2^64 : leur débordement est défini, et voulu.

namespace alife::core {

namespace {

/// Entier impair le plus proche de 2^64 / nombre d'or. Ajouté avant chaque mélange, parce que le
/// mélange de 0 est 0 : sans lui, une suite de zéros laisserait l'état à 0.
constexpr std::uint64_t increment = 0x9E37'79B9'7F4A'7C15U;

/// Bijection sur 64 bits (question 2) : deux entrées différentes donnent deux sorties différentes.
std::uint64_t melange(std::uint64_t z) noexcept {
  z = (z ^ (z >> 30U)) * 0xBF58'476D'1CE4'E5B9U;
  z = (z ^ (z >> 27U)) * 0x94D0'49BB'1331'11EBU;
  return z ^ (z >> 31U);
}

}  // namespace

void HacheurEtat::ajouter_mot(std::uint64_t mot) noexcept {
  etat_ = melange(etat_ + increment + mot);
  ++nombre_;
}

// Le nombre de valeurs sépare des suites de longueurs différentes qui mènent au même état, comme la
// suite vide et la suite d'un seul mot -increment (question 3).
std::uint64_t HacheurEtat::valeur() const noexcept {
  return melange(etat_ + increment + nombre_);
}

// Instanciations explicites : elles soumettent le corps d'ajouter, qui est dans l'en-tête, aux
// avertissements et à l'analyse statique, pour chaque sorte de conversion. Types fondamentaux et
// non std::int64_t ou std::size_t : ceux-ci désignent `long` sous Linux et `long long` sous
// Windows, et la même instanciation serait écrite deux fois sur l'une des plateformes.
template void HacheurEtat::ajouter(bool) noexcept;
template void HacheurEtat::ajouter(signed char) noexcept;
template void HacheurEtat::ajouter(short) noexcept;
template void HacheurEtat::ajouter(int) noexcept;
template void HacheurEtat::ajouter(long) noexcept;
template void HacheurEtat::ajouter(long long) noexcept;
template void HacheurEtat::ajouter(unsigned char) noexcept;
template void HacheurEtat::ajouter(unsigned short) noexcept;
template void HacheurEtat::ajouter(unsigned int) noexcept;
template void HacheurEtat::ajouter(unsigned long) noexcept;
template void HacheurEtat::ajouter(unsigned long long) noexcept;
template void HacheurEtat::ajouter(float) noexcept;
template void HacheurEtat::ajouter(double) noexcept;

}  // namespace alife::core
