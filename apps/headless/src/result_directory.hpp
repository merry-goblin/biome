// SPDX-License-Identifier: MIT
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace alife::headless {

/// Un dossier provisoire, qui sert aussi de verrou : une seule exécution peut le créer. Effacé à la
/// destruction, sauf si on l'a libéré ; ce que ce programme n'y a pas écrit reste toujours en
/// place.
class StagingDirectory {
 public:
  /// Lève RequestRejected s'il existe déjà, ou s'il ne peut pas être créé.
  explicit StagingDirectory(std::filesystem::path location);

  StagingDirectory(const StagingDirectory&) = delete;
  StagingDirectory& operator=(const StagingDirectory&) = delete;
  StagingDirectory(StagingDirectory&&) = delete;
  StagingDirectory& operator=(StagingDirectory&&) = delete;
  ~StagingDirectory();

  [[nodiscard]] const std::filesystem::path& path() const noexcept { return path_; }

  /// Il ne sera pas effacé.
  void release() noexcept { erase_on_exit_ = false; }

 private:
  std::filesystem::path path_;
  bool erase_on_exit_{true};
};

/// Le dossier de résultats d'un scénario : réservé avant le calcul, rempli sous un nom provisoire,
/// publié d'un coup. Contrat, étape par étape : alife/headless/command_line.hpp.
class ResultDirectory {
 public:
  /// Contrôles 3 à 6 du contrat. Lève RequestRejected.
  ResultDirectory(const std::filesystem::path& output, const std::string& name, bool replace);

  /// Où écrire, jusqu'à la publication.
  [[nodiscard]] const std::filesystem::path& staging() const noexcept;

  /// Où sera le résultat une fois publié.
  [[nodiscard]] const std::filesystem::path& final_path() const noexcept { return final_path_; }

  /// Où attend l'ancien résultat, de la publication à son effacement.
  [[nodiscard]] const std::filesystem::path& old() const noexcept { return old_; }

  /// Écrit ce fichier dans le dossier provisoire. Lève std::filesystem::filesystem_error.
  void write_file(const std::string& name, std::string_view contents) const;

  /// Le dossier provisoire n'est peut-être plus à cette exécution : ne plus y toucher.
  void leave_in_place() noexcept { staging_.release(); }

  /// Efface le dossier provisoire. Rend une phrase, à la suite de l'erreur, s'il en reste quelque
  /// chose : où, et quoi en faire ; un texte vide sinon.
  [[nodiscard]] std::string discard();

  /// Donne au dossier provisoire son nom, celui de l'ancien résultat s'il y en avait un. Lève
  /// std::runtime_error si un renommage échoue : le message dit où est chacun des deux.
  void publish();

  /// Après `publish` : efface l'ancien résultat, s'il y en avait un. Rend un avertissement s'il en
  /// reste quelque chose, un texte vide sinon.
  [[nodiscard]] std::string erase_old() const;

 private:
  // Dans cet ordre : le verrou est pris avant que quoi que ce soit d'autre ne soit regardé.
  std::filesystem::path final_path_;
  std::filesystem::path old_;
  StagingDirectory staging_;
  bool replacing_{false};  ///< puis, une fois publié : un ancien résultat attend sous `old_`
};

}  // namespace alife::headless
