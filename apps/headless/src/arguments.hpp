// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <filesystem>
#include <span>
#include <string_view>

namespace alife::headless {

/// Ce que demande la ligne de commande.
struct Request {
  bool help{false};  ///< alors, rien d'autre
  std::filesystem::path scenario{};
  std::filesystem::path output{"runs"};
  bool replace{false};
  std::size_t parallel_seeds{1};
  std::size_t threads_per_seed{1};
};

/// Lève RequestRejected.
[[nodiscard]] Request parse_arguments(std::span<const char* const> arguments);

/// Ce qu'affiche --aide.
[[nodiscard]] std::string_view help_text();

}  // namespace alife::headless
