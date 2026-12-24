// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <vector>

#include "alife/core/aleatoire.hpp"
#include "alife/core/temps.hpp"
#include "alife/sched/lots.hpp"

// Ce qu'écrit l'auteur d'un système : ses trois phases, et les boucles par lots qu'il y lance
// (tranche T0.9, ADR-0048). Contrat complet : fiche de tranche « conception/07 Tranches/T0.9 -
// Horloges, phases, parallélisme.md », section 1.
//
//   class Mouvement final : public Systeme {
//    public:
//     Mouvement(std::vector<Particule>& particules, Aleatoire aleatoire);
//     void appliquer(const Contexte& contexte) override {
//       const Decoupage lots{particules_.size(), 1024};
//       contexte.pour_chaque_lot(lots, [&](const Lot& lot) {
//         for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
//           Particule& p = particules_[rang];
//           FluxAleatoire flux = aleatoire_.flux(p.id, Usage::Mouvement, contexte.numero());
//           ...
//         }
//       });
//     }
//     ...
//   };
//
// Règles d'emploi, que sched ne peut pas vérifier. Les enfreindre donne un résultat qui dépend du
// nombre de threads, ou un programme faux :
//   1. un lot n'écrit que dans ses propres éléments, ou dans une case à son numéro (Lot::numero) ;
//      il ne lit rien de ce qu'un autre lot de la même boucle écrit. Ni compteur atomique, ni
//      verrou, ni variable propre au thread ne remplacent cette règle ;
//   2. les éléments ont un ordre fixe : celui des identifiants, sauf raison écrite ; jamais celui
//      d'un conteneur non ordonné ;
//   3. un résultat ne dépend jamais du thread, de l'heure ni de l'ordre d'exécution des lots ;
//   4. un lot n'attend jamais un autre lot : avec un seul thread, il attendrait toujours ;
//   5. les identifiants des nouveau-nés s'attribuent dans resoudre, en parcourant les cases des
//      lots dans l'ordre de leurs numéros : ils ne dépendent alors ni des threads, ni de la taille
//      de lot ;
//   6. les tirages emploient numero(), ou sous_pas() en sous-cyclage, jamais les deux pour un même
//      usage ;
//   7. personne ne change le réglage du calcul flottant (arrondi, nombres minuscules) : les threads
//      n'auraient plus tous le même ;
//   8. une pile de thread n'est que de 1 Mo sous Windows : pas de récursion profonde dans un lot.

namespace alife::sched {

class Pool;  // privé : src/pool.hpp

/// Ce qui s'additionne sans changer de type : entiers d'au moins 32 bits, float, double,
/// core::Energie, core::Vec3… Ni bool, ni char, ni short : leur somme est un int. Le type a une
/// valeur par défaut et se copie, comme tout ce qui se range dans un tableau ; cette valeur
/// n'entre jamais dans une somme.
template <class T>
concept Sommable = std::semiregular<T> && requires(const T& a, const T& b) {
  { a + b } -> std::same_as<T>;
};

/// Action d'une boucle : appelée avec un lot, par plusieurs threads à la fois (d'où le const : une
/// lambda mutable ne compile pas). Une lambda, un autre objet appelable, ou l'adresse d'une
/// fonction ordinaire : &fonction. Le nom seul, sans &, n'est pas promis : le const s'appliquerait
/// à un type fonction, où il n'a pas de sens, et MSVC a pour cela un avertissement (C4180), donc
/// une erreur dans ce projet.
template <class Action>
concept ActionDeLot = std::invocable<const Action&, const Lot&>;

/// Calcul d'un partiel : comme ActionDeLot, et rend exactement un T. Une conversion silencieuse
/// (départ 0 entier, partiels en double) ne compile pas.
template <class Calcul, class T>
concept PartielDeLot =
    ActionDeLot<Calcul> && std::same_as<std::invoke_result_t<const Calcul&, const Lot&>, T>;

/// Le pas en cours d'un système, et ses boucles parallèles. Créé par l'Ordonnanceur ; ne sert que
/// pendant la phase qui le reçoit. Ses accesseurs peuvent être appelés depuis les lots.
class Contexte {
 public:
  Contexte(const Contexte&) = delete;
  Contexte& operator=(const Contexte&) = delete;
  Contexte(Contexte&&) = delete;
  Contexte& operator=(Contexte&&) = delete;
  ~Contexte() = default;

