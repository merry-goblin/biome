// SPDX-License-Identifier: MIT
// Disques à dessiner et couleurs (tranche T1.2, C4). Valeurs attendues : table E de la fiche,
// section 1, et formules de disks.hpp, refaites ici.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/viewer/disks.hpp"
#include "alife/world/particles.hpp"
#include "viewer_helpers.hpp"

namespace {

using alife::core::Energy;
using alife::core::EntityId;
using alife::core::Vec2;
using alife::viewer::Camera;
using alife::viewer::Color;
using alife::viewer::Disk;
using alife::viewer::energy_color;
using alife::viewer::prepare_disks;
using alife::viewer::tests::is_near;
using alife::viewer::tests::to_text;
using alife::viewer::tests::widened;
using alife::world::Particle;

constexpr Energy full{4.0};

Particle particle(std::uint64_t id, Vec2<float> position, double energy) {
  return {.id = EntityId{id},
          .position = {position.x, position.y, 0.0F},
          .velocity = {0.5F, -0.5F, 0.0F},
          .energy = Energy{energy}};
}

/// Disques d'une liste neuve.
std::vector<Disk> disks_of(const std::vector<Particle>& particles, const Camera& camera) {
  std::vector<Disk> disks;
  prepare_disks(particles, full, camera, disks);
  return disks;
}

/// La composante d'après la formule du contrat.
std::uint8_t mixed(double low, double high, double t) {
  return static_cast<std::uint8_t>(std::lround(low + t * (high - low)));
}

Color color_formula(double energy, double whole) {
  const double t = whole > 0.0 ? std::clamp(energy / whole, 0.0, 1.0) : 0.0;
  return {mixed(40.0, 240.0, t), mixed(80.0, 200.0, t), mixed(200.0, 40.0, t)};
}

/// Le carré qui entoure le disque recouvre-t-il l'image ? En float, comme le dit le contrat.
bool is_visible(Vec2<float> center, float radius, Vec2<float> image) {
  const float left = center.x - radius;
  const float right = center.x + radius;
  const float top = center.y - radius;
  const float bottom = center.y + radius;
  return right > 0.0F && left < image.x && bottom > 0.0F && top < image.y;
}

}  // namespace

TEST_CASE("C4 T1.2 - table E couleur selon l energie", "[viewer][disks][C4]") {
  CHECK(energy_color(Energy{0.0}, full) == Color{40, 80, 200});
  CHECK(energy_color(Energy{1.0}, full) == Color{90, 110, 160});
  CHECK(energy_color(Energy{2.0}, full) == Color{140, 140, 120});
  CHECK(energy_color(Energy{4.0}, full) == Color{240, 200, 40});
  CHECK(energy_color(Energy{5.0}, full) == Color{240, 200, 40});
  CHECK(energy_color(Energy{1e100}, full) == Color{240, 200, 40});
  // Demis exacts, 52,5 et 87,5 : ils s'éloignent de zéro.
  CHECK(energy_color(Energy{0.25}, full) == Color{53, 88, 190});
  // Pleine énergie nulle ou négative : la couleur basse, sans division par zéro.
  for (const double whole : {0.0, -4.0}) {
    CAPTURE(whole);
    CHECK(energy_color(Energy{0.0}, Energy{whole}) == Color{40, 80, 200});
    CHECK(energy_color(Energy{3.0}, Energy{whole}) == Color{40, 80, 200});
  }
  // Une autre pleine énergie : seul le rapport compte.
  CHECK(energy_color(Energy{25.0}, Energy{100.0}) == Color{90, 110, 160});
}

TEST_CASE("C4 T1.2 - centre rayon couleur et ordre", "[viewer][disks][C4]") {
  // 76 px/m : rayon 19. Centres refaits à la main : 320 + (x - 4) * 76 ; 240 - (y - 3) * 76.
  const Camera camera{{8.0F, 6.0F}, {640.0F, 480.0F}};
  const std::vector<Disk> disks =
      disks_of({particle(7, {6.0F, 1.5F}, 4.0), particle(3, {2.0F, 1.5F}, 0.0),
                particle(9, {4.25F, 4.5F}, 1.0)},
               camera);
  REQUIRE(disks.size() == 3);
  const std::vector<Vec2<double>> centers{{472.0, 354.0}, {168.0, 354.0}, {339.0, 126.0}};
  const std::vector<Color> colors{{240, 200, 40}, {40, 80, 200}, {90, 110, 160}};
  for (std::size_t index = 0; index < disks.size(); ++index) {
    CAPTURE(index);
    CHECK(is_near(widened(disks[index].center), centers[index], 1e-3));
    CHECK(is_near(static_cast<double>(disks[index].radius), 19.0, 1e-5));
    CHECK(disks[index].color == colors[index]);
  }
}

