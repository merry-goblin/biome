// SPDX-License-Identifier: MIT
#include "document.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

#include "alife/scenario/parsing.hpp"

namespace alife::scenario {

std::string to_utf8(const std::filesystem::path& path) {
  std::string bytes;
  for (const char8_t byte : path.generic_u8string()) {
    bytes += static_cast<char>(byte);
  }
  return bytes;
}

std::string in_quotes(std::string_view contents) {
  constexpr std::size_t max_length = 80;
  constexpr std::string_view digits = "0123456789abcdef";
  const bool truncated = contents.size() > max_length;
  if (truncated) {
    std::size_t end = max_length;
    while (end > 0 && (static_cast<unsigned char>(contents[end]) & 0xC0U) == 0x80U) {
      --end;  // au milieu d'un caractère UTF-8 : le laisser en entier de l'autre côté
    }
    contents = contents.substr(0, end);
  }
  std::string quoted_text = "\"";
  for (const char character : contents) {
    const auto code = static_cast<unsigned char>(character);
    if (code < 0x20U || code == 0x7FU) {
      quoted_text += "\\u00";
      quoted_text += digits[code >> 4U];
      quoted_text += digits[code & 0xFU];
    } else {
      quoted_text += character;
    }
  }
  return quoted_text + (truncated ? "…\"" : "\"");
}

std::string os_error_text(const std::error_code& error) {
  return error == std::errc::permission_denied
             ? "accès refusé"
             : "erreur " + std::to_string(error.value()) + " du système";
}

// --- Fautes -------------------------------------------------------------------------------------

ErrorList::ErrorList(std::filesystem::path path) : file_{std::move(path)} {}

void ErrorList::add_error(std::size_t line, std::string_view key, std::string_view reason) {
  std::string message{key};
  message += " : ";
  message += reason;
  list_.push_back({file_, line, std::move(message)});
}

void ErrorList::append_to(std::vector<Error>& list) const {
  std::vector<Error> sorted = list_;
  std::ranges::stable_sort(sorted, {}, &Error::line);
  list.insert(list.end(), sorted.begin(), sorted.end());
}

// --- Lecture ------------------------------------------------------------------------------------

std::optional<std::string> read_bytes(const std::filesystem::path& file, ErrorList& error_list) {
  // Regarder d'abord : sous Linux, un dossier s'ouvre comme un fichier (fiche T, section 7).
  std::error_code error;
  const std::filesystem::file_status status = std::filesystem::status(file, error);
  if (status.type() == std::filesystem::file_type::not_found) {
    error_list.add_error(0, "fichier", "introuvable");
    return std::nullopt;
  }
  if (std::filesystem::is_directory(status)) {
    error_list.add_error(0, "fichier", "c'est un dossier ; il faut le chemin d'un fichier .toml");
    return std::nullopt;
  }
  std::ifstream stream{file, std::ios::binary};
  std::string contents;
  std::array<char, 4096> block{};
  while (stream.good()) {
    stream.read(block.data(), static_cast<std::streamsize>(block.size()));
    contents.append(block.data(), static_cast<std::size_t>(stream.gcount()));
  }
  // Lu jusqu'au bout : la fin du fichier, et rien d'autre, a arrêté la lecture.
  if (!stream.eof() || stream.bad()) {
    error_list.add_error(0, "fichier",
                 "illisible ; le système refuse de l'ouvrir, ou de le lire en entier");
    return std::nullopt;
  }
  return contents;
}

std::optional<toml::table> parse_toml(std::string_view contents, ErrorList& error_list) {
  try {
    return toml::parse(contents);
  } catch (const toml::parse_error& error) {
    const toml::source_position position = error.source().begin;
    error_list.add_error(position.line, "TOML mal formé",
                 "l'analyse s'arrête à la colonne " + std::to_string(position.column) +
                     " ; vérifier les nombres (un point, pas une virgule), les guillemets, les "
                     "crochets, une clé écrite deux fois, l'encodage du fichier, qui doit être "
                     "UTF-8 (toml++ : " +
                     std::string{error.description()} + ")");
  }
  return std::nullopt;
}

}  // namespace alife::scenario
