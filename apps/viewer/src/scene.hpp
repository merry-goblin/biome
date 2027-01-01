// SPDX-License-Identifier: MIT
#pragma once

#include <SDL3/SDL_gpu.h>
#include <imgui.h>
#include <span>

#include "alife/core/vector.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/viewer/disks.hpp"

// Le dessin d'une scène, le même pour la fenêtre et pour la mire : ce que le test de la mire
// vérifie vaut donc pour la fenêtre.

namespace alife::viewer {

/// Ajoute à `list` le rectangle du monde, puis les disques, dans l'ordre reçu. Le fond est posé par
/// render_frame.
void draw_scene(ImDrawList& list, const Camera& camera, core::Vec2<float> world_size,
                std::span<const Disk> disks);

/// Dessine dans `target` les listes de l'image que ImGui::Render() vient de fermer, sur un fond de
/// couleur background_color.
void render_frame(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* target);

}  // namespace alife::viewer