TEST_CASE("C4 T1.2 - rayon d un pixel et demi au moins", "[viewer][disks][C4]") {
  // 100 m dans 480 px : 4,56 px/m, soit 1,14 px pour 0,25 m.
  Camera camera{{100.0F, 100.0F}, {640.0F, 480.0F}};
  const std::vector<Particle> particles{particle(1, {50.0F, 50.0F}, 1.0)};
  std::vector<Disk> disks = disks_of(particles, camera);
  REQUIRE(disks.size() == 1);
  CHECK(disks[0].radius == 1.5F);
  // Deux crans plus près, 6,5664 px/m : 1,6416 px, au-dessus du minimum.
  camera.zoom(2.0, {320.0F, 240.0F});
  disks = disks_of(particles, camera);
  REQUIRE(disks.size() == 1);
  CHECK(is_near(static_cast<double>(disks[0].radius), 1.6416, 1e-5));
}

TEST_CASE("C4 T1.2 - un disque qui touche le bord est ecarte", "[viewer][disks][C4]") {
  // 76 px/m, image de 608 px, soit 8 m ; centre de la vue à 5,5 m ou 1,5 m. Tout tombe juste : un
  // disque posé à 4,25 m du centre de la vue touche le bord de l'image sans le recouvrir.
  constexpr float inward = 1.0F / 64.0F;
  const Vec2<float> world_x{7.0F, 6.0F};
  const Vec2<float> image_x{608.0F, 480.0F};
  const Vec2<float> world_y{6.0F, 7.0F};
  const Vec2<float> image_y{480.0F, 608.0F};
  struct Case {
    const char* side{};
    Vec2<float> world{};
    Vec2<float> image{};
    Vec2<float> drag{};
    Vec2<float> touching{};
    Vec2<double> pixel{};
    Vec2<float> move{};
  };
  const std::vector<Case> cases{
      {"gauche", world_x, image_x, {-152.0F, 0.0F}, {1.25F, 3.0F}, {-19.0, 240.0}, {inward, 0.0F}},
      {"droite", world_x, image_x, {152.0F, 0.0F}, {5.75F, 3.0F}, {627.0, 240.0}, {-inward, 0.0F}},
      {"haut", world_y, image_y, {0.0F, -152.0F}, {3.0F, 5.75F}, {240.0, -19.0}, {0.0F, -inward}},
      {"bas", world_y, image_y, {0.0F, 152.0F}, {3.0F, 1.25F}, {240.0, 627.0}, {0.0F, inward}},
  };
  for (const Case& item : cases) {
    CAPTURE(item.side);
    Camera camera{item.world, item.image};
    camera.drag(item.drag);
    REQUIRE(widened(camera.to_screen(item.touching)) == item.pixel);
    CHECK(disks_of({particle(1, item.touching, 1.0)}, camera).empty());
    CHECK(disks_of({particle(1, item.touching + item.move, 1.0)}, camera).size() == 1);
  }
}

TEST_CASE("C4 T1.2 - visibilite calculee en float", "[viewer][disks][C4]") {
  // Dix échelles ; pour chacune, deux cents positions voisines autour du bord droit. Pour
  // certaines, le même calcul fait en double donnerait la réponse contraire.
  const Vec2<float> image{640.0F, 480.0F};
  Camera camera{{100.0F, 100.0F}, image};
  camera.zoom(2.0, {320.0F, 240.0F});
  int contradicted = 0;
  for (int zoom = 0; zoom < 10; ++zoom) {
    camera.zoom(0.1, {320.0F, 240.0F});
    const auto radius = static_cast<float>(0.25 * camera.pixels_per_meter());
    const Vec2<double> edge = camera.to_world({640.0F + radius, 240.0F});
    auto x = static_cast<float>(edge.x);
    for (int index = 0; index < 100; ++index) {
      x = std::nextafter(x, 0.0F);
    }
    for (int index = 0; index < 200; ++index) {
      const Vec2<float> position{x, 50.0F};
      const Vec2<float> center = camera.to_screen(position);
      const bool expected = is_visible(center, radius, image);
      const bool in_double = static_cast<double>(center.x) - static_cast<double>(radius) < 640.0;
      contradicted += expected != in_double ? 1 : 0;
      CAPTURE(zoom, index, center.x, radius);
      REQUIRE(disks_of({particle(1, position, 1.0)}, camera).size() == (expected ? 1U : 0U));
      x = std::nextafter(x, 200.0F);
    }
  }
  CHECK(contradicted > 0);
}

