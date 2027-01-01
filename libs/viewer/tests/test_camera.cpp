// SPDX-License-Identifier: MIT
// Caméra (tranche T1.2) : table K, refus, bornes, changement de taille de l'image (C1, C2, C3).
// Valeurs attendues : table K de la fiche, section 1, refaites à la main ; formules de camera.hpp.

#include <limits>
#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/vector.hpp"
#include "alife/viewer/camera.hpp"
#include "viewer_helpers.hpp"

namespace {

using alife::core::Vec2;
using alife::viewer::Camera;
using alife::viewer::tests::is_near;
using alife::viewer::tests::widened;

constexpr float infinity = std::numeric_limits<float>::infinity();
constexpr float not_a_number = std::numeric_limits<float>::quiet_NaN();

/// Tolérance de la table K : 10^-3 m, ou px.
constexpr double table = 1e-3;
/// Pour ce qui se calcule à la main sans arrondi.
constexpr double fine = 1e-9;

/// Le cas de la table K : monde de 30 × 30 m, image de 1280 × 800.
Camera table_k() {
  return Camera{{30.0F, 30.0F}, {1280.0F, 800.0F}};
}

/// Ce que la caméra montre ; deux vues égales au bit près.
struct View {
  Vec2<double> center{};
  double scale{};
  Vec2<float> viewport{};

  friend bool operator==(const View&, const View&) = default;
};

View view_of(const Camera& camera) {
  return {camera.center(), camera.pixels_per_meter(), camera.viewport()};
}

}  // namespace

// --- C1 : cadrage et conversions ----------------------------------------------------------------

TEST_CASE("C1 T1.2 - table K cadrage et conversions", "[viewer][camera][C1]") {
  const Camera camera = table_k();
  CHECK(camera.viewport() == Vec2<float>{1280.0F, 800.0F});
  CHECK(is_near(camera.pixels_per_meter(), 0.95 * 800.0 / 30.0, fine));
  CHECK(is_near(camera.center(), {15.0, 15.0}, fine));

  CHECK(is_near(widened(camera.to_screen({10.0F, 20.0F})), {513.3333, 273.3333}, table));
  CHECK(is_near(widened(camera.to_screen({15.0F, 15.0F})), {640.0, 400.0}, table));
  CHECK(is_near(camera.to_world({1000.0F, 100.0F}), {29.2105, 26.8421}, table));
  // Hors du monde : à gauche et au-dessus.
  CHECK(is_near(camera.to_world({0.0F, 0.0F}), {15.0 - 640.0 * 30.0 / 760.0, 15.0 + 15.0 / 0.95},
                table));
}

TEST_CASE("C1 T1.2 - le cote le plus serre fixe l echelle", "[viewer][camera][C1]") {
  // La mire : 0,95 * min(640 / 8, 480 / 6) = 76.
  const Camera card{{8.0F, 6.0F}, {640.0F, 480.0F}};
  CHECK(is_near(card.pixels_per_meter(), 76.0, fine));
  CHECK(is_near(card.center(), {4.0, 3.0}, fine));
  CHECK(is_near(widened(card.to_screen({2.0F, 1.5F})), {168.0, 354.0}, table));

  const Camera wide_world{{100.0F, 20.0F}, {1000.0F, 800.0F}};
  CHECK(is_near(wide_world.pixels_per_meter(), 9.5, fine));
  CHECK(is_near(wide_world.center(), {50.0, 10.0}, fine));

  const Camera tall_world{{20.0F, 100.0F}, {1000.0F, 800.0F}};
  CHECK(is_near(tall_world.pixels_per_meter(), 7.6, fine));
  CHECK(is_near(tall_world.center(), {10.0, 50.0}, fine));
}

