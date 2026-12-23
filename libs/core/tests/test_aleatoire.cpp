// SPDX-License-Identifier: MIT
// Aléatoire à compteur (tranche T0.6, interface A) : vecteurs publiés vus par Aleatoire (C1),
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

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/philox.hpp"
#include "outils_aleatoire.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::Aleatoire;
using alife::core::BlocPhilox;
using alife::core::ClePhilox;
using alife::core::FluxAleatoire;
using alife::core::IdEntite;
using alife::core::NumeroPas;
using alife::core::philox4x32_10;
using alife::core::Usage;
using alife::core::tests::Arguments;
using alife::core::tests::base;
using alife::core::tests::cle_formule;
using alife::core::tests::compteur_formule;
using alife::core::tests::dernier_bloc;
using alife::core::tests::lire_bloc;
using alife::core::tests::mots_de_base;
using alife::core::tests::mots_du_dernier_bloc;
using alife::core::tests::ouvrir;
using alife::core::tests::Releve;
using alife::core::tests::sauter;
using alife::core::tests::tirer_arguments;
using alife::core::tests::tirer_releve;
using alife::core::tests::v_max;
using alife::core::tests::v_zero;

constexpr double infini = std::numeric_limits<double>::infinity();
constexpr double pas_un_nombre = std::numeric_limits<double>::quiet_NaN();

/// Un tirage dont le nombre de mots pris est fixe, avec des paramètres valides.
struct Tirage {
  const char* nom;
  void (*tirer)(FluxAleatoire&);
  std::uint32_t mots;
};

/// Table D, colonne « Mots pris ». Les entiers choisis ne rejettent aucun mot du flux de base
/// (6 : table E ; 1 et 2^31 : jamais de rejet).
constexpr std::array<Tirage, 16> tirages{{
    {"mot", [](FluxAleatoire& f) { static_cast<void>(f.mot()); }, 1},
    {"uniforme", [](FluxAleatoire& f) { static_cast<void>(f.uniforme()); }, 2},
    {"uniformef", [](FluxAleatoire& f) { static_cast<void>(f.uniformef()); }, 1},
    {"entier(1)", [](FluxAleatoire& f) { static_cast<void>(f.entier(1)); }, 1},
    {"entier(6)", [](FluxAleatoire& f) { static_cast<void>(f.entier(6)); }, 1},
    {"entier(2^31)", [](FluxAleatoire& f) { static_cast<void>(f.entier(0x80000000U)); }, 1},
    {"bernoulli(0,3)", [](FluxAleatoire& f) { static_cast<void>(f.bernoulli(0.3)); }, 2},
    {"bernoulli(0)", [](FluxAleatoire& f) { static_cast<void>(f.bernoulli(0.0)); }, 2},
    {"bernoulli(1)", [](FluxAleatoire& f) { static_cast<void>(f.bernoulli(1.0)); }, 2},
    {"normale(0, 1)", [](FluxAleatoire& f) { static_cast<void>(f.normale(0.0, 1.0)); }, 4},
    {"normale(5, 0)", [](FluxAleatoire& f) { static_cast<void>(f.normale(5.0, 0.0)); }, 4},
    {"exponentielle(1)", [](FluxAleatoire& f) { static_cast<void>(f.exponentielle(1.0)); }, 2},
    {"exponentielle(1e6)", [](FluxAleatoire& f) { static_cast<void>(f.exponentielle(1e6)); }, 2},
    {"poisson(3)", [](FluxAleatoire& f) { static_cast<void>(f.poisson(3.0)); }, 2},
    {"poisson(0)", [](FluxAleatoire& f) { static_cast<void>(f.poisson(0.0)); }, 2},
    {"poisson(10)", [](FluxAleatoire& f) { static_cast<void>(f.poisson(10.0)); }, 2},
}};

/// Tout tirage valide lève std::overflow_error, à chaque appel.
void verifier_epuise(FluxAleatoire& flux) {
  for (int fois = 0; fois < 2; ++fois) {
    for (const Tirage& tirage : tirages) {
      CAPTURE(fois, tirage.nom);
      CHECK_THROWS_AS(tirage.tirer(flux), std::overflow_error);
    }
  }
}

}  // namespace

