// SPDX-License-Identifier: MIT
#include "alife/viewer/time_control.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>

#include "alife/core/time.hpp"

// Formules : contrat de time_control.hpp, et fiche T1.2, section 1, partie B (table T).
//
// `target_` a deux rôles, selon `paused_` : en marche, le but de l'image en cours ; en pause, celui
// des pas demandés, ou un instant déjà atteint s'il n'y en a pas.

namespace alife::viewer {

namespace {

constexpr std::int64_t last_instant = (std::numeric_limits<std::int64_t>::max)();

/// Vitesses et reste sont en millièmes.
constexpr std::int64_t thousandths = 1'000;

}  // namespace

TimeControl::TimeControl(core::Step step) noexcept : step_{step} {}

bool TimeControl::paused() const noexcept {
  return paused_;
}

std::optional<std::int64_t> TimeControl::speed() const noexcept {
  if (speed_index_ == speeds.size()) {
    return std::nullopt;
  }
  return speeds[speed_index_];
}

void TimeControl::toggle_pause() noexcept {
  paused_ = !paused_;
  remainder_ = 0;
  // En pause, aucun pas n'est encore demandé ; le but de l'image interrompue ne compte plus.
  target_ = {};
}

void TimeControl::faster() noexcept {
  if (speed_index_ < speeds.size()) {
    ++speed_index_;
    remainder_ = 0;
  }
}

void TimeControl::slower() noexcept {
  if (speed_index_ > 0) {
    --speed_index_;
    remainder_ = 0;
  }
}

void TimeControl::request_steps(core::Instant now, std::int64_t count) {
  if (count < 1) {
    throw std::invalid_argument("TimeControl::request_steps : il faut au moins un pas");
  }
  const core::Instant start = paused_ ? std::max(target_, now) : now;
  if (count > (last_instant - start.microseconds()) / step_.microseconds()) {
    throw std::overflow_error("TimeControl::request_steps : but après le dernier instant possible");
  }
  target_ = core::Instant{start.microseconds() + count * step_.microseconds()};
  paused_ = true;
  remainder_ = 0;
}

void TimeControl::begin_frame(core::Instant now, std::chrono::microseconds elapsed) {
  if (paused_ || speed_index_ == speeds.size()) {
    return;  // le but est déjà fixé par les pas demandés, ou il n'y en a pas
  }
  const std::int64_t real =
      std::clamp(elapsed, std::chrono::microseconds::zero(), max_elapsed).count();
  // Au plus 100 000 * 500 000 + 999 : loin de déborder.
  const std::int64_t due = real * speeds[speed_index_] + remainder_;
  const std::int64_t advance = due / thousandths;
  if (advance > last_instant - now.microseconds()) {
    throw std::overflow_error("TimeControl::begin_frame : but après le dernier instant possible");
  }
  target_ = core::Instant{now.microseconds() + advance};
  remainder_ = due % thousandths;
}

std::optional<core::Instant> TimeControl::next_stop(core::Instant now,
                                                    std::chrono::microseconds spent) const {
  if (spent >= budget) {
    return std::nullopt;
  }
  if (!paused_ && speed_index_ == speeds.size()) {
    return now + step_;
  }
  if (now >= target_) {
    return std::nullopt;
  }
  // Comparer ce qui reste au pas, et non now + pas au but : près du dernier instant possible,
  // now + pas n'existe pas.
  if (target_.microseconds() - now.microseconds() <= step_.microseconds()) {
    return target_;
  }
  return now + step_;
}

}  // namespace alife::viewer
