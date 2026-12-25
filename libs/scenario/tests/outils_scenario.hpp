// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique scenario (tranche T0.12) : texte de départ de la table F,
// fautes d'une lecture en clair, contenu d'un Scenario en clair, type exact d'une erreur, dossiers.

#include <array>
#include <charconv>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <typeinfo>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/command/commandes.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/scenario/lecture.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests, par précaution, comme
// dans outils_metrics.hpp : avant l'implémentation, tout appel de la brique lève une erreur.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace alife::scenario::tests {

using core::Energie;
using core::IdEntite;
using core::Instant;
using core::Pas;
using spatial::Espace;
using spatial::Topologie;

using Lignes = std::vector<std::string>;

// --- Nombres en texte ---------------------------------------------------------------------------

/// Nombre écrit avec assez de chiffres pour être relu au bit près : « -0 » n'est pas « 0 ». Tous
/// les NaN s'écrivent « nan ».
template <class Nombre>
std::string ecrire(Nombre nombre) {
  if constexpr (std::floating_point<Nombre>) {
    if (std::isnan(nombre)) {
      return "nan";
    }
  }
  std::array<char, 40> tampon{};
  const auto fin = std::to_chars(tampon.data(), tampon.data() + tampon.size(), nombre);
  return {tampon.data(), fin.ptr};
}

// --- Texte de départ de la table F --------------------------------------------------------------

/// Une ligne à remplacer, comptée depuis 1. Remplacée par rien, elle reste, vide.
struct Remplacement {
  std::size_t ligne{};
  std::string remplacante{};
};

/// Le texte de départ de la table F, où ces lignes sont remplacées.
inline std::string scenario_avec(const std::vector<Remplacement>& remplacements) {
  std::array<std::string, 25> lignes{
      "[scenario]",
      "nom = \"essai\"",
      "duree_s = 1",
      "graines = [1, 2, 3]",
      "",
      "[monde]",
      "type = \"particules\"",
      "taille_m = [8, 8]",
      "energie_totale_j = 100",
      "",
      "[population_initiale]",
      "nombre = 20",
      "energie_max_j = 4",
      "",
      "[[evenements]]",
      "date_s = 0.5",
      "type = \"retirer_particule\"",
      "particule = 3",
      "",
      "[[criteres]]",
      "metrique = \"energie_totale\"",
      "condition = \"constant_a\"",
      "valeur = 100",
      "tolerance_relative = 1e-12",
      "",
  };
  for (const Remplacement& un : remplacements) {
    lignes.at(un.ligne - 1) = un.remplacante;
  }
  std::string contenu;
  for (const std::string& ligne : lignes) {
    contenu += ligne + '\n';
  }
  return contenu;
}

/// Pour les messages d'échec.
inline std::string en_clair(const std::vector<Remplacement>& remplacements) {
  std::string liste;
  for (const Remplacement& un : remplacements) {
    liste += "ligne " + std::to_string(un.ligne) + " : <" + un.remplacante + "> ";
  }
  return liste;
}

// --- Fautes d'une lecture -----------------------------------------------------------------------

/// Une faute, sans son texte libre : « ligne clé », ou « ligne TOML mal formé ».
inline std::string resume(const Erreur& erreur) {
  const std::size_t fin = erreur.message.find(" : ");
  const bool bien_forme = fin != std::string::npos && fin + 3 < erreur.message.size();
  return std::to_string(erreur.ligne) + " " +
         (bien_forme ? erreur.message.substr(0, fin)
                     : "(sans \" : \" suivi d'un texte) " + erreur.message);
}

/// Toutes les fautes d'un appel, dans leur ordre ; vide s'il a réussi.
template <class Appel>
std::vector<Erreur> erreurs_de(const Appel& appel) {
  try {
    static_cast<void>(appel());
  } catch (const ScenarioRefuse& refus) {
    return refus.erreurs();
  } catch (const std::exception& erreur) {
    return {{{}, 0, std::string{"erreur d'un autre type : "} + erreur.what()}};
  }
  return {};
}

