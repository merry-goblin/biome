// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests du temps et du calendrier (tranche T0.7) : bornes, affichage par Catch2,
// générateurs RapidCheck du domaine de la fiche (section 1, « Invariants »).
//
// Aucun <random> ni horloge : RapidCheck tire avec la graine fixe du projet (RC_PARAMS, posée par
// alife_add_brick).

#include <bit>
#include <cstdint>
#include <limits>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/aleatoire.hpp"
#include "alife/core/calendrier.hpp"
#include "alife/core/temps.hpp"
#include "outils_tests.hpp"

namespace alife::core::tests {

/// 2^63 - 1 : dernier instant, plus grand pas.
inline constexpr std::int64_t entier_max = (std::numeric_limits<std::int64_t>::max)();

/// -2^63.
inline constexpr std::int64_t entier_min = (std::numeric_limits<std::int64_t>::min)();

/// Jour le plus long : 86 400 s, en microsecondes.
inline constexpr std::int64_t jour_max = 86'400'000'000;

// --- Domaines (fiche, section 1, « Invariants ») ------------------------------------------------

/// Entier de `minimum` à `maximum` (0 <= minimum <= maximum) : chaque borne une fois sur douze
/// environ ; sinon minimum + un nombre d'au plus L bits, L tiré de 1 au nombre de bits de
/// l'intervalle (petites valeurs aussi bien que grandes).
inline rc::Gen<std::int64_t> gen_entier(std::int64_t minimum, std::int64_t maximum) {
  const auto etendue = static_cast<std::uint64_t>(maximum - minimum);
  const int bits = etendue == 0U ? 1 : static_cast<int>(std::bit_width(etendue));
  return rc::gen::resize(
      100, rc::gen::apply(
               [=](int choix, int largeur, std::uint64_t brut) -> std::int64_t {
                 if (choix == 0) {
                   return minimum;
                 }
                 if (choix == 1) {
                   return maximum;
                 }
                 const std::uint64_t nombre =
                     brut & (~std::uint64_t{0} >> static_cast<unsigned>(64 - largeur));
                 return minimum + static_cast<std::int64_t>(nombre % (etendue + 1U));
               },
               rc::gen::inRange(0, 12), rc::gen::inRange(1, bits + 1),
               rc::gen::arbitrary<std::uint64_t>()));
}

/// Réglages d'un calendrier, en nombres.
struct Reglages {
  std::int64_t jour{};   ///< durée d'un jour, en microsecondes
  std::int64_t annee{};  ///< nombre de jours par an
};

inline Calendrier calendrier_de(const Reglages& r) {
  return Calendrier{Pas{r.jour}, r.annee};
}

/// Calendrier du domaine : jour de 1 à 86 400 000 000 microsecondes, année de 4 à 1 000 jours,
/// multiple de 4.
inline Reglages tirer_reglages() {
  Reglages r;
  r.jour = *gen_entier(1, jour_max).as("microsecondes par jour");
  r.annee = 4 * *gen_entier(1, 250).as("jours par saison");
  return r;
}

}  // namespace alife::core::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::core::Instant> {
  static std::string convert(const alife::core::Instant& instant) {
    return "Instant{" + std::to_string(instant.microsecondes()) + "}";
  }
};

template <>
struct StringMaker<alife::core::Pas> {
  static std::string convert(const alife::core::Pas& pas) {
    return "Pas{" + std::to_string(pas.microsecondes()) + "}";
  }
};

template <>
struct StringMaker<alife::core::NumeroPas> {
  static std::string convert(const alife::core::NumeroPas& numero) {
    return "NumeroPas{" + std::to_string(numero.valeur) + "}";
  }
};

template <>
struct StringMaker<alife::core::Saison> {
  static std::string convert(alife::core::Saison saison) {
    switch (saison) {
      case alife::core::Saison::Printemps:
        return "printemps";
      case alife::core::Saison::Ete:
        return "ete";
      case alife::core::Saison::Automne:
        return "automne";
      case alife::core::Saison::Hiver:
        return "hiver";
    }
    return "saison inconnue";
  }
};

}  // namespace Catch
