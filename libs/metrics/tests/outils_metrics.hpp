// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique metrics (tranche T0.10) : type exact d'une erreur, écriture
// des fenêtres et des événements comme dans les tables de la fiche, dossier temporaire, contenu
// d'un dossier, registre et fichiers de la table X.

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <typeinfo>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests, par précaution, comme
// dans outils_sched.hpp : avant l'implémentation, tout appel de la brique lève une erreur.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace alife::metrics::tests {

using core::IdEntite;
using core::Instant;
using core::Pas;

inline constexpr double infini = std::numeric_limits<double>::infinity();
inline constexpr double nan_positif = std::numeric_limits<double>::quiet_NaN();

/// NaN dont le bit de signe est mis : celui que donne 0/0 sur un processeur x86.
inline double nan_negatif() {
  return std::copysign(nan_positif, -1.0);
}

// --- Erreurs ------------------------------------------------------------------------------------

/// Type exact d'une erreur : filesystem_error dérive de std::runtime_error, invalid_argument de
/// std::logic_error, et CHECK_THROWS_AS ne les distinguerait pas.
enum class Erreur : std::uint8_t { Aucune, ArgumentInvalide, HorsBornes, Fichier, Autre };

/// Ce que lève un appel. `code` et `en_cause` (path1) n'ont de sens que pour Erreur::Fichier.
struct Refus {
  Erreur type{Erreur::Aucune};
  std::error_code code{};
  std::filesystem::path en_cause{};
};

template <class Appel>
Refus refus_de(const Appel& appel) {
  try {
    appel();
  } catch (const std::filesystem::filesystem_error& erreur) {
    if (typeid(erreur) == typeid(std::filesystem::filesystem_error)) {
      return {Erreur::Fichier, erreur.code(), erreur.path1()};
    }
    return {Erreur::Autre};
  } catch (const std::exception& erreur) {
    if (typeid(erreur) == typeid(std::invalid_argument)) {
      return {Erreur::ArgumentInvalide};
    }
    if (typeid(erreur) == typeid(std::out_of_range)) {
      return {Erreur::HorsBornes};
    }
    return {Erreur::Autre};
  }
  return {};
}

template <class Appel>
Erreur erreur_de(const Appel& appel) {
  return refus_de(appel).type;
}

// --- Textes, comme dans les tables de la fiche --------------------------------------------------

/// Nombre écrit avec assez de chiffres pour que deux valeurs différentes s'écrivent différemment :
/// « -0 » n'est pas « 0 ». Tous les NaN s'écrivent « nan ».
inline std::string texte(double nombre) {
  if (std::isnan(nombre)) {
    return "nan";
  }
  std::array<char, 32> tampon{};
  const auto ecrit = std::to_chars(tampon.data(), tampon.data() + tampon.size(), nombre,
                                   std::chars_format::general);
  return {tampon.data(), ecrit.ptr};
}

/// Fenêtre dans la notation de la table F : « [début, fin[ nombre ; somme ; minimum ; maximum ».
inline std::string texte(const Fenetre& fenetre) {
  return "[" + std::to_string(fenetre.debut.microsecondes()) + ", " +
         std::to_string(fenetre.fin.microsecondes()) + "[ " + std::to_string(fenetre.nombre) +
         " ; " + texte(fenetre.somme) + " ; " + texte(fenetre.minimum) + " ; " +
         texte(fenetre.maximum);
}

inline std::vector<std::string> fenetres_de(const Serie& serie) {
  std::vector<std::string> textes;
  for (const Fenetre& fenetre : serie.fenetres()) {
    textes.push_back(texte(fenetre));
  }
  return textes;
}

/// « valeur à instant », ou « rien ».
inline std::string derniere_de(const Serie& serie) {
  const auto mesure = serie.derniere();
  return mesure.has_value()
             ? texte(mesure->valeur) + " a " + std::to_string(mesure->instant.microsecondes())
             : "rien";
}

/// Chaque événement : « instant ; entité ; valeurs ».
inline std::vector<std::string> evenements_de(const Evenements& evenements) {
  std::vector<std::string> textes;
  for (std::size_t rang = 0; rang < evenements.nombre(); ++rang) {
    const Evenement evenement = evenements.evenement(rang);
    std::string ligne = std::to_string(evenement.instant.microsecondes()) + " ; " +
                        std::to_string(evenement.entite.valeur);
    for (const double valeur : evenement.valeurs) {
      ligne += " ; " + texte(valeur);
    }
    textes.push_back(ligne);
  }
  return textes;
}

