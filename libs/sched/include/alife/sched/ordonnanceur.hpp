// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "alife/core/aleatoire.hpp"
#include "alife/core/temps.hpp"
#include "alife/sched/systeme.hpp"

// Ordonnanceur : fait avancer des systèmes d'horloges différentes, dans un ordre fixe, avec le même
// résultat quel que soit le nombre de threads (tranche T0.9, ADR-0048). Contrat complet : fiche de
// tranche « conception/07 Tranches/T0.9 - Horloges, phases, parallélisme.md », section 1.
//
//   constexpr core::Pas horloge_corps{10'000};       // une horloge est une période
//   constexpr core::Pas horloge_neuronale{250};
//   Ordonnanceur ordonnanceur{nb_threads};           // choisi par l'application
//   ordonnanceur.ajouter({.nom = "mouvement", .periode = horloge_corps, .priorite = 10,
//                         .usages = {core::Usage::Mouvement}}, mouvement);
//   ordonnanceur.ajouter({.nom = "cerveaux", .periode = horloge_corps, .priorite = 90,
//                         .periode_fine = horloge_neuronale,
//                         .usages = {core::Usage::BruitNeuronal}}, cerveaux);
//   ordonnanceur.avancer_jusqua(date_de_la_commande);   // tout ce qui commence avant cette date
//   appliquer(commande);                                // puis la commande
//   ordonnanceur.avancer_jusqua(fin);                   // puis ce qui commence à cette date

namespace alife::sched {

/// Comment un système s'inscrit dans l'ordonnanceur.
struct Inscription {
  /// Nom, pour les messages d'erreur ; non vide, unique.
  std::string nom{};

  /// Horloge du système. Une horloge n'est rien d'autre que sa période : son pas n commence à
  /// l'instant n * periode (core::debut_pas), et deux systèmes de même période ont la même horloge.
  core::Pas periode;

  /// Ordre à instant égal, quelles que soient les horloges : la plus petite passe la première ; à
  /// priorité égale, le premier inscrit. Toute valeur est permise.
  int priorite{0};

  /// Sous-cyclage : période d'une horloge plus fine, que le système parcourt lui-même, entité par
  /// entité (Contexte::nombre_sous_pas). Doit diviser `periode` exactement. Par défaut : aucun.
  ///
  /// Aux instants multiples de `periode`, le résultat est, au bit près, celui du même système
  /// inscrit directement sur l'horloge fine, si rien ne peut voir la différence :
  ///   a. tout système qui écrit ce que celui-ci lit, ou qui lit ce que celui-ci écrit, a une
  ///      période multiple de `periode`, et passe AVANT lui à instant égal ; de même, une commande
  ///      ou une mesure faite entre deux avancer_jusqua tombe sur un multiple de `periode` ;
  ///   b. une entité ne lit pas l'état fin d'une autre ;
  ///   c. rien de commun à plusieurs entités dans la boucle fine : ni somme, ni conflit, ni
  ///      naissance, ni mort ;
  ///   d. tirages et durées viennent de Contexte::sous_pas et de Contexte::periode_fine.
  /// Qu'une seule de ces conditions manque, et les résultats peuvent différer ; ils restent
  /// déterministes. L'ordonnanceur ne vérifie que la divisibilité, faute de savoir ce que lit
  /// et écrit un système. En pratique : le cerveau passe en dernier. S'il passait avant le corps,
  /// le corps agirait à l'instant t sur l'activité de la fin du pas.
  std::optional<core::Pas> periode_fine{};

