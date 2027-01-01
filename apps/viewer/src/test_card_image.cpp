// SPDX-License-Identifier: MIT
#include "test_card_image.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <memory>
#include <string>
#include <vector>

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/time.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/viewer/disks.hpp"
#include "alife/viewer/worlds.hpp"
#include "gpu.hpp"
#include "imgui_session.hpp"
#include "scene.hpp"
#include "sdl_support.hpp"

// Suite des appels : « conception/08 Références/Visualiseur - compléments pour T1.2.md »,
// section 4.

namespace alife::viewer {

namespace {

constexpr SDL_GPUTextureFormat texture_format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
constexpr Uint32 bytes_per_pixel = 4;

/// Ce que la carte prête, rendu avant qu'elle disparaisse.
struct ResourceDeleter {
  SDL_GPUDevice* device{};

  void operator()(SDL_GPUTexture* texture) const noexcept {
    SDL_ReleaseGPUTexture(device, texture);
  }
  void operator()(SDL_GPUTransferBuffer* buffer) const noexcept {
    SDL_ReleaseGPUTransferBuffer(device, buffer);
  }
  void operator()(SDL_GPUFence* fence) const noexcept { SDL_ReleaseGPUFence(device, fence); }
};
template <class Resource>
using Owned = std::unique_ptr<Resource, ResourceDeleter>;

struct SurfaceDeleter {
  void operator()(SDL_Surface* surface) const noexcept { SDL_DestroySurface(surface); }
};

/// Une vraie simulation du départ de la mire, ses commandes soumises à l'instant 0, sans aucun pas
/// ; puis la même suite que pour la fenêtre : caméra, disques, listes de dessin.
void draw_lists(const TestCard& card) {
  command::Simulation simulation{card.setup, 1};
  for (const command::Command& command : card.commands) {
    simulation.submit(core::Instant{}, command);
  }
  const Camera camera{card.setup.space.size(), card.image_size};
  std::vector<Disk> disks;
  prepare_disks(simulation.world().particles(), card.setup.max_initial_energy, camera, disks);
  draw_scene(*ImGui::GetBackgroundDrawList(), camera, card.setup.space.size(), disks);
}

/// Écrit ces pixels, rangés par lignes depuis le haut : rouge, vert, bleu, et un octet sans usage.
/// SDL écrit un format sans transparence en BMP de 24 bits à en-tête BITMAPINFOHEADER.
void save_image(void* pixels, int width, int height, const std::string& file) {
  const std::unique_ptr<SDL_Surface, SurfaceDeleter> surface{SDL_CreateSurfaceFrom(
      width, height, SDL_PIXELFORMAT_RGBX32, pixels, width * static_cast<int>(bytes_per_pixel))};
  require_sdl(surface != nullptr, "de préparer l'image");
  require_sdl(SDL_SaveBMP(surface.get(), file.c_str()), "d'écrire « " + file + " »");
}

}  // namespace

std::string draw_test_card(const std::string& file) {
  // « offscreen » passe avant SDL_VIDEO_DRIVER : sans lui, il faudrait un écran.
  SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen", SDL_HINT_OVERRIDE);
  const VideoSession video;
  const Device device = create_device();
  const ResourceDeleter deleter{device.get()};

  const TestCard card = test_card();
  const auto width = static_cast<Uint32>(card.image_size.x);
  const auto height = static_cast<Uint32>(card.image_size.y);

  SDL_GPUTextureCreateInfo texture_info{};
  texture_info.type = SDL_GPU_TEXTURETYPE_2D;
  texture_info.format = texture_format;
  texture_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
  texture_info.width = width;
  texture_info.height = height;
  texture_info.layer_count_or_depth = 1;
  texture_info.num_levels = 1;
  const Owned<SDL_GPUTexture> texture{SDL_CreateGPUTexture(device.get(), &texture_info), deleter};
  require_sdl(texture != nullptr, "de créer l'image sur la carte");

  SDL_GPUTransferBufferCreateInfo buffer_info{};
  buffer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
  buffer_info.size = width * height * bytes_per_pixel;
  const Owned<SDL_GPUTransferBuffer> buffer{SDL_CreateGPUTransferBuffer(device.get(), &buffer_info),
                                            deleter};
  require_sdl(buffer != nullptr, "de réserver de quoi relire l'image");

  ImGuiSession imgui{device.get(), texture_format, nullptr};
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = {card.image_size.x, card.image_size.y};
  io.DeltaTime = 1.0F / 60.0F;
  imgui.begin_frame();
  draw_lists(card);
  ImGui::Render();

  SDL_GPUCommandBuffer* const commands = SDL_AcquireGPUCommandBuffer(device.get());
  require_sdl(commands != nullptr, "de parler à la carte");
  render_frame(commands, texture.get());

  SDL_GPUTextureRegion region{};
  region.texture = texture.get();
  region.w = width;
  region.h = height;
  region.d = 1;
  SDL_GPUTextureTransferInfo transfer{};
  transfer.transfer_buffer = buffer.get();
  SDL_GPUCopyPass* const copy = SDL_BeginGPUCopyPass(commands);
  require_sdl(copy != nullptr, "de relire l'image");
  SDL_DownloadFromGPUTexture(copy, &region, &transfer);
  SDL_EndGPUCopyPass(copy);

  const Owned<SDL_GPUFence> fence{SDL_SubmitGPUCommandBufferAndAcquireFence(commands), deleter};
  require_sdl(fence != nullptr, "d'envoyer le dessin à la carte");
  // Avant la barrière, les pixels ne sont pas garantis.
  SDL_GPUFence* const awaited = fence.get();
  require_sdl(SDL_WaitForGPUFences(device.get(), true, &awaited, 1), "d'attendre la carte");

  void* const pixels = SDL_MapGPUTransferBuffer(device.get(), buffer.get(), false);
  require_sdl(pixels != nullptr, "de lire les pixels");
  save_image(pixels, static_cast<int>(width), static_cast<int>(height), file);
  SDL_UnmapGPUTransferBuffer(device.get(), buffer.get());
  return describe(device.get());
}

}  // namespace alife::viewer
