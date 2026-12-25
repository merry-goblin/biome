// SPDX-License-Identifier: MIT
// Fichiers relus et contrôlés contre leur schéma (tranche T0.10, C8) : tout ce que le registre a en
// mémoire se retrouve dans les fichiers, au bit près, pour des registres tirés au hasard.

#include <bit>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "outils_metrics.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::metrics::Champ;
using alife::metrics::DefinitionEvenements;
using alife::metrics::Evenement;
using alife::metrics::Evenements;
using alife::metrics::exporter;
using alife::metrics::Fenetre;
using alife::metrics::Registre;
using alife::metrics::Serie;

// --- Lecture ------------------------------------------------------------------------------------

std::vector<std::string_view> couper(std::string_view ligne, char separateur) {
  std::vector<std::string_view> morceaux;
  std::size_t debut = 0;
  for (std::size_t fin = ligne.find(separateur); fin != std::string_view::npos;
       fin = ligne.find(separateur, debut)) {
    morceaux.push_back(ligne.substr(debut, fin - debut));
    debut = fin + 1;
  }
  morceaux.push_back(ligne.substr(debut));
  return morceaux;
}

/// Lignes d'un fichier dont la dernière finit par LF, elle aussi ; sinon, rien.
std::vector<std::string_view> lignes_de(std::string_view octets) {
  if (octets.empty() || octets.back() != '\n') {
    return {};
  }
  octets.remove_suffix(1);
  return couper(octets, '\n');
}

/// Une valeur d'une colonne « entier » ou « reel », donnée par ses bits ; tous les NaN sont
/// confondus.
struct Case {
  bool entier{};
  std::uint64_t bits{};

  friend bool operator==(const Case&, const Case&) = default;
};

Case entier(std::uint64_t nombre) {
  return {true, nombre};
}

Case reel(double nombre) {
  return {false, std::bit_cast<std::uint64_t>(std::isnan(nombre) ? nan_positif : nombre)};
}

/// Relit tout le champ : « 1,5 » se lirait 1 sans erreur, en s'arrêtant à la virgule.
template <class Nombre>
bool relire(std::string_view champ, Nombre& nombre) {
  const char* const fin = champ.data() + champ.size();
  const auto lu = std::from_chars(champ.data(), fin, nombre);
  return lu.ec == std::errc{} && lu.ptr == fin;
}

bool relire(std::string_view champ, std::string_view type, Case& valeur) {
  if (type == "entier") {
    std::uint64_t nombre = 0;
    const bool lu = relire(champ, nombre);
    valeur = entier(nombre);
    return lu;
  }
  double nombre = 0.0;
  const bool lu = type == "reel" && relire(champ, nombre);
  valeur = reel(nombre);
  return lu;
}

// --- Mémoire ------------------------------------------------------------------------------------

using Tableau = std::vector<std::vector<Case>>;

/// Ce que doit contenir chaque fichier, sauf schema.csv.
std::map<std::string, Tableau> tableaux_de(const Registre& registre) {
  std::map<std::string, Tableau> tableaux;
  for (const Serie& serie : registre.series()) {
    Tableau& tableau = tableaux["serie_" + serie.definition().nom + ".csv"];
    for (const Fenetre& fenetre : serie.fenetres()) {
      tableau.push_back({entier(static_cast<std::uint64_t>(fenetre.debut.microsecondes())),
                         entier(static_cast<std::uint64_t>(fenetre.fin.microsecondes())),
                         entier(fenetre.nombre), reel(fenetre.moyenne()), reel(fenetre.minimum),
                         reel(fenetre.maximum)});
    }
  }
  for (const Evenements& evenements : registre.evenements()) {
    Tableau& tableau = tableaux["evenements_" + evenements.definition().nom + ".csv"];
    for (std::size_t rang = 0; rang < evenements.nombre(); ++rang) {
      const Evenement evenement = evenements.evenement(rang);
      tableau.push_back({entier(static_cast<std::uint64_t>(evenement.instant.microsecondes())),
                         entier(evenement.entite.valeur)});
      for (const double valeur : evenement.valeurs) {
        tableau.back().push_back(reel(valeur));
      }
    }
  }
  return tableaux;
}

// --- Contrôle -----------------------------------------------------------------------------------