  /// Usages aléatoires dont le système tire des nombres. Un usage n'appartient qu'à un système
  /// (aleatoire.hpp, règle 1). sched ne voit pas les tirages : un usage employé sans être déclaré
  /// passe inaperçu.
  std::vector<core::Usage> usages{};
};

/// Fait avancer le temps. Tient les threads et l'ordre des systèmes ; ne connaît aucun état de la
/// simulation. Les threads sont créés à la construction et arrêtés à la destruction.
///
/// Employé par un seul thread à la fois ; sched ne détecte pas le contraire. Seule exception, ses
/// propres lots, qui tournent dans plusieurs threads à la fois : maintenant() y est permis, ajouter
/// et avancer_jusqua y sont refusés sans rien modifier. Plusieurs ordonnanceurs sont indépendants :
/// des graines différentes peuvent tourner en même temps, chacune avec son ordonnanceur et son
/// thread.
///
/// Après une erreur sortie d'un système, la simulation est à moitié faite : l'ordonnanceur est
/// arrêté pour de bon. ajouter et avancer_jusqua lèvent alors std::logic_error ; maintenant() rend
/// l'instant de l'erreur ; la destruction reste possible.
///
/// Si un appel a plusieurs raisons d'être refusé, le moment l'emporte sur les arguments :
/// std::logic_error d'abord, std::invalid_argument ensuite. Entre plusieurs arguments fautifs, le
/// message en décrit un ; lequel n'est pas promis.
class Ordonnanceur {
 public:
  /// Plus grand nombre de threads accepté : arrête une faute de frappe avant le système.
  static constexpr std::size_t nb_threads_max = 256;

  /// `nb_threads` : threads employés par les boucles, celui de l'appelant compris ; avec 1, aucun
  /// n'est créé. Ne change que la vitesse, jamais un résultat. Lève std::invalid_argument hors de
  /// 1 à nb_threads_max, std::system_error si le système refuse un thread.
  explicit Ordonnanceur(std::size_t nb_threads);

  /// Ni copiable ni déplaçable.
  Ordonnanceur(const Ordonnanceur&) = delete;
  Ordonnanceur& operator=(const Ordonnanceur&) = delete;
  Ordonnanceur(Ordonnanceur&&) = delete;
  Ordonnanceur& operator=(Ordonnanceur&&) = delete;

  /// Arrête les threads. Permise à tout moment, sauf depuis un système.
  ~Ordonnanceur();

  /// Inscrit un système, qui doit vivre aussi longtemps que l'ordonnanceur. Son premier pas est le
  /// pas 0, à l'instant 0. Un objet ne s'inscrit qu'une fois : deux horloges, deux objets.
  ///
  /// Lève std::logic_error si le temps a déjà avancé (maintenant() > 0), pendant un avancement, ou
  /// après une erreur. Lève std::invalid_argument si cet objet est déjà inscrit ici, même sous un
  /// autre nom, si le nom est vide ou déjà pris, si la période fine ne divise pas la période, ou si
  /// un usage est déjà déclaré, par un autre système (le message cite les deux noms) ou deux fois
  /// dans cette inscription. Après un refus, rien n'a changé.
  void ajouter(const Inscription& inscription, Systeme& systeme);

  /// Exécute, dans l'ordre du temps, tous les pas qui commencent avant `fin`, à partir de
  /// maintenant(). Un pas qui commence exactement à `fin` n'est pas exécuté : il le sera au
  /// prochain appel. Avancer en une ou en plusieurs fois donne donc le même résultat, et de 0 à
  /// T un système de période p est appelé T / p fois, arrondi à l'entier supérieur.
  ///
  /// À chaque instant, les systèmes dont un pas commence passent l'un après l'autre, avec leurs
  /// trois phases, dans l'ordre des priorités puis des inscriptions.
  ///
  /// Lève std::invalid_argument si fin < maintenant() : le temps ne recule jamais, et rien ne
  /// change. Lève std::logic_error depuis un système, ou après une erreur, quel que soit `fin`. Une
  /// exception sortie d'un système sort d'ici telle quelle : ni ses phases suivantes ni les
  /// systèmes suivants ne sont appelés, et l'ordonnanceur est arrêté.
  void avancer_jusqua(core::Instant fin);

  /// Entre deux avancements, l'instant atteint : tous les pas qui commencent avant lui sont faits,
  /// aucun de ceux qui commencent à lui ou après. 0 au départ, puis `fin` après
  /// avancer_jusqua(fin). C'est alors tout l'état de l'ordonnanceur : il n'y aura que lui à
  /// sauvegarder dans un instantané.
  ///
  /// Pendant un avancement, depuis une phase ou un lot : l'instant où commence le pas en cours,
  /// comme Contexte::maintenant(). C'est aussi celui qui reste après une erreur.
  [[nodiscard]] core::Instant maintenant() const noexcept;

 private:
  class Interne;
  std::unique_ptr<Interne> interne_;
};

}  // namespace alife::sched
