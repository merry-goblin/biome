// SPDX-License-Identifier: MIT
#include "measure.hpp"

#include <SDL3/SDL_rect.h>
#include <array>
#include <chrono>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "alife/viewer/frame.hpp"
#include "alife/viewer/time_control.hpp"
#include "alife/viewer/worlds.hpp"
#include "live_view.hpp"
#include "text.hpp"
#include "window.hpp"

namespace alife::viewer {

namespace {

using std::chrono::microseconds;

constexpr microseconds warm_up{1'000'000};
constexpr microseconds part_duration{10'000'000};

/// De quoi ranger 10 s à 3 000 images par seconde sans agrandir le tableau pendant la mesure.
constexpr std::size_t expected_frames = 30'000;

constexpr const char* resized_warning =
    "Attention : la taille de l'image a changé pendant la mesure ; recommencer sans toucher à la "
    "fenêtre\n";

/// Range les images des deux parties : monde arrêté, puis en marche. Le monde est arrêté au départ.
class Measurement {
 public:
  Measurement() {
    for (std::vector<FrameTimes>& part : parts_) {
      part.reserve(expected_frames);
    }
  }

  /// Range une image, et met le monde en marche entre les deux parties. Faux quand la seconde est
  /// finie. Une image commencée pendant l'échauffement ne compte pas. Le temps passé fenêtre
  /// réduite non plus : aucune image n'est alors montrée. `image_size` : la taille de cette image.
  bool add(const FrameTimes& frame, SDL_Point image_size, TimeControl& control) {
    if (elapsed_ >= warm_up) {
      parts_.at(part_).push_back(frame);
      const SDL_Point first = image_size_.value_or(image_size);
      resized_ = resized_ || image_size.x != first.x || image_size.y != first.y;
      image_size_ = first;
    }
    elapsed_ += frame.total;
    if (elapsed_ < warm_up + part_duration) {
      return true;
    }
    elapsed_ = {};
    ++part_;
    control.toggle_pause();
    return part_ < parts_.size();
  }

  [[nodiscard]] const std::vector<FrameTimes>& stopped() const noexcept { return parts_[0]; }
  [[nodiscard]] const std::vector<FrameTimes>& running() const noexcept { return parts_[1]; }

  /// Vrai si les images comptées, les deux parties ensemble, n'ont pas toutes la même taille.
  [[nodiscard]] bool resized() const noexcept { return resized_; }

 private:
  std::array<std::vector<FrameTimes>, 2> parts_{};
  std::size_t part_{0};
  microseconds elapsed_{};
  std::optional<SDL_Point> image_size_{};  ///< celle de la première image comptée
  bool resized_{false};
};

/// « 1,25 ms par image, 8 % du temps ».
std::string share(double ms, const FrameSummary& summary) {
  // Une image dure en moyenne 1000 / (images par seconde) millisecondes.
  const double percent = ms * summary.frames_per_second / 10.0;
  return decimal(ms, 2) + " ms par image, " + decimal(percent, 0) + " % du temps\n";
}

std::string describe_part(std::string_view title, const std::vector<FrameTimes>& times) {
  const FrameSummary summary = summarize(times);
  return std::string{title} + " (" + std::to_string(summary.frames) + " images)\n" +
         "  images par seconde : " + decimal(summary.frames_per_second, 1) + "\n" +
         "  durée médiane      : " + decimal(summary.median_ms, 2) + " ms\n" +
         "  99 % des images    : " + decimal(summary.slowest_ms, 2) + " ms au plus\n" +
         "  simulation         : " + share(summary.simulation_ms, summary) +
         "  préparation        : " + share(summary.preparation_ms, summary) +
         "  vitesse obtenue    : × " + decimal(summary.world_speed, 2) + "\n";
}

}  // namespace

std::string measure_smoothness() {
  Window window;
  const bool free_running = window.disable_vertical_sync();
  LiveView view{window, crowded_world(), LiveView::Use::Measurement};
  view.control().toggle_pause();
  Measurement measurement;
  const auto observer = [&](const FrameTimes& frame) {
    return measurement.add(frame, window.image_size(), view.control());
  };
  if (!view.run(observer)) {
    throw std::runtime_error("mesure abandonnée : la fenêtre a été fermée avant la fin");
  }

  const SDL_Point image = window.image_size();
  return "Carte : " + window.gpu_name() + "\n" + "Image : " + std::to_string(image.x) + " × " +
         std::to_string(image.y) + " pixels, écran à " +
         decimal(static_cast<double>(window.display_scale()) * 100.0, 0) + " %\n" +
         (measurement.resized() ? resized_warning : "") + "Synchronisation verticale : " +
         (free_running ? "coupée" : "active, la carte ne permet pas de la couper") + "\n" +
         "Disques dessinés : " + std::to_string(view.disk_count()) + "\n" +
         describe_part("Monde arrêté", measurement.stopped()) +
         describe_part("Monde en marche à × 1", measurement.running());
}

}  // namespace alife::viewer
