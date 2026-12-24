// SPDX-License-Identifier: MIT
#pragma once

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <thread>
#include <vector>

#include "alife/sched/lots.hpp"

// Pool de threads d'un ordonnanceur (tranche T0.9) : exécute les boucles par lots. Privé à la
// brique ; les règles qu'il suit viennent de la fiche de référence « Threads standard et
// ThreadSanitizer » (« fiche T » dans pool.cpp).
//
// Deux sortes de threads : celui de l'appelant, qui lance les boucles et y travaille aussi, et les
// ouvriers, qui dorment entre deux boucles. Une seule boucle est partagée à la fois.
//
// Qui écrit quoi :
//   - boucle_, places_, presents_ et arret_ : toujours lus et écrits sous verrou_ ;
//   - boucle_en_cours_ : écrit par le seul thread de l'appelant, quand aucun lot ne tourne. Les
//     lots le lisent sans verrou : ceux d'un ouvrier commencent après l'ouverture de la boucle, qui
//     passe par verrou_, et finissent avant sa fermeture, qui y passe aussi ;
//   - reveils_ et threads_ : ces tableaux ne changent plus après la construction. Un ouvrier ne lit
//     jamais threads_, qui se remplit encore quand les premiers démarrent.
// La même règle protège tout ce que l'appelant écrit entre deux boucles et que les lots lisent :
// l'état de la simulation, celui du Contexte et celui de l'Ordonnanceur.

namespace alife::sched {

class Pool {
 public:
  /// Appelle, avec ce lot, l'action dont voici l'adresse.
  using Appel = void (*)(const void* action, const Lot& lot);

  /// Crée nb_threads - 1 ouvriers ; nb_threads vaut au moins 1 (vérifié par l'Ordonnanceur). Lève
  /// std::system_error si le système refuse un thread ; ceux déjà créés sont alors arrêtés.
  explicit Pool(std::size_t nb_threads);

  Pool(const Pool&) = delete;
  Pool& operator=(const Pool&) = delete;
  Pool(Pool&&) = delete;
  Pool& operator=(Pool&&) = delete;

  /// Arrête les ouvriers et les attend. Jamais pendant une boucle.
  ~Pool();

  /// Contrat de Contexte::pour_chaque_lot, la phase mise à part. Au retour, même par une exception,
  /// plus aucun ouvrier ne touche à l'action ni à rien de cette boucle.
  void executer(const Decoupage& lots, const void* action, Appel appeler);

 private:
  class Boucle;

  void ouvrir(Boucle& boucle, std::size_t renforts) noexcept;
  void fermer() noexcept;
  void servir(std::size_t rang);
  void demander_arret() noexcept;

  std::mutex verrou_;

  /// Une condition par ouvrier, où lui seul dort. Avec une condition commune à tous, un notify_one
  /// peut rester sans effet : défaut de la glibc depuis la version 2.27 (rapport 25847), où un
  /// dormeur lent prend le signal destiné à un autre. Il faut pour cela plusieurs dormeurs.
  std::vector<std::condition_variable> reveils_;

  std::condition_variable plus_personne_;  ///< presents_ est tombé à 0 ; seul l'appelant y dort
  Boucle* boucle_{};                       ///< la boucle à partager ; valable si places_ > 0
  std::size_t places_{};                   ///< ouvriers qui peuvent encore y entrer
  std::size_t presents_{};                 ///< ouvriers entrés et pas encore sortis
  bool arret_{};                           ///< les ouvriers doivent finir

  bool boucle_en_cours_{};  ///< vrai pendant toute boucle, même d'un seul lot

  /// En dernier : ils emploient tout ce qui précède, et sont donc attendus avant sa destruction.
  std::vector<std::jthread> threads_;
};

}  // namespace alife::sched
