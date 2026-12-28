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

#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"

// Contrat : alife/metrics/export.hpp, et fiche T0.10, section 1 (tables E, X et N).
// Sources : fiches « conception/08 Références/CSV et nombres en texte.md » (« fiche C ») et
// « Écrire des fichiers avec la bibliothèque standard.md » (« fiche F »).
//
// Un chemin reste un std::filesystem::path : sous Windows, il est en UTF-16, et le convertir en
// std::string peut échouer. Les noms ajoutés ici sont en ASCII, donc sans danger dans l'autre sens.

namespace alife::metrics {

namespace {

[[noreturn]] void reject(const std::string& reason, const std::filesystem::path& culprit,
                          std::error_code code) {
  throw std::filesystem::filesystem_error("alife::metrics, export : " + reason, culprit, code);
}

// --- Nombres ------------------------------------------------------------------------------------
// Les deux seules fonctions qui écrivent un nombre. std::to_chars ne dépend pas de la « locale ».

/// Assez pour un entier de 64 bits (20 caractères au plus) comme pour un double (24) : fiche C,
/// section 4. std::to_chars ne manque donc jamais de place.
using Digits = std::array<char, 32>;

void append_integer(std::string& text, std::uint64_t number) {
  Digits digits{};
  const auto written = std::to_chars(digits.data(), digits.data() + digits.size(), number);
  text.append(digits.data(), written.ptr);
}

void append_real(std::string& text, double number) {
  if (std::isnan(number)) {  // chaque bibliothèque a son texte pour NaN, signe compris
    text += "nan";
    return;
  }
  Digits digits{};
  // Format explicite : la règle de la forme sans format va changer (fiche C, section 4).
  const auto written = std::to_chars(digits.data(), digits.data() + digits.size(), number,
                                   std::chars_format::general);
  text.append(digits.data(), written.ptr);
}

// --- Fichier ------------------------------------------------------------------------------------

/// Un fichier CSV, écrit champ après champ. Lève filesystem_error, avec le chemin du fichier, dès
/// qu'une écriture échoue. Complet seulement après `fermer` : le destructeur, lui, ne signale
/// rien (fiche F, section 1).
class CsvFile {
 public:
  /// Ouvre le fichier, en binaire : le mode texte de Windows écrirait CRLF pour LF.
  explicit CsvFile(std::filesystem::path path)
      : path_{std::move(path)}, stream_{path_, std::ios::binary} {
    check();
  }

  void write_text(std::string_view contents) {
    buffer_ += contents;
    buffer_ += ',';
  }

  void write_integer(std::uint64_t number) {
    append_integer(buffer_, number);
    buffer_ += ',';
  }

  void write_real(double number) {
    append_real(buffer_, number);
    buffer_ += ',';
  }

  void write_instant(core::Instant instant) {
    write_integer(static_cast<std::uint64_t>(instant.microseconds()));
  }

  /// Finit une ligne, d'au moins un champ : la virgule du dernier devient la fin de ligne.
  void end_line() {
    buffer_.back() = '\n';
    if (buffer_.size() >= block_size) {
      flush_buffer();
    }
  }

  void close() {
    flush_buffer();
    stream_.close();
    check();
  }

 private:
  static constexpr std::size_t block_size = 65'536;

  void flush_buffer() {
    stream_.write(buffer_.data(), static_cast<std::streamsize>(buffer_.size()));
    check();
    buffer_.clear();
  }

  /// Un flux ne dit pas la cause de l'erreur : le code est toujours le même.
  void check() const {
    if (!stream_) {
      reject("fichier impossible à écrire", path_, std::make_error_code(std::errc::io_error));
    }
  }

