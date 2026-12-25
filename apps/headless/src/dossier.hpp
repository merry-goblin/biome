// SPDX-License-Identifier: MIT
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace alife::headless {

/// Un dossier provisoire, qui sert aussi de verrou : une seule exécution peut le créer. Effacé à la
/// destruction, sauf si on l'a libéré.
class DossierProvisoire {
 public:
  /// Lève DemandeRefusee s'il existe déjà, ou s'il ne peut pas être créé.
  explicit DossierProvisoire(std::filesystem::path emplacement);

  DossierProvisoire(const DossierProvisoire&) = delete;
  DossierProvisoire& operator=(const DossierProvisoire&) = delete;
  DossierProvisoire(DossierProvisoire&&) = delete;
  DossierProvisoire& operator=(DossierProvisoire&&) = delete;
  ~DossierProvisoire();

  [[nodiscard]] const std::filesystem::path& chemin() const noexcept { return chemin_; }

  /// Il ne sera pas effacé.
  void liberer() noexcept { a_effacer_ = false; }

 private:
  std::filesystem::path chemin_;
  bool a_effacer_{true};
};

/// Le dossier de résultats d'un scénario : réservé avant le calcul, rempli sous un nom provisoire,
/// publié d'un coup. Contrat, étape par étape : alife/headless/commande.hpp.
class DossierDeResultats {
 public:
  /// Contrôles 3 à 6 du contrat. Lève DemandeRefusee.
  DossierDeResultats(const std::filesystem::path& sortie, const std::string& nom, bool remplacer);

  /// Où écrire, jusqu'à la publication.
  [[nodiscard]] const std::filesystem::path& provisoire() const noexcept;

  /// Où sera le résultat une fois publié.
  [[nodiscard]] const std::filesystem::path& definitif() const noexcept { return definitif_; }

  /// Écrit ce fichier dans le dossier provisoire. Lève std::filesystem::filesystem_error.
  void ecrire_fichier(const std::string& nom, std::string_view contenu) const;

  /// Donne au dossier son nom, puis efface l'ancien résultat. Rend un avertissement si celui-ci n'a
  /// pas pu l'être, un texte vide sinon. Lève std::runtime_error si un renommage échoue : le
  /// message dit où sont le nouveau résultat et l'ancien.
  [[nodiscard]] std::string publier();

 private:
  // Dans cet ordre : le verrou est pris avant que quoi que ce soit d'autre ne soit regardé.
  std::filesystem::path definitif_;
  std::filesystem::path ancien_;
  DossierProvisoire provisoire_;
  bool a_remplacer_{false};
};

}  // namespace alife::headless
