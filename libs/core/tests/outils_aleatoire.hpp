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

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/philox.hpp"

namespace alife::core::tests {

// --- Flux de la fiche ---------------------------------------------------------------------------

/// Arguments d'un flux d'entité.
struct Arguments {
  std::uint64_t graine{};
  std::uint64_t entite{};
  Usage usage{};
  std::uint64_t pas{};
  std::uint32_t bloc{};
};

/// Flux d'une entité ouvert avec ces arguments.
inline FluxAleatoire ouvrir(const Arguments& a) {
  const Aleatoire aleatoire{a.graine};
  return aleatoire.flux(IdEntite{a.entite}, a.usage, NumeroPas{a.pas}, a.bloc);
}

/// Table V, ligne V-a : flux de base.
inline constexpr Arguments base{1, 1, Usage::Essai, 0, 0};

/// Table V, ligne V-l : flux de base, ouvert à son dernier bloc (2^32 - 1).
inline constexpr Arguments dernier_bloc{1, 1, Usage::Essai, 0, 0xFFFFFFFFU};

/// Table V, V-max : les quatre premiers mots valent 2^32 - 1.
inline constexpr Arguments v_max{159, 0xE21A4D5B78ULL, Usage::Essai, 0xDAA505576FF7ULL,
                                 0x9DEDE39BU};

/// Table V, V-zéro : les quatre premiers mots sont nuls.
inline constexpr Arguments v_zero{209, 0x1DBBA91448ULL, Usage::Essai, 0x825F22788428ULL,
                                  0x969BD4E4U};

/// Mots 0 à 11 du flux de base : V-a (bloc 0), V-k (bloc 1), table E (bloc 2). Tous différents.
inline constexpr std::array<std::uint32_t, 12> mots_de_base{
    0x439F79A6U, 0x144380D1U, 0x27CAFB80U, 0xA7BEF722U, 0x45F03892U, 0xE98B4B72U,
    0xCCF791C6U, 0x0C9C1EE8U, 0xC6CBC8F4U, 0x24FC5241U, 0xB60BE283U, 0x168445FDU};

/// Mots du dernier bloc du flux de base (V-l).
inline constexpr BlocPhilox mots_du_dernier_bloc{0x0C7BF0A2U, 0x1A119353U, 0x0C29E13FU,
                                                 0xF541F931U};

/// Les quatre mots suivants du flux.
inline BlocPhilox lire_bloc(FluxAleatoire& flux) {
  BlocPhilox bloc{};
  for (std::uint32_t& mot : bloc) {
    mot = flux.mot();
  }
  return bloc;
}

/// Passe `nombre` mots du flux.
inline void sauter(FluxAleatoire& flux, std::uint32_t nombre) {
  for (std::uint32_t i = 0; i < nombre; ++i) {
    static_cast<void>(flux.mot());
  }
}

// --- Formules des tables B et D -----------------------------------------------------------------

/// Table B : clé d'une graine.
inline ClePhilox cle_formule(std::uint64_t graine) {
  return {static_cast<std::uint32_t>(graine & 0xFFFFFFFFULL),
          static_cast<std::uint32_t>(graine >> 32U)};
}

/// Table B : compteur, écrit octet de champ par octet de champ, comme les colonnes de la table.
inline BlocPhilox compteur_formule(const Arguments& a) {
  const auto bits = [](std::uint64_t champ, unsigned premier, unsigned nombre) {
    return static_cast<std::uint32_t>((champ >> premier) & ((std::uint64_t{1} << nombre) - 1U));
  };
  const auto usage = static_cast<std::uint32_t>(a.usage);
  return {a.bloc, (bits(a.pas, 24, 8) << 24U) | (bits(a.pas, 16, 8) << 16U) | bits(a.pas, 0, 16),
          (bits(a.entite, 8, 8) << 24U) | (bits(a.entite, 0, 8) << 16U) | bits(a.pas, 32, 16),
          (usage << 24U) | (bits(a.entite, 32, 8) << 16U) | bits(a.entite, 16, 16)};
}

/// Table D, `uniforme` : m1 est le premier mot pris, de poids faible.
inline double uniforme_formule(std::uint32_t m1, std::uint32_t m2) {
  const std::uint64_t mot_double = (std::uint64_t{m2} << 32U) | std::uint64_t{m1};
  return static_cast<double>(mot_double >> 11U) * 0x1p-53;
}

/// Même formule, sur les deux mots suivants du flux.
inline double uniforme_formule(FluxAleatoire& flux) {
  const std::uint32_t m1 = flux.mot();
  const std::uint32_t m2 = flux.mot();
  return uniforme_formule(m1, m2);
}

// --- Un tirage de chaque sorte ------------------------------------------------------------------

/// Résultats d'un tirage de chaque sorte. Comparaison exacte (==) ; un NaN diffère de tout.
struct Releve {
  std::uint32_t mot{};
  double uniforme{};
  float uniformef{};
  std::uint32_t entier{};
  bool bernoulli{};
  double normale{};
  double exponentielle{};
  std::uint32_t poisson{};

