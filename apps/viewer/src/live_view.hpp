// SPDX-License-Identifier: MIT
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "alife/command/simulation.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/viewer/disks.hpp"
#include "alife/viewer/frame.hpp"
#include "alife/viewer/time_control.hpp"
#include "alife/world/particles.hpp"
#include "window.hpp"

namespace alife::viewer {

/// Reçoit les durées de chaque image montrée, dès qu'elles sont connues, donc au début de la
/// suivante. Rend faux pour arrêter la boucle.
using FrameObserver = std::function<bool(const FrameTimes&)>;

/// Un monde qui vit dans une fenêtre. À chaque image : commandes, temps (advance_frame), disques
/// (prepare_disks), dessin. Tout se fait dans un seul thread.
class LiveView {
 public:
  /// Commands : clavier et souris agissent. Measurement : ils sont ignorés, et le panneau ne se
  /// replie ni ne se déplace ; seule la taille de la fenêtre peut encore changer.
  enum class Use : std::uint8_t { Commands, Measurement };

  /// `window` vit plus longtemps que cet objet.
  LiveView(Window& window, const world::Setup& setup, Use use);

  /// Une image après l'autre. Vrai si c'est `observer` qui a arrêté ; faux si l'on a fermé la
  /// fenêtre.
  bool run(const FrameObserver& observer);

  /// En marche à × 1 au départ.
  [[nodiscard]] TimeControl& control() noexcept;

  /// Disques de la dernière image.
  [[nodiscard]] std::size_t disk_count() const noexcept;

 private:
  /// Clavier et souris, sauf ce que le panneau prend pour lui.
  void follow_commands();

  /// Les listes de dessin de l'image : scène, puis panneau.
  void draw();

  /// Une image dont la durée est connue : résumé refait toutes les demi-secondes.
  void record(const FrameTimes& times);

  Window& window_;
  Use use_;
  command::Simulation simulation_;
  core::Vec2<float> world_size_;
  core::Energy full_energy_;
  TimeControl control_;
  Camera camera_;
  bool dragging_{false};  ///< bouton gauche enfoncé hors du panneau
  std::vector<Disk> disks_{};

  std::vector<FrameTimes> recent_{};
  std::chrono::microseconds recent_total_{};
  FrameSummary summary_{};
};

}  // namespace alife::viewer
