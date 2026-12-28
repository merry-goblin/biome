// SPDX-License-Identifier: MIT
#include "alife/sched/scheduler.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/sched/system.hpp"
#include "pool.hpp"

// Contrat : alife/sched/ordonnanceur.hpp, et fiche T0.9, section 1.
//
// Dans ce fichier, les instants sont des entiers non signés de 64 bits : le début du prochain pas
// d'un système peut dépasser 2^63 - 1, dernier instant possible, mais jamais 2^64.

namespace alife::sched {

namespace {

/// Après tous les instants : début du prochain pas quand aucun système n'est inscrit.
constexpr std::uint64_t never = (std::numeric_limits<std::uint64_t>::max)();

std::uint64_t to_microseconds(core::Instant instant) {
  return static_cast<std::uint64_t>(instant.microseconds());
}

[[noreturn]] void reject_argument(const std::string& reason) {
  throw std::invalid_argument("alife::sched, ordonnanceur : " + reason);
}

[[noreturn]] void reject_timing(const std::string& reason) {
  throw std::logic_error("alife::sched, ordonnanceur : " + reason);
}

}  // namespace

// --- Un système inscrit -------------------------------------------------------------------------

/// Un système, son inscription, et le prochain pas de son horloge.
class Registered {
 public:
  Registered(Registration new_registration, System& new_system)
      : registration_{std::move(new_registration)}, system_{&new_system} {}

  [[nodiscard]] const Registration& registration() const { return registration_; }
  [[nodiscard]] const System* system() const { return system_; }

  /// Instant où commence son prochain pas.
  [[nodiscard]] std::uint64_t start() const { return start_; }

  /// Exécute les trois phases de ce pas, puis passe au suivant.
  void run_step(Pool& pool) {
    const core::Step period = registration_.period;
    Context context{pool, core::Instant{static_cast<std::int64_t>(start_)},
                      core::StepNumber{number_}, period,
                      registration_.fine_period.value_or(period)};
    system_->prepare(context);
    context.loops_allowed_ = false;
    system_->resolve(context);
    context.loops_allowed_ = true;
    system_->apply(context);
    ++number_;
    start_ += static_cast<std::uint64_t>(period.microseconds());
  }

 private:
  Registration registration_;
  System* system_;
  std::uint64_t number_{};
  std::uint64_t start_{};
};

namespace {

/// Refuse une inscription fautive, sans rien changer.
void check(const Registration& new_registration, const System& system,
              const std::vector<Registered>& registered_systems) {
  if (new_registration.name.empty()) {
    reject_argument("un système doit avoir un nom");
  }
  const std::string label = "système « " + new_registration.name + " » : ";
  if (new_registration.fine_period &&
      new_registration.period.microseconds() % new_registration.fine_period->microseconds() != 0) {
    reject_argument(label + "la période fine (" +
                     std::to_string(new_registration.fine_period->microseconds()) +
                     " µs) ne divise pas la période (" +
                     std::to_string(new_registration.period.microseconds()) + " µs)");
  }
  for (const core::Usage usage : new_registration.usages) {
    if (std::count(new_registration.usages.begin(), new_registration.usages.end(), usage) > 1) {
      reject_argument(label + "usage aléatoire " + std::to_string(static_cast<int>(usage)) +
                       " déclaré deux fois");
    }
  }
  for (const Registered& registered_system : registered_systems) {
    const Registration& other = registered_system.registration();
    if (new_registration.name == other.name) {
      reject_argument(label + "nom déjà pris");
    }
    if (&system == registered_system.system()) {
      reject_argument(label + "objet déjà inscrit sous le nom « " + other.name + " »");
    }
    for (const core::Usage usage : new_registration.usages) {
      if (std::count(other.usages.begin(), other.usages.end(), usage) > 0) {
        reject_argument(label + "usage aléatoire " + std::to_string(static_cast<int>(usage)) +
                         " déjà déclaré par « " + other.name + " »");
      }
    }
  }
}

}  // namespace

// --- Ordonnanceur -------------------------------------------------------------------------------

/// État de l'ordonnanceur. Écrit par le seul thread qui l'emploie, quand aucun lot ne tourne : les
/// lots peuvent donc lire `maintenant` et `etat` sans verrou (raisonnement : pool.hpp).
class Scheduler::Impl {
 public:
  enum class State : std::uint8_t { Idle, Advancing, StoppedByError };

  explicit Impl(std::size_t thread_count) : pool{thread_count} {}

  /// Refuse les appels faits depuis un système, ou après une erreur.
  void require_idle() const {
    if (state == State::Advancing) {
      reject_timing("ajouter et avancer_jusqua sont refusés depuis un système");
    }
    if (state == State::StoppedByError) {
      reject_timing("arrêté par l'erreur d'un système, à l'instant " +
                     std::to_string(now.microseconds()) + " µs");
    }
  }

  /// Instant où commence le prochain pas, tous systèmes confondus.
  [[nodiscard]] std::uint64_t next_start() const {
    std::uint64_t first = never;
    for (const Registered& registered_system : registered_systems) {
      first = (std::min)(first, registered_system.start());
    }
    return first;
  }

  Pool pool;
  std::vector<Registered> registered_systems{};  ///< par priorité, puis dans l'ordre des inscriptions
  core::Instant now{};
  State state{State::Idle};
};

Scheduler::Scheduler(std::size_t thread_count) {
  if (thread_count < 1 || thread_count > max_thread_count) {
    reject_argument(std::to_string(thread_count) + " threads demandés ; il en faut de 1 à " +
                     std::to_string(max_thread_count));
  }
  impl_ = std::make_unique<Impl>(thread_count);
}

Scheduler::~Scheduler() = default;

void Scheduler::add(const Registration& registration, System& system) {
  impl_->require_idle();
  if (impl_->now > core::Instant{}) {
    reject_timing("les systèmes s'inscrivent avant que le temps n'avance");
  }
  std::vector<Registered>& registered_systems = impl_->registered_systems;
  check(registration, system, registered_systems);
  // Après tous ceux de même priorité : à égalité, l'ordre des inscriptions est gardé.
  const auto position = std::upper_bound(registered_systems.begin(), registered_systems.end(), registration.priority,
                                      [](int priority, const Registered& registered_system) {
                                        return priority < registered_system.registration().priority;
                                      });
  registered_systems.insert(position, Registered{registration, system});
}

void Scheduler::advance_to(core::Instant end) {
  Impl& impl = *impl_;
  impl.require_idle();
  if (end < impl.now) {
    reject_argument("le temps ne recule pas : instant " + std::to_string(end.microseconds()) +
                     " µs demandé, instant " + std::to_string(impl.now.microseconds()) +
                     " µs déjà atteint");
  }
  impl.state = Impl::State::Advancing;
  try {
    for (std::uint64_t instant = impl.next_start(); instant < to_microseconds(end);
         instant = impl.next_start()) {
      impl.now = core::Instant{static_cast<std::int64_t>(instant)};
      for (Registered& registered_system : impl.registered_systems) {
        if (registered_system.start() == instant) {
          registered_system.run_step(impl.pool);
        }
      }
    }
  } catch (...) {
    impl.state = Impl::State::StoppedByError;
    throw;
  }
  impl.now = end;
  impl.state = Impl::State::Idle;
}

core::Instant Scheduler::now() const noexcept {
  return impl_->now;
}

}  // namespace alife::sched