/// Les fautes d'un texte, résumées ; chacune doit citer le fichier `chemin`.
inline Lignes fautes_de(std::string_view contenu,
                        const std::filesystem::path& chemin = "essai.toml") {
  Lignes fautes;
  for (const Erreur& une : erreurs_de([&] { return analyser_scenario(contenu, chemin); })) {
    fautes.push_back(resume(une) + (une.fichier == chemin ? "" : " (fichier mal cite)"));
  }
  return fautes;
}

// --- Contenu d'un scénario ----------------------------------------------------------------------

inline std::string ecrire(const command::Commande& commande) {
  if (const auto* const ajout = std::get_if<command::AjouterParticule>(&commande)) {
    return "ajouter en (" + ecrire(ajout->position.x) + " ; " + ecrire(ajout->position.y) +
           "), vitesse (" + ecrire(ajout->vitesse.x) + " ; " + ecrire(ajout->vitesse.y) + "), " +
           ecrire(ajout->energie.valeur()) + " J";
  }
  if (const auto* const retrait = std::get_if<command::RetirerParticule>(&commande)) {
    return "retirer " + ecrire(retrait->id.valeur);
  }
  const auto& reglage = std::get<command::ModifierParametre>(commande);
  constexpr std::array<const char*, 4> noms{"VitesseMax", "Agitation", "PorteeEchange",
                                            "PartEchangee"};
  return std::string{noms.at(static_cast<std::size_t>(reglage.parametre))} + " = " +
         ecrire(reglage.valeur);
}

inline std::string ecrire(const Critere& critere) {
  constexpr std::array<const char*, 3> noms{"au_moins", "au_plus", "constant_a"};
  return critere.metrique + " " + noms.at(static_cast<std::size_t>(critere.condition)) + " " +
         ecrire(critere.valeur) + ", tolerance " + ecrire(critere.tolerance_relative) + ", " +
         (critere.date ? "a " + ecrire(critere.date->microsecondes()) + " us" : "toujours") +
         ", proportion " + ecrire(critere.proportion_graines_min);
}

/// Tous les champs d'un scénario, une information par ligne.
inline Lignes decrire(const Scenario& scenario) {
  const world::Depart& depart = scenario.depart;
  Lignes lignes{
      "nom " + scenario.nom,
      "fin " + ecrire(scenario.fin.microsecondes()) + " us",
      "graine du depart " + ecrire(depart.graine),
      "espace " + ecrire(depart.espace.taille().x) + " x " + ecrire(depart.espace.taille().y) +
          (depart.espace.topologie() == Topologie::Tore ? " en tore" : " entre des murs"),
      "vitesse_max " + ecrire(depart.parametres.vitesse_max),
      "agitation " + ecrire(depart.parametres.agitation),
      "portee_echange " + ecrire(depart.parametres.portee_echange),
      "part_echangee " + ecrire(depart.parametres.part_echangee),
      "nombre_particules " + ecrire(depart.nombre_particules),
      "energie_totale " + ecrire(depart.energie_totale.valeur()),
      "energie_max_initiale " + ecrire(depart.energie_max_initiale.valeur()),
      "periode_mouvement " + ecrire(depart.periode_mouvement.microsecondes()) + " us",
      "periode_echange " + ecrire(depart.periode_echange.microsecondes()) + " us",
  };
  for (const std::uint64_t graine : scenario.graines) {
    lignes.push_back("graine " + ecrire(graine));
  }
  for (const Evenement& evenement : scenario.evenements) {
    lignes.push_back("a " + ecrire(evenement.date.microsecondes()) + " us, " +
                     ecrire(evenement.commande));
  }
  for (const Critere& critere : scenario.criteres) {
    lignes.push_back("critere " + ecrire(critere));
  }
  return lignes;
}

