// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique command (tranche T0.11) : type exact d'une erreur, journal
// écrit en clair, commandes tirées au hasard, affichage.

#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/command/commandes.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"

namespace alife::command::tests {

using core::Energie;
using core::IdEntite;
using core::Instant;
using core::Pas;
using core::Vec2;
using spatial::Espace;
using spatial::Topologie;
using world::Depart;
using world::Parametre;
using world::Refus;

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

// --- Journal en clair ---------------------------------------------------------------------------

template <class Nombre>
std::string ecrire(Nombre nombre) {
  std::array<char, 40> tampon{};
  const auto fin = std::to_chars(tampon.data(), tampon.data() + tampon.size(), nombre);
  return {tampon.data(), fin.ptr};
}

inline std::string ecrire(const Commande& commande) {
  if (const auto* const ajout = std::get_if<AjouterParticule>(&commande)) {
    const std::string texte = "ajouter en (" + ecrire(ajout->position.x) + " ; " +
                              ecrire(ajout->position.y) + "), " + ecrire(ajout->energie.valeur()) +
                              " J";
    return ajout->vitesse == Vec2<float>{} ? texte
                                           : texte + ", vitesse (" + ecrire(ajout->vitesse.x) +
                                                 " ; " + ecrire(ajout->vitesse.y) + ")";
  }
  if (const auto* const retrait = std::get_if<RetirerParticule>(&commande)) {
    return "retirer " + ecrire(retrait->id.valeur);
  }
  const auto& reglage = std::get<ModifierParametre>(commande);
  constexpr std::array<const char*, 4> noms{"VitesseMax", "Agitation", "PorteeEchange",
                                            "PartEchangee"};
  return std::string{noms.at(static_cast<std::size_t>(reglage.parametre))} + " = " +
         ecrire(reglage.valeur);
}

inline std::string ecrire(const world::Reponse& reponse) {
  constexpr std::array<const char*, 7> noms{
      "acceptee",        "PositionHorsDuMonde",  "VitesseInvalide",
      "EnergieInvalide", "ReservoirInsuffisant", "ParticuleInconnue",
      "ValeurInvalide"};
  const std::string texte = noms.at(static_cast<std::size_t>(reponse.refus));
  return reponse.entite == IdEntite{} ? texte
                                      : texte + ", particule " + ecrire(reponse.entite.valeur);
}

/// Une ligne du journal : « date : commande -> réponse ».
inline std::string ecrire(const Entree& entree) {
  return ecrire(entree.instant.microsecondes()) + " : " + ecrire(entree.commande) + " -> " +
         ecrire(entree.reponse);
}

/// Première différence entre deux journaux ; vide s'ils sont égaux.
inline std::string difference(const std::vector<Entree>& obtenu,
                              const std::vector<Entree>& attendu) {
  if (obtenu == attendu) {
    return {};
  }
  const std::size_t communes = std::min(obtenu.size(), attendu.size());
  for (std::size_t rang = 0; rang < communes; ++rang) {
    if (obtenu[rang] != attendu[rang]) {
      return "ligne " + ecrire(rang) + " : <" + ecrire(obtenu[rang]) + "> au lieu de <" +
             ecrire(attendu[rang]) + ">";
    }
  }
  return ecrire(obtenu.size()) + " lignes au lieu de " + ecrire(attendu.size());
}

inline std::size_t nombre_de_refus(const std::vector<Entree>& journal) {
  return static_cast<std::size_t>(
      std::count_if(journal.begin(), journal.end(),
                    [](const Entree& entree) { return entree.reponse.refus != Refus::Aucun; }));
}

// --- Commandes au hasard ------------------------------------------------------------------------

struct CommandeDatee {
  Instant instant{};
  Commande commande{};
};

inline void soumettre_tout(Simulation& simulation, const std::vector<CommandeDatee>& commandes) {
  for (const CommandeDatee& datee : commandes) {
    simulation.soumettre(datee.instant, datee.commande);
  }
}

/// Départ des essais au hasard : cent particules qui se touchent souvent, et un réservoir de 120 J
/// environ, que les ajouts épuisent. Mouvement toutes les 10 ms, échange toutes les 15 ms.
inline Depart depart_d_essai(std::uint64_t graine, Topologie topologie) {
  return {.graine = graine,
          .espace = Espace{{12.0F, 9.0F}, topologie},
          .nombre_particules = 100,
          .energie_totale = Energie{240.0},
          .energie_max_initiale = Energie{2.4},
          .periode_mouvement = Pas{10'000},
          .periode_echange = Pas{15'000}};
}

/// Commandes pour ce départ, tirées par le test : moitié d'ajouts, un quart de retraits, un quart
/// de réglages, dont certains seront refusés. Vingt dates possibles, de 0 à 225 001 us, donc
/// souvent les mêmes : au début d'un pas du mouvement, de l'échange ou des deux, ou de rien ; et
/// une microseconde après. Elles ne sont pas dans l'ordre du temps.
inline std::vector<CommandeDatee> commandes_au_hasard(std::uint64_t graine, std::size_t nombre) {
  core::FluxAleatoire flux =
      core::Aleatoire{graine}.flux_monde(core::Usage::Essai, core::NumeroPas{0});
  const auto entre = [&](double minimum, double maximum) {
    return minimum + (maximum - minimum) * flux.uniforme();
  };
  std::vector<CommandeDatee> commandes;
  while (commandes.size() < nombre) {
    const std::int64_t date = std::int64_t{flux.entier(10)} * 25'000;
    const Instant instant{date + std::int64_t{flux.entier(2)}};
    const std::uint32_t genre = flux.entier(4);
    if (genre < 2) {
      const auto x = static_cast<float>(entre(-0.5, 12.5));
      const auto y = static_cast<float>(entre(-0.5, 9.5));
      const auto vx = static_cast<float>(entre(-3.0, 3.0));
      const auto vy = static_cast<float>(entre(-3.0, 3.0));
      commandes.push_back({instant, AjouterParticule{{x, y}, {vx, vy}, Energie{entre(0.0, 14.0)}}});
    } else if (genre == 2) {
      commandes.push_back({instant, RetirerParticule{IdEntite{flux.entier(130)}}});
    } else {
      constexpr std::array<double, 4> plus_grandes{6.0, 1.1, 3.0, 1.1};
      const std::uint32_t rang = flux.entier(4);
      const double valeur = entre(0.0, plus_grandes.at(rang));
      commandes.push_back({instant, ModifierParametre{static_cast<Parametre>(rang), valeur}});
    }
  }
  return commandes;
}

}  // namespace alife::command::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::command::tests::Erreur> {
  static std::string convert(alife::command::tests::Erreur erreur) {
    switch (erreur) {
      case alife::command::tests::Erreur::Aucune:
        return "aucune erreur";
      case alife::command::tests::Erreur::ArgumentInvalide:
        return "std::invalid_argument";
      case alife::command::tests::Erreur::Autre:
        break;
    }
    return "une erreur d'un autre type";
  }
};

}  // namespace Catch
