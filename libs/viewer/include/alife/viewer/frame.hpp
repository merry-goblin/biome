// SPDX-License-Identifier: MIT
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>

#include "alife/command/simulation.hpp"
#include "alife/viewer/time_control.hpp"

// Une image : avancer la simulation, puis savoir combien de temps tout a pris (tranche T1.2).

namespace alife::viewer {

/// Horloge réelle, qui ne recule jamais ; son origine est sans importance. Le programme donne
/// std::chrono::steady_clock, un test donne la sienne.
using RealClock = std::function<std::chrono::microseconds()>;

/// Avance la simulation pour une image, comme le demande `control`, et rend le temps réel passé.
///   1. début = clock() ; control.begin_frame(instant atteint, elapsed) ;
///   2. tant que control.next_stop(instant atteint, clock() - début) donne un instant,
///      simulation.advance_to(cet instant) ;
///   3. rend la dernière valeur de clock() - début.
/// L'horloge est donc lue une fois au début, puis une fois avant chaque morceau et une dernière
/// fois pour s'arrêter.
///
/// Regarder ne change rien : quels que soient les vitesses, les pauses et l'horloge, l'état atteint
/// à un instant est celui d'une simulation avancée d'un coup jusqu'à lui.
std::chrono::microseconds advance_frame(TimeControl& control, command::Simulation& simulation,
                                        std::chrono::microseconds elapsed, const RealClock& clock);

/// Durées réelles d'une image, et temps du monde qu'elle a fait passer.
struct FrameTimes {
  std::chrono::microseconds total{};        ///< du début de cette image au début de la suivante
  std::chrono::microseconds simulation{};   ///< advance_frame
  std::chrono::microseconds preparation{};  ///< disques et listes de dessin, sans la carte
  std::int64_t world_microseconds{};
};

/// Ce que disent plusieurs images ensemble. Durées en millisecondes.
struct FrameSummary {
  std::size_t frames{0};
  double frames_per_second{0.0};  ///< nombre d'images / somme des `total`
  double median_ms{0.0};          ///< la moitié des images durent au plus cela
  double slowest_ms{0.0};         ///< 99 % des images durent au plus cela : les à-coups s'y voient
  double simulation_ms{0.0};      ///< moyenne
  double preparation_ms{0.0};     ///< moyenne
  double world_speed{0.0};        ///< temps du monde / temps réel : la vitesse obtenue
};

/// Résume ces images. Médiane et 99 % : avec les n `total` rangés par ordre croissant et comptés
/// depuis 1, celui de rang plafond(n / 2) et celui de rang plafond(99 * n / 100). Tout vaut 0 sans
/// image ; images par seconde et vitesse valent 0 si la somme des `total` est nulle.
[[nodiscard]] FrameSummary summarize(std::span<const FrameTimes> times);

}  // namespace alife::viewer