// --- Dossiers -----------------------------------------------------------------------------------

/// Dossier neuf, à ce seul test, effacé avec tout son contenu à la fin, même après un échec. ctest
/// lance plusieurs tests à la fois : un seul obtient chaque nom.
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

  /// Essaie les noms l'un après l'autre. Une erreur fait passer au suivant, comme un nom pris : si
  /// un autre test efface son dossier au même instant, create_directory peut voir le nom occupé,
  /// puis ne plus trouver de dossier, et signaler une erreur au lieu de rendre « faux ».
  static std::filesystem::path creer() {
    const std::filesystem::path base = std::filesystem::temp_directory_path();
    std::error_code erreur;
    for (int numero = 0; numero < essais_max; ++numero) {
      std::filesystem::path essai = base / ("biome-metrics-" + std::to_string(numero));
      if (std::filesystem::create_directory(essai, erreur)) {
        return essai;
      }
    }
    throw std::filesystem::filesystem_error{
        "aucun dossier temporaire : tous les noms biome-metrics-<n> sont pris ou refuses", base,
        erreur};
  }

  std::filesystem::path chemin_;
};

inline void ecrire(const std::filesystem::path& fichier, std::string_view octets) {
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

/// Fichiers d'un dossier : nom, puis octets.
using Contenu = std::map<std::string, std::string>;

inline Contenu contenu_de(const std::filesystem::path& dossier) {
  Contenu contenu;
  for (const auto& entree : std::filesystem::directory_iterator{dossier}) {
    contenu[entree.path().filename().string()] =
        entree.is_directory() ? "un dossier" : lire(entree.path());
  }
  return contenu;
}

/// Ligne qui contient cet octet, sans sa fin de ligne.
inline std::string ligne_autour(const std::string& octets, std::size_t rang) {
  const std::size_t precedente = rang == 0 ? std::string::npos : octets.rfind('\n', rang - 1);
  const std::size_t debut = precedente == std::string::npos ? 0 : precedente + 1;
  return octets.substr(debut, octets.find('\n', rang) - debut);
}

/// Première différence entre deux contenus, en clair ; vide s'ils sont égaux octet pour octet.
inline std::string difference(const Contenu& obtenu, const Contenu& attendu) {
  for (const auto& [nom, octets] : attendu) {
    const auto trouve = obtenu.find(nom);
    if (trouve == obtenu.end()) {
      return nom + " manque";
    }
    const std::string& lus = trouve->second;
    if (lus != octets) {
      std::size_t rang = 0;
      while (rang < lus.size() && rang < octets.size() && lus[rang] == octets[rang]) {
        ++rang;
      }
      return nom + ", octet " + std::to_string(rang) + " sur " + std::to_string(octets.size()) +
             " : obtenu <" + ligne_autour(lus, rang) + "> ; attendu <" +
             ligne_autour(octets, rang) + ">";
    }
  }
  for (const auto& [nom, octets] : obtenu) {
    if (!attendu.contains(nom)) {
      return nom + " est en trop (" + std::to_string(octets.size()) + " octets)";
    }
  }
  return {};
}

// --- Table X ------------------------------------------------------------------------------------

inline constexpr std::size_t fenetres_table_x = 4;

/// Les neuf mesures de la table F (1), aux instants 0, 10, 20…
inline constexpr std::array<double, 9> mesures_table_f{5, 3, 8, 8, 1, 9, 2, 7, 4};

/// Remplit ce registre vide, de `fenetres_table_x` fenêtres, comme le dit la table X.
inline void remplir_table_x(Registre& registre) {
  Serie& energie = registre.ajouter_serie({.nom = "energie",
                                           .unite = "J",
                                           .description = "particules et reservoir",
                                           .periode = Pas{10}});
  std::int64_t instant = 0;
  for (const double valeur : mesures_table_f) {
    energie.mesurer(Instant{instant}, valeur);
    instant += 10;
  }
  registre.ajouter_serie(
      {.nom = "taille", .unite = "1", .description = "jamais mesuree", .periode = Pas{1'000'000}});
  Evenements& retrait = registre.ajouter_evenements(
      {.nom = "retrait",
       .description = "particule retiree",
       .champs = {{.nom = "energie", .unite = "J", .description = "rendue au reservoir"},
                  {.nom = "x", .unite = "m", .description = "position"}}});
  retrait.noter(Instant{0}, IdEntite{7}, {0.1, -0.5});
  retrait.noter(Instant{25}, IdEntite{3}, {1e23, nan_positif});
  retrait.noter(Instant{25}, IdEntite{std::uint64_t{1} << 40U}, {-0.0, 2.0});
  Evenements& averse =
      registre.ajouter_evenements({.nom = "averse", .description = "pluie sur tout le monde"});
  averse.noter(Instant{40}, IdEntite{}, {});
}

struct FichierAttendu {
  std::string_view nom;
  std::string_view octets;
};

inline constexpr std::string_view premiere_ligne_du_schema =
    "fichier,colonne,type,unite,description\n";

/// Les cinq fichiers de la table X, recopiés de la fiche.
inline constexpr std::array<FichierAttendu, 5> table_x{{
    {"serie_energie.csv",
     "debut_us,fin_us,nombre,moyenne,minimum,maximum\n"
     "0,40,4,6,3,8\n"
     "40,80,4,4.75,1,9\n"
     "80,120,1,4,4,4\n"},
    {"serie_taille.csv", "debut_us,fin_us,nombre,moyenne,minimum,maximum\n"},
    {"evenements_retrait.csv",
     "t_us,entite,energie,x\n"
     "0,7,0.1,-0.5\n"
     "25,3,1e+23,nan\n"
     "25,1099511627776,0,2\n"},
    {"evenements_averse.csv",
     "t_us,entite\n"
     "40,0\n"},
    {"schema.csv",
     "fichier,colonne,type,unite,description\n"
     "serie_energie.csv,debut_us,entier,us,debut de la fenetre\n"
     "serie_energie.csv,fin_us,entier,us,fin de la fenetre (non comprise)\n"
     "serie_energie.csv,nombre,entier,1,nombre de mesures (au plus une toutes les 10 us)\n"
     "serie_energie.csv,moyenne,reel,J,moyenne : particules et reservoir\n"
     "serie_energie.csv,minimum,reel,J,minimum : particules et reservoir\n"
     "serie_energie.csv,maximum,reel,J,maximum : particules et reservoir\n"
     "serie_taille.csv,debut_us,entier,us,debut de la fenetre\n"
     "serie_taille.csv,fin_us,entier,us,fin de la fenetre (non comprise)\n"
     "serie_taille.csv,nombre,entier,1,nombre de mesures (au plus une toutes les 1000000 us)\n"
     "serie_taille.csv,moyenne,reel,1,moyenne : jamais mesuree\n"
     "serie_taille.csv,minimum,reel,1,minimum : jamais mesuree\n"
     "serie_taille.csv,maximum,reel,1,maximum : jamais mesuree\n"
     "evenements_retrait.csv,t_us,entier,us,date : particule retiree\n"
     "evenements_retrait.csv,entite,entier,1,identifiant de l'entite (0 : aucune)\n"
     "evenements_retrait.csv,energie,reel,J,rendue au reservoir\n"
     "evenements_retrait.csv,x,reel,m,position\n"
     "evenements_averse.csv,t_us,entier,us,date : pluie sur tout le monde\n"
     "evenements_averse.csv,entite,entier,1,identifiant de l'entite (0 : aucune)\n"},
}};

// Tailles données par la fiche : une faute de copie ci-dessus ne compile pas.
static_assert(table_x[0].octets.size() == 92);
static_assert(table_x[1].octets.size() == 47);
static_assert(table_x[2].octets.size() == 71);
static_assert(table_x[3].octets.size() == 17);
static_assert(table_x[4].octets.size() == 1210);

/// Écart entre ce dossier et la table X, en clair ; vide s'il contient ces cinq fichiers, avec ces
/// octets, et rien d'autre.
inline std::string ecart_avec_table_x(const std::filesystem::path& dossier) {
  Contenu attendu;
  for (const FichierAttendu& fichier : table_x) {
    attendu.emplace(fichier.nom, fichier.octets);
  }
  return difference(contenu_de(dossier), attendu);
}

}  // namespace alife::metrics::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::metrics::tests::Erreur> {
  static std::string convert(alife::metrics::tests::Erreur erreur) {
    switch (erreur) {
      case alife::metrics::tests::Erreur::Aucune:
        return "aucune erreur";
      case alife::metrics::tests::Erreur::ArgumentInvalide:
        return "std::invalid_argument";
      case alife::metrics::tests::Erreur::HorsBornes:
        return "std::out_of_range";
      case alife::metrics::tests::Erreur::Fichier:
        return "std::filesystem::filesystem_error";
      case alife::metrics::tests::Erreur::Autre:
        break;
    }
    return "une erreur d'un autre type";
  }
};

}  // namespace Catch
