// SPDX-License-Identifier: MIT
#include "alife/viewer/measurement.hpp"

#include <stdexcept>
#include <vector>

#include "alife/viewer/frame.hpp"
#include "alife/viewer/time_control.hpp"

namespace alife::viewer {

// Squelette (T1.3) : le calcul est encore dans apps/viewer/src/measure.cpp.

Measurement::Measurement() {
  // Clang refuse un champ privé que rien ne lit encore.
  static_cast<void>(part_);
  static_cast<void>(elapsed_);
  static_cast<void>(image_size_);
}

bool Measurement::add(const FrameTimes& /*frame*/, ImageSize /*image_size*/,
                      TimeControl& /*control*/) {
  throw std::runtime_error("Measurement::add : non implémenté");
}

const std::vector<FrameTimes>& Measurement::stopped() const noexcept {
  return parts_[0];
}

const std::vector<FrameTimes>& Measurement::running() const noexcept {
  return parts_[1];
}

bool Measurement::resized() const noexcept {
  return resized_;
}

}  // namespace alife::viewer
