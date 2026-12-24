// SPDX-License-Identifier: MIT
#include "alife/metrics/export.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"

// Contrat : alife/metrics/export.hpp, et fiche T0.10, section 1 (tables E, X et N).
// Sources : fiches « conception/08 Références/CSV et nombres en texte.md » (« fiche C ») et
// « Écrire des fichiers avec la bibliothèque standard.md » (« fiche F »).
//
// Un chemin reste un std::filesystem::path : sous Windows, il est en UTF-16, et le convertir en
// std::string peut échouer. Les noms ajoutés ici sont en ASCII, donc sans danger dans l'autre sens.

namespace alife::metrics {

namespace {

[[noreturn]] void refuser(const std::string& raison, const std::filesystem::path& en_cause,
                          std::error_code code) {
  throw std::filesystem::filesystem_error("alife::metrics, export : " + raison, en_cause, code);
}

// --- Nombres ------------------------------------------------------------------------------------
// Les deux seules fonctions qui écrivent un nombre. std::to_chars ne dépend pas de la « locale ».

/// Assez pour un entier de 64 bits (20 caractères au plus) comme pour un double (24) : fiche C,
/// section 4. std::to_chars ne manque donc jamais de place.
using Chiffres = std::array<char, 32>;

void ajouter_entier(std::string& texte, std::uint64_t nombre) {
  Chiffres chiffres{};
  const auto ecrit = std::to_chars(chiffres.data(), chiffres.data() + chiffres.size(), nombre);
  texte.append(chiffres.data(), ecrit.ptr);
}

void ajouter_reel(std::string& texte, double nombre) {
  if (std::isnan(nombre)) {  // chaque bibliothèque a son texte pour NaN, signe compris
    texte += "nan";
    return;
  }
  Chiffres chiffres{};
  // Format explicite : la règle de la forme sans format va changer (fiche C, section 4).
  const auto ecrit = std::to_chars(chiffres.data(), chiffres.data() + chiffres.size(), nombre,
                                   std::chars_format::general);
  texte.append(chiffres.data(), ecrit.ptr);
}

// --- Fichier ------------------------------------------------------------------------------------

/// Un fichier CSV, écrit champ après champ. Lève filesystem_error, avec le chemin du fichier, dès
/// qu'une écriture échoue. Complet seulement après `fermer` : le destructeur, lui, ne signale
/// rien (fiche F, section 1).
class FichierCsv {
 public:
  /// Ouvre le fichier, en binaire : le mode texte de Windows écrirait CRLF pour LF.
  explicit FichierCsv(std::filesystem::path chemin)
      : chemin_{std::move(chemin)}, flux_{chemin_, std::ios::binary} {
    controler();
  }

  void champ_texte(std::string_view contenu) {
    tampon_ += contenu;
    tampon_ += ',';
  }

  void champ_entier(std::uint64_t nombre) {
    ajouter_entier(tampon_, nombre);
    tampon_ += ',';
  }

  void champ_reel(double nombre) {
    ajouter_reel(tampon_, nombre);
    tampon_ += ',';
  }

  void champ_instant(core::Instant instant) {
    champ_entier(static_cast<std::uint64_t>(instant.microsecondes()));
  }

  /// Finit une ligne, d'au moins un champ : la virgule du dernier devient la fin de ligne.
  void finir_la_ligne() {
    tampon_.back() = '\n';
    if (tampon_.size() >= taille_bloc) {
      ecrire_le_tampon();
    }
  }

  void fermer() {
    ecrire_le_tampon();
    flux_.close();
    controler();
  }

 private:
  static constexpr std::size_t taille_bloc = 65'536;

  void ecrire_le_tampon() {
    flux_.write(tampon_.data(), static_cast<std::streamsize>(tampon_.size()));
    controler();
    tampon_.clear();
  }

  /// Un flux ne dit pas la cause de l'erreur : le code est toujours le même.
  void controler() const {
    if (!flux_) {
      refuser("fichier impossible à écrire", chemin_, std::make_error_code(std::errc::io_error));
    }
  }

