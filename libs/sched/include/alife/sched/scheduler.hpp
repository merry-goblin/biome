// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/sched/system.hpp"

// Ordonnanceur : fait avancer des systèmes d'horloges différentes, dans un ordre fixe, avec le même
// résultat quel que soit le nombre de threads (tranche T0.9, ADR-0048). Contrat complet : fiche de
// tranche « conception/07 Tranches/T0.9 - Horloges, phases, parallélisme.md », section 1.
//
//   constexpr core::Step body_clock{10'000};       // une horloge est une période
//   constexpr core::Step neural_clock{250};
//   Scheduler scheduler{thread_count};            // choisi par l'application
//   scheduler.add({.name = "mouvement", .period = body_clock, .priority = 10,
//                         .usages = {core::Usage::Movement}}, movement);
//   scheduler.add({.name = "cerveaux", .period = body_clock, .priority = 90,
//                         .fine_period = neural_clock,
//                         .usages = {core::Usage::NeuralNoise}}, brains);
//   scheduler.advance_to(command_time);           // tout ce qui commence avant cette date
//   apply(command);                               // puis la commande
//   scheduler.advance_to(end);                    // puis ce qui commence à cette date

namespace alife::sched {

/// Comment un système s'inscrit dans l'ordonnanceur.
struct Registration {
  /// Nom, pour les messages d'erreur ; non vide, unique.
  std::string name{};

  /// Horloge du système. Une horloge n'est rien d'autre que sa période : son pas n commence à
  /// l'instant n * period (core::step_start), et deux systèmes de même période ont la même horloge.
  core::Step period;

  /// Ordre à instant égal, quelles que soient les horloges : la plus petite passe la première ; à
  /// priorité égale, le premier inscrit. Toute valeur est permise.
  int priority{0};

  /// Sous-cyclage : période d'une horloge plus fine, que le système parcourt lui-même, entité par
  /// entité (Context::substep_count). Doit diviser `period` exactement. Par défaut : aucun.
  ///
  /// Aux instants multiples de `period`, le résultat est, au bit près, celui du même système
  /// inscrit directement sur l'horloge fine, si rien ne peut voir la différence :
  ///   a. tout système qui écrit ce que celui-ci lit, ou qui lit ce que celui-ci écrit, a une
  ///      période multiple de `period`, et passe AVANT lui à instant égal ; de même, une commande
  ///      ou une mesure faite entre deux advance_to tombe sur un multiple de `period` ;
  ///   b. une entité ne lit pas l'état fin d'une autre ;
  ///   c. rien de commun à plusieurs entités dans la boucle fine : ni somme, ni conflit, ni
  ///      naissance, ni mort ;
  ///   d. tirages et durées viennent de Context::substep et de Context::fine_period.
  /// Qu'une seule de ces conditions manque, et les résultats peuvent différer ; ils restent
  /// déterministes. L'ordonnanceur ne vérifie que la divisibilité, faute de savoir ce que lit
  /// et écrit un système. En pratique : le cerveau passe en dernier. S'il passait avant le corps,
  /// le corps agirait à l'instant t sur l'activité de la fin du pas.
  std::optional<core::Step> fine_period{};

