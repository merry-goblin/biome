// SPDX-License-Identifier: MIT
#pragma once

#include "alife/core/vector.hpp"

// Caméra : quelle partie du monde l'image montre, et où (tranche T1.2). Contrat complet : fiche de
// tranche « conception/07 Tranches/T1.2 - Visualiseur sur le monde de particules.md », section 1.
//
// Monde en mètres, y vers le haut ; image en pixels, origine en haut à gauche, y vers le bas. Une
// seule échelle pour les deux axes : un disque reste un disque. Avec W × H la taille de l'image,
// C le centre de la vue et s l'échelle :
//   x écran = W / 2 + (x - C.x) * s ;  y écran = H / 2 - (y - C.y) * s.
//
// Calculs en double, dans l'ordre écrit ; rien ici n'agit sur la simulation.

namespace alife::viewer {

class Camera {
 public:
  /// Cadrer laisse 5 % de marge : échelle de cadrage = 0,95 * min(W / largeur, H / hauteur).
  static constexpr double fit_fraction{0.95};

  /// Échelle permise, en multiples de l'échelle de cadrage.
  static constexpr double min_zoom{0.5};
  static constexpr double max_zoom{64.0};

  /// Un cran de molette multiplie l'échelle par ce nombre.
  static constexpr double zoom_per_notch{1.2};

  /// Vue cadrée sur le monde entier (fit). `world_size` : côtés du monde, en mètres (Space::size).
  /// `viewport` : taille de l'image, en pixels. Lève std::invalid_argument si un côté du monde
  /// n'est pas fini et strictement positif, ou si un côté de l'image n'est pas fini ou est
  /// inférieur à 1.
  Camera(core::Vec2<float> world_size, core::Vec2<float> viewport);

  [[nodiscard]] core::Vec2<float> viewport() const noexcept;

  /// Point du monde au centre de l'image. Toujours dans le rectangle du monde, bords compris : on
  /// ne peut pas perdre le monde de vue.
  [[nodiscard]] core::Vec2<double> center() const noexcept;

  /// Échelle s, en pixels par mètre.
  [[nodiscard]] double pixels_per_meter() const noexcept;

  [[nodiscard]] core::Vec2<float> to_screen(core::Vec2<float> point) const noexcept;

  /// L'inverse de to_screen. Peut être hors du monde.
  [[nodiscard]] core::Vec2<double> to_world(core::Vec2<float> pixel) const noexcept;

  // Les fonctions suivantes lèvent std::invalid_argument, sans rien changer, si un argument n'est
  // pas fini ; ce contrôle passe avant tout le reste, même quand l'appel serait sans effet.

  /// Centre la vue sur le milieu du monde, à l'échelle de cadrage.
  void fit() noexcept;

  /// L'image change de taille. Une vue cadrée, que ni drag ni zoom n'ont changée depuis, est
  /// cadrée de nouveau ; sinon, le centre et l'échelle restent, l'échelle ramenée à ses nouvelles
  /// bornes. Mêmes erreurs que le constructeur pour `viewport`, sans rien changer.
  void resize(core::Vec2<float> viewport);

  /// Le monde suit la souris, déplacée de `pixels` : centre = (C.x - dx / s, C.y + dy / s), puis
  /// ramené dans le monde. {0, 0} ne change rien.
  void drag(core::Vec2<float> pixels);

  /// Multiplie l'échelle par 1,2 puissance `notches` (positif : on approche), puis la ramène à ses
  /// bornes. Le point du monde qui est sous le pixel `anchor` y reste, sauf si le centre doit être
  /// ramené dans le monde. 0 ne change rien, mais un `anchor` non fini reste une erreur.
  void zoom(double notches, core::Vec2<float> anchor);

 private:
  core::Vec2<float> world_size_;
  core::Vec2<float> viewport_;
  core::Vec2<double> center_{};
  double pixels_per_meter_{1.0};
  bool fitted_{true};  ///< ni drag ni zoom depuis le dernier cadrage
};

}  // namespace alife::viewer
