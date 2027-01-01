// SPDX-License-Identifier: MIT
#pragma once

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>
#include <imgui.h>
#include <implot.h>
#include <memory>

// Dear ImGui et ImPlot : leurs contextes, et le module qui dessine leurs listes avec SDL GPU.

namespace alife::viewer {

/// Vit moins longtemps que la carte et que la fenêtre. Un seul à la fois : Dear ImGui garde son
/// contexte courant dans une variable globale à lui.
class ImGuiSession {
 public:
  /// `format` : celui de la texture où l'on dessinera. `window` : nullptr pour dessiner sans
  /// fenêtre ; il faut alors remplir io.DisplaySize et io.DeltaTime soi-même.
  ImGuiSession(SDL_GPUDevice* device, SDL_GPUTextureFormat format, SDL_Window* window);
  ~ImGuiSession();

  ImGuiSession(const ImGuiSession&) = delete;
  ImGuiSession& operator=(const ImGuiSession&) = delete;
  ImGuiSession(ImGuiSession&&) = delete;
  ImGuiSession& operator=(ImGuiSession&&) = delete;

  /// Ouvre une image. Ensuite, dessiner, puis ImGui::Render().
  void begin_frame();

 private:
  struct ContextDeleter {
    void operator()(ImGuiContext* context) const noexcept { ImGui::DestroyContext(context); }
    void operator()(ImPlotContext* context) const noexcept { ImPlot::DestroyContext(context); }
  };

  SDL_GPUDevice* device_;
  bool has_window_;
  std::unique_ptr<ImGuiContext, ContextDeleter> context_;
  /// Sans usage avant les courbes (T1.7) ; créé dès maintenant pour qu'ImPlot soit vraiment lié.
  std::unique_ptr<ImPlotContext, ContextDeleter> plot_context_;
};

/// Règle la taille des textes et des marges pour cette échelle d'écran (1,5 pour 150 %).
void apply_scale(float scale);

}  // namespace alife::viewer
