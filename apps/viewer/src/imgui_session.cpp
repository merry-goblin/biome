// SPDX-License-Identifier: MIT
#include "imgui_session.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>
#include <implot.h>

namespace alife::viewer {

namespace {

/// Taille des textes à 100 %, en pixels.
constexpr float font_size = 16.0F;

}  // namespace

ImGuiSession::ImGuiSession(SDL_GPUDevice* device, SDL_GPUTextureFormat format, SDL_Window* window)
    : device_{device},
      has_window_{window != nullptr},
      context_{ImGui::CreateContext()},
      plot_context_{ImPlot::CreateContext()} {
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;  // rien n'est écrit sur le disque
  io.Fonts->AddFontDefaultVector();

  // Ces deux initialisations rendent toujours vrai (Dear ImGui 1.93.1, code lu).
  if (has_window_) {
    ImGui_ImplSDL3_InitForSDLGPU(window);
  }
  ImGui_ImplSDLGPU3_InitInfo info{};
  info.Device = device;
  info.ColorTargetFormat = format;
  ImGui_ImplSDLGPU3_Init(&info);
}

ImGuiSession::~ImGuiSession() {
  SDL_WaitForGPUIdle(device_);
  ImGui_ImplSDLGPU3_Shutdown();
  if (has_window_) {
    ImGui_ImplSDL3_Shutdown();
  }
}

void ImGuiSession::begin_frame() {
  ImGui_ImplSDLGPU3_NewFrame();
  if (has_window_) {
    ImGui_ImplSDL3_NewFrame();
  }
  ImGui::NewFrame();
}

void apply_scale(float scale) {
  // Un style neuf à chaque fois : ScaleAllSizes multiplie les valeurs en place.
  ImGuiStyle style;
  style.FontSizeBase = font_size;
  style.FontScaleDpi = scale;
  style.ScaleAllSizes(scale);
  ImGui::GetStyle() = style;
}

}  // namespace alife::viewer
