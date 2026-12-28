// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique sched (tranche T0.9) : type exact d'une erreur, système
// dont les phases sont écrites dans le test, attente limitée d'un autre lot, affichage.
//
// Règle suivie par tous les tests : aucune assertion Catch2 ni RapidCheck dans une phase ou dans un
// lot. Le lot range un résultat à son numéro, et le test le vérifie après, dans son propre thread :
// une assertion qui échouerait dans un ouvrier arrêterait tout le programme.

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <typeinfo>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/scheduler.hpp"
#include "alife/sched/system.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests. Avant l'implémentation,
// une boucle par lots lève toujours une erreur ; une fois dépliée en Release, tout ce qui la suit
// est inatteignable. C'est un avertissement de génération de code : il se juge fonction par
// fonction, d'où une désactivation pour le reste du fichier.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace alife::sched::tests {

using core::Instant;
using core::StepNumber;
using core::Step;
using core::Usage;

/// Nombres de threads des critères de déterminisme.
inline constexpr std::array<std::size_t, 4> thread_counts{1, 2, 8, 16};

// --- Erreurs ------------------------------------------------------------------------------------

/// Type exact d'une erreur. std::invalid_argument et std::out_of_range dérivent de
/// std::logic_error : CHECK_THROWS_AS ne les distinguerait pas.
enum class Error : std::uint8_t { None, InvalidArgument, OutOfRange, Logic, Other };

inline Error exact_type(const std::exception& error) {
  if (typeid(error) == typeid(std::invalid_argument)) {
    return Error::InvalidArgument;
  }
  if (typeid(error) == typeid(std::out_of_range)) {
    return Error::OutOfRange;
  }
  if (typeid(error) == typeid(std::logic_error)) {
    return Error::Logic;
  }
  return Error::Other;
}

/// Ce que lève cet appel. `message`, s'il est donné, reçoit le texte de l'erreur.
template <class Call>
Error error_from(const Call& call, std::string* message = nullptr) {
  try {
    call();
  } catch (const std::exception& error) {
    if (message != nullptr) {
      *message = error.what();
    }
    return exact_type(error);
  }
  return Error::None;
}

/// Erreur levée par un lot, ou par une phase : un type que sched ne connaît pas.
class TestError final : public std::runtime_error {
 public:
  explicit TestError(const std::string& where) : std::runtime_error{where} {}
};

/// Message de l'ErreurDEssai que lève cet appel ; une phrase s'il ne lève rien ou autre chose.
template <class Call>
std::string test_error_message(const Call& call) {
  try {
    call();
  } catch (const TestError& error) {
    return error.what();
  } catch (const std::exception& error) {
    return std::string{"une autre erreur : "} + error.what();
  } catch (...) {
    return "une erreur d'un autre type";
  }
  return "aucune erreur";
}

// --- Systèmes -----------------------------------------------------------------------------------

/// Système dont les phases sont des fonctions données par le test ; une phase absente ne fait rien.
class TestSystem final : public System {
 public:
  using Phase = std::function<void(const Context&)>;

  struct Phases {
    Phase on_prepare{};
    Phase on_resolve{};
    Phase on_apply{};
  };

  explicit TestSystem(Phases phases) : phases_{std::move(phases)} {}

  void prepare(const Context& context) override { run(phases_.on_prepare, context); }
  void resolve(const Context& context) override { run(phases_.on_resolve, context); }
  void apply(const Context& context) override { run(phases_.on_apply, context); }

 private:
  static void run(const Phase& phase, const Context& context) {
    if (phase) {
      phase(context);
    }
  }

  Phases phases_;
};

/// Exécute ce travail une fois, dans la phase appliquer d'un système, avec ce nombre de threads.
inline void run_in_phase(std::size_t thread_count, const TestSystem::Phase& work) {
  TestSystem system{{.on_apply = work}};
  Scheduler scheduler{thread_count};
  scheduler.add({.name = "essai", .period = Step{1}}, system);
  scheduler.advance_to(Instant{1});
}

