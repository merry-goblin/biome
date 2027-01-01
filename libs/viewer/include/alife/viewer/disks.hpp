// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/world/particles.hpp"

// Ce qu'il faut dessiner, sans savoir dessiner (tranche T1.2, ADR-0057, point 4) : une liste de
// disques en pixels. Le programme la donne aux listes de dessin de Dear ImGui ; un autre moyen de
// dessiner lirait la même liste.

namespace alife::viewer {

/// Une couleur opaque ; 255 : la composante au plus fort.
struct Color {
  std::uint8_t red{};
  std::uint8_t green{};
  std::uint8_t blue{};

  friend bool operator==(const Color&, const Color&) = default;
};

/// Un disque de l'image. Longueurs en pixels.
struct Disk {
  core::Vec2<float> center{};
  float radius{};
  Color color{};

  friend bool operator==(const Disk&, const Disk&) = default;
};

inline constexpr Color background_color{12, 14, 12};  ///< hors du monde
inline constexpr Color ground_color{32, 36, 32};      ///< rectangle du monde
inline constexpr Color low_energy_color{40, 80, 200};
inline constexpr Color high_energy_color{240, 200, 40};

/// Une particule n'a pas de taille : elle est dessinée comme une plante pleine du palier 1, 0,25 m.
inline constexpr float particle_radius{0.25F};

/// Plus petit rayon dessiné, en pixels : de loin, une particule reste visible.
inline constexpr float min_disk_radius{1.5F};

/// Du bleu (énergie nulle) au jaune (`full` ou plus). En double, avec
/// t = std::clamp(energy / full, 0, 1), ou 0 si `full` n'est pas strictement positive, chaque
/// composante vaut std::lround(basse + t * (haute - basse)).
[[nodiscard]] Color energy_color(core::Energy energy, core::Energy full) noexcept;

/// Remplace le contenu de `disks` par un disque pour chaque particule visible, dans l'ordre de
/// `particles` : dessinées dans cet ordre, la dernière est au-dessus.
///   centre = camera.to_screen(x, y) ; rayon = max((float)(0,25 * s), 1,5) ;
///   couleur = energy_color(énergie, full_energy).
/// Visible : le carré qui entoure le disque recouvre l'image, bords exclus, soit, avec W × H la
/// taille de l'image : x + r > 0, x - r < W, y + r > 0 et y - r < H, calculés en float, sur le
/// centre et le rayon déjà arrondis.
///
/// En tore, une particule au bord du monde est dessinée une fois, entière, sans son image de
/// l'autre côté. N'alloue rien si la capacité du tableau suffit.
void prepare_disks(std::span<const world::Particle> particles, core::Energy full_energy,
                   const Camera& camera, std::vector<Disk>& disks);

}  // namespace alife::viewer
