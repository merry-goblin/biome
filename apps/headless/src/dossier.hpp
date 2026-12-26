// SPDX-License-Identifier: MIT
#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace alife::headless {

/// Un dossier provisoire, qui sert aussi de verrou : une seule exécution peut le créer. Effacé à la
/// destruction, sauf si on l'a libéré ; ce que ce programme n'y a pas écrit reste toujours en
/// place.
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

  /// Où attend l'ancien résultat, de la publication à son effacement.
  [[nodiscard]] const std::filesystem::path& ancien() const noexcept { return ancien_; }

  /// Écrit ce fichier dans le dossier provisoire. Lève std::filesystem::filesystem_error.
  void ecrire_fichier(const std::string& nom, std::string_view contenu) const;

  /// Le dossier provisoire n'est peut-être plus à cette exécution : ne plus y toucher.
  void laisser_en_place() noexcept { provisoire_.liberer(); }

  /// Efface le dossier provisoire. Rend une phrase, à la suite de l'erreur, s'il en reste quelque
  /// chose : où, et quoi en faire ; un texte vide sinon.
  [[nodiscard]] std::string abandonner();

  /// Donne au dossier provisoire son nom, celui de l'ancien résultat s'il y en avait un. Lève
  /// std::runtime_error si un renommage échoue : le message dit où est chacun des deux.
  void publier();

  /// Après `publier` : efface l'ancien résultat, s'il y en avait un. Rend un avertissement s'il en
  /// reste quelque chose, un texte vide sinon.
  [[nodiscard]] std::string effacer_l_ancien() const;

 private:
  // Dans cet ordre : le verrou est pris avant que quoi que ce soit d'autre ne soit regardé.
  std::filesystem::path definitif_;
  std::filesystem::path ancien_;
  DossierProvisoire provisoire_;
  bool a_remplacer_{false};  ///< puis, une fois publié : un ancien résultat attend sous `ancien_`
};

}  // namespace alife::headless