  std::filesystem::path chemin_;
  std::ofstream flux_;
  std::string tampon_{};
};

// --- Contenu des fichiers -----------------------------------------------------------------------
// Pour une série comme pour un type d'événements : le nom du fichier, ses colonnes, ses lignes.

/// Une colonne : son nom forme la première ligne du fichier, et le tout une ligne du schéma.
struct Colonne {
  std::string nom{};
  std::string_view type{};
  std::string unite{};
  std::string description{};
};

constexpr std::string_view type_entier = "entier";
constexpr std::string_view type_reel = "reel";

std::string nom_du_fichier(const Serie& serie) {
  return "serie_" + serie.definition().nom + ".csv";
}

std::vector<Colonne> colonnes_de(const Serie& serie) {
  const DefinitionSerie& definition = serie.definition();
  std::string mesures = "nombre de mesures (au plus une toutes les ";
  ajouter_entier(mesures, static_cast<std::uint64_t>(definition.periode.microsecondes()));
  mesures += " us)";
  return {{"debut_us", type_entier, "us", "debut de la fenetre"},
          {"fin_us", type_entier, "us", "fin de la fenetre (non comprise)"},
          {"nombre", type_entier, "1", mesures},
          {"moyenne", type_reel, definition.unite, "moyenne : " + definition.description},
          {"minimum", type_reel, definition.unite, "minimum : " + definition.description},
          {"maximum", type_reel, definition.unite, "maximum : " + definition.description}};
}

void ecrire_les_lignes(FichierCsv& fichier, const Serie& serie) {
  for (const Fenetre& fenetre : serie.fenetres()) {
    fichier.champ_instant(fenetre.debut);
    fichier.champ_instant(fenetre.fin);
    fichier.champ_entier(fenetre.nombre);
    fichier.champ_reel(fenetre.moyenne());
    fichier.champ_reel(fenetre.minimum);
    fichier.champ_reel(fenetre.maximum);
    fichier.finir_la_ligne();
  }
}

std::string nom_du_fichier(const Evenements& evenements) {
  return "evenements_" + evenements.definition().nom + ".csv";
}

std::vector<Colonne> colonnes_de(const Evenements& evenements) {
  const DefinitionEvenements& definition = evenements.definition();
  std::vector<Colonne> colonnes{
      {"t_us", type_entier, "us", "date : " + definition.description},
      {"entite", type_entier, "1", "identifiant de l'entite (0 : aucune)"}};
  for (const Champ& champ : definition.champs) {
    colonnes.push_back({champ.nom, type_reel, champ.unite, champ.description});
  }
  return colonnes;
}

void ecrire_les_lignes(FichierCsv& fichier, const Evenements& evenements) {
  for (std::size_t rang = 0; rang < evenements.nombre(); ++rang) {
    const Evenement evenement = evenements.evenement(rang);
    fichier.champ_instant(evenement.instant);
    fichier.champ_entier(evenement.entite.valeur);
    for (const double valeur : evenement.valeurs) {
      fichier.champ_reel(valeur);
    }
    fichier.finir_la_ligne();
  }
}

// --- Dossier ------------------------------------------------------------------------------------

/// Crée le dossier au besoin ; le refuse s'il contient quelque chose, ou si ce n'en est pas un.
void preparer_le_dossier(const std::filesystem::path& dossier) {
  std::error_code erreur;
  // La valeur rendue ne dit rien : « faux » pour un dossier déjà là (fiche F, section 2).
  std::filesystem::create_directories(dossier, erreur);
  if (erreur) {
    refuser("dossier impossible à créer", dossier, erreur);
  }
  // Avant is_empty, qui accepte un fichier vide.
  if (!std::filesystem::is_directory(dossier, erreur)) {
    refuser("ce chemin n'est pas celui d'un dossier", dossier,
            erreur ? erreur : std::make_error_code(std::errc::not_a_directory));
  }
  const bool vide = std::filesystem::is_empty(dossier, erreur);
  if (erreur) {
    refuser("dossier illisible", dossier, erreur);
  }
  if (!vide) {
    refuser("ce dossier contient déjà quelque chose", dossier,
            std::make_error_code(std::errc::directory_not_empty));
  }
}

// --- Export -------------------------------------------------------------------------------------

/// Écrit le fichier d'une série ou d'un type d'événements.
template <class Mesures>
void ecrire_le_fichier(const Mesures& mesures, const std::filesystem::path& dossier) {
  FichierCsv fichier{dossier / nom_du_fichier(mesures)};
  for (const Colonne& colonne : colonnes_de(mesures)) {
    fichier.champ_texte(colonne.nom);
  }
  fichier.finir_la_ligne();
  ecrire_les_lignes(fichier, mesures);
  fichier.fermer();
}

/// Écrit dans le schéma les colonnes du fichier d'une série ou d'un type d'événements.
template <class Mesures>
void decrire(const Mesures& mesures, FichierCsv& schema) {
  const std::string fichier = nom_du_fichier(mesures);
  for (const Colonne& colonne : colonnes_de(mesures)) {
    schema.champ_texte(fichier);
    schema.champ_texte(colonne.nom);
    schema.champ_texte(colonne.type);
    schema.champ_texte(colonne.unite);
    schema.champ_texte(colonne.description);
    schema.finir_la_ligne();
  }
}

/// Écrit le schéma, sous le nom donné.
void ecrire_le_schema(const Registre& registre, const std::filesystem::path& chemin) {
  FichierCsv schema{chemin};
  for (const std::string_view nom : {"fichier", "colonne", "type", "unite", "description"}) {
    schema.champ_texte(nom);
  }
  schema.finir_la_ligne();
  for (const Serie& serie : registre.series()) {
    decrire(serie, schema);
  }
  for (const Evenements& evenements : registre.evenements()) {
    decrire(evenements, schema);
  }
  schema.fermer();
}

}  // namespace

void exporter(const Registre& registre, const std::filesystem::path& dossier) {
  preparer_le_dossier(dossier);
  for (const Serie& serie : registre.series()) {
    ecrire_le_fichier(serie, dossier);
  }
  for (const Evenements& evenements : registre.evenements()) {
    ecrire_le_fichier(evenements, dossier);
  }

  // schema.csv dit que l'export est complet : il apparaît donc en dernier, et entier. Son fichier
  // est fermé avant d'être renommé, ce que Windows exige.
  const std::filesystem::path provisoire = dossier / "schema.csv.tmp";
  const std::filesystem::path definitif = dossier / "schema.csv";
  ecrire_le_schema(registre, provisoire);
  std::error_code erreur;
  std::filesystem::rename(provisoire, definitif, erreur);
  if (erreur) {
    refuser("schéma impossible à renommer", definitif, erreur);
  }
}

}  // namespace alife::metrics
