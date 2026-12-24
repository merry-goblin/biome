// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "alife/core/temps.hpp"

// Séries temporelles : un nombre mesuré à intervalles réguliers (tranche T0.10, ADR-0049). Contrat
// complet : fiche de tranche « conception/07 Tranches/T0.10 - Séries, événements, export.md »,
// section 1. Une série se crée par Registre::ajouter_serie (registre.hpp).
//
//   Serie& energie = registre.ajouter_serie({.nom = "energie_totale",
//                                            .unite = "J",
//                                            .description = "particules et reservoir",
//                                            .periode = core::Pas{10'000}});
//   energie.mesurer(contexte.maintenant(), total.valeur());
//
// Mémoire bornée, toute la durée gardée : une série ne garde pas ses mesures, mais au plus C
// fenêtres qui les résument. Tant qu'il y a au plus C mesures, chacune a sa fenêtre et rien n'est
// perdu. Ensuite, les fenêtres voisines fusionnent deux à deux et durent deux fois plus longtemps.
// Minimum, maximum et nombre de mesures restent exacts : « toujours sous 5 » se juge sans erreur
// sur les fenêtres, quelle que soit la durée de la simulation.

namespace alife::metrics {

/// Ce qui décrit une série : tout figure dans le fichier de schéma (export.hpp).
struct DefinitionSerie {
  /// Nom simple, unique parmi les séries : une lettre minuscule, puis des lettres minuscules, des
  /// chiffres ou « _ », sans accent, 64 caractères au plus. C'est celui qu'emploient les critères
  /// d'un scénario, et celui du fichier.
  std::string nom{};

  /// Texte simple : au moins un caractère, ASCII imprimable (donc sans accent ni fin de ligne),
  /// sans virgule ni guillemet. « 1 » pour un nombre sans unité.
  std::string unite{};

  /// Texte simple, comme l'unité.
  std::string description{};

  /// Période d'échantillonnage : une mesure ne tombe que sur un multiple de cette période.
  core::Pas periode;
};

/// Une valeur et sa date.
struct Mesure {
  core::Instant instant{};
  double valeur{};
};

/// Résumé des mesures d'un intervalle de temps ; au moins une.
struct Fenetre {
  core::Instant debut{};   ///< compris ; multiple de la durée de la fenêtre
  core::Instant fin{};     ///< non compris ; ramené à 2^63 - 1 microsecondes s'il les dépasse
  std::uint64_t nombre{};  ///< mesures reçues ; moins que d'habitude s'il en manque
  double somme{};
  double minimum{};
  double maximum{};

  /// q = somme / nombre, ramené entre minimum et maximum : minimum si q < minimum, maximum si
  /// q > maximum, q sinon. L'arrondi de la somme ferait sinon parfois sortir q de cet intervalle
  /// (trois fois 0,1 donnent 0,10000000000000002). Une valeur constante a donc exactement la même
  /// moyenne, le même minimum et le même maximum.
  ///
  /// Si des mesures finies, de l'ordre de 10^308, font déborder la somme, celle-ci vaut l'infini et
  /// la moyenne est la borne du même côté ; si deux sommes infinies de signes opposés fusionnent,
  /// somme et moyenne valent NaN. Le nombre, le minimum et le maximum restent exacts.
  [[nodiscard]] double moyenne() const noexcept;
};

/// Une série. Ni copiable ni déplaçable : une copie prise par erreur recevrait les mesures à la
/// place de l'original. Employée par un seul thread à la fois (registre.hpp).
class Serie {
 public:
  /// Série vide, d'au plus `fenetres_max` fenêtres (C dans les contrats). Lève
  /// std::invalid_argument si fenetres_max vaut 0, ou si le nom, l'unité ou la description n'a pas
  /// la forme demandée.
  Serie(DefinitionSerie definition_serie, std::size_t fenetres_max);

  Serie(const Serie&) = delete;
  Serie& operator=(const Serie&) = delete;
  Serie(Serie&&) = delete;
  Serie& operator=(Serie&&) = delete;
  ~Serie() = default;

  [[nodiscard]] const DefinitionSerie& definition() const noexcept;

  /// Reçoit une mesure. Lève std::invalid_argument, sans rien changer, si l'instant n'est pas un
  /// multiple de la période, ou s'il n'est pas après celui de la mesure précédente (en double, en
  /// retard). La première mesure peut tomber sur n'importe quel multiple.
  ///
  /// Une mesure peut manquer : une valeur qui n'existe pas (moyenne d'une population éteinte) ne
  /// se mesure pas.
  ///
  /// Toute valeur est acceptée, car observer ne doit pas arrêter une simulation :
  ///   - NaN, signe d'un calcul faux, est gardé : somme, minimum, maximum et moyenne de sa fenêtre
  ///     valent NaN, et de même après chaque fusion. Toute comparaison avec NaN étant fausse, un
  ///     critère « toujours sous 5 » écrit « maximum < 5 » échoue, comme il se doit ;
  ///   - les infinis suivent les règles ordinaires ; +infini et -infini ensemble ont pour moyenne
  ///     NaN ;
  ///   - -0 est reçu comme 0.
  void mesurer(core::Instant instant, double valeur);

  /// Les fenêtres, dans l'ordre du temps ; vide avant la première mesure. Vue valable jusqu'à la
  /// mesure suivante.
  ///
  /// Toutes durent D = période * 2^k ; celle d'une mesure à l'instant t commence à (t / D) * D,
  /// division entière. k est le plus petit entier pour lequel les mesures reçues occupent au plus
  /// C fenêtres. Une fenêtre sans mesure n'existe pas. Après la première fusion, il y a donc
  /// toujours plus de C / 2 fenêtres.
  ///
  /// Chaque mesure s'ajoute à la somme de sa fenêtre, dans l'ordre ; une fusion, faite avant
  /// d'ajouter la mesure qui la provoque, additionne la somme de gauche et celle de droite. Une
  /// même suite de mesures donne donc toujours les mêmes bits, mais le dernier chiffre d'une somme
  /// peut dépendre de C.
  [[nodiscard]] std::span<const Fenetre> fenetres() const noexcept;

  /// La dernière mesure reçue, seule et non résumée ; rien avant la première. Pour juger un critère
  /// à une date, l'application s'arrête juste après la mesure de cette date et lit cette valeur.
  [[nodiscard]] std::optional<Mesure> derniere() const noexcept;

 private:
  DefinitionSerie definition_;
  std::size_t fenetres_max_;
  std::uint64_t duree_;  // d'une fenêtre : période * 2^k ; peut dépasser 2^63 - 1
  std::vector<Fenetre> fenetres_{};
  std::optional<Mesure> derniere_{};
};

}  // namespace alife::metrics
