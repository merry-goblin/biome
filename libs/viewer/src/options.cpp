// SPDX-License-Identifier: MIT
#include "alife/viewer/options.hpp"

#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace alife::viewer {

namespace {

std::string quoted(std::string_view word) {
  return "« " + std::string{word} + " »";
}

/// Le fichier qui suit --image, à cette place dans les arguments.
std::string_view image_file(std::span<const char* const> arguments, std::size_t index) {
  if (index >= arguments.size()) {
    throw OptionsRejected("il manque le fichier après « --image »");
  }
  const std::string_view file{arguments[index]};
  if (file.empty()) {
    throw OptionsRejected("le fichier donné après « --image » a un nom vide");
  }
  if (file.starts_with("--")) {
    throw OptionsRejected("il manque le fichier après « --image » : " + quoted(file) +
                          " est une option");
  }
  return file;
}

}  // namespace

Options parse_options(std::span<const char* const> arguments) {
  Options options;
  std::string_view chosen;  // l'option qui a fixé le mode ; vide : aucune
  const auto choose = [&](std::string_view option, Mode mode) {
    if (!chosen.empty()) {
      throw OptionsRejected(quoted(option) + " ne peut pas suivre " + quoted(chosen) +
                            " : une seule option à la fois");
    }
    chosen = option;
    options.mode = mode;
  };
  for (std::size_t index = 0; index < arguments.size(); ++index) {
    const std::string_view word{arguments[index]};
    if (word == "--help") {
      choose(word, Mode::Help);
    } else if (word == "--measure") {
      choose(word, Mode::Measure);
    } else if (word == "--image") {
      choose(word, Mode::Image);
      ++index;
      options.image = image_file(arguments, index);
    } else {
      throw OptionsRejected("argument inconnu : " + quoted(word));
    }
  }
  return options;
}

std::string_view help_text() noexcept {
  return R"(Emploi :
  biome-viewer                    regarder 400 particules
  biome-viewer --measure          mesurer la fluidité avec 11 000 disques (22 s environ)
  biome-viewer --image <fichier>  dessiner la mire dans un fichier BMP, sans fenêtre
  biome-viewer --help             afficher cette aide

Dans la fenêtre :
  Espace                       pause, ou reprise
  flèche droite                met en pause et avance d'un pas de calcul
  Maj + flèche droite          met en pause et avance de 100 pas
  flèche haut, flèche bas      plus vite, moins vite
  molette                      approcher, éloigner, autour de la souris
  glisser, bouton gauche       déplacer la vue
  C                            cadrer le monde entier

Codes de sortie :
  0  tout s'est bien passé
  2  arguments refusés
  4  erreur en cours de route
  5  aucune carte graphique utilisable, même logicielle
)";
}

}  // namespace alife::viewer