/// Ce que contient ce texte, ou ses fautes s'il est refusé.
inline Lignes contenu_lu(std::string_view contenu) {
  Lignes lignes;
  const std::vector<Erreur> fautes = erreurs_de([&] {
    const Scenario lu = analyser_scenario(contenu, "essai.toml");
    lignes = decrire(lu);
    return 0;
  });
  for (const Erreur& une : fautes) {
    lignes.push_back("faute " + resume(une));
  }
  return lignes;
}

// --- Autres erreurs -----------------------------------------------------------------------------

/// Type exact d'une erreur : std::out_of_range et d'autres dérivent de std::logic_error, comme
/// std::invalid_argument, et CHECK_THROWS_AS accepte aussi les types dérivés.
enum class Levee : std::uint8_t { Rien, ArgumentInvalide, Autre };

template <class Appel>
Levee levee_par(const Appel& appel) {
  try {
    static_cast<void>(appel());
  } catch (const std::exception& erreur) {
    return typeid(erreur) == typeid(std::invalid_argument) ? Levee::ArgumentInvalide : Levee::Autre;
  }
  return Levee::Rien;
}

// --- Dossiers -----------------------------------------------------------------------------------

/// Dossier neuf, à ce seul test, effacé avec tout son contenu à la fin, même après un échec. ctest
/// lance plusieurs tests à la fois : un seul obtient chaque nom. Une erreur fait passer au nom
/// suivant, comme un nom pris (voir outils_metrics.hpp).
class DossierTemporaire {
 public:
  DossierTemporaire() : chemin_{creer()} {}

  DossierTemporaire(const DossierTemporaire&) = delete;
  DossierTemporaire& operator=(const DossierTemporaire&) = delete;
  DossierTemporaire(DossierTemporaire&&) = delete;
  DossierTemporaire& operator=(DossierTemporaire&&) = delete;

  ~DossierTemporaire() {
    std::error_code ignore;
    std::filesystem::remove_all(chemin_, ignore);
  }

  [[nodiscard]] const std::filesystem::path& chemin() const { return chemin_; }

 private:
  static constexpr int essais_max = 1000;

  static std::filesystem::path creer() {
    const std::filesystem::path base = std::filesystem::temp_directory_path();
    std::error_code erreur;
    for (int numero = 0; numero < essais_max; ++numero) {
      std::filesystem::path essai = base / ("biome-scenario-" + std::to_string(numero));
      if (std::filesystem::create_directory(essai, erreur)) {
        return essai;
      }
    }
    throw std::filesystem::filesystem_error{
        "aucun dossier temporaire : tous les noms biome-scenario-<n> sont pris ou refuses", base,
        erreur};
  }

  std::filesystem::path chemin_;
};

/// Change le dossier courant du programme ; revient à l'ancien à la fin, même après une erreur.
class DossierCourant {
 public:
  explicit DossierCourant(const std::filesystem::path& dossier)
      : ancien_{std::filesystem::current_path()} {
    std::filesystem::current_path(dossier);
  }
  DossierCourant(const DossierCourant&) = delete;
  DossierCourant& operator=(const DossierCourant&) = delete;
  DossierCourant(DossierCourant&&) = delete;
  DossierCourant& operator=(DossierCourant&&) = delete;
  ~DossierCourant() {
    std::error_code ignore;
    std::filesystem::current_path(ancien_, ignore);
  }

 private:
  std::filesystem::path ancien_;
};

/// Écrit ce fichier, et ses dossiers parents au besoin.
inline void ecrire_fichier(const std::filesystem::path& fichier, std::string_view octets) {
  std::filesystem::create_directories(fichier.parent_path());
  std::ofstream flux{fichier, std::ios::binary};
  flux << octets;
}

}  // namespace alife::scenario::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::scenario::tests::Levee> {
  static std::string convert(alife::scenario::tests::Levee levee) {
    switch (levee) {
      case alife::scenario::tests::Levee::Rien:
        return "aucune erreur";
      case alife::scenario::tests::Levee::ArgumentInvalide:
        return "std::invalid_argument";
      case alife::scenario::tests::Levee::Autre:
        break;
    }
    return "une erreur d'un autre type";
  }
};

}  // namespace Catch
