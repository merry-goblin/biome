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

#include "alife/core/hachage.hpp"

namespace {

using alife::core::HacheurEtat;

constexpr std::uint64_t gamma_splitmix = 0x9E37'79B9'7F4A'7C15U;

// --- Construction recalculée (fiche, section 1, « Choix de l'interface H ») ---------------------

/// Mélange de SplitMix64.
std::uint64_t melange_formule(std::uint64_t z) {
  z = (z ^ (z >> 30U)) * 0xBF58'476D'1CE4'E5B9U;
  z = (z ^ (z >> 27U)) * 0x94D0'49BB'1331'11EBU;
  return z ^ (z >> 31U);
}

/// Hash attendu d'une suite de mots.
std::uint64_t hash_formule(const std::vector<std::uint64_t>& mots) {
  std::uint64_t h = 0;
  for (const std::uint64_t mot : mots) {
    h = melange_formule(h + gamma_splitmix + mot);
  }
  return melange_formule(h + gamma_splitmix + std::uint64_t{mots.size()});
}

/// Mot d'un entier signé de cette largeur (8 à 64 bits), donné par ses bits : extension du signe,
/// écrite sans aucune conversion signée.
std::uint64_t mot_signe(std::uint64_t brut, unsigned largeur) {
  const std::uint64_t masque = ~std::uint64_t{0} >> (64U - largeur);
  const std::uint64_t bits = brut & masque;
  const bool negatif = (bits >> (largeur - 1U)) != 0U;
  return negatif ? (bits | ~masque) : bits;
}

// --- Suites hachées -----------------------------------------------------------------------------

/// Hash d'une suite d'au moins une valeur, de types quelconques, par le hacheur testé.
template <class... Types>
std::uint64_t hash_de(Types... valeurs) {
  HacheurEtat hacheur;
  (hacheur.ajouter(valeurs), ...);
  return hacheur.valeur();
}

/// Hash d'une suite de mots de 64 bits, par le hacheur testé.
std::uint64_t hash_des_mots(const std::vector<std::uint64_t>& mots) {
  HacheurEtat hacheur;
  for (const std::uint64_t mot : mots) {
    hacheur.ajouter(mot);
  }
  return hacheur.valeur();
}

/// `double` et `float` donnés par leurs bits.
double double_de(std::uint64_t bits) {
  return std::bit_cast<double>(bits);
}

float float_de(std::uint32_t bits) {
  return std::bit_cast<float>(bits);
}

// Les deux NaN de la table H.
constexpr std::uint64_t bits_nan_positif = 0x7FF8'0000'0000'0000U;
constexpr std::uint64_t bits_nan_negatif = 0xFFF8'0000'0000'0000U;

// --- Valeurs mêlées (fiche, section 1, « Invariants ») ------------------------------------------

/// Valeur de l'un des types acceptés, donnée par ses bits de poids faible.
struct Valeur {
  int sorte{};  ///< 0 : bool ; 1 à 4 : signés de 8 à 64 bits ; 5 à 8 : non signés ; 9 et 10 : float
                ///< et double
  std::uint64_t brut{};
};

constexpr int nombre_de_sortes = 11;

/// Pour RapidCheck : affichage d'un contre-exemple.
void showValue(const Valeur& valeur, std::ostream& flux) {  // NOLINT(readability-identifier-naming)
  constexpr std::array<const char*, nombre_de_sortes> noms{
      "bool", "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "float", "double"};
  flux << noms[static_cast<std::size_t>(valeur.sorte)] << " de bits " << valeur.brut;
}

/// Mots remarquables (nul, tous les bits, bit de signe en 8, 32 et 64 bits) et mots quelconques,
/// petits aussi bien que grands, ou proches de 2^64.
rc::Gen<std::uint64_t> gen_mot() {
  return rc::gen::resize(100, rc::gen::apply(
                                  [](int choix, int largeur, std::uint64_t brut) -> std::uint64_t {
                                    constexpr std::uint64_t tous = ~std::uint64_t{0};
                                    const std::uint64_t petit =
                                        brut & (tous >> static_cast<unsigned>(64 - largeur));
                                    switch (choix) {
                                      case 0:
                                        return 0U;
                                      case 1:
                                        return tous;
                                      case 2:
                                        return std::uint64_t{1} << 63U;
                                      case 3:
                                        return std::uint64_t{1} << 31U;
                                      case 4:
                                        return std::uint64_t{1} << 7U;
                                      case 5:
                                      case 6:
                                        return ~petit;
                                      default:
                                        return petit;
                                    }
                                  },
                                  rc::gen::inRange(0, 16), rc::gen::inRange(1, 65),
                                  rc::gen::arbitrary<std::uint64_t>()));
}

/// Bits d'un flottant sans NaN : un NaN devient fini par effacement du bit de poids fort de
/// l'exposant (les seuls NaN testés sont ceux de la table H).
std::uint32_t bits_float(std::uint64_t brut) {
  const auto bits = static_cast<std::uint32_t>(brut & 0xFFFF'FFFFU);
  const bool est_nan = (bits & 0x7FFF'FFFFU) > 0x7F80'0000U;
  return est_nan ? (bits & 0xBFFF'FFFFU) : bits;
}

std::uint64_t bits_double(std::uint64_t brut) {
  const bool est_nan = (brut & 0x7FFF'FFFF'FFFF'FFFFU) > 0x7FF0'0000'0000'0000U;
  return est_nan ? (brut & 0xBFFF'FFFF'FFFF'FFFFU) : brut;
}

/// Ajoute la valeur au hacheur testé, dans son type.
void ajouter_valeur(HacheurEtat& hacheur, const Valeur& valeur) {
  const std::uint64_t brut = valeur.brut;
  const auto bits8 = static_cast<std::uint8_t>(brut & 0xFFU);
  const auto bits16 = static_cast<std::uint16_t>(brut & 0xFFFFU);
  const auto bits32 = static_cast<std::uint32_t>(brut & 0xFFFF'FFFFU);
  switch (valeur.sorte) {
    case 0:
      hacheur.ajouter((brut & 1U) != 0U);
      break;
    case 1:
      hacheur.ajouter(std::bit_cast<std::int8_t>(bits8));
      break;
    case 2:
      hacheur.ajouter(std::bit_cast<std::int16_t>(bits16));
      break;
    case 3:
      hacheur.ajouter(std::bit_cast<std::int32_t>(bits32));
      break;
    case 4:
      hacheur.ajouter(std::bit_cast<std::int64_t>(brut));
      break;
    case 5:
      hacheur.ajouter(bits8);
      break;
    case 6:
      hacheur.ajouter(bits16);
      break;
    case 7:
      hacheur.ajouter(bits32);
      break;
    case 8:
      hacheur.ajouter(brut);
      break;
    case 9:
      hacheur.ajouter(float_de(bits_float(brut)));
      break;
    default:
      hacheur.ajouter(double_de(bits_double(brut)));
      break;
  }
}

/// Mot de 64 bits que le contrat attribue à cette valeur.
std::uint64_t mot_formule(const Valeur& valeur) {
  switch (valeur.sorte) {
    case 0:
      return valeur.brut & 1U;
    case 1:
      return mot_signe(valeur.brut, 8);
    case 2:
      return mot_signe(valeur.brut, 16);
    case 3:
      return mot_signe(valeur.brut, 32);
    case 4:
      return valeur.brut;
    case 5:
      return valeur.brut & 0xFFU;
    case 6:
      return valeur.brut & 0xFFFFU;
    case 7:
      return valeur.brut & 0xFFFF'FFFFU;
    case 8:
      return valeur.brut;
    case 9:
      return std::uint64_t{bits_float(valeur.brut)};
    default:
      return bits_double(valeur.brut);
  }
}

std::vector<std::uint64_t> mots_formule(const std::vector<Valeur>& valeurs) {
  std::vector<std::uint64_t> mots;
  mots.reserve(valeurs.size());
  for (const Valeur& valeur : valeurs) {
    mots.push_back(mot_formule(valeur));
  }
  return mots;
}

std::uint64_t hash_des_valeurs(const std::vector<Valeur>& valeurs) {
  HacheurEtat hacheur;
  for (const Valeur& valeur : valeurs) {
    ajouter_valeur(hacheur, valeur);
  }
  return hacheur.valeur();
}

rc::Gen<Valeur> gen_valeur_melee() {
  return rc::gen::resize(
      100, rc::gen::apply([](int sorte, std::uint64_t brut) { return Valeur{sorte, brut}; },
                          rc::gen::inRange(0, nombre_de_sortes), gen_mot()));
}

/// Entier de `minimum` à `maximum`, tout l'intervalle dès le premier cas.
rc::Gen<int> gen_indice(int minimum, int maximum) {
  return rc::gen::resize(100, rc::gen::inRange(minimum, maximum + 1));
}

/// Longueur de `minimum` à `maximum`, puis suite de cette longueur.
template <class T>
std::vector<T> tirer_suite(int minimum, int maximum, const rc::Gen<T>& gen) {
  const int longueur = *gen_indice(minimum, maximum).as("longueur");
  return *rc::gen::container<std::vector<T>>(static_cast<std::size_t>(longueur), gen).as("suite");
}

/// Deux rangs différents d'une suite d'au moins deux valeurs.
std::pair<std::size_t, std::size_t> tirer_deux_rangs(std::size_t taille) {
  const auto n = static_cast<int>(taille);
  const int premier = *gen_indice(0, n - 1).as("premier rang");
  const int ecart = *gen_indice(1, n - 1).as("écart");
  return {static_cast<std::size_t>(premier), static_cast<std::size_t>((premier + ecart) % n)};
}

}  // namespace

// --- C12 : construction -------------------------------------------------------------------------

TEST_CASE("C12 T07 - sorties publiees de SplitMix64", "[core][hachage][C12]") {
  struct Ligne {
    std::uint64_t mot;
    std::uint64_t sortie;
  };
  constexpr std::array<Ligne, 8> table{{
      {0x0965'D25F'376C'8410U, 6'457'827'717'110'365'317U},
      {0xC89F'563B'ED78'0116U, 3'203'168'211'198'807'973U},
      {0x7FFF'541F'82EB'9E12U, 9'817'491'932'198'370'423U},
      {0x60D4'9936'E3CE'7CB3U, 4'593'380'528'125'082'431U},
      {0x8ADF'C4CD'5F8A'70B9U, 16'408'922'859'458'223'821U},
      {0xED08'57AE'2ACE'C6D7U, 1'985'237'415'132'408'290U},
      {0x2C88'84EA'7881'F0DDU, 2'979'275'885'539'914'483U},
      {0x09C7'9AFF'73DF'4C27U, 13'511'426'838'097'143'398U},
  }};
  for (const Ligne& ligne : table) {
    CAPTURE(ligne.mot);
    CHECK(hash_de(ligne.mot) == ligne.sortie);
  }
}

TEST_CASE("C12 T07 - vecteurs maison", "[core][hachage][C12]") {
  SECTION("C12 suites d'entiers") {
    CHECK(HacheurEtat{}.valeur() == 0xE220'A839'7B1D'CDAFU);
    CHECK(hash_de(0) == 0x2A98'F501'AF37'E97FU);
    CHECK(hash_de(0, 0) == 0x9328'BE5E'FF96'922FU);
    CHECK(hash_de(0, 0, 0, 0, 0, 0, 0) == 0xB5FF'02FE'C26E'25C7U);
    CHECK(hash_de(1) == 0x86D6'FD95'3217'AE03U);
    CHECK(hash_de(true) == 0x86D6'FD95'3217'AE03U);
    CHECK(hash_de(1, 2) == 0x8BC4'4036'4068'FD88U);
    CHECK(hash_de(2, 1) == 0xA6AC'6A00'E3F5'01CCU);
    CHECK(hash_de(1, 2, 3) == 0xC392'F828'7629'21E5U);
    CHECK(hash_de(1'234'567) == 0x71AF'1D06'89CC'A354U);
  }

  SECTION("C12 bornes des types entiers") {
    constexpr std::uint64_t moins_un = 0x6863'1D79'EEAD'940DU;
    CHECK(hash_de(std::int8_t{-1}) == moins_un);
    CHECK(hash_de(std::int16_t{-1}) == moins_un);
    CHECK(hash_de(std::int32_t{-1}) == moins_un);
    CHECK(hash_de(std::int64_t{-1}) == moins_un);
    CHECK(hash_de(std::uint8_t{255}) == 0x53B5'AA07'7E9A'E6BDU);
    CHECK(hash_de(std::uint32_t{0xFFFF'FFFFU}) == 0x3336'FA28'8CD3'53A9U);
    CHECK(hash_de((std::numeric_limits<std::int64_t>::min)()) == 0x86F5'205C'BB1E'CA52U);
    CHECK(hash_de(std::uint64_t{0x61C8'8646'80B5'83EBU}) == 0x910A'2DEC'8902'5CC1U);
  }

  SECTION("C12 flottants") {
    CHECK(hash_de(1.0) == 0x2B0C'FCD4'C718'A206U);
    CHECK(hash_de(1.0F) == 0x6A58'5FF5'F491'7992U);
    CHECK(hash_de(-0.0) == 0x86F5'205C'BB1E'CA52U);
    CHECK(hash_de(-0.0F) == 0x7CCC'3D12'EF7F'FA71U);
    CHECK(hash_de(std::numeric_limits<double>::infinity()) == 0x8604'8B29'F75F'45E3U);
    CHECK(hash_de(double_de(bits_nan_positif)) == 0x4B5F'58E5'D600'E318U);
    CHECK(hash_de(double_de(bits_nan_negatif)) == 0xAC33'DF6E'4059'BA1AU);
  }

  SECTION("C12 types mêlés") {
    CHECK(hash_de(std::int16_t{3}, std::int64_t{-2}, std::uint32_t{0xFFFF'FFFFU}, 0.5F, -2.5,
                  true) == 0xCAF4'F51D'5461'908EU);
  }
}

TEST_CASE("C12 T07 - lecture et copie", "[core][hachage][C12]") {
  constexpr std::uint64_t hash_1 = 0x86D6'FD95'3217'AE03U;
  constexpr std::uint64_t hash_1_2 = 0x8BC4'4036'4068'FD88U;
  constexpr std::uint64_t hash_1_2_3 = 0xC392'F828'7629'21E5U;

  SECTION("C12 lire le hash ne change pas la suite") {
    HacheurEtat hacheur;
    CHECK(hacheur.valeur() == 0xE220'A839'7B1D'CDAFU);
    hacheur.ajouter(1);
    CHECK(hacheur.valeur() == hash_1);
    CHECK(hacheur.valeur() == hash_1);
    hacheur.ajouter(2);
    CHECK(hacheur.valeur() == hash_1_2);
    hacheur.ajouter(3);
    CHECK(hacheur.valeur() == hash_1_2_3);
    CHECK(hacheur.valeur() == hash_1_2_3);
  }

  SECTION("C12 une copie et l'original continuent chacun de leur côté") {
    HacheurEtat original;
    original.ajouter(1);
    HacheurEtat copie{original};
    original.ajouter(2);
    CHECK(original.valeur() == hash_1_2);
    CHECK(copie.valeur() == hash_1);
    copie.ajouter(2);
    copie.ajouter(3);
    CHECK(original.valeur() == hash_1_2);
    CHECK(copie.valeur() == hash_1_2_3);

    copie = original;
    original.ajouter(3);
    CHECK(copie.valeur() == hash_1_2);
    CHECK(original.valeur() == hash_1_2_3);
  }

  SECTION("C12 deux hacheurs employés en alternance ne se mêlent pas") {
    HacheurEtat a;
    HacheurEtat b;
    a.ajouter(1);
    b.ajouter(2);
    a.ajouter(2);
    b.ajouter(1);
    CHECK(a.valeur() == hash_1_2);
    CHECK(b.valeur() == 0xA6AC'6A00'E3F5'01CCU);
  }
}

TEST_CASE("C12 T07 - propriete - construction recalculee", "[core][hachage][C12]") {
  // Le mélange du test est d'abord contrôlé sur les sorties publiées : la k-ième sortie de
  // SplitMix64 vaut mélange(graine + k × gamma).
  constexpr std::array<std::uint64_t, 5> sorties_a{
      6'457'827'717'110'365'317U, 3'203'168'211'198'807'973U, 9'817'491'932'198'370'423U,
      4'593'380'528'125'082'431U, 16'408'922'859'458'223'821U};
  constexpr std::array<std::uint64_t, 3> sorties_b{
      1'985'237'415'132'408'290U, 2'979'275'885'539'914'483U, 13'511'426'838'097'143'398U};
  std::uint64_t etat = 1'234'567U;
  for (const std::uint64_t sortie : sorties_a) {
    etat += gamma_splitmix;
    REQUIRE(melange_formule(etat) == sortie);
  }
  etat = 1'477'776'061'723'855'037U;
  for (const std::uint64_t sortie : sorties_b) {
    etat += gamma_splitmix;
    REQUIRE(melange_formule(etat) == sortie);
  }

  rc::prop("C12 hash d'une suite de 0 à 50 valeurs mêlées = construction de la fiche", [] {
    const std::vector<Valeur> valeurs = tirer_suite(0, 50, gen_valeur_melee());
    RC_ASSERT(hash_des_valeurs(valeurs) == hash_formule(mots_formule(valeurs)));
  });

  rc::prop("C12 de même en lisant le hash après chaque ajout", [] {
    const std::vector<Valeur> valeurs = tirer_suite(0, 50, gen_valeur_melee());
    HacheurEtat hacheur;
    std::vector<std::uint64_t> mots;
    RC_ASSERT(hacheur.valeur() == hash_formule(mots));
    for (const Valeur& valeur : valeurs) {
      ajouter_valeur(hacheur, valeur);
      mots.push_back(mot_formule(valeur));
      RC_ASSERT(hacheur.valeur() == hash_formule(mots));
    }
  });
}

// --- C13 : un seul bit --------------------------------------------------------------------------

namespace {

/// Nombre de bits (parmi 64 × longueur) dont l'inversion laisse le hash inchangé.
std::size_t inversions_sans_effet(std::vector<std::uint64_t> mots) {
  const std::uint64_t reference = hash_des_mots(mots);
  std::size_t anomalies = 0;
  for (std::uint64_t& mot : mots) {
    for (unsigned rang = 0; rang < 64U; ++rang) {
      const std::uint64_t bit = std::uint64_t{1} << rang;
      mot ^= bit;
      anomalies += hash_des_mots(mots) == reference ? 1U : 0U;
      mot ^= bit;
    }
  }
  return anomalies;
}

}  // namespace

TEST_CASE("C13 T07 - un seul bit - suites de 1 a 24 mots", "[core][hachage][C13]") {
  SECTION("C13 mots nuls") {
    for (std::size_t longueur = 1; longueur <= 24; ++longueur) {
      CAPTURE(longueur);
      CHECK(inversions_sans_effet(std::vector<std::uint64_t>(longueur, 0U)) == 0U);
    }
  }

  SECTION("C13 mots quelconques") {
    // Suite fixe : mots 1, 1 + g, 1 + 2g… avec g = gamma.
    std::vector<std::uint64_t> mots;
    for (std::size_t longueur = 1; longueur <= 24; ++longueur) {
      CAPTURE(longueur);
      mots.push_back(mots.empty() ? 1U : mots.back() + gamma_splitmix);
      CHECK(inversions_sans_effet(mots) == 0U);
    }
  }
}

TEST_CASE("C13 T07 - propriete - une seule valeur differente", "[core][hachage][C13]") {
  rc::prop("C13 inverser n'importe quel bit d'une suite de 1 à 24 mots change le hash",
           [] { RC_ASSERT(inversions_sans_effet(tirer_suite(1, 24, gen_mot())) == 0U); });

  rc::prop("C13 remplacer une seule valeur par une autre change le hash", [] {
    std::vector<Valeur> valeurs = tirer_suite(1, 24, gen_valeur_melee());
    const std::uint64_t reference = hash_des_valeurs(valeurs);
    const auto rang =
        static_cast<std::size_t>(*gen_indice(0, static_cast<int>(valeurs.size()) - 1).as("rang"));
    const std::uint64_t ancien_mot = mot_formule(valeurs[rang]);
    Valeur autre = *gen_valeur_melee().as("autre valeur");
    if (mot_formule(autre) == ancien_mot) {  // même mot, donc même hash : on en prend un voisin
      autre = Valeur{8, ancien_mot ^ 1U};
    }
    valeurs[rang] = autre;
    RC_ASSERT(hash_des_valeurs(valeurs) != reference);
  });
}

// --- C14 : ordre, longueur, frontières ----------------------------------------------------------

TEST_CASE("C14 T07 - ordre longueur et frontieres", "[core][hachage][C14]") {
  SECTION("C14 l'ordre compte") {
    CHECK(hash_de(1, 2) != hash_de(2, 1));
    CHECK(hash_de(0, 1) != hash_de(1, 0));
    CHECK(hash_de(1.0, -1.0) != hash_de(-1.0, 1.0));
  }

  SECTION("C14 suites de 0 à 1 000 zéros, toutes différentes") {
    HacheurEtat hacheur;
    std::vector<std::uint64_t> hashs{hacheur.valeur()};
    for (int i = 0; i < 1000; ++i) {
      hacheur.ajouter(0);
      hashs.push_back(hacheur.valeur());
    }
    std::sort(hashs.begin(), hashs.end());
    const auto fin = std::unique(hashs.begin(), hashs.end());
    CHECK(fin - hashs.begin() == 1001);
  }

  SECTION("C14 la suite vide et une valeur qui laisse l'état nul") {
    CHECK(HacheurEtat{}.valeur() != hash_de(std::uint64_t{0x61C8'8646'80B5'83EBU}));
  }

  SECTION("C14 deux entiers de 32 bits et l'entier de 64 bits qui les réunit") {
    constexpr std::uint32_t bas = 0x89AB'CDEFU;
    constexpr std::uint32_t haut = 0x0123'4567U;
    constexpr std::uint64_t reunis = 0x0123'4567'89AB'CDEFU;
    CHECK(hash_de(bas, haut) != hash_de(reunis));
    CHECK(hash_de(haut, bas) != hash_de(reunis));
    CHECK(hash_de(std::uint32_t{1}, std::uint32_t{0}) != hash_de(std::uint64_t{1}));
    CHECK(hash_de(std::uint32_t{0}, std::uint32_t{0}) != hash_de(std::uint64_t{0}));
  }

  SECTION("C14 [1, 2] [3] et [1] [2, 3], avec la taille avant les éléments") {
    CHECK(hash_de(2, 1, 2, 1, 3) != hash_de(1, 1, 2, 2, 3));
  }

  SECTION("C14 les mêmes listes sans les tailles : même hash, d'où la règle") {
    HacheurEtat premier;
    for (const int element : std::vector<int>{1, 2}) {
      premier.ajouter(element);
    }
    for (const int element : std::vector<int>{3}) {
      premier.ajouter(element);
    }
    HacheurEtat second;
    for (const int element : std::vector<int>{1}) {
      second.ajouter(element);
    }
    for (const int element : std::vector<int>{2, 3}) {
      second.ajouter(element);
    }
    CHECK(premier.valeur() == second.valeur());
    CHECK(premier.valeur() == 0xC392'F828'7629'21E5U);  // table H : 1, 2, 3
  }
}

TEST_CASE("C14 T07 - propriete - ordre et frontieres", "[core][hachage][C14]") {
  // Seulement presque sûr (une exception sur 2^64) ; la graine étant fixe, le résultat est
  // toujours le même.
  rc::prop("C14 échanger deux valeurs différentes change le hash", [] {
    std::vector<Valeur> valeurs = tirer_suite(2, 24, gen_valeur_melee());
    const auto [i, j] = tirer_deux_rangs(valeurs.size());
    if (mot_formule(valeurs[i]) == mot_formule(valeurs[j])) {  // les rendre différentes
      valeurs[j] = Valeur{8, mot_formule(valeurs[i]) ^ 1U};
    }
    const std::uint64_t reference = hash_des_valeurs(valeurs);
    std::swap(valeurs[i], valeurs[j]);
    RC_ASSERT(hash_des_valeurs(valeurs) != reference);
  });

  rc::prop("C14 deux entiers de 32 bits et l'entier de 64 bits qui les réunit", [] {
    const std::uint64_t reunis = *gen_mot().as("entier de 64 bits");
    const auto bas = static_cast<std::uint32_t>(reunis & 0xFFFF'FFFFU);
    const auto haut = static_cast<std::uint32_t>(reunis >> 32U);
    RC_ASSERT(hash_de(bas, haut) != hash_de(reunis));
    RC_ASSERT(hash_de(haut, bas) != hash_de(reunis));
  });
}

// --- C15 : types et bits ------------------------------------------------------------------------

namespace {

template <class... Types>
struct Liste {};

/// Tous les types entiers du contrat. `long` : 32 bits sous Windows, 64 sous Linux.
using Entiers = Liste<std::int8_t, std::int16_t, std::int32_t, std::int64_t, long, long long,
                      std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t, unsigned long,
                      unsigned long long, std::size_t>;

/// Hash de cette valeur dans le type T.
template <class T, class Nombre>
std::uint64_t hash_en(Nombre nombre) {
  return hash_de(static_cast<T>(nombre));
}

/// Nombre de types de la liste qui peuvent représenter ce nombre.
template <class... Types, class Nombre>
int types_possibles(Liste<Types...> /*types*/, Nombre nombre) {
  return ((std::in_range<Types>(nombre) ? 1 : 0) + ...);
}

/// Parmi eux, nombre de types qui donnent ce hash.
template <class... Types, class Nombre>
int types_conformes(Liste<Types...> /*types*/, Nombre nombre, std::uint64_t attendu) {
  return ((std::in_range<Types>(nombre) && hash_en<Types>(nombre) == attendu ? 1 : 0) + ...);
}

}  // namespace

TEST_CASE("C15 T07 - meme entier et meme hash dans tous les types", "[core][hachage][C15]") {
  struct Ligne {
    std::int64_t nombre;
    std::uint64_t hash;  // table H
    int types;           // types capables de représenter le nombre
  };
  // Dernière colonne : -1 dans les 6 types signés ; 255 dans tous sauf int8 ; 1 234 567 dans tous
  // sauf ceux de 8 et 16 bits.
  constexpr std::array<Ligne, 5> table{{
      {-1, 0x6863'1D79'EEAD'940DU, 6},
      {0, 0x2A98'F501'AF37'E97FU, 13},
      {1, 0x86D6'FD95'3217'AE03U, 13},
      {255, 0x53B5'AA07'7E9A'E6BDU, 12},
      {1'234'567, 0x71AF'1D06'89CC'A354U, 9},
  }};
  for (const Ligne& ligne : table) {
    CAPTURE(ligne.nombre);
    CHECK(types_possibles(Entiers{}, ligne.nombre) == ligne.types);
    CHECK(types_conformes(Entiers{}, ligne.nombre, ligne.hash) == ligne.types);
  }

  SECTION("C15 2^32 - 1, sur 32 bits non signés et sur 64 bits") {
    constexpr std::uint64_t attendu = 0x3336'FA28'8CD3'53A9U;
    CHECK(hash_de(std::uint32_t{0xFFFF'FFFFU}) == attendu);
    CHECK(hash_de(std::int64_t{0xFFFF'FFFF}) == attendu);
    CHECK(hash_de(std::uint64_t{0xFFFF'FFFFU}) == attendu);
  }

  SECTION("C15 vrai vaut 1, faux vaut 0") {
    CHECK(hash_de(true) == 0x86D6'FD95'3217'AE03U);
    CHECK(hash_de(false) == 0x2A98'F501'AF37'E97FU);
  }
}

TEST_CASE("C15 T07 - bits bruts", "[core][hachage][C15]") {
  SECTION("C15 -1 et 255, sur 8 bits, diffèrent") {
    CHECK(hash_de(std::int8_t{-1}) != hash_de(std::uint8_t{255}));
  }

  SECTION("C15 -0 et +0 diffèrent") {
    CHECK(hash_de(-0.0) != hash_de(0.0));
    CHECK(hash_de(-0.0F) != hash_de(0.0F));
    CHECK(hash_de(0.0) == 0x2A98'F501'AF37'E97FU);  // mêmes bits que l'entier 0
    CHECK(hash_de(0.0F) == 0x2A98'F501'AF37'E97FU);
  }

  SECTION("C15 deux NaN de bits différents diffèrent") {
    CHECK(hash_de(double_de(bits_nan_positif)) != hash_de(double_de(bits_nan_negatif)));
  }

  SECTION("C15 1 en float et 1 en double diffèrent") {
    CHECK(hash_de(1.0F) != hash_de(1.0));
  }
}

TEST_CASE("C15 T07 - propriete - types entiers", "[core][hachage][C15]") {
  rc::prop("C15 un entier signé : même hash dans tous les types qui le contiennent", [] {
    const unsigned largeur = 8U << static_cast<unsigned>(*gen_indice(0, 3).as("log2 des octets"));
    const std::uint64_t mot = mot_signe(*gen_mot().as("bits"), largeur);
    const auto nombre = std::bit_cast<std::int64_t>(mot);
    const int possibles = types_possibles(Entiers{}, nombre);
    RC_LOG() << "nombre " << nombre << ", types " << possibles << '\n';
    RC_ASSERT(possibles >= 2);  // au moins int64_t et long long
    RC_ASSERT(types_conformes(Entiers{}, nombre, hash_formule({mot})) == possibles);
  });

  rc::prop("C15 un entier non signé : même hash dans tous les types qui le contiennent", [] {
    const unsigned largeur = 8U << static_cast<unsigned>(*gen_indice(0, 3).as("log2 des octets"));
    const std::uint64_t nombre = *gen_mot().as("bits") & (~std::uint64_t{0} >> (64U - largeur));
    const int possibles = types_possibles(Entiers{}, nombre);
    RC_LOG() << "nombre " << nombre << ", types " << possibles << '\n';
    RC_ASSERT(possibles >= 3);  // au moins uint64_t, unsigned long long et size_t
    RC_ASSERT(types_conformes(Entiers{}, nombre, hash_formule({nombre})) == possibles);
  });
}

TEST_CASE("C15 T07 - propriete - signe de deux double", "[core][hachage][C15]") {
  rc::prop("C15 changer le signe de deux double d'une suite change le hash", [] {
    std::vector<std::uint64_t> suite = tirer_suite(2, 24, gen_mot());
    for (std::uint64_t& bits : suite) {
      bits = bits_double(bits);
    }
    const auto [i, j] = tirer_deux_rangs(suite.size());
    const auto hacher = [&suite] {
      HacheurEtat hacheur;
      for (const std::uint64_t bits : suite) {
        hacheur.ajouter(double_de(bits));
      }
      return hacheur.valeur();
    };
    const std::uint64_t reference = hacher();
    constexpr std::uint64_t signe = std::uint64_t{1} << 63U;
    suite[i] ^= signe;
    suite[j] ^= signe;
    RC_ASSERT(hacher() != reference);
  });
}
