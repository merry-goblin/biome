// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <filesystem>
#include <span>
#include <string_view>

namespace alife::headless {

/// Ce que demande la ligne de commande.
struct Demande {
  bool aide{false};  ///< alors, rien d'autre
  std::filesystem::path scenario{};
  std::filesystem::path sortie{"runs"};
  bool remplacer{false};
  std::size_t graines_a_la_fois{1};
  std::size_t threads_par_graine{1};
};

/// Lève DemandeRefusee.
[[nodiscard]] Demande lire_arguments(std::span<const char* const> arguments);

/// Ce qu'affiche --aide.
[[nodiscard]] std::string_view texte_d_aide();

}  // namespace alife::headless