TEST_CASE("C4 T1.2 - ancien contenu remplace sans allouer", "[viewer][disks][C4]") {
  const Camera camera{{8.0F, 6.0F}, {640.0F, 480.0F}};
  std::vector<Disk> disks(5, Disk{{1.0F, 2.0F}, 3.0F, {4, 5, 6}});
  disks.reserve(10);
  const Disk* const storage = disks.data();
  const std::size_t capacity = disks.capacity();

  std::vector<Particle> particles;
  for (std::uint64_t id = 1; id <= 10; ++id) {
    particles.push_back(particle(id, {4.0F, 3.0F}, 2.0));
  }
  prepare_disks(particles, full, camera, disks);
  REQUIRE(disks.size() == 10);
  CHECK(std::all_of(disks.begin(), disks.end(),
                    [](const Disk& disk) { return disk.color == Color{140, 140, 120}; }));
  CHECK(disks.data() == storage);
  CHECK(disks.capacity() == capacity);

  prepare_disks({}, full, camera, disks);
  CHECK(disks.empty());
  CHECK(disks.capacity() == capacity);
}

TEST_CASE("C4 T1.2 - autant que l examen une par une", "[viewer][disks][C4][property]") {
  rc::prop("prepare_disks = les formules du contrat, particule par particule", [] {
    const auto side = [] { return static_cast<float>(*rc::gen::inRange(1, 121)); };
    const Vec2<float> world{side(), side()};
    const Vec2<float> image{static_cast<float>(*rc::gen::inRange(1, 2'000)),
                            static_cast<float>(*rc::gen::inRange(1, 2'000))};
    Camera camera{world, image};
    camera.zoom(static_cast<double>(*rc::gen::inRange(-40, 200)) / 10.0,
                {image.x * 0.25F, image.y * 0.75F});
    camera.drag({static_cast<float>(*rc::gen::inRange(-500, 500)),
                 static_cast<float>(*rc::gen::inRange(-500, 500))});

    const double scale = camera.pixels_per_meter();
    const float radius = std::max(static_cast<float>(0.25 * scale), 1.5F);
    std::vector<Particle> particles;
    std::vector<Disk> expected;
    const auto count = *rc::gen::inRange<std::uint64_t>(0, 60);
    for (std::uint64_t id = 1; id <= count; ++id) {
      // La moitié près du centre de la vue, l'autre n'importe où dans le monde.
      const auto fraction = [] {
        return static_cast<float>(*rc::gen::inRange(0, 10'000)) / 10'000.0F;
      };
      Vec2<float> position{fraction() * world.x, fraction() * world.y};
      if (id % 2 == 0) {
        const auto pixel = camera.to_world({fraction() * image.x, fraction() * image.y});
        position = {static_cast<float>(pixel.x), static_cast<float>(pixel.y)};
      }
      const double energy = static_cast<double>(*rc::gen::inRange(0, 5'000)) / 1'000.0;
      const Vec2<float> center = camera.to_screen(position);
      const bool visible = is_visible(center, radius, image);
      particles.push_back(particle(id, position, energy));
      if (visible) {
        expected.push_back({center, radius, color_formula(energy, 4.0)});
      }
    }
    RC_CLASSIFY(expected.size() < particles.size(), "des disques écartés");
    const std::vector<Disk> disks = disks_of(particles, camera);
    RC_ASSERT(disks.size() == expected.size());
    for (std::size_t index = 0; index < disks.size(); ++index) {
      RC_LOG() << "obtenu " << to_text(disks[index]) << ", attendu " << to_text(expected[index])
               << '\n';
      RC_ASSERT(disks[index] == expected[index]);
    }
  });
}