struct Colonne {
  std::string_view nom;
  std::string_view type;
};

/// Contrôle un fichier : ses colonnes d'après le schéma, ses valeurs d'après la mémoire. Rend le
/// premier défaut, en clair, ou un texte vide.
std::string defaut_du_fichier(const std::string& octets, const std::vector<Colonne>& colonnes,
                              const Tableau& tableau) {
  const std::vector<std::string_view> lignes = lignes_de(octets);
  if (lignes.size() != tableau.size() + 1) {
    return std::to_string(lignes.size()) + " lignes, pour " + std::to_string(tableau.size()) +
           " attendues sous celle des noms";
  }
  std::string noms;
  for (const Colonne& colonne : colonnes) {
    noms += (noms.empty() ? "" : ",") + std::string{colonne.nom};
  }
  if (lignes.front() != noms) {
    return "noms <" + std::string{lignes.front()} + "> au lieu de <" + noms + ">";
  }
  for (std::size_t rang = 0; rang < tableau.size(); ++rang) {
    const std::string ligne{lignes[rang + 1]};
    const std::vector<std::string_view> champs = couper(ligne, ',');
    if (champs.size() != colonnes.size() || champs.size() != tableau[rang].size()) {
      return "nombre de champs : <" + ligne + ">";
    }
    for (std::size_t numero = 0; numero < champs.size(); ++numero) {
      Case lue;
      if (!relire(champs[numero], colonnes[numero].type, lue)) {
        return std::string{colonnes[numero].nom} + " illisible : <" + ligne + ">";
      }
      if (lue != tableau[rang][numero]) {
        return std::string{colonnes[numero].nom} + " different de la memoire : <" + ligne + ">";
      }
    }
  }
  return {};
}

/// Exporte dans ce dossier, puis relit tout. Rend le premier défaut, en clair, ou un texte vide.
std::string defaut_de_l_export(const Registre& registre, const std::filesystem::path& dossier) {
  exporter(registre, dossier);
  Contenu fichiers = contenu_de(dossier);
  const std::string schema = fichiers["schema.csv"];
  fichiers.erase("schema.csv");
  const std::vector<std::string_view> lignes = lignes_de(schema);
  if (lignes.empty() || std::string{lignes.front()} + "\n" != premiere_ligne_du_schema) {
    return "schema.csv : premiere ligne";
  }
  std::map<std::string, std::vector<Colonne>> colonnes;
  for (std::size_t rang = 1; rang < lignes.size(); ++rang) {
    const std::vector<std::string_view> champs = couper(lignes[rang], ',');
    if (champs.size() != 5) {
      return "schema.csv : <" + std::string{lignes[rang]} + ">";
    }
    colonnes[std::string{champs[0]}].push_back({champs[1], champs[2]});
  }

  const std::map<std::string, Tableau> tableaux = tableaux_de(registre);
  if (fichiers.size() != tableaux.size() || colonnes.size() != tableaux.size()) {
    return std::to_string(fichiers.size()) + " fichiers, " + std::to_string(colonnes.size()) +
           " dans le schema, " + std::to_string(tableaux.size()) + " attendus";
  }
  for (const auto& [nom, tableau] : tableaux) {
    if (!fichiers.contains(nom) || !colonnes.contains(nom)) {
      return nom + " manque, ou n'est pas dans le schema";
    }
    const std::string defaut = defaut_du_fichier(fichiers[nom], colonnes[nom], tableau);
    if (!defaut.empty()) {
      return nom + " : " + defaut;
    }
  }
  return {};
}

/// Pour chaque fenêtre sans NaN : minimum <= moyenne <= maximum.
bool moyennes_encadrees(const Registre& registre) {
  for (const Serie& serie : registre.series()) {
    for (const Fenetre& fenetre : serie.fenetres()) {
      const double moyenne = fenetre.moyenne();
      if (moyenne < fenetre.minimum || moyenne > fenetre.maximum) {
        return false;
      }
    }
  }
  return true;
}

// --- Registres tirés au hasard ------------------------------------------------------------------

