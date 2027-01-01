// SPDX-License-Identifier: MIT
#include "alife/viewer/frame.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <ratio>
#include <span>
#include <vector>

#include "alife/command/simulation.hpp"
#include "alife/viewer/time_control.hpp"

namespace alife::viewer {

namespace {

double to_ms(std::chrono::microseconds duration) noexcept {
  return std::chrono::duration<double, std::milli>{duration}.count();
}

}  // namespace

std::chrono::microseconds advance_frame(TimeControl& control, command::Simulation& simulation,
                                        std::chrono::microseconds elapsed, const RealClock& clock) {
  const std::chrono::microseconds start = clock();
  control.begin_frame(simulation.world().now(), elapsed);
  std::chrono::microseconds spent = clock() - start;
  while (const auto stop = control.next_stop(simulation.world().now(), spent)) {
    simulation.advance_to(*stop);
    spent = clock() - start;
  }
  return spent;
}

FrameSummary summarize(std::span<const FrameTimes> times) {
  if (times.empty()) {
    return {};
  }
  FrameTimes sum;
  std::vector<std::chrono::microseconds> totals;
  totals.reserve(times.size());
  for (const FrameTimes& frame : times) {
    sum.total += frame.total;
    sum.simulation += frame.simulation;
    sum.preparation += frame.preparation;
    sum.world_microseconds += frame.world_microseconds;
    totals.push_back(frame.total);
  }
  std::sort(totals.begin(), totals.end());

  // Rangs comptés depuis 1 : plafond(n / 2) et plafond(99 n / 100), en entiers.
  const std::size_t count = times.size();
  const std::size_t median_rank = (count + 1) / 2;
  const std::size_t slowest_rank = (99 * count + 99) / 100;

  const auto frames = static_cast<double>(count);
  FrameSummary summary{.frames = count,
                       .median_ms = to_ms(totals[median_rank - 1]),
                       .slowest_ms = to_ms(totals[slowest_rank - 1]),
                       .simulation_ms = to_ms(sum.simulation) / frames,
                       .preparation_ms = to_ms(sum.preparation) / frames};
  if (sum.total > std::chrono::microseconds::zero()) {
    const std::chrono::duration<double> seconds{sum.total};
    summary.frames_per_second = frames / seconds.count();
    summary.world_speed =
        static_cast<double>(sum.world_microseconds) / static_cast<double>(sum.total.count());
  }
  return summary;
}

}  // namespace alife::viewer
