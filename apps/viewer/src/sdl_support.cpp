// SPDX-License-Identifier: MIT
#include "sdl_support.hpp"

#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>
#include <string_view>

namespace alife::viewer {

void require_sdl(bool succeeded, std::string_view action) {
  if (!succeeded) {
    throw std::runtime_error("impossible " + std::string{action} + " : " + SDL_GetError());
  }
}

VideoSession::VideoSession() {
  SDL_SetHint(SDL_HINT_ASSERT, "abort");
  require_sdl(SDL_Init(SDL_INIT_VIDEO), "de démarrer la vidéo");
}

VideoSession::~VideoSession() {
  SDL_Quit();
}

}  // namespace alife::viewer