  std::filesystem::path path_;
  std::ofstream stream_;
  std::string buffer_{};
};

// --- Contenu des fichiers -----------------------------------------------------------------------
// Pour une série comme pour un type d'événements : le nom du fichier, ses colonnes, ses lignes.

/// Une colonne : son nom forme la première ligne du fichier, et le tout une ligne du schéma.
struct Column {
  std::string name{};
  std::string_view type{};
  std::string unit{};
  std::string description{};
};

constexpr std::string_view integer_type = "entier";
constexpr std::string_view real_type = "reel";

std::string file_name(const Series& series) {
  return "serie_" + series.definition().name + ".csv";
}

std::vector<Column> columns_of(const Series& series) {
  const SeriesDefinition& definition = series.definition();
  std::string records = "nombre de mesures (au plus une toutes les ";
  append_integer(records, static_cast<std::uint64_t>(definition.period.microseconds()));
  records += " us)";
  return {{"debut_us", integer_type, "us", "debut de la fenetre"},
          {"fin_us", integer_type, "us", "fin de la fenetre (non comprise)"},
          {"nombre", integer_type, "1", records},
          {"moyenne", real_type, definition.unit, "moyenne : " + definition.description},
          {"minimum", real_type, definition.unit, "minimum : " + definition.description},
          {"maximum", real_type, definition.unit, "maximum : " + definition.description}};
}

void write_rows(CsvFile& file, const Series& series) {
  for (const Window& window : series.windows()) {
    file.write_instant(window.start);
    file.write_instant(window.end);
    file.write_integer(window.count);
    file.write_real(window.mean());
    file.write_real(window.minimum);
    file.write_real(window.maximum);
    file.end_line();
  }
}

std::string file_name(const EventLog& events) {
  return "evenements_" + events.definition().name + ".csv";
}

std::vector<Column> columns_of(const EventLog& events) {
  const EventDefinition& definition = events.definition();
  std::vector<Column> columns{
      {"t_us", integer_type, "us", "date : " + definition.description},
      {"entite", integer_type, "1", "identifiant de l'entite (0 : aucune)"}};
  for (const EventField& field : definition.fields) {
    columns.push_back({field.name, real_type, field.unit, field.description});
  }
  return columns;
}

void write_rows(CsvFile& file, const EventLog& events) {
  for (std::size_t index = 0; index < events.count(); ++index) {
    const Event event = events.event(index);
    file.write_instant(event.instant);
    file.write_integer(event.entity.value);
    for (const double value : event.values) {
      file.write_real(value);
    }
    file.end_line();
  }
}

// --- Dossier ------------------------------------------------------------------------------------

/// Crée le dossier au besoin ; le refuse s'il contient quelque chose, ou si ce n'en est pas un.
void prepare_directory(const std::filesystem::path& directory) {
  std::error_code error;
  // La valeur rendue ne dit rien : « faux » pour un dossier déjà là (fiche F, section 2).
  std::filesystem::create_directories(directory, error);
  if (error) {
    reject("dossier impossible à créer", directory, error);
  }
  // Avant is_empty, qui accepte un fichier vide.
  if (!std::filesystem::is_directory(directory, error)) {
    reject("ce chemin n'est pas celui d'un dossier", directory,
            error ? error : std::make_error_code(std::errc::not_a_directory));
  }
  const bool empty = std::filesystem::is_empty(directory, error);
  if (error) {
    reject("dossier illisible", directory, error);
  }
  if (!empty) {
    reject("ce dossier contient déjà quelque chose", directory,
            std::make_error_code(std::errc::directory_not_empty));
  }
}

// --- Export -------------------------------------------------------------------------------------

/// Écrit le fichier d'une série ou d'un type d'événements.
template <class Records>
void write_file(const Records& records, const std::filesystem::path& directory) {
  CsvFile file{directory / file_name(records)};
  for (const Column& column : columns_of(records)) {
    file.write_text(column.name);
  }
  file.end_line();
  write_rows(file, records);
  file.close();
}

/// Écrit dans le schéma les colonnes du fichier d'une série ou d'un type d'événements.
template <class Records>
void describe(const Records& records, CsvFile& schema) {
  const std::string file = file_name(records);
  for (const Column& column : columns_of(records)) {
    schema.write_text(file);
    schema.write_text(column.name);
    schema.write_text(column.type);
    schema.write_text(column.unit);
    schema.write_text(column.description);
    schema.end_line();
  }
}

/// Écrit le schéma, sous le nom donné.
void write_schema(const Registry& registry, const std::filesystem::path& path) {
  CsvFile schema{path};
  for (const std::string_view name : {"fichier", "colonne", "type", "unite", "description"}) {
    schema.write_text(name);
  }
  schema.end_line();
  for (const Series& series : registry.series_list()) {
    describe(series, schema);
  }
  for (const EventLog& events : registry.event_logs()) {
    describe(events, schema);
  }
  schema.close();
}

}  // namespace

void export_csv(const Registry& registry, const std::filesystem::path& directory) {
  prepare_directory(directory);
  for (const Series& series : registry.series_list()) {
    write_file(series, directory);
  }
  for (const EventLog& events : registry.event_logs()) {
    write_file(events, directory);
  }

  // schema.csv dit que l'export est complet : il apparaît donc en dernier, et entier. Son fichier
  // est fermé avant d'être renommé, ce que Windows exige.
  const std::filesystem::path staging = directory / "schema.csv.tmp";
  const std::filesystem::path final_path = directory / "schema.csv";
  write_schema(registry, staging);
  std::error_code error;
  std::filesystem::rename(staging, final_path, error);
  if (error) {
    reject("schéma impossible à renommer", final_path, error);
  }
}

}  // namespace alife::metrics