/// Double donné par 64 bits quelconques ; une fois sur quatre, une valeur particulière.
rc::Gen<double> gen_double() {
  return rc::gen::resize(100, rc::gen::apply(
                                  [](int choix, std::uint64_t bits) -> double {
                                    switch (choix) {
                                      case 0:
                                        return nan_positif;
                                      case 1:
                                        return nan_negatif();
                                      case 2:
                                        return infini;
                                      case 3:
                                        return -infini;
                                      case 4:
                                        return -0.0;
                                      default:
                                        return std::bit_cast<double>(bits);
                                    }
                                  },
                                  rc::gen::inRange(0, 20), rc::gen::arbitrary<std::uint64_t>()));
}

/// Note un événement de zéro à trois valeurs, toutes tirées de `valeur`.
void noter(Evenements& evenements, std::int64_t instant, std::uint64_t entite, double valeur) {
  const Instant date{instant};
  const IdEntite id{entite};
  switch (evenements.definition().champs.size()) {
    case 0:
      evenements.noter(date, id, {});
      break;
    case 1:
      evenements.noter(date, id, {valeur});
      break;
    case 2:
      evenements.noter(date, id, {valeur, -valeur});
      break;
    default:
      evenements.noter(date, id, {valeur, -valeur, valeur / 3.0});
      break;
  }
}

DefinitionEvenements type_a_champs(std::size_t nombre) {
  DefinitionEvenements definition{.nom = "essai", .description = "essai"};
  for (std::size_t numero = 0; numero < nombre; ++numero) {
    definition.champs.push_back(
        Champ{.nom = "c" + std::to_string(numero), .unite = "1", .description = "champ"});
  }
  return definition;
}

}  // namespace

TEST_CASE("C8 T10 - propriete - fichiers relus contre leur schema", "[metrics][export][C8]") {
  const DossierTemporaire temporaire;
  int essais = 0;  // un dossier par registre ; tout s'efface à la fin
  rc::prop("C8 les fichiers relus d'après le schéma redonnent la mémoire, bits compris", [&] {
    const auto fenetres_max =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(1, 20)).as("nombre de fenêtres");
    const auto nb_series =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 3)).as("nombre de séries");
    const auto nb_champs =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 4)).as("nombre de champs");

    Registre registre{fenetres_max};
    for (std::size_t numero = 0; numero < nb_series; ++numero) {
      Serie& serie = registre.ajouter_serie({.nom = "s" + std::to_string(numero),
                                             .unite = "1",
                                             .description = "essai",
                                             .periode = Pas{250}});
      std::int64_t instant = 0;
      for (const double valeur : *rc::gen::container<std::vector<double>>(gen_double())) {
        serie.mesurer(Instant{instant}, valeur);
        instant += 250;
      }
    }
    Evenements& evenements = registre.ajouter_evenements(type_a_champs(nb_champs));
    std::int64_t instant = 0;
    for (const double valeur : *rc::gen::container<std::vector<double>>(gen_double())) {
      const auto entite = *rc::gen::resize(100, rc::gen::arbitrary<std::uint64_t>());
      noter(evenements, instant, entite, valeur);
      instant += static_cast<std::int64_t>(entite % 3U);  // parfois, plusieurs au même instant
    }

    RC_ASSERT(defaut_de_l_export(registre, temporaire.chemin() / std::to_string(essais++)) == "");
    RC_ASSERT(moyennes_encadrees(registre));
  });
}

TEST_CASE("C8 T10 - vingt mille evenements relus", "[metrics][export][C8]") {
  constexpr std::int64_t nombre = 20'000;
  Registre registre;
  Evenements& evenements = registre.ajouter_evenements(type_a_champs(1));
  alife::core::FluxAleatoire flux =
      alife::core::Aleatoire{1008}.flux_monde(alife::core::Usage::Essai, alife::core::NumeroPas{0});
  for (std::int64_t instant = 0; instant < nombre; ++instant) {
    const std::uint64_t haut = flux.mot();
    const std::uint64_t bits = (haut << 32U) | flux.mot();
    evenements.noter(Instant{instant}, IdEntite{flux.mot()}, {std::bit_cast<double>(bits)});
  }
  const DossierTemporaire temporaire;
  const std::filesystem::path dossier = temporaire.chemin() / "essai";
  CHECK(defaut_de_l_export(registre, dossier) == "");
  // Bien plus que tout tampon d'écriture raisonnable.
  CHECK(std::filesystem::file_size(dossier / "evenements_essai.csv") > 500'000U);
}
