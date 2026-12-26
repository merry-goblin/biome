// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "alife/scenario/scenario.hpp"

// Lire un scénario dans un fichier TOML (tranche T0.12, ADR-0051). Toutes les clés, leurs valeurs
// par défaut et leurs bornes : « scenarios/README.md ». Exemples de fautes, avec leur ligne :
// fiche de tranche « conception/07 Tranches/T0.12 - Scénarios et app-headless.md », tables F et G.
//
// Rien n'est ignoré en silence : une clé inconnue, une valeur hors de ses bornes, nan ou inf sont
// des erreurs. Ce qui se sait d'avance se refuse ici, avec sa ligne ; il ne reste à l'exécution que
// ce qui dépend de l'état du monde (une particule déjà retirée, un réservoir trop pauvre).
//
// toml++ n'apparaît pas dans cet en-tête : c'est une affaire privée de la brique.

namespace alife::scenario {

/// Une faute dans un fichier.
struct Erreur {
  std::filesystem::path fichier{};

  /// Comptée depuis 1. Celle de la clé en cause, ou de l'élément en cause dans une liste ; pour une
  /// clé absente, celle de l'en-tête de sa section. 0 : le fichier entier (fichier introuvable,
  /// section absente, aucun critère, jeu de graines sans la clé `graines`).
  std::size_t ligne{0};

  /// En français. Commence par le chemin de la clé, puis « : » entre deux espaces :
  /// « monde.agitation : doit aller de 0 à 1 (lu : 2) ». Pas de rang pour un événement ou un
  /// critère, la ligne suffit : « criteres.valeur : … ». Une erreur de syntaxe commence par
  /// « TOML mal formé : », une erreur de fichier par « fichier : ».
  std::string message{};
};

/// « fichier:ligne: message », ou « fichier: message » si la ligne vaut 0 ; en UTF-8, avec des
/// « / » dans le chemin sur tous les systèmes.
[[nodiscard]] std::string texte(const Erreur& erreur);

/// Un scénario refusé, avec toutes ses fautes. what() donne leurs textes, une par ligne.
class ScenarioRefuse : public std::runtime_error {
 public:
  /// Lève std::invalid_argument si la liste est vide.
  explicit ScenarioRefuse(std::vector<Erreur> liste);

  /// Au moins une. Une faute de syntaxe du scénario est seule : l'analyse s'arrête là. Sinon,
  /// toutes les fautes du scénario, une au plus par clé, par ligne croissante (0 d'abord ; à ligne
  /// égale, ordre libre), puis celles du jeu de graines, de même.
  ///
  /// Une faute n'en fait pas apparaître d'autres : ce qui dépend d'une valeur absente ou refusée
  /// n'est pas contrôlé. Ainsi, sans `duree_s` juste, aucune date n'est comparée à la fin ; sans
  /// `monde.type` connu, rien de ce qu'il décide n'est regardé (le reste de `monde`,
  /// `population_initiale`, `evenements`, le nom des métriques) ; sans `evenements.type` connu, le
  /// reste de l'événement non plus, sauf sa date.
  ///
  /// Une exception : le nom d'une clé facultative, mal écrit. La clé inconnue est une faute, et la
  /// vraie garde sa valeur par défaut, avec laquelle le reste est jugé. `topologi = "murs"` laisse
  /// ainsi un tore, où une particule posée sur le côté du monde est une seconde faute. La première
  /// corrigée, l'autre disparaît.
  [[nodiscard]] const std::vector<Erreur>& erreurs() const noexcept;

 private:
  std::vector<Erreur> erreurs_;
};

/// Le scénario que contient ce texte, comme s'il était lu dans le fichier `chemin`. Ce fichier
/// n'est pas ouvert : son chemin sert aux messages, et à trouver le jeu de graines.
///
/// `graines = "<nom>"` désigne le fichier `graines/<nom>.toml`, cherché dans le dossier de
/// `chemin` (depuis le dossier courant, si ce chemin est relatif), puis dans chaque dossier
/// parent ; le premier trouvé est le bon. On ne remonte d'un dossier que si le fichier en est
/// absent : s'il s'y trouve quelque chose de ce nom qui ne peut pas être lu (accès refusé, lien
/// sans cible, dossier), c'est une faute de la clé `graines`, et aucun autre jeu n'est pris à sa
/// place. Avec une liste écrite dans le scénario, aucun fichier n'est ouvert.
///
/// Lève ScenarioRefuse.
[[nodiscard]] Scenario analyser_scenario(std::string_view contenu,
                                         const std::filesystem::path& chemin);

/// Lit le fichier, puis analyser_scenario. Lève ScenarioRefuse, y compris si le fichier est absent,
/// illisible, ou si c'est un dossier.
[[nodiscard]] Scenario lire_scenario(const std::filesystem::path& chemin);

}  // namespace alife::scenario
