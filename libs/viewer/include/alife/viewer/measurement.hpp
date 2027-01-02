// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <optional>
#include <vector>

#include "alife/viewer/frame.hpp"
#include "alife/viewer/time_control.hpp"

// Mesure de la fluidité (biome-viewer --measure) : quelles images comptent, et quand le monde
// repart. Du calcul pur : ni fenêtre, ni horloge. Écrit en T1.2 dans le programme, déplacé ici en
// T1.3 pour être testé.
//
//   control.toggle_pause();                             // le monde est arrêté au départ
//   while (measurement.add(frame, size, control)) { … image suivante … }
//   summarize(measurement.stopped());  summarize(measurement.running());

namespace alife::viewer {

/// Taille d'une image, en pixels.
struct ImageSize {
  int width{};
  int height{};

  friend bool operator==(const ImageSize&, const ImageSize&) = default;
};

/// Range les images en deux parties : monde arrêté, puis en marche.
class Measurement {
 public:
  /// Début de chaque partie, qui ne compte pas ; puis durée de ce qui compte. En temps réel.
  static constexpr std::chrono::microseconds warm_up{1'000'000};
  static constexpr std::chrono::microseconds part_duration{10'000'000};

  Measurement();

  /// Range une image. Soit e la somme des `total` des images déjà reçues dans cette partie :
  ///   1. si e >= warm_up, l'image compte : elle s'ajoute à la partie, et sa taille est comparée à
  ///      celle de la première image comptée, toutes parties ensemble. Une image commencée pendant
  ///      l'échauffement ne compte donc pas, même si elle finit après ;
  ///   2. e augmente de frame.total (jamais négatif) ;
  ///   3. si e < warm_up + part_duration, rend vrai. Sinon la partie est finie : e revient à 0 pour
  ///      la suivante, control.toggle_pause() est appelé une fois, et la réponse est vrai après la
  ///      première partie, faux après la seconde.
  /// Le monde, en pause au départ, est donc en marche pendant la seconde partie, et de nouveau en
  /// pause à la fin.
  ///
  /// Après une réponse fausse, lève std::logic_error sans rien changer, ni ici, ni dans `control`.
  bool add(const FrameTimes& frame, ImageSize image_size, TimeControl& control);

  /// Les images comptées, dans leur ordre : monde arrêté, puis en marche.
  [[nodiscard]] const std::vector<FrameTimes>& stopped() const noexcept;
  [[nodiscard]] const std::vector<FrameTimes>& running() const noexcept;

  /// Vrai si les images comptées, les deux parties ensemble, n'ont pas toutes la même taille. Faux
  /// sans image comptée. Un changement défait pendant l'échauffement ne se voit pas.
  [[nodiscard]] bool resized() const noexcept;

 private:
  std::array<std::vector<FrameTimes>, 2> parts_{};
  std::size_t part_{0};
  std::chrono::microseconds elapsed_{};
  std::optional<ImageSize> image_size_{};  ///< celle de la première image comptée
  bool resized_{false};
};

}  // namespace alife::viewer
