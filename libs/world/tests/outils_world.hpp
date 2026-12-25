// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique world (tranche T0.11) : type exact d'une erreur, copie de
// l'état d'un monde, premier écart entre deux états, au bit près et en clair, affichage.

#include <array>
#include <bit>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"

namespace alife::world::tests {

using core::Energie;
using core::IdEntite;
using core::Instant;
using core::Pas;
using core::Vec2;
using core::Vec3;
using spatial::Espace;
using spatial::Topologie;

inline constexpr double infini = std::numeric_limits<double>::infinity();
inline constexpr double pas_un_nombre = std::numeric_limits<double>::quiet_NaN();
inline constexpr float infini_f = std::numeric_limits<float>::infinity();
inline constexpr float pas_un_nombre_f = std::numeric_limits<float>::quiet_NaN();

inline constexpr std::array<Topologie, 2> deux_topologies{Topologie::Tore, Topologie::Murs};

inline std::string nom_de(Topologie topologie) {
  return topologie == Topologie::Tore ? "tore" : "murs";
}

// --- Erreurs ------------------------------------------------------------------------------------

/// Type exact d'une erreur : std::out_of_range et d'autres dérivent de std::logic_error, comme
/// std::invalid_argument, et CHECK_THROWS_AS accepte aussi les types dérivés.
enum class Erreur : std::uint8_t { Aucune, ArgumentInvalide, Autre };

template <class Appel>
Erreur erreur_de(const Appel& appel) {
  try {
    appel();
  } catch (const std::exception& erreur) {
    return typeid(erreur) == typeid(std::invalid_argument) ? Erreur::ArgumentInvalide
                                                           : Erreur::Autre;
  }
  return Erreur::Aucune;
}

// --- État d'un monde ----------------------------------------------------------------------------

/// Copie de tout ce qui se lit d'un monde.
struct Etat {
  Instant instant{};
  Energie reserve{};  ///< énergie du réservoir
  Parametres reglages{};
  std::vector<Particule> presentes{};
};

inline Etat etat_de(const MondeParticules& monde) {
  const auto vues = monde.particules();
  return {monde.maintenant(), monde.reservoir(), monde.parametres(), {vues.begin(), vues.end()}};
}

/// Nombre écrit avec assez de chiffres pour que deux valeurs différentes s'écrivent différemment :
/// « -0 » n'est pas « 0 ».
template <class Nombre>
std::string ecrire(Nombre nombre) {
  if constexpr (std::floating_point<Nombre>) {
    std::array<char, 40> tampon{};
    const auto fin = std::to_chars(tampon.data(), tampon.data() + tampon.size(), nombre);
    return {tampon.data(), fin.ptr};
  } else {
    return std::to_string(nombre);
  }
}

/// Retient le premier écart entre deux suites de nombres, comparés par leurs bits.
class PremierEcart {
 public:
  template <class Nombre>
  void comparer(const char* nom, Nombre obtenu, Nombre attendu) {
    if (texte_.empty() && !memes_bits(obtenu, attendu)) {
      texte_ = std::string{nom} + " : " + ecrire(obtenu) + " au lieu de " + ecrire(attendu);
    }
  }

  void comparer(const char* nom, Vec3<float> obtenu, Vec3<float> attendu) {
    const std::string debut{nom};
    comparer((debut + " x").c_str(), obtenu.x, attendu.x);
    comparer((debut + " y").c_str(), obtenu.y, attendu.y);
    comparer((debut + " z").c_str(), obtenu.z, attendu.z);
  }

  [[nodiscard]] bool trouve() const { return !texte_.empty(); }
  [[nodiscard]] const std::string& texte() const { return texte_; }

 private:
  template <class Nombre>
  static bool memes_bits(Nombre a, Nombre b) {
    if constexpr (std::same_as<Nombre, double>) {
      return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
    } else if constexpr (std::same_as<Nombre, float>) {
      return std::bit_cast<std::uint32_t>(a) == std::bit_cast<std::uint32_t>(b);
    } else {
      return a == b;
    }
  }