// --- C1 : vecteurs publiés, par l'interface Aleatoire -------------------------------------------

TEST_CASE("C1 aleatoire - vecteurs publies par les flux", "[core][aleatoire][C1]") {
  SECTION("C1 V1 : flux du monde, tous les champs nuls") {
    FluxAleatoire flux = Aleatoire{0}.flux_monde(static_cast<Usage>(0), NumeroPas{0}, 0);
    CHECK(lire_bloc(flux) == BlocPhilox{0x6627E8D5U, 0xE169C58DU, 0xBC57AC4CU, 0x9B00DBD8U});
  }

  SECTION("C1 V2 : tous les champs à leur maximum") {
    FluxAleatoire flux =
        Aleatoire{0xFFFFFFFFFFFFFFFFULL}.flux(IdEntite{0xFFFFFFFFFFULL}, static_cast<Usage>(255),
                                              NumeroPas{0xFFFFFFFFFFFFULL}, 0xFFFFFFFFU);
    CHECK(lire_bloc(flux) == BlocPhilox{0x408F276DU, 0x41C83B0EU, 0xA20BC7C6U, 0x6D5451FDU});
  }

  SECTION("C1 V3 : chiffres de pi") {
    FluxAleatoire flux =
        Aleatoire{0x299F31D0A4093822ULL}.flux(IdEntite{0x7073441319ULL}, static_cast<Usage>(3),
                                              NumeroPas{0x8A2E85A308D3ULL}, 0x243F6A88U);
    CHECK(lire_bloc(flux) == BlocPhilox{0xD16CFE09U, 0x94FDCCEBU, 0x5001E420U, 0x24126EA1U});
  }
}

// --- C2 : répartition des champs ----------------------------------------------------------------

