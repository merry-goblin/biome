// SPDX-License-Identifier: MIT
#include "alife/viewer/camera.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "alife/core/vector.hpp"

// Formules : contrat de camera.hpp, et fiche T1.2, section 1, partie A (table K).

namespace alife::viewer {

namespace {

core::Vec2<double> widened(core::Vec2<float> v) noexcept {
  return {static_cast<double>(v.x), static_cast<double>(v.y)};
}

bool is_finite(core::Vec2<float> v) noexcept {
  return std::isfinite(v.x) && std::isfinite(v.y);
}

void check_viewport(core::Vec2<float> viewport) {
  if (!is_finite(viewport) || viewport.x < 1.0F || viewport.y < 1.0F) {
    throw std::invalid_argument("Camera : l'image doit avoir des côtés finis, d'au moins un pixel");
  }
}

/// Échelle qui montre le monde entier, à la marge près.
double fit_scale(core::Vec2<float> world_size, core::Vec2<float> viewport) noexcept {
  const core::Vec2<double> world = widened(world_size);
  const core::Vec2<double> image = widened(viewport);
  return Camera::fit_fraction * std::min(image.x / world.x, image.y / world.y);
}

/// Cette échelle, ramenée à ses bornes. Une échelle infinie est permise : elle donne la plus
/// grande.
double bounded_scale(double scale, core::Vec2<float> world_size,
                     core::Vec2<float> viewport) noexcept {
  const double fitted = fit_scale(world_size, viewport);
  return std::clamp(scale, Camera::min_zoom * fitted, Camera::max_zoom * fitted);
}

core::Vec2<double> inside_world(core::Vec2<double> center, core::Vec2<float> world_size) noexcept {
  const core::Vec2<double> world = widened(world_size);
  return {std::clamp(center.x, 0.0, world.x), std::clamp(center.y, 0.0, world.y)};
}

}  // namespace

Camera::Camera(core::Vec2<float> world_size, core::Vec2<float> viewport)
    : world_size_{world_size}, viewport_{viewport} {
  if (!is_finite(world_size) || !(world_size.x > 0.0F) || !(world_size.y > 0.0F)) {
    throw std::invalid_argument("Camera : les côtés du monde doivent être finis et positifs");
  }
  check_viewport(viewport);
  fit();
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

core::Vec2<float> Camera::to_screen(core::Vec2<float> point) const noexcept {
  const core::Vec2<double> world = widened(point);
  const core::Vec2<double> image = widened(viewport_);
  return {static_cast<float>(image.x / 2.0 + (world.x - center_.x) * pixels_per_meter_),
          static_cast<float>(image.y / 2.0 - (world.y - center_.y) * pixels_per_meter_)};
}

core::Vec2<double> Camera::to_world(core::Vec2<float> pixel) const noexcept {
  const core::Vec2<double> screen = widened(pixel);
  const core::Vec2<double> image = widened(viewport_);
  return {center_.x + (screen.x - image.x / 2.0) / pixels_per_meter_,
          center_.y - (screen.y - image.y / 2.0) / pixels_per_meter_};
}

void Camera::fit() noexcept {
  center_ = widened(world_size_) / 2.0;
  pixels_per_meter_ = fit_scale(world_size_, viewport_);
  fitted_ = true;
}

void Camera::resize(core::Vec2<float> viewport) {
  check_viewport(viewport);
  viewport_ = viewport;
  if (fitted_) {
    fit();
  } else {
    pixels_per_meter_ = bounded_scale(pixels_per_meter_, world_size_, viewport_);
  }
}

void Camera::drag(core::Vec2<float> pixels) {
  if (!is_finite(pixels)) {
    throw std::invalid_argument("Camera::drag : le déplacement doit être fini");
  }
  if (pixels == core::Vec2<float>{}) {
    return;
  }
  const core::Vec2<double> moved = widened(pixels);
  center_ = inside_world(
      {center_.x - moved.x / pixels_per_meter_, center_.y + moved.y / pixels_per_meter_},
      world_size_);
  fitted_ = false;
}

void Camera::zoom(double notches, core::Vec2<float> anchor) {
  if (!std::isfinite(notches) || !is_finite(anchor)) {
    throw std::invalid_argument("Camera::zoom : les crans et le pixel visé doivent être finis");
  }
  if (notches == 0.0) {
    return;
  }
  const double scale =
      bounded_scale(pixels_per_meter_ * std::pow(zoom_per_notch, notches), world_size_, viewport_);
  // Le point sous `anchor`, avant : C + d / s ; après : C' + d / s'. Les deux sont égaux si
  // C' = C + (d / s - d / s') ; écrit ainsi, C' vaut exactement C quand l'échelle ne change pas.
  const core::Vec2<double> offset = widened(anchor) - widened(viewport_) / 2.0;
  const core::Vec2<double> shift = offset / pixels_per_meter_ - offset / scale;
  center_ = inside_world({center_.x + shift.x, center_.y - shift.y}, world_size_);
  pixels_per_meter_ = scale;
  fitted_ = false;
}

}  // namespace alife::viewer