  /// Instant où commence le pas : numero() * periode().
  [[nodiscard]] core::Instant maintenant() const noexcept;

  /// Numéro du pas de l'horloge du système : 0 au premier appel, puis 1, 2… sans trou ni retour.
  [[nodiscard]] core::NumeroPas numero() const noexcept;

  /// Période de l'horloge du système, donc durée du pas.
  [[nodiscard]] core::Pas periode() const noexcept;

  // --- Sous-cyclage (Inscription::periode_fine) ---
  // Un système sous-cyclé avance chaque entité de nombre_sous_pas() petits pas d'un coup. Sans
  // sous-cyclage, il y a un seul petit pas, égal au pas : la même boucle sert dans les deux cas.
  //   for (std::uint64_t rang = 0; rang < contexte.nombre_sous_pas(); ++rang) {
  //     cerveau.avancer(contexte.sous_pas(rang), contexte.periode_fine());
  //   }

  /// Durée d'un petit pas : la période fine déclarée, ou periode() sans sous-cyclage.
  [[nodiscard]] core::Pas periode_fine() const noexcept;

  /// Nombre N de petits pas dans un pas : periode() / periode_fine(), au moins 1.
  [[nodiscard]] std::uint64_t nombre_sous_pas() const noexcept;

  /// Numéro du petit pas de ce rang, sur l'horloge fine : numero() * N + rang. C'est lui qui indexe
  /// les tirages de la boucle fine. Lève std::out_of_range si rang >= nombre_sous_pas().
  [[nodiscard]] core::NumeroPas sous_pas(std::uint64_t rang) const;

  // --- Boucles par lots ---
  // Appelables dans preparer et dans appliquer, depuis le thread de la phase ou depuis un lot ;
  // nulle part ailleurs. Dans resoudre : std::logic_error, même sans aucun élément.

  /// Appelle action(lot) une fois pour chaque lot du découpage, puis rend la main quand tous sont
  /// finis. Les lots tournent dans un ordre quelconque, sur les threads de l'ordonnanceur (celui de
  /// l'appelant compris) ; s'il y a au moins autant de threads que de lots, tous peuvent tourner en
  /// même temps. Avec un seul thread, les mêmes lots sont faits l'un après l'autre.
  ///
  /// Si des lots lèvent une exception, tous les autres sont exécutés quand même, puis celle du lot
  /// de plus petit numéro sort d'ici, avec son type et son message : l'erreur et l'état écrit sont
  /// les mêmes quel que soit le nombre de threads.
  ///
  /// Depuis un lot, la boucle interne s'exécute sur place, dans le thread de ce lot : mêmes lots,
  /// même contrat, aucun parallélisme en plus et aucun risque d'interblocage.
  template <ActionDeLot Action>
  void pour_chaque_lot(const Decoupage& decoupage, const Action& action) const;

  /// Somme par lots : chaque lot rend son partiel, et le résultat est
  ///   ((depart + partiel du lot 0) + partiel du lot 1) + …
  /// additionné dans l'ordre des numéros par le thread appelant, après la fin de tous les lots.
  /// Sans aucun lot, rend `depart`. Pour le reste, contrat de pour_chaque_lot. Une somme globale
  /// d'énergie ou de matière se fait en double (ADR-0015). Réserve un tableau d'un T par lot.
  template <Sommable T, PartielDeLot<T> Calcul>
  [[nodiscard]] T sommer(const Decoupage& decoupage, T depart, const Calcul& calcul) const;

 private:
  friend class Inscrit;  // privé : src/ordonnanceur.cpp ; crée le contexte et suit les phases