  std::string texte_{};
};

/// Premier écart entre deux états, au bit près ; vide s'ils sont identiques.
inline std::string difference(const Etat& obtenu, const Etat& attendu) {
  PremierEcart ecart;
  ecart.comparer("instant", obtenu.instant.microsecondes(), attendu.instant.microsecondes());
  ecart.comparer("vitesse_max", obtenu.reglages.vitesse_max, attendu.reglages.vitesse_max);
  ecart.comparer("agitation", obtenu.reglages.agitation, attendu.reglages.agitation);
  ecart.comparer("portee_echange", obtenu.reglages.portee_echange, attendu.reglages.portee_echange);
  ecart.comparer("part_echangee", obtenu.reglages.part_echangee, attendu.reglages.part_echangee);
  ecart.comparer("nombre de particules", obtenu.presentes.size(), attendu.presentes.size());
  for (std::size_t rang = 0; rang < attendu.presentes.size() && !ecart.trouve(); ++rang) {
    const Particule& une = obtenu.presentes[rang];
    const Particule& autre = attendu.presentes[rang];
    ecart.comparer("identifiant", une.id.valeur, autre.id.valeur);
    ecart.comparer("position", une.position, autre.position);
    ecart.comparer("vitesse", une.vitesse, autre.vitesse);
    ecart.comparer("energie", une.energie.valeur(), autre.energie.valeur());
    if (ecart.trouve()) {
      return "particule " + ecrire(autre.id.valeur) + ", " + ecart.texte();
    }
  }
  ecart.comparer("reservoir", obtenu.reserve.valeur(), attendu.reserve.valeur());
  return ecart.texte();
}

/// Vide si deux mondes ont le même hash ; sinon, ce qui diffère en premier.
template <class Monde, class AutreMonde>
std::string ecart_des_hash(const Monde& obtenu, const AutreMonde& attendu) {
  if (obtenu.hash() == attendu.hash()) {
    return {};
  }
  const std::string ecart = difference(etat_de(obtenu), etat_de(attendu));
  return ecart.empty() ? "etats egaux, hash differents : dernier identifiant ou calcul du hash"
                       : ecart;
}

// --- Tirages du test ----------------------------------------------------------------------------

/// Nombres tirés par le test lui-même, dans l'usage Essai : aucun lien avec ceux du monde.
class Tirages {
 public:
  explicit Tirages(std::uint64_t graine)
      : flux_{core::Aleatoire{graine}.flux_monde(core::Usage::Essai, core::NumeroPas{0})} {}

  /// Point de l'espace, jamais sur le côté.
  Vec2<float> point(const Espace& espace) {
    const float x = flux_.uniformef() * espace.taille().x;
    const float y = flux_.uniformef() * espace.taille().y;
    return {x, y};
  }

  /// Vitesse dont chaque composante est entre -limite et limite.
  Vec2<float> vitesse(float limite) {
    const float x = limite * (2.0F * flux_.uniformef() - 1.0F);
    const float y = limite * (2.0F * flux_.uniformef() - 1.0F);
    return {x, y};
  }

  Energie energie(double maximum) { return Energie{maximum * flux_.uniforme()}; }

  /// Entier de 0 à borne - 1.
  std::size_t rang(std::size_t borne) { return flux_.entier(static_cast<std::uint32_t>(borne)); }

 private:
  core::FluxAleatoire flux_;
};

}  // namespace alife::world::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::world::tests::Erreur> {
  static std::string convert(alife::world::tests::Erreur erreur) {
    switch (erreur) {
      case alife::world::tests::Erreur::Aucune:
        return "aucune erreur";
      case alife::world::tests::Erreur::ArgumentInvalide:
        return "std::invalid_argument";
      case alife::world::tests::Erreur::Autre:
        break;
    }
    return "une erreur d'un autre type";
  }
};

template <>
struct StringMaker<alife::world::Reponse> {
  static std::string convert(const alife::world::Reponse& reponse) {
    static constexpr std::array<const char*, 7> noms{
        "acceptee",        "PositionHorsDuMonde",  "VitesseInvalide",
        "EnergieInvalide", "ReservoirInsuffisant", "ParticuleInconnue",
        "ValeurInvalide"};
    const auto rang = static_cast<std::size_t>(reponse.refus);
    return std::string{rang < noms.size() ? noms[rang] : "refus inconnu"} + ", particule " +
           std::to_string(reponse.entite.valeur);
  }
};

template <>
struct StringMaker<alife::core::Energie> {
  static std::string convert(const alife::core::Energie& energie) {
    return alife::world::tests::ecrire(energie.valeur()) + " J";
  }
};

}  // namespace Catch
