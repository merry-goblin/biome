// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

// Ligne de commande de biome-viewer (tranche T1.2). Mode d'emploi : « apps/viewer/README.md ».
//
//   biome-viewer                    regarder 400 particules
//   biome-viewer --measure          mesurer la fluidité avec 11 000 disques
//   biome-viewer --image <fichier>  dessiner la mire dans un fichier BMP, sans fenêtre
//   biome-viewer --help

namespace alife::viewer {

// Codes de sortie ; 0, 2 et 4 ont le même sens que pour biome-headless. 3 est pris par Windows.
inline constexpr int code_passed = 0;
inline constexpr int code_rejected = 2;  ///< arguments refusés
inline constexpr int code_error = 4;     ///< erreur en cours de route
inline constexpr int code_no_gpu = 5;    ///< aucune carte utilisable, même logicielle

enum class Mode : std::uint8_t { Window, Measure, Image, Help };

struct Options {
  Mode mode{Mode::Window};
  std::string image{};  ///< fichier à écrire, en UTF-8 ; pour Mode::Image seulement

  friend bool operator==(const Options&, const Options&) = default;
};

/// Arguments refusés. what() : la raison, en français, en UTF-8 ; elle cite l'argument en cause.
class OptionsRejected : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

/// Lit les arguments, sans le nom du programme. Ils sont en UTF-8, sous Windows aussi :
/// <SDL3/SDL_main.h> les donne ainsi, et SDL attend ses noms de fichiers de même. Lève
/// OptionsRejected pour un argument inconnu (un scénario, par exemple : il faudra T1.3), un fichier
/// absent ou vide après --image, ou plus d'un mode, le même deux fois compris. À la place du
/// fichier, un mot qui commence par « -- » est une option : le fichier manque (« ./--x » pour un
/// fichier de ce nom). S'il y a plusieurs fautes, la première dans l'ordre des arguments.
[[nodiscard]] Options parse_options(std::span<const char* const> arguments);

/// Aide affichée par --help ; cite les trois options.
[[nodiscard]] std::string_view help_text() noexcept;

}  // namespace alife::viewer
