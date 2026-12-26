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

#include "alife/scenario/lecture.hpp"

namespace alife::scenario {

std::string en_utf8(const std::filesystem::path& chemin) {
  std::string octets;
  for (const char8_t octet : chemin.generic_u8string()) {
    octets += static_cast<char>(octet);
  }
  return octets;
}

std::string entre_guillemets(std::string_view contenu) {
  constexpr std::size_t longueur_max = 80;
  constexpr std::string_view chiffres = "0123456789abcdef";
  const bool coupe = contenu.size() > longueur_max;
  if (coupe) {
    std::size_t fin = longueur_max;
    while (fin > 0 && (static_cast<unsigned char>(contenu[fin]) & 0xC0U) == 0x80U) {
      --fin;  // au milieu d'un caractère UTF-8 : le laisser en entier de l'autre côté
    }
    contenu = contenu.substr(0, fin);
  }
  std::string cite = "\"";
  for (const char caractere : contenu) {
    const auto code = static_cast<unsigned char>(caractere);
    if (code < 0x20U || code == 0x7FU) {
      cite += "\\u00";
      cite += chiffres[code >> 4U];
      cite += chiffres[code & 0xFU];
    } else {
      cite += caractere;
    }
  }
  return cite + (coupe ? "…\"" : "\"");
}

std::string refus_du_systeme(const std::error_code& erreur) {
  return erreur == std::errc::permission_denied
             ? "accès refusé"
             : "erreur " + std::to_string(erreur.value()) + " du système";
}

// --- Fautes -------------------------------------------------------------------------------------

Fautes::Fautes(std::filesystem::path chemin) : fichier_{std::move(chemin)} {}

void Fautes::noter(std::size_t ligne, std::string_view cle, std::string_view raison) {
  std::string message{cle};
  message += " : ";
  message += raison;
  liste_.push_back({fichier_, ligne, std::move(message)});
}

void Fautes::verser_dans(std::vector<Erreur>& liste) const {
  std::vector<Erreur> triees = liste_;
  std::ranges::stable_sort(triees, {}, &Erreur::ligne);
  liste.insert(liste.end(), triees.begin(), triees.end());
}

// --- Lecture ------------------------------------------------------------------------------------

std::optional<std::string> lire_octets(const std::filesystem::path& fichier, Fautes& fautes) {
  // Regarder d'abord : sous Linux, un dossier s'ouvre comme un fichier (fiche T, section 7).
  std::error_code erreur;
  const std::filesystem::file_status etat = std::filesystem::status(fichier, erreur);
  if (etat.type() == std::filesystem::file_type::not_found) {
    fautes.noter(0, "fichier", "introuvable");
    return std::nullopt;
  }
  if (std::filesystem::is_directory(etat)) {
    fautes.noter(0, "fichier", "c'est un dossier ; il faut le chemin d'un fichier .toml");
    return std::nullopt;
  }
  std::ifstream flux{fichier, std::ios::binary};
  std::string contenu;
  std::array<char, 4096> bloc{};
  while (flux.good()) {
    flux.read(bloc.data(), static_cast<std::streamsize>(bloc.size()));
    contenu.append(bloc.data(), static_cast<std::size_t>(flux.gcount()));
  }
  // Lu jusqu'au bout : la fin du fichier, et rien d'autre, a arrêté la lecture.
  if (!flux.eof() || flux.bad()) {
    fautes.noter(0, "fichier",
                 "illisible ; le système refuse de l'ouvrir, ou de le lire en entier");
    return std::nullopt;
  }
  return contenu;
}

std::optional<toml::table> analyser_toml(std::string_view contenu, Fautes& fautes) {
  try {
    return toml::parse(contenu);
  } catch (const toml::parse_error& erreur) {
    const toml::source_position position = erreur.source().begin;
    fautes.noter(position.line, "TOML mal formé",
                 "l'analyse s'arrête à la colonne " + std::to_string(position.column) +
                     " ; vérifier les nombres (un point, pas une virgule), les guillemets, les "
                     "crochets, une clé écrite deux fois, l'encodage du fichier, qui doit être "
                     "UTF-8 (toml++ : " +
                     std::string{erreur.description()} + ")");
  }
  return std::nullopt;
}

}  // namespace alife::scenario