TEST_CASE("C1 T1.2 - mondes et images refuses", "[viewer][camera][C1]") {
  for (const float side : {0.0F, -30.0F, infinity, -infinity, not_a_number}) {
    CAPTURE(side);
    CHECK_THROWS_AS((Camera{{side, 30.0F}, {1280.0F, 800.0F}}), std::invalid_argument);
    CHECK_THROWS_AS((Camera{{30.0F, side}, {1280.0F, 800.0F}}), std::invalid_argument);
  }
  for (const float side : {0.0F, 0.99F, -800.0F, infinity, not_a_number}) {
    CAPTURE(side);
    CHECK_THROWS_AS((Camera{{30.0F, 30.0F}, {side, 800.0F}}), std::invalid_argument);
    CHECK_THROWS_AS((Camera{{30.0F, 30.0F}, {1280.0F, side}}), std::invalid_argument);
  }
  // La plus petite image permise.
  const Camera smallest{{30.0F, 30.0F}, {1.0F, 1.0F}};
  CHECK(is_near(smallest.pixels_per_meter(), 0.95 / 30.0, fine));
}

// --- C2 : approcher et déplacer -----------------------------------------------------------------

TEST_CASE("C2 T1.2 - table K approcher puis deplacer", "[viewer][camera][C2]") {
  Camera camera = table_k();
  camera.zoom(1.0, {1000.0F, 100.0F});
  CHECK(is_near(camera.pixels_per_meter(), 30.4, fine));
  CHECK(is_near(camera.center(), {17.36842, 16.97368}, table));
  CHECK(is_near(camera.to_world({1000.0F, 100.0F}), {29.2105, 26.8421}, table));

  camera.drag({100.0F, -50.0F});
  CHECK(is_near(camera.pixels_per_meter(), 30.4, fine));
  CHECK(is_near(camera.center(), {14.07895, 15.32895}, table));
}

