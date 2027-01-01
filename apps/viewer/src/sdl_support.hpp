// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

// Ce que tous les appels à SDL ont en commun : ses erreurs, et sa durée de vie.

namespace alife::viewer {

/// Lève std::runtime_error si `succeeded` est faux : « impossible <action> : <raison de SDL> ».
/// `action` commence par « de ».
void require_sdl(bool succeeded, std::string_view action);

/// La vidéo de SDL, tant que cet objet existe. Une assertion de SDL arrête alors le programme avec
/// un texte, au lieu d'ouvrir une boîte de dialogue qui attend un clic.
class VideoSession {
 public:
  VideoSession();
  ~VideoSession();

  VideoSession(const VideoSession&) = delete;
  VideoSession& operator=(const VideoSession&) = delete;
  VideoSession(VideoSession&&) = delete;
  VideoSession& operator=(VideoSession&&) = delete;
};

}  // namespace alife::viewer
