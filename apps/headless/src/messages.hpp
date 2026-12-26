// SPDX-License-Identifier: MIT
#pragma once

#include <exception>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

// Ce que le programme dit quand quelque chose ne va pas : en français et en UTF-8 sur tous les
// systèmes. Sous Windows, error_code::message() et le what() des erreurs de fichiers sont dans la
// page de codes du système : rien d'ici ne les affiche.

namespace alife::headless {

/// La demande ne peut pas être satisfaite, et rien n'est commencé : code_demande. what() est le
/// message entier.
class DemandeRefusee : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

/// Un chemin entre guillemets, avec des « / ».
[[nodiscard]] std::string citer(const std::filesystem::path& chemin);

/// Le même, sans guillemets.
[[nodiscard]] std::string en_utf8(const std::filesystem::path& chemin);

/// Pourquoi le système a refusé.
[[nodiscard]] std::string raison(const std::error_code& erreur);

/// Ce que dit une erreur, avec le fichier en cause s'il y en a un.
[[nodiscard]] std::string expliquer(const std::exception& erreur);

}  // namespace alife::headless
