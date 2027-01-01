// SPDX-License-Identifier: MIT
#include "window.hpp"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <imgui_impl_sdl3.h>
#include <string>

#include "gpu.hpp"
#include "imgui_session.hpp"
#include "scene.hpp"
#include "sdl_support.hpp"

namespace alife::viewer {

namespace {

/// Taille de la fenêtre à 100 %.
constexpr float default_width = 1280.0F;
constexpr float default_height = 800.0F;

/// Ramène la fenêtre à la place libre de l'écran et l'y centre. Barre des tâches, barre de titre et
/// bordures comptent : à 150 % sur un écran de 1920 × 1080, le titre sortirait par le haut.
void keep_on_screen(SDL_Window* window, SDL_DisplayID display) {
  SDL_Rect available{};
  if (!SDL_GetDisplayUsableBounds(display, &available)) {
    return;  // place inconnue : le système a déjà placé la fenêtre
  }
  int top = 0;
  int left = 0;
  int bottom = 0;
  int right = 0;
  SDL_GetWindowBordersSize(window, &top, &left, &bottom, &right);  // 0 si le système l'ignore
  available.x += left;
  available.y += top;
  available.w -= left + right;
  available.h -= top + bottom;

  int width = 0;
  int height = 0;
  SDL_GetWindowSize(window, &width, &height);
  width = std::max(std::min(width, available.w), 1);
  height = std::max(std::min(height, available.h), 1);
  SDL_SetWindowSize(window, width, height);
  SDL_SetWindowPosition(window, available.x + (available.w - width) / 2,
                        available.y + (available.h - height) / 2);
}

/// La fenêtre, encore cachée.
SDL_Window* open_window() {
  const SDL_DisplayID display = SDL_GetPrimaryDisplay();
  const float content_scale = SDL_GetDisplayContentScale(display);
  const float scale = content_scale > 0.0F ? content_scale : 1.0F;  // 0 : échelle inconnue
  SDL_Window* const window =
      SDL_CreateWindow("Biome", static_cast<int>(std::lround(default_width * scale)),
                       static_cast<int>(std::lround(default_height * scale)),
                       SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
  require_sdl(window != nullptr, "d'ouvrir la fenêtre");
  keep_on_screen(window, display);
  return window;
}

SDL_Window* claimed(SDL_GPUDevice* device, SDL_Window* window) {
  require_sdl(SDL_ShowWindow(window), "de montrer la fenêtre");
  require_sdl(SDL_ClaimWindowForGPUDevice(device, window), "de dessiner dans la fenêtre");
  return window;
}

}  // namespace

Window::Window()
    : device_{create_device()},
      window_{open_window()},
      claim_{claimed(device_.get(), window_.get()), ClaimDeleter{device_.get()}},
      imgui_{device_.get(), SDL_GetGPUSwapchainTextureFormat(device_.get(), window_.get()),
             window_.get()} {
  apply_scale(display_scale());
}

bool Window::disable_vertical_sync() {
  return SDL_WindowSupportsGPUPresentMode(device_.get(), window_.get(),
                                          SDL_GPU_PRESENTMODE_IMMEDIATE) &&
         SDL_SetGPUSwapchainParameters(device_.get(), window_.get(),
                                       SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
                                       SDL_GPU_PRESENTMODE_IMMEDIATE);
}

bool Window::process_events() {
  bool open = true;
  SDL_Event event{};
  while (SDL_PollEvent(&event)) {
    ImGui_ImplSDL3_ProcessEvent(&event);
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access) : type est commun à tous les membres
    const Uint32 type = event.type;
    if (type == SDL_EVENT_QUIT) {  // envoyé aussi à la fermeture de la dernière fenêtre
      open = false;
    } else if (type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED) {
      apply_scale(display_scale());
    }
  }
  return open;
}

bool Window::is_drawable() const {
  int width = 0;
  int height = 0;
  SDL_GetWindowSize(window_.get(), &width, &height);
  return (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_MINIMIZED) == 0 && width >= 1 &&
         height >= 1;
}

void Window::begin_frame() {
  imgui_.begin_frame();
}

bool Window::show_frame() {
  SDL_GPUCommandBuffer* const commands = SDL_AcquireGPUCommandBuffer(device_.get());
  require_sdl(commands != nullptr, "de parler à la carte");
  SDL_GPUTexture* target = nullptr;
  Uint32 width = 0;
  Uint32 height = 0;
  require_sdl(
      SDL_WaitAndAcquireGPUSwapchainTexture(commands, window_.get(), &target, &width, &height),
      "d'obtenir où dessiner");
  if (target != nullptr) {
    render_frame(commands, target);
    image_size_ = {static_cast<int>(width), static_cast<int>(height)};
  }
  require_sdl(SDL_SubmitGPUCommandBuffer(commands), "d'envoyer le dessin à la carte");
  return target != nullptr;
}

std::string Window::gpu_name() const {
  return describe(device_.get());
}

float Window::display_scale() const {
  const float scale = SDL_GetWindowDisplayScale(window_.get());
  return scale > 0.0F ? scale : 1.0F;  // 0 : échelle inconnue
}

SDL_Point Window::image_size() const noexcept {
  return image_size_;
}

}  // namespace alife::viewer
