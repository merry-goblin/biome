// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <toml++/toml.hpp>

#include "document.hpp"

// Une section d'un fichier TOML, lue clé par clé. Chaque lecture note elle-même la faute de sa clé,
// avec sa ligne : qui lit un scénario n'écrit que ce qu'il attend. Demander une clé la fait aussi
// connaître ; à la fin, refuser_inconnues signale toutes les autres.

namespace alife::scenario {

/// Valeurs permises pour un réel, bornes comprises, et l'exigence en clair.
struct Domaine {
  double minimum{};
  double maximum{};
  const char* exigence{};
};

/// De même pour un entier.
struct DomaineEntier {
  std::int64_t minimum{};
  std::int64_t maximum{};
  const char* exigence{};
};

/// « Plus grand que 0 » : à partir du plus petit réel qui le soit.
inline constexpr double juste_au_dessus_de_zero = std::numeric_limits<double>::denorm_min();

inline constexpr Domaine nombre_fini{std::numeric_limits<double>::lowest(),
                                     (std::numeric_limits<double>::max)(),
                                     "doit être un nombre fini"};
inline constexpr Domaine de_zero_a_un{0.0, 1.0, "doit aller de 0 à 1"};
inline constexpr Domaine duree_permise{juste_au_dessus_de_zero, 1e9,
                                       "doit être plus grand que 0, et 1 000 000 000 s au plus"};
inline constexpr Domaine date_permise{0.0, 1e9, "doit aller de 0 à 1 000 000 000 s"};

/// Un réel dans un message, sans exposant tant qu'il reste lisible ; toujours reconnaissable comme
/// un réel : « 20.0 ». Un float garde ses propres chiffres : 8,1 ne devient pas 8,100000381.
[[nodiscard]] std::string ecrire_reel(double nombre);
[[nodiscard]] std::string ecrire_reel(float nombre);

/// Une date ou une durée dans un message : « 0.01 s ».
[[nodiscard]] std::string ecrire_secondes(std::int64_t microsecondes);

/// Emploi : une lecture sans valeur par défaut concerne une clé obligatoire. Le résultat est vide
/// si la clé est refusée, ou absente sans valeur par défaut ; la faute est alors notée. Les clés
/// sont des textes constants du programme : cet objet n'en garde que des vues.
class Section {
 public:
  /// Le fichier entier. Ses clés n'ont pas de préfixe ; ce qui y manque se cite à la ligne 0.
  Section(const toml::table& racine, Fautes& fautes);

  /// Cette clé est permise, même si rien ne la lit.
  void connaitre(std::string_view cle);

  /// Vrai si cette clé est écrite, juste ou non.
  [[nodiscard]] bool contient(std::string_view cle);

  /// Ce qui est écrit pour cette clé, obligatoire ; nullptr si elle manque.
  [[nodiscard]] const toml::node* exiger(std::string_view cle);

  [[nodiscard]] std::optional<double> reel(std::string_view cle, const Domaine& domaine,
                                           std::optional<double> defaut = std::nullopt);

  /// Une liste de deux réels. `forme` : son écriture, pour un message, comme « [x, y] ».
  [[nodiscard]] std::optional<std::array<double, 2>> paire(
      std::string_view cle, const Domaine& domaine, const char* forme,
      std::optional<std::array<double, 2>> defaut = std::nullopt);

  [[nodiscard]] std::optional<std::int64_t> entier(std::string_view cle,
                                                   const DomaineEntier& domaine);

  /// Une durée ou une date écrite en secondes, rendue en microsecondes.
  [[nodiscard]] std::optional<std::int64_t> microsecondes(
      std::string_view cle, const Domaine& domaine,
      std::optional<std::int64_t> defaut = std::nullopt);

  /// Un nom de scénario ou de jeu de graines : il devient un nom de fichier.
  [[nodiscard]] std::optional<std::string> nom_de_fichier(std::string_view cle);

  /// Un texte parmi ceux-ci : son rang.
  [[nodiscard]] std::optional<std::size_t> choix(std::string_view cle,
                                                 std::span<const std::string_view> possibles,
                                                 std::optional<std::size_t> defaut = std::nullopt);

  /// La section [cle].
  [[nodiscard]] std::optional<Section> section(std::string_view cle, bool obligatoire);

  /// Les blocs [[cle]], dans l'ordre du fichier.
  [[nodiscard]] std::vector<Section> blocs(std::string_view cle, bool au_moins_un);

  /// Note une faute sur une clé déjà lue. Une seule par clé : ne plus l'appeler si la lecture a
  /// déjà refusé la valeur.
  void refuser(std::string_view cle, std::string_view raison);

  /// De même, sur un élément de la liste qu'est cette clé.
  void refuser_element(std::string_view cle, std::size_t rang, std::string_view raison);

  /// Une faute pour chaque clé que personne n'a demandée. `genre` : ce dont dépendent les clés
  /// permises, s'il y a lieu (« retirer_particule »).
  void refuser_inconnues(std::string_view genre = {});

 private:
  Section(const toml::table& contenu, std::string nom, Fautes& fautes);

  /// Ce qui est écrit pour cette clé, ou nullptr.
  const toml::node* chercher(std::string_view cle);

  /// De même ; si elle manque, une faute est notée, sauf si elle est facultative.
  const toml::node* chercher(std::string_view cle, bool facultative);

  void noter(std::size_t ligne, std::string_view cle, std::string_view raison);
  void noter_valeur(const toml::node& valeur, std::string_view cle, std::string_view raison);

  /// Le réel écrit dans cette valeur, s'il est permis.
  std::optional<double> reel_dans(const toml::node& valeur, std::string_view cle,
                                  const Domaine& domaine);

  const toml::table* table_;
  std::string prefixe_{};
  std::size_t ligne_{0};  // de l'en-tête
  Fautes* fautes_;
  std::vector<std::string_view> connues_{};
};

}  // namespace alife::scenario