// --- Attentes entre lots ------------------------------------------------------------------------

/// Signal donné une fois, attendu par un seul thread, qui se réveille aussitôt. Pour une longue
/// chaîne de lots qui s'attendent l'un l'autre : Echeance::attendre fait de petites pauses, et sous
/// Windows la plus courte dure environ 16 ms.
class Signal {
 public:
  void raise() {
    {
      const std::lock_guard lock{mutex_};
      raised_ = true;
    }
    condition_.notify_one();
  }

  /// Rend faux si le signal n'est pas donné avant cet instant.
  bool wait_until(std::chrono::steady_clock::time_point end) {
    std::unique_lock lock{mutex_};
    return condition_.wait_until(lock, end, [this] { return raised_; });
  }

 private:
  std::mutex mutex_{};
  std::condition_variable condition_{};
  bool raised_{false};
};

/// Échéance commune à tous les lots d'une boucle. Un ordonnanceur correct ne l'atteint jamais, même
/// sur une machine très chargée : elle ne sert qu'à faire échouer vite un ordonnanceur fautif, au
/// lieu de le laisser bloqué.
class Deadline {
 public:
  /// Attend que la condition soit vraie. Rend faux, et le retient, si l'échéance passe avant.
  template <class Condition>
  bool wait_for(const Condition& condition) {
    for (int round = 0; !condition(); ++round) {
      if (std::chrono::steady_clock::now() >= end_) {
        expired_ = true;
        return false;
      }
      // Laisser la main ; et, si l'attente dure, laisser aussi le processeur : le lot attendu peut
      // être dans un thread que la machine n'a pas encore servi.
      if (round < 200) {
        std::this_thread::yield();
      } else {
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
      }
    }
    return true;
  }

  /// De même pour un signal.
  bool wait_for_signal(Signal& expected) {
    if (expected.wait_until(end_)) {
      return true;
    }
    expired_ = true;
    return false;
  }

  [[nodiscard]] bool expired() const { return expired_; }

 private:
  std::chrono::steady_clock::time_point end_{std::chrono::steady_clock::now() +
                                             std::chrono::seconds{10}};
  std::atomic<bool> expired_{false};
};

/// Boucle de n lots où chacun attend l'arrivée de tous les autres. Rend vrai s'ils se sont trouvés
/// tous ensemble. `erreur` : tous les lots lèvent ensuite une erreur, attrapée ici.
inline bool all_together(const Context& context, std::size_t n, bool error = false) {
  Deadline deadline;
  std::atomic<std::size_t> arrived{0};
  try {
    context.for_each_chunk(Partition{n, 1}, [&](const Chunk&) {
      ++arrived;
      deadline.wait_for([&] { return arrived == n; });
      if (error) {
        throw TestError{"rendez-vous"};
      }
    });
  } catch (const TestError&) {
    return error && !deadline.expired();
  }
  return !error && !deadline.expired();
}

}  // namespace alife::sched::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::sched::tests::Error> {
  static std::string convert(alife::sched::tests::Error error) {
    switch (error) {
      case alife::sched::tests::Error::None:
        return "aucune erreur";
      case alife::sched::tests::Error::InvalidArgument:
        return "std::invalid_argument";
      case alife::sched::tests::Error::OutOfRange:
        return "std::out_of_range";
      case alife::sched::tests::Error::Logic:
        return "std::logic_error";
      case alife::sched::tests::Error::Other:
        break;
    }
    return "une erreur d'un autre type";
  }
};

template <>
struct StringMaker<alife::sched::Chunk> {
  static std::string convert(const alife::sched::Chunk& chunk) {
    return "lot " + std::to_string(chunk.number) + " [" + std::to_string(chunk.start) + ", " +
           std::to_string(chunk.end) + ")";
  }
};

template <>
struct StringMaker<alife::core::Instant> {
  static std::string convert(const alife::core::Instant& instant) {
    return "Instant{" + std::to_string(instant.microseconds()) + "}";
  }
};

}  // namespace Catch
