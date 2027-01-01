// SPDX-License-Identifier: MIT
#pragma once

#include <SDL3/SDL_gpu.h>
#include <memory>
#include <stdexcept>
#include <string>

// La carte graphique, par SDL GPU : Direct3D 12 sous Windows, Vulkan sous Linux. Fiches :
//   « conception/08 Références/Visualiseur - compléments pour T1.2.md »
//   « conception/08 Références/Visualiseur - SDL3, Dear ImGui, ImPlot.md »

namespace alife::viewer {

/// Aucune carte utilisable, même logicielle. what() : la raison donnée par SDL.
class NoGpu : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

struct DeviceDeleter {
  void operator()(SDL_GPUDevice* device) const noexcept { SDL_DestroyGPUDevice(device); }
};
using Device = std::unique_ptr<SDL_GPUDevice, DeviceDeleter>;

/// La carte que SDL choisit. La vidéo de SDL doit être démarrée. Lève NoGpu s'il n'y en a pas.
[[nodiscard]] Device create_device();

/// « <nom de la carte>, par <interface graphique> ».
[[nodiscard]] std::string describe(SDL_GPUDevice* device);

}  // namespace alife::viewer
