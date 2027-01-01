// SPDX-License-Identifier: MIT
// Caméra (tranche T1.2) : invariants de la fiche, section 1, après des suites d'appels tirées au
// hasard (C1, C2, C3). RapidCheck, graine fixe du projet, cent suites par propriété. Tolérances :
// 10^-3 m pour l'aller-retour, celle de la fiche ; 10^-6 m ailleurs, où tout est calculé en double.

#include <algorithm>
#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/vector.hpp"
#include "alife/viewer/camera.hpp"
#include "viewer_helpers.hpp"

namespace {

using alife::core::Vec2;
using alife::viewer::Camera;
using alife::viewer::tests::is_near;
using alife::viewer::tests::to_text;
using alife::viewer::tests::widened;

constexpr double tolerance = 1e-6;

/// Nombre de `minimum` à `maximum`, par quarts : exact en float.
float draw_quarters(int minimum, int maximum) {
  return static_cast<float>(*rc::gen::inRange(4 * minimum, 4 * maximum + 1)) / 4.0F;
}

Vec2<float> draw_viewport() {
  const float width = draw_quarters(1, 4'000);
  const float height = draw_quarters(1, 3'000);
  return {width, height};
}

/// Un point de l'image, ou un peu à côté.
Vec2<float> draw_anchor() {
  const float x = draw_quarters(-500, 4'500);
  const float y = draw_quarters(-500, 3'500);
  return {x, y};
}

/// De -12 à 12 crans, par dixièmes.
double draw_notches() {
  return static_cast<double>(*rc::gen::inRange(-120, 121)) / 10.0;
}

Vec2<float> draw_movement() {
  const float x = draw_quarters(-800, 800);
  const float y = draw_quarters(-800, 800);
  return {x, y};
}

double fit_scale(Vec2<float> world, Vec2<float> viewport) {
  const Vec2<double> w = widened(world);
  const Vec2<double> v = widened(viewport);
  return 0.95 * std::min(v.x / w.x, v.y / w.y);
}

void zoom_or_drag(Camera& camera) {
  if (*rc::gen::inRange(0, 2) == 0) {
    camera.zoom(draw_notches(), draw_anchor());
  } else {
    camera.drag(draw_movement());
  }
}

Vec2<double> kept_inside(Vec2<double> center, Vec2<float> world) {
  const Vec2<double> w = widened(world);
  return {std::clamp(center.x, 0.0, w.x), std::clamp(center.y, 0.0, w.y)};
}

}  // namespace

TEST_CASE("C1 T1.2 - aller et retour entre le monde et l image", "[viewer][camera][C1][property]") {
  rc::prop("to_world(to_screen(p)) redonne p, à un millimètre près, dans un monde de 30 m", [] {
    Camera camera{{30.0F, 30.0F}, draw_viewport()};
    const int calls = *rc::gen::inRange(0, 12);
    for (int call = 0; call < calls; ++call) {
      zoom_or_drag(camera);
    }
    for (int repeat = 0; repeat < 10; ++repeat) {
      const float x = draw_quarters(0, 30);
      const float y = draw_quarters(0, 30);
      const Vec2<double> back = camera.to_world(camera.to_screen({x, y}));
      RC_LOG() << "obtenu " << to_text(back) << '\n';
      RC_ASSERT(is_near(back, widened(Vec2<float>{x, y}), 1e-3));
    }
  });
}

TEST_CASE("C2 T1.2 - centre dans le monde et echelle dans ses bornes",
          "[viewer][camera][C2][property]") {
  rc::prop("après toute suite de zoom, drag, resize et fit", [] {
    const Vec2<float> world{draw_quarters(1, 200), draw_quarters(1, 200)};
    Vec2<float> viewport = draw_viewport();
    Camera camera{world, viewport};
    for (int call = 0; call < 20; ++call) {
      const int kind = *rc::gen::inRange(0, 10);
      if (kind == 0) {
        camera.fit();
      } else if (kind <= 2) {
        viewport = draw_viewport();
        camera.resize(viewport);
      } else {
        zoom_or_drag(camera);
      }
      const double scale = camera.pixels_per_meter();
      const double fitted = fit_scale(world, viewport);
      RC_LOG() << "centre " << to_text(camera.center()) << ", échelle " << scale << '\n';
      RC_ASSERT(camera.center() == kept_inside(camera.center(), world));
      RC_ASSERT(scale >= 0.5 * fitted * (1.0 - 1e-12));
      RC_ASSERT(scale <= 64.0 * fitted * (1.0 + 1e-12));
    }
  });
}

TEST_CASE("C2 T1.2 - le point sous la souris ne bouge pas", "[viewer][camera][C2][property]") {
  rc::prop("zoom : échelle, centre et point sous anchor", [] {
    const Vec2<float> world{draw_quarters(1, 200), draw_quarters(1, 200)};
    const Vec2<float> viewport = draw_viewport();
    Camera camera{world, viewport};
    for (int call = 0; call < 10; ++call) {
      const Vec2<float> anchor = draw_anchor();
      const double notches = draw_notches();
      const Vec2<double> point = camera.to_world(anchor);
      const double fitted = fit_scale(world, viewport);
      const double scale = std::clamp(camera.pixels_per_meter() * std::pow(1.2, notches),
                                      0.5 * fitted, 64.0 * fitted);
      // Centre qui laisse ce point sous la souris, avant d'être ramené dans le monde.
      const Vec2<double> free{point.x - (widened(anchor).x - widened(viewport).x / 2.0) / scale,
                              point.y + (widened(anchor).y - widened(viewport).y / 2.0) / scale};
      camera.zoom(notches, anchor);
      RC_LOG() << "centre " << to_text(camera.center()) << ", sans les bords " << to_text(free)
               << '\n';
      RC_ASSERT(is_near(camera.pixels_per_meter(), scale, scale * 1e-9));
      RC_ASSERT(is_near(camera.center(), kept_inside(free, world), tolerance));
      const bool inside = free == kept_inside(free, world);
      RC_CLASSIFY(inside, "centre resté libre");
      if (inside) {
        RC_ASSERT(is_near(camera.to_world(anchor), point, tolerance));
      }
    }
  });
}

TEST_CASE("C2 T1.2 - le monde suit la souris", "[viewer][camera][C2][property]") {
  rc::prop("drag : centre = (C.x - dx / s, C.y + dy / s), ramené dans le monde", [] {
    const Vec2<float> world{draw_quarters(1, 200), draw_quarters(1, 200)};
    Camera camera{world, draw_viewport()};
    for (int call = 0; call < 10; ++call) {
      if (*rc::gen::inRange(0, 3) == 0) {
        camera.zoom(draw_notches(), draw_anchor());
      }
      const Vec2<float> pixels = draw_movement();
      const Vec2<double> before = camera.center();
      const double scale = camera.pixels_per_meter();
      camera.drag(pixels);
      const Vec2<double> expected = kept_inside(
          {before.x - widened(pixels).x / scale, before.y + widened(pixels).y / scale}, world);
      RC_ASSERT(is_near(camera.center(), expected, tolerance));
      RC_ASSERT(is_near(camera.pixels_per_meter(), scale, 0.0));
    }
  });
}