  /// Appelle, avec ce lot, l'action dont voici l'adresse.
  using Appel = void (*)(const void* action, const Lot& lot);

  Contexte(Pool& pool, core::Instant maintenant_du_pas, core::NumeroPas numero_du_pas,
           core::Pas periode_du_pas, core::Pas periode_des_sous_pas) noexcept;

  void exiger_boucles_permises() const;
  void executer(const Decoupage& decoupage, const void* action, Appel appeler) const;

  Pool* pool_;
  core::Instant maintenant_;
  core::NumeroPas numero_;
  core::Pas periode_;
  core::Pas periode_fine_;
  std::uint64_t nombre_sous_pas_;
  bool boucles_permises_{true};  // faux pendant resoudre
};

/// Un morceau de la simulation, exécuté à chaque pas de son horloge : mouvement, croissance,
/// cerveau… Il tient lui-même les références vers l'état qu'il lit et qu'il écrit : sched ne
/// connaît aucun état. Ne redéfinir que les phases utiles ; les autres ne font rien.
///
/// Les trois phases se suivent, puis le système suivant commence. Elles sont appelées dans le
/// thread d'Ordonnanceur::avancer_jusqua ; seules leurs boucles par lots emploient les autres.
///
/// Règle de lecture :
///   - entre systèmes, et d'une phase à la suivante : on lit ce qui vient d'être écrit, au même
///     instant, par ceux qui sont passés avant ;
///   - dans une boucle : tous les lots lisent le même état, celui d'avant la boucle. Un état que
///     d'autres entités lisent s'écrit donc dans une copie (double tampon), ou plus tard, dans
///     resoudre ou appliquer. L'état privé d'une entité (son cerveau) s'écrit sur place.
class Systeme {
 public:
  /// Ni copiable ni déplaçable : l'ordonnanceur garde son adresse.
  Systeme(const Systeme&) = delete;
  Systeme& operator=(const Systeme&) = delete;
  Systeme(Systeme&&) = delete;
  Systeme& operator=(Systeme&&) = delete;
  virtual ~Systeme() = default;

  /// Boucles permises. Lire l'état et écrire des intentions, dans des cases propres à chaque lot
  /// ou à chaque élément.
  virtual void preparer(const Contexte& contexte);

  /// Un seul thread, aucune boucle par lots. Trancher les conflits dans un ordre stable, réunir les
  /// cases des lots dans l'ordre des lots, attribuer les identifiants des nouveau-nés.
  virtual void resoudre(const Contexte& contexte);

  /// Boucles permises. Écrire le nouvel état, chaque lot dans ses propres éléments.
  virtual void appliquer(const Contexte& contexte);

 protected:
  Systeme() = default;
};

// --- Corps ---------------------------------------------------------------------------------------
// Seulement les deux boucles, qui sont des modèles. Elles ne passent au pool, privé, que l'adresse
// de l'action et la fonction qui sait l'appeler : aucune réservation de mémoire par boucle.

template <ActionDeLot Action>
void Contexte::pour_chaque_lot(const Decoupage& decoupage, const Action& action) const {
  // Une lambda de plus, car l'action peut être une simple fonction, dont l'adresse ne se convertit
  // pas en const void*.
  const auto appel = [&action](const Lot& lot) { static_cast<void>(std::invoke(action, lot)); };
  using TypeAppel = decltype(appel);  // const compris
  executer(decoupage, &appel,
           [](const void* adresse, const Lot& lot) { (*static_cast<TypeAppel*>(adresse))(lot); });
}

template <Sommable T, PartielDeLot<T> Calcul>
T Contexte::sommer(const Decoupage& decoupage, T depart, const Calcul& calcul) const {
  exiger_boucles_permises();  // avant de réserver le tableau
  std::vector<T> partiels(decoupage.nombre_lots());
  pour_chaque_lot(decoupage,
                  [&](const Lot& lot) { partiels[lot.numero] = std::invoke(calcul, lot); });
  for (const T& partiel : partiels) {
    depart = depart + partiel;
  }
  return depart;
}

}  // namespace alife::sched
