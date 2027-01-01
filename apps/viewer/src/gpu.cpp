// SPDX-License-Identifier: MIT
#include "gpu.hpp"

#include <SDL3/SDL.h>
#include <string>

namespace alife::viewer {

Device create_device() {
  // Les deux formats des shaders que Dear ImGui fournit compilés. Sans débogage : il fausserait la
  // mesure. Aucune interface graphique imposée (nullptr) : SDL_GPU_DRIVER garde son effet.
  Device device{
      SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXBC, false, nullptr)};
  if (!device) {
    throw NoGpu(SDL_GetError());
  }
  return device;
}

std::string describe(SDL_GPUDevice* device) {
  const char* const name = SDL_GetStringProperty(SDL_GetGPUDeviceProperties(device),
                                                 SDL_PROP_GPU_DEVICE_NAME_STRING, "carte sans nom");
  const char* const driver = SDL_GetGPUDeviceDriver(device);
  return std::string{name} + ", par " + (driver != nullptr ? driver : "une interface inconnue");
}

}  // namespace alife::viewer
