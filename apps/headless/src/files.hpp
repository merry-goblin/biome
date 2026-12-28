// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

// Ce que ce programme écrit sous <sortie>/<nom>, et de quoi le renommer et l'effacer sans jamais
// toucher au reste. Rien ici n'efface « un dossier et tout ce qu'il contient » : chaque fichier est
// effacé parce que le programme connaît son nom, chaque dossier parce qu'il est vide. La garantie
// ne dépend donc d'aucun contrôle fait plus tôt.

namespace alife::headless {

/// Ce qu'on voit à un endroit, sans suivre les liens. Un lien sans cible est quelque chose.
enum class Presence : std::uint8_t { Nothing, Something, Unknown };

struct Inspection {
  Presence presence{Presence::Unknown};
  std::error_code error{};  ///< pourquoi le système n'a pas laissé regarder, si Inconnue
};

[[nodiscard]] Inspection inspect(const std::filesystem::path& path);

/// Le contenu d'un dossier de résultats, provisoire ou non, trié selon ce que ce programme écrit.
struct Inventory {
  /// verdict.toml d'abord, s'il y est ; puis rapport.md et les mesures de chaque graine.
  std::vector<std::filesystem::path> files{};

  /// Les dossiers nommés d'une graine.
  std::vector<std::filesystem::path> seeds{};

  /// Tout le reste, liens compris ; le dossier lui-même, si ce n'en est pas un.
  std::vector<std::filesystem::path> foreign_entries{};

  /// Le premier endroit que le système n'a pas laissé regarder, s'il y en a un, et pourquoi.
  std::filesystem::path unreadable{};
  std::error_code error{};

  /// Vrai si verdict.toml y est. Il s'écrit en dernier : le résultat est alors complet.
  [[nodiscard]] bool complete() const;
};

/// Vide si le dossier n'existe pas.
[[nodiscard]] Inventory take_inventory(const std::filesystem::path& directory);

// Les trois fonctions suivantes insistent tant que le système refuse, pendant trois secondes au
// plus : sous Windows, un antivirus tient parfois un fichier un instant. `erreur` : celle du
// dernier essai, ou aucune.

/// Donne à ce dossier un nom libre. Si le nom est pris (std::errc::file_exists), ou s'il n'y a rien
/// à renommer, l'échec est immédiat.
void rename_with_retry(const std::filesystem::path& from, const std::filesystem::path& to,
                       std::error_code& error);

/// Efface d'un dossier de résultats ce que ce programme écrit, puis chaque dossier resté vide. S'il
/// y reste quelque chose d'étranger, l'échec est immédiat (std::errc::directory_not_empty).
void erase(const std::filesystem::path& directory, std::error_code& error);

/// Taille d'un fichier, en octets. S'il est absent, l'échec est immédiat.
[[nodiscard]] std::uintmax_t size(const std::filesystem::path& file, std::error_code& error);

/// Ce que l'utilisateur a à faire de ce dossier, qu'il doit libérer à la main : « supprimer … »,
/// ou, s'il s'y trouve un fichier étranger, « ranger ailleurs …, puis supprimer … ». Parcourt le
/// dossier : réservé à ceux de cette exécution.
[[nodiscard]] std::string advice_for(const std::filesystem::path& directory);

/// De même, pour un dossier peut-être à une autre exécution : Windows refuse de renommer un dossier
/// que quelqu'un parcourt.
inline constexpr const char* unchecked_advice =
    "ranger ailleurs ce qu'on y aurait posé, puis supprimer ce dossier";

}  // namespace alife::headless
