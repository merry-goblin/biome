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

std::string to_utf8(const std::filesystem::path& path) {
  std::string bytes;
  try {
    for (const char8_t byte : path.generic_u8string()) {
      bytes += static_cast<char>(byte);
    }
  } catch (const std::system_error&) {
    return "(nom impossible à écrire en UTF-8)";  // Windows admet de tels noms
  }
  return bytes;
}

std::string quote(const std::filesystem::path& path) {
  return "« " + to_utf8(path) + " »";
}

std::string reason(const std::error_code& error) {
  struct Cause {
    std::errc condition;
    std::string_view text;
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
    if (error == cause.condition) {
      return std::string{cause.text};
    }
  }
  return "erreur " + std::to_string(error.value()) + " du système";
}

std::string explain(const std::exception& error) {
  if (const auto* const file = dynamic_cast<const std::filesystem::filesystem_error*>(&error)) {
    return quote(file->path1()) + " : " + reason(file->code());
  }
  if (const auto* const system = dynamic_cast<const std::system_error*>(&error)) {
    return "refus du système : " + reason(system->code());
  }
  if (dynamic_cast<const std::bad_alloc*>(&error) != nullptr) {
    return "mémoire épuisée";
  }
  return error.what();
}

}  // namespace alife::headless
