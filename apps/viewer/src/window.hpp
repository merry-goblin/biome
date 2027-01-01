// SPDX-License-Identifier: MIT
#pragma once

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>
#include <memory>
#include <string>

#include "alife/core/vector.hpp"
#include "gpu.hpp"
#include "imgui_session.hpp"
#include "sdl_support.hpp"

namespace alife::viewer {

/// La fenêtre, la carte qui y dessine et Dear ImGui. Contrat : fiche T1.2, section 1, « Fenêtre ».
///
///   while (window.process_events()) {
///     window.begin_frame();
///     … dessiner avec Dear ImGui, puis ImGui::Render() …
///     window.show_frame();
///   }
class Window {
 public:
  /// Ouvre une fenêtre de 1280 × 800 à l'échelle de l'écran, réduite à la place disponible, avec
  /// synchronisation verticale. Lève NoGpu sans carte utilisable, std::runtime_error sinon.
  Window();

  /// Coupe la synchronisation verticale, pour mesurer. Faux si la carte ne le permet pas.
  bool disable_vertical_sync();

  /// Donne à Dear ImGui les événements arrivés depuis le dernier appel. Faux si l'on a demandé à
  /// fermer.
  [[nodiscard]] bool process_events();

  /// Faux si elle est réduite, ou trop petite pour contenir un pixel : il ne faut alors pas ouvrir
  /// d'image.
  [[nodiscard]] bool is_drawable() const;

  void begin_frame();

  /// Dessine l'image que ImGui::Render() vient de fermer. Faux si le système n'a pas donné où
  /// dessiner : l'image est perdue. Attend l'écran si la synchronisation verticale est active.
  bool show_frame();

  [[nodiscard]] std::string gpu_name() const;

  /// Échelle de l'écran : 1,5 pour 150 %.
  [[nodiscard]] float display_scale() const;

  /// Taille de la dernière image montrée, en pixels.
  [[nodiscard]] SDL_Point image_size() const noexcept;

 private:
  struct WindowDeleter {
    void operator()(SDL_Window* window) const noexcept { SDL_DestroyWindow(window); }
  };
  /// Le lien entre la carte et la fenêtre, à défaire avant de perdre l'une ou l'autre.
  struct ClaimDeleter {
    SDL_GPUDevice* device{};
    void operator()(SDL_Window* window) const noexcept {
      SDL_ReleaseWindowFromGPUDevice(device, window);
    }
  };

  // Dans l'ordre où tout se crée ; tout se défait dans l'ordre inverse.
  VideoSession video_;
  Device device_;
  std::unique_ptr<SDL_Window, WindowDeleter> window_;
  std::unique_ptr<SDL_Window, ClaimDeleter> claim_;
  ImGuiSession imgui_;
  SDL_Point image_size_{};
};

}  // namespace alife::viewer