TEST_CASE("C2 T1.2 - bornes de l echelle", "[viewer][camera][C2]") {
  const Vec2<float> middle{640.0F, 400.0F};
  const double fitted = 0.95 * 800.0 / 30.0;
  // 1 000 crans et plus : 1,2 puissance n déborde en double, ou vaut 0.
  for (const double notches : {30.0, 1'000.0, 1e6, 1e300}) {
    CAPTURE(notches);
    Camera camera = table_k();
    camera.zoom(notches, middle);
    CHECK(is_near(camera.pixels_per_meter(), 64.0 * fitted, 1e-6));
    CHECK(is_near(camera.center(), {15.0, 15.0}, fine));
    camera.zoom(-notches - 30.0, middle);
    CHECK(is_near(camera.pixels_per_meter(), 0.5 * fitted, 1e-6));
    CHECK(is_near(camera.center(), {15.0, 15.0}, fine));
  }
  // Trois crans, puis deux et demi dans l'autre sens : rien n'est arrondi au cran entier.
  Camera camera = table_k();
  camera.zoom(3.0, middle);
  CHECK(is_near(camera.pixels_per_meter(), fitted * 1.728, fine));
  camera.zoom(-2.5, middle);
  CHECK(is_near(camera.pixels_per_meter(), fitted * 1.0954451150103321, fine));
}

TEST_CASE("C2 T1.2 - a la borne le point sous la souris reste", "[viewer][camera][C2]") {
  // Un cran de trop : l'échelle ne change plus, donc le centre non plus.
  Camera camera = table_k();
  camera.zoom(100.0, {640.0F, 400.0F});
  camera.zoom(1.0, {1000.0F, 100.0F});
  CHECK(is_near(camera.center(), {15.0, 15.0}, fine));
  // Une partie du cran seulement est permise : le point sous la souris reste quand même.
  Camera other = table_k();
  other.zoom(22.0, {640.0F, 400.0F});  // 1,2 puissance 22 = 55 ; puissance 23 = 66, plus de 64
  const Vec2<double> before = other.to_world({1000.0F, 100.0F});
  other.zoom(5.0, {1000.0F, 100.0F});
  CHECK(is_near(other.pixels_per_meter(), 64.0 * 0.95 * 800.0 / 30.0, 1e-6));
  CHECK(is_near(other.to_world({1000.0F, 100.0F}), before, 1e-6));
}

TEST_CASE("C2 T1.2 - le centre reste dans le monde", "[viewer][camera][C2]") {
  // drag : le monde suit la souris ; vers la droite, le centre va vers les x décroissants.
  struct Case {
    Vec2<float> pixels{};
    Vec2<double> center{};
  };
  const std::vector<Case> cases{{{1e6F, 0.0F}, {0.0, 15.0}},
                                {{-1e6F, 0.0F}, {30.0, 15.0}},
                                {{0.0F, 1e6F}, {15.0, 30.0}},
                                {{0.0F, -1e6F}, {15.0, 0.0}},
                                {{3e38F, 3e38F}, {0.0, 30.0}}};
  for (const Case& item : cases) {
    CAPTURE(item.pixels.x, item.pixels.y);
    Camera camera = table_k();
    camera.drag(item.pixels);
    CHECK(camera.center() == item.center);
  }
  // zoom en s'éloignant, souris loin à droite et en bas : le centre irait en (-25,5 ; 40,5).
  Camera camera = table_k();
  camera.zoom(-2.0, {3000.0F, 1900.0F});
  CHECK(is_near(camera.pixels_per_meter(), 0.95 * 800.0 / 30.0 / 1.44, fine));
  CHECK(camera.center() == Vec2<double>{0.0, 30.0});
}

TEST_CASE("C2 T1.2 - argument non fini refuse sans rien changer", "[viewer][camera][C2]") {
  Camera moved = table_k();
  moved.zoom(2.0, {700.0F, 300.0F});
  moved.drag({12.0F, 34.0F});
  Camera fitted = table_k();
  for (Camera* const camera : {&moved, &fitted}) {
    const View before = view_of(*camera);
    for (const float bad : {infinity, -infinity, not_a_number}) {
      CAPTURE(bad);
      CHECK_THROWS_AS(camera->drag({bad, 1.0F}), std::invalid_argument);
      CHECK_THROWS_AS(camera->drag({1.0F, bad}), std::invalid_argument);
      CHECK_THROWS_AS(camera->zoom(static_cast<double>(bad), {1.0F, 1.0F}), std::invalid_argument);
      CHECK_THROWS_AS(camera->zoom(1.0, {bad, 1.0F}), std::invalid_argument);
      CHECK_THROWS_AS(camera->zoom(1.0, {1.0F, bad}), std::invalid_argument);
      // Le contrôle passe avant tout, même quand l'appel serait sans effet.
      CHECK_THROWS_AS(camera->zoom(0.0, {bad, 1.0F}), std::invalid_argument);
      CHECK_THROWS_AS(camera->zoom(0.0, {1.0F, bad}), std::invalid_argument);
      CHECK(view_of(*camera) == before);
    }
  }
  // Un refus ne fait pas d'une vue cadrée une vue déplacée.
  fitted.resize({640.0F, 400.0F});
  CHECK(is_near(fitted.pixels_per_meter(), 0.95 * 400.0 / 30.0, fine));
}

TEST_CASE("C2 T1.2 - zero cran et deplacement nul sans effet", "[viewer][camera][C2]") {
  Camera moved = table_k();
  moved.zoom(2.3, {700.0F, 300.0F});
  moved.drag({12.0F, 34.0F});
  Camera fitted = table_k();
  for (Camera* const camera : {&moved, &fitted}) {
    const View before = view_of(*camera);
    camera->zoom(0.0, {1000.0F, 100.0F});
    camera->drag({0.0F, 0.0F});
    CHECK(view_of(*camera) == before);
  }
  // La vue cadrée l'est toujours.
  fitted.resize({640.0F, 400.0F});
  CHECK(is_near(fitted.pixels_per_meter(), 0.95 * 400.0 / 30.0, fine));
}

// --- C3 : l'image change de taille --------------------------------------------------------------

TEST_CASE("C3 T1.2 - une vue cadree se recadre", "[viewer][camera][C3]") {
  Camera camera = table_k();
  camera.resize({600.0F, 1200.0F});
  CHECK(camera.viewport() == Vec2<float>{600.0F, 1200.0F});
  CHECK(is_near(camera.pixels_per_meter(), 19.0, fine));
  CHECK(is_near(camera.center(), {15.0, 15.0}, fine));
  CHECK(is_near(widened(camera.to_screen({15.0F, 15.0F})), {300.0, 600.0}, table));
  // Encore cadrée après un premier changement.
  camera.resize({1280.0F, 800.0F});
  CHECK(is_near(camera.pixels_per_meter(), 0.95 * 800.0 / 30.0, fine));
}

TEST_CASE("C3 T1.2 - une vue deplacee garde centre et echelle", "[viewer][camera][C3]") {
  Camera dragged = table_k();
  dragged.drag({100.0F, -50.0F});
  Camera zoomed = table_k();
  zoomed.zoom(1.0, {1000.0F, 100.0F});
  // Revenue à l'échelle et au centre de départ, mais déplacée depuis le cadrage.
  Camera back = table_k();
  back.zoom(1.0, {640.0F, 400.0F});
  back.zoom(-1.0, {640.0F, 400.0F});
  for (Camera* const camera : {&dragged, &zoomed, &back}) {
    const View before = view_of(*camera);
    camera->resize({1000.0F, 700.0F});
    CHECK(camera->viewport() == Vec2<float>{1000.0F, 700.0F});
    CHECK(is_near(camera->pixels_per_meter(), before.scale, fine));
    CHECK(is_near(camera->center(), before.center, fine));
    // Le centre de la vue est au milieu de la nouvelle image.
    CHECK(is_near(camera->to_world({500.0F, 350.0F}), before.center, fine));
  }
}

TEST_CASE("C3 T1.2 - l echelle est ramenee aux nouvelles bornes", "[viewer][camera][C3]") {
  const Vec2<float> middle{640.0F, 400.0F};
  Camera closest = table_k();
  closest.zoom(100.0, middle);
  closest.resize({640.0F, 400.0F});
  CHECK(is_near(closest.pixels_per_meter(), 64.0 * 0.95 * 400.0 / 30.0, 1e-6));
  CHECK(is_near(closest.center(), {15.0, 15.0}, fine));
  // Elle ne remonte pas quand l'image redevient grande : la vue n'est pas cadrée.
  closest.resize({1280.0F, 800.0F});
  CHECK(is_near(closest.pixels_per_meter(), 64.0 * 0.95 * 400.0 / 30.0, 1e-6));

  Camera farthest = table_k();
  farthest.zoom(-100.0, middle);
  farthest.resize({2560.0F, 1600.0F});
  CHECK(is_near(farthest.pixels_per_meter(), 0.5 * 0.95 * 1600.0 / 30.0, 1e-6));
  CHECK(is_near(farthest.center(), {15.0, 15.0}, fine));
}

TEST_CASE("C3 T1.2 - fit recadre", "[viewer][camera][C3]") {
  Camera camera = table_k();
  camera.zoom(4.0, {1000.0F, 100.0F});
  camera.drag({300.0F, 20.0F});
  camera.fit();
  CHECK(is_near(camera.pixels_per_meter(), 0.95 * 800.0 / 30.0, fine));
  CHECK(is_near(camera.center(), {15.0, 15.0}, fine));
  // La vue est de nouveau cadrée : elle suit la taille de l'image.
  camera.resize({600.0F, 1200.0F});
  CHECK(is_near(camera.pixels_per_meter(), 19.0, fine));
  // À la taille courante, pas à celle du départ.
  camera.drag({30.0F, 20.0F});
  camera.fit();
  CHECK(is_near(camera.pixels_per_meter(), 19.0, fine));
}

TEST_CASE("C3 T1.2 - taille d image refusee sans rien changer", "[viewer][camera][C3]") {
  Camera moved = table_k();
  moved.zoom(2.0, {700.0F, 300.0F});
  Camera fitted = table_k();
  for (Camera* const camera : {&moved, &fitted}) {
    const View before = view_of(*camera);
    for (const float bad : {0.0F, 0.99F, -5.0F, infinity, not_a_number}) {
      CAPTURE(bad);
      CHECK_THROWS_AS(camera->resize({bad, 800.0F}), std::invalid_argument);
      CHECK_THROWS_AS(camera->resize({1280.0F, bad}), std::invalid_argument);
      CHECK(view_of(*camera) == before);
    }
  }
}