TEST_CASE("C2 aleatoire - vecteurs maison", "[core][aleatoire][C2]") {
  struct Vecteur {
    const char* nom{};
    Arguments arguments{};
    BlocPhilox compteur{};
    BlocPhilox bloc{};
  };
  constexpr Usage essai = Usage::Essai;
  constexpr std::uint64_t un = 1;
  constexpr std::array<Vecteur, 15> vecteurs{{
      {"V-a",
       {1, 1, essai, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF000000U},
       {0x439F79A6U, 0x144380D1U, 0x27CAFB80U, 0xA7BEF722U}},
      {"V-b",
       {1 + (un << 32U), 1, essai, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF000000U},
       {0x921B7EE6U, 0x0E3CFC79U, 0x89752CD2U, 0x136F1846U}},
      {"V-c",
       {1 + (un << 63U), 1, essai, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF000000U},
       {0xB1B89D09U, 0x07382970U, 0xB8EB89F5U, 0x9E0AA196U}},
      {"V-d",
       {1, 2, essai, 0, 0},
       {0U, 0U, 0x00020000U, 0xFF000000U},
       {0x64B1247DU, 0xEA21123EU, 0x0047076EU, 0x42637089U}},
      {"V-e",
       {1, 1 + (un << 16U), essai, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF000001U},
       {0x8DFD2547U, 0x53B88552U, 0xD5B511BDU, 0x7EA9C1A1U}},
      {"V-f",
       {1, 1 + (un << 39U), essai, 0, 0},
       {0U, 0U, 0x00010000U, 0xFF800000U},
       {0xD8900F84U, 0xB2FA0B16U, 0xA59A102AU, 0xDD2C130FU}},
      {"V-g",
       {1, 1, static_cast<Usage>(254), 0, 0},
       {0U, 0U, 0x00010000U, 0xFE000000U},
       {0x1F5CC725U, 0xAD9084A8U, 0xA7332DD8U, 0x15358808U}},
      {"V-h",
       {1, 1, essai, 1, 0},
       {0U, 1U, 0x00010000U, 0xFF000000U},
       {0x733D9142U, 0x5203564FU, 0xA5CB7378U, 0xE60F594FU}},
      {"V-i",
       {1, 1, essai, un << 32U, 0},
       {0U, 0U, 0x00010001U, 0xFF000000U},
       {0x4623AD9EU, 0x1F39EE2FU, 0xED86320AU, 0xFF262156U}},
      {"V-j",
       {1, 1, essai, un << 47U, 0},
       {0U, 0U, 0x00018000U, 0xFF000000U},
       {0xAE9E4E60U, 0xCAA7BD69U, 0x68140BBDU, 0xBB8739DDU}},
      {"V-k",
       {1, 1, essai, 0, 1},
       {1U, 0U, 0x00010000U, 0xFF000000U},
       {0x45F03892U, 0xE98B4B72U, 0xCCF791C6U, 0x0C9C1EE8U}},
      {"V-l",
       {1, 1, essai, 0, 0xFFFFFFFFU},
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

  for (const Vecteur& vecteur : vecteurs) {
    DYNAMIC_SECTION("C2 " << vecteur.nom) {
      CHECK(philox4x32_10(vecteur.compteur, cle_formule(vecteur.arguments.graine)) == vecteur.bloc);
      CHECK(compteur_formule(vecteur.arguments) == vecteur.compteur);
      FluxAleatoire flux = ouvrir(vecteur.arguments);
      CHECK(lire_bloc(flux) == vecteur.bloc);
    }
  }

  SECTION("C2 V-m : flux du monde") {
    const BlocPhilox bloc{0x5DC67DBFU, 0x5B8E4922U, 0x7CBF52A1U, 0x7E4A029DU};
    CHECK(philox4x32_10({0U, 0U, 0U, 0xFF000000U}, {1U, 0U}) == bloc);
    FluxAleatoire flux = Aleatoire{1}.flux_monde(Usage::Essai, NumeroPas{0}, 0);
    CHECK(lire_bloc(flux) == bloc);
  }

  SECTION("C2 bloc qui suit V-zéro") {
    FluxAleatoire flux = ouvrir(v_zero);
    CHECK(lire_bloc(flux) == BlocPhilox{0U, 0U, 0U, 0U});
    CHECK(lire_bloc(flux) == BlocPhilox{0x36E4D6BFU, 0x867D370AU, 0xB6DCB596U, 0xA2938C9DU});
  }
}

TEST_CASE("C2 aleatoire - propriete - repartition des champs", "[core][aleatoire][C2]") {
  rc::prop("C2 flux d'une entité : bloc Philox du compteur et de la clé de la table B", [] {
    const Arguments a = tirer_arguments(0);
    FluxAleatoire flux = ouvrir(a);
    RC_ASSERT(lire_bloc(flux) == philox4x32_10(compteur_formule(a), cle_formule(a.graine)));
  });

  rc::prop("C2 flux du monde : même compteur, champ entité nul", [] {
    Arguments a = tirer_arguments(0);
    a.entite = 0;
    FluxAleatoire flux = Aleatoire{a.graine}.flux_monde(a.usage, NumeroPas{a.pas}, a.bloc);
    RC_ASSERT(lire_bloc(flux) == philox4x32_10(compteur_formule(a), cle_formule(a.graine)));
  });
}

TEST_CASE("C2 aleatoire - propriete - un champ change et le bloc change", "[core][aleatoire][C2]") {
  // Un seul bit d'un seul champ est inversé : un champ tronqué laisserait le bloc identique.
  // Entité, usage, pas, bloc : certain (bijection). Graine : presque sûr (fiche).
  rc::prop("C2 inverser un bit d'un champ change le bloc tiré", [] {
    const Arguments a = tirer_arguments(0);
    Arguments autre = a;
    const int champ = *rc::gen::inRange(0, 5).as("champ");
    constexpr std::array<int, 5> largeurs{64, 40, 8, 48, 32};
    const int rang = *rc::gen::inRange(0, largeurs[static_cast<std::size_t>(champ)]).as("bit");
    const std::uint64_t bit = std::uint64_t{1} << static_cast<unsigned>(rang);
    switch (champ) {
      case 0:
        autre.graine ^= bit;
        break;
      case 1:
        autre.entite ^= bit;
        if (autre.entite == 0U) {  // 0 n'est pas une entité : on prend une voisine
          autre.entite = a.entite == 1U ? 2U : 1U;
        }
        break;
      case 2:
        autre.usage = static_cast<Usage>(
            static_cast<std::uint8_t>(static_cast<std::uint64_t>(a.usage) ^ bit));
        break;
      case 3:
        autre.pas ^= bit;
        break;
      default:
        autre.bloc ^= static_cast<std::uint32_t>(bit);
        break;
    }
    FluxAleatoire flux = ouvrir(a);
    FluxAleatoire autre_flux = ouvrir(autre);
    RC_ASSERT(lire_bloc(flux) != lire_bloc(autre_flux));
  });
}

// --- C3 : limites -------------------------------------------------------------------------------

// Passe dès la porte : constantes de l'en-tête.
TEST_CASE("C3 aleatoire - limites publiees", "[core][aleatoire][C3]") {
  CHECK(Aleatoire::entite_max == IdEntite{1099511627775ULL});  // 2^40 - 1
  CHECK(Aleatoire::pas_max.valeur == 281474976710655ULL);      // 2^48 - 1
  CHECK(FluxAleatoire::moyenne_poisson_max == 10.0);           // table D
}

TEST_CASE("C3 aleatoire - valeurs acceptees et refusees", "[core][aleatoire][C3]") {
  const Aleatoire aleatoire{1};
  constexpr std::uint64_t entite_max = 0xFFFFFFFFFFULL;
  constexpr std::uint64_t pas_max = 0xFFFFFFFFFFFFULL;
  constexpr std::uint64_t maximum = 0xFFFFFFFFFFFFFFFFULL;

  SECTION("C3 les plus grandes valeurs sont acceptées") {
    CHECK_NOTHROW(aleatoire.flux(IdEntite{entite_max}, Usage::Essai, NumeroPas{0}));
    CHECK_NOTHROW(aleatoire.flux(IdEntite{1}, Usage::Essai, NumeroPas{pas_max}));
    CHECK_NOTHROW(aleatoire.flux(IdEntite{entite_max}, Usage::Essai, NumeroPas{pas_max}));
    CHECK_NOTHROW(aleatoire.flux_monde(Usage::Essai, NumeroPas{pas_max}));
  }

  SECTION("C3 entité trop grande") {
    for (const std::uint64_t entite :
         {entite_max + 1, entite_max + 2, std::uint64_t{1} << 63U, maximum}) {
      CAPTURE(entite);
      CHECK_THROWS_AS(aleatoire.flux(IdEntite{entite}, Usage::Essai, NumeroPas{0}),
                      std::out_of_range);
    }
  }

  SECTION("C3 numéro de pas trop grand") {
    for (const std::uint64_t pas : {pas_max + 1, pas_max + 2, std::uint64_t{1} << 63U, maximum}) {
      CAPTURE(pas);
      CHECK_THROWS_AS(aleatoire.flux(IdEntite{1}, Usage::Essai, NumeroPas{pas}), std::out_of_range);
      CHECK_THROWS_AS(aleatoire.flux_monde(Usage::Essai, NumeroPas{pas}), std::out_of_range);
    }
  }

  SECTION("C3 entité 0, « aucune entité »") {
    CHECK_THROWS_AS(aleatoire.flux(IdEntite{0}, Usage::Essai, NumeroPas{0}), std::invalid_argument);
    CHECK_THROWS_AS(aleatoire.flux(IdEntite{}, Usage::Climat, NumeroPas{1}, 5),
                    std::invalid_argument);
  }
}

// --- C4 : suite des mots ------------------------------------------------------------------------

TEST_CASE("C4 aleatoire - blocs successifs du flux de base", "[core][aleatoire][C4]") {
  FluxAleatoire flux = ouvrir(base);
  std::array<std::uint32_t, 12> mots{};
  for (std::uint32_t& mot : mots) {
    mot = flux.mot();
  }
  CHECK(mots == mots_de_base);

  SECTION("C4 le premier bloc vaut 0 par défaut") {
    FluxAleatoire par_defaut = Aleatoire{1}.flux(IdEntite{1}, Usage::Essai, NumeroPas{0});
    CHECK(par_defaut.mot() == mots_de_base[0]);
    FluxAleatoire monde = Aleatoire{1}.flux_monde(Usage::Essai, NumeroPas{0});
    CHECK(monde.mot() == 0x5DC67DBFU);  // V-m
  }
}

TEST_CASE("C4 aleatoire - propriete - acces direct a un bloc", "[core][aleatoire][C4]") {
  rc::prop("C4 le flux ouvert au bloc b est la suite du flux ouvert au bloc 0", [] {
    Arguments a = tirer_arguments(0);
    const auto b = static_cast<std::uint32_t>(*rc::gen::inRange(0, 101).as("b"));
    a.bloc = 0;
    FluxAleatoire depuis_zero = ouvrir(a);
    sauter(depuis_zero, 4U * b);
    a.bloc = b;
    FluxAleatoire direct = ouvrir(a);
    for (int i = 0; i < 10; ++i) {
      RC_ASSERT(direct.mot() == depuis_zero.mot());
    }
  });
}

TEST_CASE("C4 aleatoire - propriete - memes arguments et memes tirages", "[core][aleatoire][C4]") {
  rc::prop("C4 deux flux, deux sources de même graine, une source copiée", [] {
    const Arguments a = tirer_arguments(100);
    const Aleatoire source{a.graine};
    const Aleatoire jumelle{a.graine};
    const Aleatoire copie{source};
    Aleatoire affectee{a.graine ^ 1U};
    affectee = source;
    const auto ouvrir_de = [&a](const Aleatoire& aleatoire) {
      return aleatoire.flux(IdEntite{a.entite}, a.usage, NumeroPas{a.pas}, a.bloc);
    };
    FluxAleatoire f1 = ouvrir_de(source);
    FluxAleatoire f2 = ouvrir_de(source);
    FluxAleatoire f3 = ouvrir_de(jumelle);
    FluxAleatoire f4 = ouvrir_de(copie);
    FluxAleatoire f5 = ouvrir_de(affectee);
    for (int i = 0; i < 3; ++i) {
      const Releve attendu = tirer_releve(f1);
      RC_ASSERT(tirer_releve(f2) == attendu);
      RC_ASSERT(tirer_releve(f3) == attendu);
      RC_ASSERT(tirer_releve(f4) == attendu);
      RC_ASSERT(tirer_releve(f5) == attendu);
    }
  });
}

// --- C5 : fin du flux ---------------------------------------------------------------------------

TEST_CASE("C5 aleatoire - fin du flux", "[core][aleatoire][C5]") {
  FluxAleatoire flux = ouvrir(dernier_bloc);

  SECTION("C5 quatre mots, puis une erreur à chaque appel") {
    CHECK(lire_bloc(flux) == mots_du_dernier_bloc);
    verifier_epuise(flux);
  }

  SECTION("C5 l'avant-dernier bloc est suivi du dernier, puis de l'erreur") {
    Arguments a = dernier_bloc;
    a.bloc -= 1U;
    FluxAleatoire avant_dernier = ouvrir(a);
    sauter(avant_dernier, 4);
    CHECK(lire_bloc(avant_dernier) == mots_du_dernier_bloc);
    verifier_epuise(avant_dernier);
  }

  SECTION("C5 après un mot : normale lève sans avancer") {
    sauter(flux, 1);
    CHECK_THROWS_AS(flux.normale(0.0, 1.0), std::overflow_error);
    CHECK_THROWS_AS(flux.normale(0.0, 1.0), std::overflow_error);
    CHECK(flux.mot() == 0x1A119353U);
  }

  SECTION("C5 après trois mots : les tirages de deux mots lèvent sans avancer") {
    sauter(flux, 3);
    CHECK_THROWS_AS(flux.uniforme(), std::overflow_error);
    CHECK_THROWS_AS(flux.bernoulli(0.0), std::overflow_error);
    CHECK_THROWS_AS(flux.bernoulli(1.0), std::overflow_error);
    CHECK_THROWS_AS(flux.exponentielle(1.0), std::overflow_error);
    CHECK_THROWS_AS(flux.poisson(0.0), std::overflow_error);
    CHECK_THROWS_AS(flux.poisson(3.0), std::overflow_error);
    CHECK_THROWS_AS(flux.normale(0.0, 1.0), std::overflow_error);
    CHECK(flux.mot() == 0xF541F931U);
    CHECK_THROWS_AS(flux.mot(), std::overflow_error);
  }

  SECTION("C5 entier : le dernier mot est rejeté, la position revient avant lui") {
    CHECK(flux.entier(0x80000001U) == 218679721U);
    CHECK(flux.entier(0x80000001U) == 102035615U);
    CHECK_THROWS_AS(flux.entier(0x80000001U), std::overflow_error);
    CHECK_THROWS_AS(flux.entier(0x80000001U), std::overflow_error);
    CHECK(flux.mot() == 0xF541F931U);
  }
}

// --- C13 : consommation -------------------------------------------------------------------------

TEST_CASE("C13 aleatoire - nombre de mots pris par tirage", "[core][aleatoire][C13]") {
  for (const Tirage& tirage : tirages) {
    DYNAMIC_SECTION("C13 " << tirage.nom) {
      for (std::uint32_t depart = 0; depart < 4; ++depart) {
        CAPTURE(depart);
        FluxAleatoire flux = ouvrir(base);
        sauter(flux, depart);
        tirage.tirer(flux);
        CHECK(flux.mot() == mots_de_base[std::size_t{depart} + tirage.mots]);
      }
    }
  }

  SECTION("C13 entier avec rejets (table E : mots 0, 2, 4, 7 et 10 rejetés)") {
    // Départ à 0 : mots 0 et 1 ; à 1 : mot 1 ; à 2 : mots 2 et 3 ; à 3 : mot 3.
    constexpr std::array<std::uint32_t, 4> pris{2, 1, 2, 1};
    for (std::uint32_t depart = 0; depart < 4; ++depart) {
      CAPTURE(depart);
      FluxAleatoire flux = ouvrir(base);
      sauter(flux, depart);
      static_cast<void>(flux.entier(0x80000001U));
      CHECK(flux.mot() == mots_de_base[std::size_t{depart} + pris[depart]]);
    }
  }
}

// --- C16 : copie, déplacement, typage -----------------------------------------------------------

namespace {

template <class Entite, class U, class Pas>
concept flux_accepte = requires(const Aleatoire& aleatoire, Entite entite, U usage, Pas pas) {
  { aleatoire.flux(entite, usage, pas) } -> std::same_as<FluxAleatoire>;
};

template <class U, class Pas>
concept flux_monde_accepte = requires(const Aleatoire& aleatoire, U usage, Pas pas) {
  { aleatoire.flux_monde(usage, pas) } -> std::same_as<FluxAleatoire>;
};

}  // namespace

// Passe dès la porte : ne dépend que des déclarations.
TEST_CASE("C16 aleatoire - copie interdite et typage", "[core][aleatoire][C16]") {
  SECTION("C16 un flux se déplace sans exception et ne se copie pas") {
    CHECK_FALSE(std::is_copy_constructible_v<FluxAleatoire>);
    CHECK_FALSE(std::is_copy_assignable_v<FluxAleatoire>);
    CHECK(std::is_nothrow_move_constructible_v<FluxAleatoire>);
    CHECK(std::is_nothrow_move_assignable_v<FluxAleatoire>);
  }

  SECTION("C16 une source se copie, et ne se construit pas par mégarde") {
    CHECK(std::is_copy_constructible_v<Aleatoire>);
    CHECK(std::is_copy_assignable_v<Aleatoire>);
    CHECK(std::is_nothrow_constructible_v<Aleatoire, std::uint64_t>);
    CHECK_FALSE(std::is_convertible_v<std::uint64_t, Aleatoire>);
  }

  SECTION("C16 flux refuse un entier nu à la place d'un argument") {
    CHECK(flux_accepte<IdEntite, Usage, NumeroPas>);
    CHECK_FALSE(flux_accepte<IdEntite, Usage, std::uint64_t>);
    CHECK_FALSE(flux_accepte<IdEntite, Usage, int>);
    CHECK_FALSE(flux_accepte<IdEntite, std::uint8_t, NumeroPas>);
    CHECK_FALSE(flux_accepte<IdEntite, int, NumeroPas>);
    CHECK_FALSE(flux_accepte<std::uint64_t, Usage, NumeroPas>);
  }

  SECTION("C16 flux_monde refuse un entier nu à la place d'un argument") {
    CHECK(flux_monde_accepte<Usage, NumeroPas>);
    CHECK_FALSE(flux_monde_accepte<Usage, std::uint64_t>);
    CHECK_FALSE(flux_monde_accepte<Usage, int>);
    CHECK_FALSE(flux_monde_accepte<int, NumeroPas>);
  }
}

TEST_CASE("C16 aleatoire - deplacement d un flux", "[core][aleatoire][C16]") {
  // Départ de 0 à 5 mots : début, milieu et fin d'un bloc, puis bloc suivant.
  for (std::uint32_t lus = 0; lus <= 5; ++lus) {
    DYNAMIC_SECTION("C16 construction par déplacement après " << lus << " mots") {
      FluxAleatoire source = ouvrir(base);
      sauter(source, lus);
      FluxAleatoire destination{std::move(source)};
      // NOLINTNEXTLINE(bugprone-use-after-move) : l'état de la source fait partie du contrat.
      verifier_epuise(source);
      for (std::size_t rang = lus; rang < mots_de_base.size(); ++rang) {
        CAPTURE(rang);
        CHECK(destination.mot() == mots_de_base[rang]);
      }
    }

    DYNAMIC_SECTION("C16 affectation par déplacement après " << lus << " mots") {
      FluxAleatoire source = ouvrir(base);
      sauter(source, lus);
      FluxAleatoire destination = ouvrir(v_max);
      sauter(destination, 2);
      destination = std::move(source);
      // NOLINTNEXTLINE(bugprone-use-after-move) : l'état de la source fait partie du contrat.
      verifier_epuise(source);
      for (std::size_t rang = lus; rang < mots_de_base.size(); ++rang) {
        CAPTURE(rang);
        CHECK(destination.mot() == mots_de_base[rang]);
      }
    }
  }

  SECTION("C16 un flux épuisé reçoit la suite d'un autre") {
    FluxAleatoire destination = ouvrir(dernier_bloc);
    sauter(destination, 4);
    destination = ouvrir(base);
    CHECK(destination.mot() == mots_de_base[0]);
    CHECK(destination.mot() == mots_de_base[1]);
  }
}

// --- C17 : usages figés -------------------------------------------------------------------------

// Passe dès la porte : valeurs de l'en-tête. Un échec ici signale un usage renuméroté, ce qui
// changerait toutes les simulations.
TEST_CASE("C17 aleatoire - valeurs des usages", "[core][aleatoire][C17]") {
  CHECK(static_cast<int>(Usage::PlacementInitial) == 1);
  CHECK(static_cast<int>(Usage::Mouvement) == 2);
  CHECK(static_cast<int>(Usage::BruitNeuronal) == 3);
  CHECK(static_cast<int>(Usage::Climat) == 4);
  CHECK(static_cast<int>(Usage::Essai) == 255);
  CHECK(std::is_same_v<std::underlying_type_t<Usage>, std::uint8_t>);
}

// --- C19 : paramètres invalides -----------------------------------------------------------------

TEST_CASE("C19 aleatoire - parametres invalides", "[core][aleatoire][C19]") {
  struct Appel {
    const char* nom;
    void (*tirer)(FluxAleatoire&);
  };
  constexpr std::array<Appel, 26> appels{{
      {"entier(0)", [](FluxAleatoire& f) { static_cast<void>(f.entier(0)); }},
      {"bernoulli(NaN)", [](FluxAleatoire& f) { static_cast<void>(f.bernoulli(pas_un_nombre)); }},
      {"bernoulli(+inf)", [](FluxAleatoire& f) { static_cast<void>(f.bernoulli(infini)); }},
      {"bernoulli(-inf)", [](FluxAleatoire& f) { static_cast<void>(f.bernoulli(-infini)); }},
      {"bernoulli(-1e-300)", [](FluxAleatoire& f) { static_cast<void>(f.bernoulli(-1e-300)); }},
      {"bernoulli(1 + 2^-52)",
       [](FluxAleatoire& f) { static_cast<void>(f.bernoulli(1.0 + 0x1p-52)); }},
      {"normale(NaN, 1)",
       [](FluxAleatoire& f) { static_cast<void>(f.normale(pas_un_nombre, 1.0)); }},
      {"normale(+inf, 1)", [](FluxAleatoire& f) { static_cast<void>(f.normale(infini, 1.0)); }},
      {"normale(-inf, 1)", [](FluxAleatoire& f) { static_cast<void>(f.normale(-infini, 1.0)); }},
      {"normale(0, NaN)",
       [](FluxAleatoire& f) { static_cast<void>(f.normale(0.0, pas_un_nombre)); }},
      {"normale(0, +inf)", [](FluxAleatoire& f) { static_cast<void>(f.normale(0.0, infini)); }},
      {"normale(0, -inf)", [](FluxAleatoire& f) { static_cast<void>(f.normale(0.0, -infini)); }},
      {"normale(0, -1)", [](FluxAleatoire& f) { static_cast<void>(f.normale(0.0, -1.0)); }},
      {"normale(0, -1e-300)", [](FluxAleatoire& f) { static_cast<void>(f.normale(0.0, -1e-300)); }},
      {"exponentielle(NaN)",
       [](FluxAleatoire& f) { static_cast<void>(f.exponentielle(pas_un_nombre)); }},
      {"exponentielle(+inf)", [](FluxAleatoire& f) { static_cast<void>(f.exponentielle(infini)); }},
      {"exponentielle(-inf)",
       [](FluxAleatoire& f) { static_cast<void>(f.exponentielle(-infini)); }},
      {"exponentielle(0)", [](FluxAleatoire& f) { static_cast<void>(f.exponentielle(0.0)); }},
      {"exponentielle(-0)", [](FluxAleatoire& f) { static_cast<void>(f.exponentielle(-0.0)); }},
      {"exponentielle(-1)", [](FluxAleatoire& f) { static_cast<void>(f.exponentielle(-1.0)); }},
      {"poisson(NaN)", [](FluxAleatoire& f) { static_cast<void>(f.poisson(pas_un_nombre)); }},
      {"poisson(+inf)", [](FluxAleatoire& f) { static_cast<void>(f.poisson(infini)); }},
      {"poisson(-inf)", [](FluxAleatoire& f) { static_cast<void>(f.poisson(-infini)); }},
      {"poisson(-1e-300)", [](FluxAleatoire& f) { static_cast<void>(f.poisson(-1e-300)); }},
      {"poisson(double qui suit 10)",
       [](FluxAleatoire& f) { static_cast<void>(f.poisson(std::nextafter(10.0, 11.0))); }},
      {"poisson(11)", [](FluxAleatoire& f) { static_cast<void>(f.poisson(11.0)); }},
  }};

  for (const Appel& appel : appels) {
    DYNAMIC_SECTION("C19 " << appel.nom) {
      // Au milieu d'un bloc, puis juste avant un changement de bloc.
      for (const std::uint32_t lus : {1U, 4U}) {
        CAPTURE(lus);
        FluxAleatoire flux = ouvrir(base);
        sauter(flux, lus);
        CHECK_THROWS_AS(appel.tirer(flux), std::invalid_argument);
        CHECK(flux.mot() == mots_de_base[lus]);
      }
      // Paramètre vérifié avant de prendre un mot : même erreur sur un flux épuisé.
      FluxAleatoire epuise = ouvrir(dernier_bloc);
      sauter(epuise, 4);
      CHECK_THROWS_AS(appel.tirer(epuise), std::invalid_argument);
    }
  }

  SECTION("C19 poisson(10) est accepté") {
    FluxAleatoire flux = ouvrir(base);
    CHECK_NOTHROW(flux.poisson(10.0));
  }
}