  friend bool operator==(const Releve&, const Releve&) = default;
};

inline constexpr int nombre_de_sortes = 8;

/// Fait le tirage de rang `sorte` (0 à 7) et l'écrit dans le relevé. L'entier a une borne qui
/// rejette un mot sur deux : la consommation varie d'un flux à l'autre.
inline void tirer_sorte(FluxAleatoire& flux, int sorte, Releve& releve) {
  switch (sorte) {
    case 0:
      releve.mot = flux.mot();
      break;
    case 1:
      releve.uniforme = flux.uniforme();
      break;
    case 2:
      releve.uniformef = flux.uniformef();
      break;
    case 3:
      releve.entier = flux.entier(0x80000001U);
      break;
    case 4:
      releve.bernoulli = flux.bernoulli(0.5);
      break;
    case 5:
      releve.normale = flux.normale(10.0, 2.0);
      break;
    case 6:
      releve.exponentielle = flux.exponentielle(0.5);
      break;
    default:
      releve.poisson = flux.poisson(4.0);
      break;
  }
}

/// Huit tirages successifs, un de chaque sorte.
inline Releve tirer_releve(FluxAleatoire& flux) {
  Releve releve;
  for (int sorte = 0; sorte < nombre_de_sortes; ++sorte) {
    tirer_sorte(flux, sorte, releve);
  }
  return releve;
}

// --- Domaine des propriétés (fiche, section 1, « Invariants ») ----------------------------------

/// Entier de `minimum` à 2^bits - 1 : chaque borne une fois sur douze environ ; sinon un nombre
/// d'au plus L bits, L tiré de 1 à `bits` (petites valeurs aussi bien que grandes).
inline rc::Gen<std::uint64_t> gen_champ(int bits, std::uint64_t minimum) {
  return rc::gen::resize(100, rc::gen::apply(
                                  [=](int choix, int largeur, std::uint64_t brut) -> std::uint64_t {
                                    constexpr std::uint64_t tous = ~std::uint64_t{0};
                                    if (choix == 0) {
                                      return minimum;
                                    }
                                    if (choix == 1) {
                                      return tous >> static_cast<unsigned>(64 - bits);
                                    }
                                    const std::uint64_t valeur =
                                        brut & (tous >> static_cast<unsigned>(64 - largeur));
                                    return valeur < minimum ? minimum : valeur;
                                  },
                                  rc::gen::inRange(0, 12), rc::gen::inRange(1, bits + 1),
                                  rc::gen::arbitrary<std::uint64_t>()));
}

/// Arguments quelconques du domaine de la fiche. `blocs_lus` : blocs que le test lira après le
/// premier ; le numéro de bloc est réduit d'autant pour ne pas atteindre la fin du flux.
inline Arguments tirer_arguments(std::uint32_t blocs_lus) {
  Arguments a;
  a.graine = *gen_champ(64, 0).as("graine");
  a.entite = *gen_champ(40, 1).as("entité");
  a.usage = static_cast<Usage>(static_cast<std::uint8_t>(*gen_champ(8, 0).as("usage")));
  a.pas = *gen_champ(48, 0).as("pas");
  const auto bloc = static_cast<std::uint32_t>(*gen_champ(32, 0).as("bloc"));
  const std::uint32_t bloc_max = 0xFFFFFFFFU - blocs_lus;
  a.bloc = bloc < bloc_max ? bloc : bloc_max;
  return a;
}

}  // namespace alife::core::tests
