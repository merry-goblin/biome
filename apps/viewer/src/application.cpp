// SPDX-License-Identifier: MIT
#include "application.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlgpu3.h>
#include <implot.h>
#include <span>
#include <stdexcept>

#include "alife/viewer/options.hpp"

// Squelette (T1.2) : rien n'est implémenté. Il touche à chacune des bibliothèques, pour que la CI
// vérifie la compilation et l'édition de liens dès la porte.

namespace alife::viewer {

namespace {

template <class Function>
bool is_linked(Function* function) {
  return function != nullptr;
}

}  // namespace

int run_application(std::span<const char* const> /*arguments*/) {
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImPlot::CreateContext();
  ImPlot::DestroyContext();
  ImGui::DestroyContext();
  if (SDL_GetVersion() < SDL_VERSION) {
    throw std::runtime_error("SDL est plus ancienne que ses en-têtes");
  }
  // Jamais appelées ici : leur adresse suffit à exiger les deux modules de Dear ImGui.
  if (!is_linked(&ImGui_ImplSDL3_InitForSDLGPU) || !is_linked(&ImGui_ImplSDLGPU3_Init)) {
    return code_error;
  }
  throw std::logic_error("non implémenté");
}

}  // namespace alife::viewer
