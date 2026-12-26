// SPDX-License-Identifier: MIT
#include "messages.hpp"

#include <array>
#include <exception>
#include <filesystem>
#include <new>
#include <string>
#include <string_view>
#include <system_error>

namespace alife::headless {

std::string en_utf8(const std::filesystem::path& chemin) {
  std::string octets;
  try {
    for (const char8_t octet : chemin.generic_u8string()) {
      octets += static_cast<char>(octet);
    }
  } catch (const std::system_error&) {
    return "(nom impossible à écrire en UTF-8)";  // Windows admet de tels noms
  }
  return octets;
}

std::string citer(const std::filesystem::path& chemin) {
  return "« " + en_utf8(chemin) + " »";
}

std::string raison(const std::error_code& erreur) {
  struct Cause {
    std::errc condition;
    std::string_view texte;
  };
  constexpr std::array<Cause, 13> causes{{
      {std::errc::permission_denied, "accès refusé"},
      {std::errc::operation_not_permitted, "accès refusé"},
      {std::errc::device_or_resource_busy, "occupé par un autre programme"},
      {std::errc::file_exists, "ce nom est déjà pris"},
      {std::errc::directory_not_empty, "le dossier n'est pas vide"},
      {std::errc::no_such_file_or_directory, "fichier ou dossier introuvable"},
      {std::errc::not_a_directory, "ce n'est pas un dossier"},
      {std::errc::filename_too_long, "chemin trop long"},
      {std::errc::read_only_file_system, "disque en lecture seule"},
      {std::errc::no_space_on_device, "disque plein"},
      {std::errc::resource_unavailable_try_again, "trop de threads, ou pas assez de ressources"},
      {std::errc::not_enough_memory, "mémoire épuisée"},
      {std::errc::io_error, "écriture impossible ; le disque est peut-être plein"},
  }};
  for (const Cause& cause : causes) {
    if (erreur == cause.condition) {
      return std::string{cause.texte};
    }
  }
  return "erreur " + std::to_string(erreur.value()) + " du système";
}

std::string expliquer(const std::exception& erreur) {
  if (const auto* const fichier = dynamic_cast<const std::filesystem::filesystem_error*>(&erreur)) {
    return citer(fichier->path1()) + " : " + raison(fichier->code());
  }
  if (const auto* const systeme = dynamic_cast<const std::system_error*>(&erreur)) {
    return "refus du système : " + raison(systeme->code());
  }
  if (dynamic_cast<const std::bad_alloc*>(&erreur) != nullptr) {
    return "mémoire épuisée";
  }
  return erreur.what();
}

}  // namespace alife::headless
