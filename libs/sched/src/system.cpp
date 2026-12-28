// SPDX-License-Identifier: MIT
#include "alife/sched/system.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

#include "alife/core/random.hpp"
#include "alife/core/time.hpp"
#include "alife/sched/chunks.hpp"
#include "pool.hpp"

// Contrat : alife/sched/systeme.hpp, et fiche T0.9, section 1.

namespace alife::sched {

Context::Context(Pool& pool, core::Instant step_instant, core::StepNumber step_number,
                   core::Step step_period, core::Step substep_period) noexcept
    : pool_{&pool},
      now_{step_instant},
      number_{step_number},
      period_{step_period},
      fine_period_{substep_period},
      substep_count_{static_cast<std::uint64_t>(step_period.microseconds() /
                                                  substep_period.microseconds())} {}

core::Instant Context::now() const noexcept {
  return now_;
}

core::StepNumber Context::number() const noexcept {
  return number_;
}

core::Step Context::period() const noexcept {
  return period_;
}

core::Step Context::fine_period() const noexcept {
  return fine_period_;
}

std::uint64_t Context::substep_count() const noexcept {
  return substep_count_;
}

core::StepNumber Context::substep(std::uint64_t index) const {
  if (index >= substep_count_) {
    throw std::out_of_range("alife::sched, contexte : petit pas de rang " + std::to_string(index) +
                            " demandé, sur " + std::to_string(substep_count_) +
                            " numérotés à partir de 0");
  }
  // Aucun débordement : le pas commence avant 2^63 microsecondes et en dure moins de 2^63. Il finit
  // donc avant 2^64, et le numéro de son dernier petit pas est plus petit encore.
  return core::StepNumber{number_.value * substep_count_ + index};
}

void Context::require_loops_allowed() const {
  if (!loops_allowed_) {
    throw std::logic_error(
        "alife::sched, contexte : aucune boucle par lots dans la phase resoudre, qui est "
        "séquentielle ; la lancer dans preparer ou dans appliquer");
  }
}

void Context::execute(const Partition& partition, const void* action, Call call_action) const {
  require_loops_allowed();
  pool_->execute(partition, action, call_action);
}

void System::prepare(const Context& /*contexte*/) {}

void System::resolve(const Context& /*contexte*/) {}

void System::apply(const Context& /*contexte*/) {}

}  // namespace alife::sched
