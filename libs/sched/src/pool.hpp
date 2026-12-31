// SPDX-License-Identifier: MIT
#pragma once

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <thread>
#include <vector>

#include "alife/sched/chunks.hpp"

// Pool de threads d'un ordonnanceur (tranche T0.9) : exécute les boucles par lots. Privé à la
// brique ; les règles qu'il suit viennent de la fiche de référence « Threads standard et
// ThreadSanitizer » (« fiche T » dans pool.cpp).
//
// Deux sortes de threads : celui de l'appelant, qui lance les boucles et y travaille aussi, et les
// ouvriers, qui dorment entre deux boucles. Une seule boucle est partagée à la fois.
//
// Qui écrit quoi :
//   - loop_, open_places_, active_workers_ et stopping_ : toujours lus et écrits sous mutex_ ;
//   - loop_running_ : écrit par le seul thread de l'appelant, quand aucun lot ne tourne. Les
//     lots le lisent sans verrou : ceux d'un ouvrier commencent après l'ouverture de la boucle, qui
//     passe par mutex_, et finissent avant sa fermeture, qui y passe aussi ;
//   - wakeups_ et threads_ : ces tableaux ne changent plus après la construction. Un ouvrier ne lit
//     jamais threads_, qui se remplit encore quand les premiers démarrent.
// La même règle protège tout ce que l'appelant écrit entre deux boucles et que les lots lisent :
// l'état de la simulation, celui du Context et celui du Scheduler.

namespace alife::sched {

class Pool {
 public:
  /// Appelle, avec ce lot, l'action dont voici l'adresse.
  using Call = void (*)(const void* action, const Chunk& chunk);

  /// Crée thread_count - 1 ouvriers ; thread_count vaut au moins 1 (vérifié par le Scheduler). Lève
  /// std::system_error si le système refuse un thread ; ceux déjà créés sont alors arrêtés.
  explicit Pool(std::size_t thread_count);

  Pool(const Pool&) = delete;
  Pool& operator=(const Pool&) = delete;
  Pool(Pool&&) = delete;
  Pool& operator=(Pool&&) = delete;

  /// Arrête les ouvriers et les attend. Jamais pendant une boucle.
  ~Pool();

  /// Contrat de Context::for_each_chunk, la phase mise à part. Au retour, même par une exception,
  /// plus aucun ouvrier ne touche à l'action ni à rien de cette boucle.
  void execute(const Partition& chunks, const void* action, Call call_action);

 private:
  class Loop;

  void open(Loop& loop, std::size_t helper_count) noexcept;
  void close() noexcept;
  void run_worker(std::size_t index);
  void request_stop() noexcept;

  std::mutex mutex_;

  /// Une condition par ouvrier, où lui seul dort. Avec une condition commune à tous, un notify_one
  /// peut rester sans effet : défaut de la glibc (rapport 25847 ; il daterait de la version 2.27,
  /// d'après le suivi de Red Hat), pas encore corrigé dans Ubuntu 24.04 (2.39-0ubuntu8.14, décembre
  /// 2026). Un dormeur lent croit avoir pris un signal destiné à d'autres, le « rend », et fausse
  /// ainsi les comptes. Il faut pour cela que d'autres dorment sur la même condition.
  std::vector<std::condition_variable> wakeups_;

  std::condition_variable all_exited_;  ///< active_workers_ est tombé à 0 ; seul l'appelant y dort
  Loop* loop_{};                        ///< la boucle à partager ; valable si open_places_ > 0
  std::size_t open_places_{};           ///< entrées encore permises
  std::size_t active_workers_{};        ///< ouvriers entrés et pas encore sortis
  bool stopping_{};                     ///< les ouvriers doivent finir

  bool loop_running_{};  ///< vrai pendant toute boucle, même d'un seul lot

  /// En dernier : ils emploient tout ce qui précède, et sont donc attendus avant sa destruction.
  std::vector<std::jthread> threads_;
};

}  // namespace alife::sched
