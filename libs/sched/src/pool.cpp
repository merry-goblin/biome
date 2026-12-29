// SPDX-License-Identifier: MIT
#include "pool.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <exception>
#include <limits>
#include <mutex>
#include <utility>

#include "alife/sched/chunks.hpp"

namespace alife::sched {

namespace {

/// Une exception sortie d'un lot, avec le numéro de ce lot.
struct ChunkError {
  /// Plus grand que tout numéro de lot : un découpage a au plus 2^64 - 1 lots, numérotés de 0.
  static constexpr std::size_t no_chunk = (std::numeric_limits<std::size_t>::max)();

  std::size_t number{no_chunk};
  std::exception_ptr exception{};

  /// Garde, des deux, celle du plus petit numéro ; l'autre est détruite avant le retour.
  void keep_lowest(ChunkError other) {
    if (other.number < number) {
      std::swap(*this, other);
    }
  }
};

}  // namespace

// --- Une boucle ---------------------------------------------------------------------------------

/// Une boucle en cours. Elle vit sur la pile du thread qui la lance : celui-ci ne rend la main
/// qu'une fois tous les ouvriers sortis (close).
class Pool::Loop {
 public:
  Loop(const Partition& chunks, const void* action, Call call_action)
      : chunks_{chunks}, action_{action}, call_action_{call_action} {}

  /// Prend des lots et les exécute, tant qu'il en reste, malgré les erreurs : aucune ne sort d'ici.
  /// Appelée par chacun des threads qui se partagent la boucle ; rend l'erreur du plus petit numéro
  /// parmi les lots de cet appel. Au retour, tous les lots sont pris, pas forcément finis.
  ///
  /// Quel thread prend quel lot change d'une exécution à l'autre, mais ne se voit pas : un lot ne
  /// connaît que son numéro et ses bornes.
  ChunkError run_chunks() noexcept {
    ChunkError first;
    for (std::size_t number = next_++; number < chunks_.chunk_count(); number = next_++) {
      try {
        call_action_(action_, chunks_.chunk(number));
      } catch (...) {
        // Un thread prend des numéros croissants : sa première erreur est celle du plus petit.
        if (!first.exception) {
          first = {number, std::current_exception()};
        }
      }
    }
    return first;
  }

  /// Erreur du plus petit numéro parmi les lots des ouvriers sortis. Écrite par eux sous le verrou
  /// du pool, lue par l'appelant quand tous sont sortis.
  ChunkError& worker_error() { return worker_error_; }

