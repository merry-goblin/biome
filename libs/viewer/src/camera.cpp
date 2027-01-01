// SPDX-License-Identifier: MIT
#include "alife/viewer/camera.hpp"

#include <stdexcept>

#include "alife/core/vector.hpp"

// Squelette (T1.2) : rien n'est implémenté.

namespace alife::viewer {

Camera::Camera(core::Vec2<float> world_size, core::Vec2<float> viewport)
    : world_size_{world_size}, viewport_{viewport} {
  throw std::logic_error("Camera : non implémenté");
}

core::Vec2<float> Camera::viewport() const noexcept {
  return viewport_;
}

core::Vec2<double> Camera::center() const noexcept {
  return center_;
}

double Camera::pixels_per_meter() const noexcept {
  return pixels_per_meter_;
}

core::Vec2<float> Camera::to_screen(core::Vec2<float> /*point*/) const noexcept {
  return {};
}

core::Vec2<double> Camera::to_world(core::Vec2<float> /*pixel*/) const noexcept {
  return {};
}

void Camera::fit() noexcept {
  fitted_ = world_size_.x > 0.0F;
}

void Camera::resize(core::Vec2<float> /*viewport*/) {
  throw std::logic_error("Camera::resize : non implémenté");
}

void Camera::drag(core::Vec2<float> /*pixels*/) {
  throw std::logic_error("Camera::drag : non implémenté");
}

void Camera::zoom(double /*notches*/, core::Vec2<float> /*anchor*/) {
  throw std::logic_error("Camera::zoom : non implémenté");
}

}  // namespace alife::viewer
