// SPDX-License-Identifier: MIT
#include "scene.hpp"

#include <SDL3/SDL.h>
#include <cstdint>
#include <imgui.h>
#include <imgui_impl_sdlgpu3.h>
#include <span>

#include "alife/core/vector.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/viewer/disks.hpp"
#include "sdl_support.hpp"

namespace alife::viewer {

namespace {

/// Couleur opaque, rangée comme Dear ImGui la veut.
ImU32 packed(Color color) noexcept {
  return (ImU32{color.red} << IM_COL32_R_SHIFT) | (ImU32{color.green} << IM_COL32_G_SHIFT) |
         (ImU32{color.blue} << IM_COL32_B_SHIFT) | (ImU32{255} << IM_COL32_A_SHIFT);
}

/// Composante de 0 à 1. La carte la ramène à la même valeur de 0 à 255 dans une texture à 8 bits.
float fraction(std::uint8_t component) noexcept {
  return static_cast<float>(component) / 255.0F;
}

ImVec2 to_imgui(core::Vec2<float> v) noexcept {
  return {v.x, v.y};
}

}  // namespace

void draw_scene(ImDrawList& list, const Camera& camera, core::Vec2<float> world_size,
                std::span<const Disk> disks) {
  // y monte dans le monde et descend dans l'image : le coin du haut est à l'ordonnée la plus
  // grande.
  const core::Vec2<float> top_left = camera.to_screen({0.0F, world_size.y});
  const core::Vec2<float> bottom_right = camera.to_screen({world_size.x, 0.0F});
  list.AddRectFilled(to_imgui(top_left), to_imgui(bottom_right), packed(ground_color));
  for (const Disk& disk : disks) {
    list.AddCircleFilled(to_imgui(disk.center), disk.radius, packed(disk.color));
  }
}

void render_frame(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* target) {
  ImDrawData* const data = ImGui::GetDrawData();
  // Obligatoire avant d'ouvrir la passe : c'est lui qui envoie les sommets à la carte.
  ImGui_ImplSDLGPU3_PrepareDrawData(data, commands);

  SDL_GPUColorTargetInfo color{};
  color.texture = target;
  color.clear_color = {fraction(background_color.red), fraction(background_color.green),
                       fraction(background_color.blue), 1.0F};
  color.load_op = SDL_GPU_LOADOP_CLEAR;
  color.store_op = SDL_GPU_STOREOP_STORE;
  SDL_GPURenderPass* const pass = SDL_BeginGPURenderPass(commands, &color, 1, nullptr);
  require_sdl(pass != nullptr, "de commencer le dessin");
  ImGui_ImplSDLGPU3_RenderDrawData(data, commands, pass);
  SDL_EndGPURenderPass(pass);
}

}  // namespace alife::viewer