  /// Usages aléatoires dont le système tire des nombres. Un usage n'appartient qu'à un système
  /// (random.hpp, règle 1). sched ne voit pas les tirages : un usage employé sans être déclaré
  /// passe inaperçu.
  std::vector<core::Usage> usages{};
};

/// Fait avancer le temps. Tient les threads et l'ordre des systèmes ; ne connaît aucun état de la
/// simulation. Les threads sont créés à la construction et arrêtés à la destruction.
///
/// Employé par un seul thread à la fois ; sched ne détecte pas le contraire. Seule exception, ses
/// propres lots, qui tournent dans plusieurs threads à la fois : now() y est permis, add
/// et advance_to y sont refusés sans rien modifier. Plusieurs ordonnanceurs sont indépendants :
/// des graines différentes peuvent tourner en même temps, chacune avec son ordonnanceur et son
/// thread.
///
/// Après une erreur sortie d'un système, la simulation est à moitié faite : l'ordonnanceur est
/// arrêté pour de bon. add et advance_to lèvent alors std::logic_error ; now() rend
/// l'instant de l'erreur ; la destruction reste possible.
///
/// Si un appel a plusieurs raisons d'être refusé, le moment l'emporte sur les arguments :
/// std::logic_error d'abord, std::invalid_argument ensuite. Entre plusieurs arguments fautifs, le
/// message en décrit un ; lequel n'est pas promis.
class Scheduler {
 public:
  /// Plus grand nombre de threads accepté : arrête une faute de frappe avant le système.
  static constexpr std::size_t max_thread_count = 256;

  /// `thread_count` : threads employés par les boucles, celui de l'appelant compris ; avec 1, aucun
  /// n'est créé. Ne change que la vitesse, jamais un résultat. Lève std::invalid_argument hors de
  /// 1 à max_thread_count, std::system_error si le système refuse un thread.
  explicit Scheduler(std::size_t thread_count);

  /// Ni copiable ni déplaçable.
  Scheduler(const Scheduler&) = delete;
  Scheduler& operator=(const Scheduler&) = delete;
  Scheduler(Scheduler&&) = delete;
  Scheduler& operator=(Scheduler&&) = delete;

  /// Arrête les threads. Permise à tout moment, sauf depuis un système.
  ~Scheduler();

  /// Inscrit un système, qui doit vivre aussi longtemps que l'ordonnanceur. Son premier pas est le
  /// pas 0, à l'instant 0. Un objet ne s'inscrit qu'une fois : deux horloges, deux objets.
  ///
  /// Lève std::logic_error si le temps a déjà avancé (now() > 0), pendant un avancement, ou
  /// après une erreur. Lève std::invalid_argument si cet objet est déjà inscrit ici, même sous un
  /// autre nom, si le nom est vide ou déjà pris, si la période fine ne divise pas la période, ou si
  /// un usage est déjà déclaré, par un autre système (le message cite les deux noms) ou deux fois
  /// dans cette inscription. Après un refus, rien n'a changé.
  void add(const Registration& registration, System& system);

  /// Exécute, dans l'ordre du temps, tous les pas qui commencent avant `end`, à partir de
  /// now(). Un pas qui commence exactement à `end` n'est pas exécuté : il le sera au
  /// prochain appel. Avancer en une ou en plusieurs fois donne donc le même résultat, et de 0 à
  /// T un système de période p est appelé T / p fois, arrondi à l'entier supérieur.
  ///
  /// À chaque instant, les systèmes dont un pas commence passent l'un après l'autre, avec leurs
  /// trois phases, dans l'ordre des priorités puis des inscriptions.
  ///
  /// Lève std::invalid_argument si end < now() : le temps ne recule jamais, et rien ne
  /// change. Lève std::logic_error depuis un système, ou après une erreur, quel que soit `end`. Une
  /// exception sortie d'un système sort d'ici telle quelle : ni ses phases suivantes ni les
  /// systèmes suivants ne sont appelés, et l'ordonnanceur est arrêté.
  void advance_to(core::Instant end);

  /// Entre deux avancements, l'instant atteint : tous les pas qui commencent avant lui sont faits,
  /// aucun de ceux qui commencent à lui ou après. 0 au départ, puis `end` après
  /// advance_to(end). C'est alors tout l'état de l'ordonnanceur : il n'y aura que lui à
  /// sauvegarder dans un instantané.
  ///
  /// Pendant un avancement, depuis une phase ou un lot : l'instant où commence le pas en cours,
  /// comme Context::now(). C'est aussi celui qui reste après une erreur.
  [[nodiscard]] core::Instant now() const noexcept;

 private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace alife::sched