 private:
  Partition chunks_;
  const void* action_;
  Call call_action_;
  std::atomic<std::size_t> next_{0};  ///< numéro du prochain lot à prendre
  ChunkError worker_error_{};
};

// --- Côté appelant ------------------------------------------------------------------------------

Pool::Pool(std::size_t thread_count) : wakeups_(thread_count - 1) {
  threads_.reserve(wakeups_.size());
  try {
    for (std::size_t index = 0; index < wakeups_.size(); ++index) {
      threads_.emplace_back([this, index] { run_worker(index); });
    }
  } catch (...) {
    // Le destructeur du pool ne sera pas appelé, mais celui de threads_ attendra les threads déjà
    // créés : sans cette demande, il les attendrait toujours.
    request_stop();
    throw;
  }
}

Pool::~Pool() {
  request_stop();
}

void Pool::execute(const Partition& chunks, const void* action, Call call_action) {
  Loop loop{chunks, action, call_action};
  ChunkError error;
  if (loop_running_) {
    // Appel depuis un lot : la boucle interne se fait ici, sans les autres threads. Les attendre
    // bloquerait tout s'ils attendaient eux aussi (fiche de référence « Lots déterministes et
    // tâches de Jolt », section 6). Plusieurs lots peuvent passer ici à la fois : rien du pool
    // n'est écrit.
    error = loop.run_chunks();
  } else {
    // Mêmes lots, par le même chemin, quel que soit le nombre de threads ; seuls changent les
    // renforts. Sans renfort (0 ou 1 lot, ou un seul thread), le verrou ne sert pas.
    const std::size_t count = chunks.chunk_count();
    const std::size_t helper_count = count > 1 ? (std::min)(wakeups_.size(), count - 1) : 0;
    loop_running_ = true;
    if (helper_count > 0) {
      open(loop, helper_count);
    }
    error = loop.run_chunks();
    if (helper_count > 0) {
      close();
      error.keep_lowest(std::move(loop.worker_error()));
    }
    loop_running_ = false;
  }
  if (error.exception) {
    std::rethrow_exception(std::move(error.exception));
  }
}

/// Propose la boucle aux ouvriers, avec `helper_count` places, et en réveille autant.
///
/// Aucun réveil ne se perd. Un ouvrier appelé dort sur sa condition, et la notification le
/// réveille, ou ne dort pas encore, et lira open_places_ sous le verrou avant de dormir. Un ouvrier
/// non appelé, encore éveillé après la boucle d'avant, peut prendre une place ; l'appelé qui n'en
/// trouve plus se rendort. Toutes les places finissent donc par être prises, sauf si l'appelant
/// ferme avant.
///
/// Avec au moins autant de threads que de lots, tous les lots peuvent tourner en même temps, parce
/// qu'un ouvrier ne quitte une boucle que lorsque tous ses lots sont pris. Tant qu'il reste un lot
/// à prendre, aucun ouvrier entré n'est ressorti : les places vont à des ouvriers différents.
///
/// Ensuite, un ouvrier qui sort peut reprendre aussitôt une place restante, et entrer ainsi
/// plusieurs fois dans la même boucle. C'est courant quand les lots sont courts, et sans danger :
/// s'il reste une place, l'appelant n'a pas encore fermé, et la boucle est valable ; il n'y a plus
/// de lot à prendre, donc pas d'erreur à rendre ; et chaque entrée consomme une place.
///
/// noexcept, comme close : une erreur du verrou laisserait des ouvriers sur une boucle détruite ;
/// mieux vaut alors arrêter le programme.
void Pool::open(Loop& loop, std::size_t helper_count) noexcept {
  {
    const std::lock_guard guard{mutex_};
    loop_ = &loop;
    open_places_ = helper_count;
  }
  for (std::size_t index = 0; index < helper_count; ++index) {
    wakeups_[index].notify_one();
  }
}

/// Attend la sortie de tous les ouvriers entrés dans la boucle, et n'en laisse plus entrer : celui
/// qui se réveille en retard ne trouve aucune place, et ne touche donc jamais à une boucle finie.
void Pool::close() noexcept {
  std::unique_lock guard{mutex_};
  open_places_ = 0;
  all_exited_.wait(guard, [this] { return active_workers_ == 0; });
  loop_ = nullptr;
}

/// Demande aux ouvriers de finir ; c'est la destruction de threads_ qui les attend. Un jthread ne
/// réveille pas de lui-même un thread qui dort sur une condition ordinaire (fiche T, section 8).
void Pool::request_stop() noexcept {
  {
    const std::lock_guard guard{mutex_};
    stopping_ = true;
  }
  for (std::condition_variable& wakeup : wakeups_) {
    wakeup.notify_one();
  }
}

// --- Côté ouvrier -------------------------------------------------------------------------------

/// Vie d'un ouvrier : dormir, entrer dans la boucle proposée, y faire des lots, en sortir.
void Pool::run_worker(std::size_t index) {
  std::unique_lock guard{mutex_};
  while (true) {
    wakeups_[index].wait(guard, [this] { return stopping_ || open_places_ > 0; });
    if (stopping_) {
      return;
    }
    --open_places_;
    ++active_workers_;  // à partir d'ici, l'appelant attend cet ouvrier : la boucle reste valable
    Loop& loop = *loop_;
    guard.unlock();

    // Les exceptions sont rangées, et leurs catch quittés, avant de reprendre le verrou : sinon
    // ThreadSanitizer signale une fausse course sur leur compteur de références (fiche T,
    // section 4).
    ChunkError error = loop.run_chunks();

    guard.lock();
    loop.worker_error().keep_lowest(std::move(error));
    --active_workers_;  // dernier contact avec cette boucle, sauf s'il y entre de nouveau (open)
    if (active_workers_ == 0) {
      all_exited_.notify_one();
    }
  }
}

}  // namespace alife::sched
