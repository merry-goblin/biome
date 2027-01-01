// SPDX-License-Identifier: MIT
#include "alife/viewer/time_control.hpp"

#include <chrono>
#include <cstdint>
#include <optional>
#include <stdexcept>

#include "alife/core/time.hpp"

// Squelette (T1.2) : rien n'est implémenté.

namespace alife::viewer {

TimeControl::TimeControl(core::Step step) noexcept : step_{step} {}

bool TimeControl::paused() const noexcept {
  return paused_;
}

std::optional<std::int64_t> TimeControl::speed() const noexcept {
  return std::nullopt;
}

void TimeControl::toggle_pause() noexcept {
  target_ = {};
}

void TimeControl::faster() noexcept {
  speed_index_ = 0;
}

void TimeControl::slower() noexcept {
  remainder_ = 0;
}

void TimeControl::request_steps(core::Instant /*now*/, std::int64_t /*count*/) {
  throw std::logic_error("TimeControl::request_steps : non implémenté");
}

void TimeControl::begin_frame(core::Instant /*now*/, std::chrono::microseconds /*elapsed*/) {
  throw std::logic_error("TimeControl::begin_frame : non implémenté");
}

std::optional<core::Instant> TimeControl::next_stop(core::Instant /*now*/,
                                                    std::chrono::microseconds /*spent*/) const {
  throw std::logic_error("TimeControl::next_stop : non implémenté");
}

}  // namespace alife::viewer
