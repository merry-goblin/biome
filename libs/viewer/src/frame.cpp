// SPDX-License-Identifier: MIT
#include "alife/viewer/frame.hpp"

#include <chrono>
#include <span>
#include <stdexcept>

#include "alife/command/simulation.hpp"
#include "alife/viewer/time_control.hpp"

// Squelette (T1.2) : rien n'est implémenté.

namespace alife::viewer {

std::chrono::microseconds advance_frame(TimeControl& /*control*/,
                                        command::Simulation& /*simulation*/,
                                        std::chrono::microseconds /*elapsed*/,
                                        const RealClock& /*clock*/) {
  throw std::logic_error("advance_frame : non implémenté");
}

FrameSummary summarize(std::span<const FrameTimes> /*times*/) {
  throw std::logic_error("summarize : non implémenté");
}

}  // namespace alife::viewer
