// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de l'application headless (tranche T0.12) : lancer une commande sans
// processus, dossiers temporaires, contenu complet d'un dossier et première différence, scénario
// d'essai, type exact d'une erreur.

#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <typeinfo>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/headless/command_line.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests, par précaution, comme
// dans outils_metrics.hpp : avant l'implémentation, tout appel de la brique lève une erreur.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace alife::headless::tests {

using Lignes = std::vector<std::string>;

inline Lignes lignes_de(const std::string& contenu) {
  Lignes lignes;
  std::istringstream flux{contenu};
  for (std::string ligne; std::getline(flux, ligne);) {
    lignes.push_back(ligne);
  }
  return lignes;
}

// --- Commandes ----------------------------------------------------------------------------------

/// Ce que donne une commande.
struct Issue {
  int code{};
  std::string sortie{};
  std::string erreurs{};
};

inline Issue lancer(const std::vector<std::string>& mots) {
  std::vector<const char*> arguments;
  for (const std::string& mot : mots) {
    arguments.push_back(mot.c_str());
  }
  std::ostringstream sortie;
  std::ostringstream erreurs;
  const int code = executer_commande(arguments, sortie, erreurs);
  return {code, sortie.str(), erreurs.str()};
}

/// La dernière ligne affichée, sans sa fin de ligne.
inline std::string derniere_ligne(const std::string& contenu) {
  const Lignes lignes = lignes_de(contenu);
  return lignes.empty() ? std::string{} : lignes.back();
}

// --- Erreurs ------------------------------------------------------------------------------------

/// Vrai si l'appel lève exactement std::invalid_argument, et non un type dérivé.
template <class Appel>
bool argument_invalide(const Appel& appel) {
  try {
    static_cast<void>(appel());
  } catch (const std::exception& erreur) {
    return typeid(erreur) == typeid(std::invalid_argument);
  }
  return false;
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
      std::filesystem::path essai = base / ("biome-headless-" + std::to_string(numero));
      if (std::filesystem::create_directory(essai, erreur)) {
        return essai;
      }
    }
    throw std::filesystem::filesystem_error{
        "aucun dossier temporaire : tous les noms biome-headless-<n> sont pris ou refuses", base,
        erreur};
  }

  std::filesystem::path chemin_;
};

/// Change le dossier courant du programme ; revient à l'ancien à la fin, même après une erreur. À
/// déclarer après le dossier temporaire : Windows n'efface pas un dossier courant.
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

/// Octets du fichier, sans aucune traduction des fins de ligne.
inline std::string lire(const std::filesystem::path& fichier) {
  std::ifstream flux{fichier, std::ios::binary};
  if (!flux.is_open()) {
    return "fichier illisible";
  }
  return {std::istreambuf_iterator<char>{flux}, std::istreambuf_iterator<char>{}};
}

/// Tout ce qu'il y a sous un dossier : chemin depuis lui, avec des « / », puis octets.
using Contenu = std::map<std::string, std::string>;

inline Contenu contenu_de(const std::filesystem::path& dossier) {
  Contenu contenu;
  if (!std::filesystem::is_directory(dossier)) {
    contenu["."] = "n'est pas un dossier";
    return contenu;
  }
  for (const auto& entree : std::filesystem::recursive_directory_iterator{dossier}) {
    const std::string nom = entree.path().lexically_relative(dossier).generic_string();
    if (entree.is_symlink()) {
      contenu[nom] =
          "un lien vers " + std::filesystem::read_symlink(entree.path()).generic_string();
    } else {
      contenu[nom] = entree.is_directory() ? "un dossier" : lire(entree.path());
    }
  }
  return contenu;
}

/// Première différence entre deux contenus, en clair ; vide s'ils sont égaux octet pour octet.
inline std::string difference(const Contenu& obtenu, const Contenu& attendu) {
  for (const auto& [nom, octets] : attendu) {
    const auto trouve = obtenu.find(nom);
    if (trouve == obtenu.end()) {
      return nom + " manque";
    }
    if (trouve->second != octets) {
      const Lignes lues = lignes_de(trouve->second);
      const Lignes voulues = lignes_de(octets);
      std::size_t rang = 0;
      while (rang < lues.size() && rang < voulues.size() && lues[rang] == voulues[rang]) {
        ++rang;
      }
      return nom + ", ligne " + std::to_string(rang + 1) + " : obtenu <" +
             (rang < lues.size() ? lues[rang] : "rien") + "> ; attendu <" +
             (rang < voulues.size() ? voulues[rang] : "rien") + ">";
    }
  }
  for (const auto& [nom, octets] : obtenu) {
    if (!attendu.contains(nom)) {
      return nom + " est en trop (" + std::to_string(octets.size()) + " octets)";
    }
  }
  return {};
}

/// Le texte d'un rapport sans sa ligne « Date : », la seule qui change d'une exécution à l'autre.
inline std::string sans_date(const std::string& rapport) {
  std::string reste;
  for (const std::string& ligne : lignes_de(rapport)) {
    if (!ligne.starts_with("Date : ")) {
      reste += ligne + "\n";
    }
  }
  return reste;
}

/// Le contenu d'un dossier de résultats, sans la ligne « Date : » de son rapport.
inline Contenu resultat_de(const std::filesystem::path& dossier) {
  Contenu contenu = contenu_de(dossier);
  const auto rapport = contenu.find("rapport.md");
  if (rapport != contenu.end()) {
    rapport->second = sans_date(rapport->second);
  }
  return contenu;
}

// --- Scénario d'essai ---------------------------------------------------------------------------

/// Ce qui change d'un essai à l'autre.
struct Essai {
  std::string graines{"[1, 2, 3]"};
  std::string critere{"valeur = 200"};  ///< fin du critère « au plus » de particules
  std::string evenement{};              ///< bloc entier, facultatif
  std::string duree{"0.1"};
};

/// Un scénario « essai » de trente particules, qui réussit, avec deux critères.
inline std::string scenario_d_essai(const Essai& essai = {}) {
  return "[scenario]\nnom = \"essai\"\nduree_s = " + essai.duree + "\ngraines = " + essai.graines +
         "\n\n[monde]\ntype = \"particules\"\ntaille_m = [6, 5]\nenergie_totale_j = 200\n"
         "\n[population_initiale]\nnombre = 30\nenergie_max_j = 4\n\n" +
         essai.evenement +
         "\n[[criteres]]\nmetrique = \"energie_totale\"\ncondition = \"constant_a\"\n"
         "valeur = 200\ntolerance_relative = 1e-12\n"
         "\n[[criteres]]\nmetrique = \"particules\"\ncondition = \"au_plus\"\n" +
         essai.critere + "\n";
}

}  // namespace alife::headless::tests
