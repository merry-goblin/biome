// SPDX-License-Identifier: MIT
// Ligne de commande de biome-viewer (tranche T1.2, C10). Le vrai programme est essayé par
// « apps/viewer/tests/test_command_line.py ».

#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/viewer/options.hpp"
#include "viewer_helpers.hpp"

namespace {

using alife::viewer::help_text;
using alife::viewer::Mode;
using alife::viewer::Options;
using alife::viewer::OptionsRejected;
using alife::viewer::parse_options;

using Words = std::vector<std::string>;

Options parse(const Words& words) {
  std::vector<const char*> arguments;
  for (const std::string& word : words) {
    arguments.push_back(word.c_str());
  }
  return parse_options(arguments);
}

/// Message du refus ; « accepté » s'il n'y en a pas, « autre erreur » pour un autre type.
std::string rejection(const Words& words) {
  try {
    static_cast<void>(parse(words));
  } catch (const OptionsRejected& error) {
    return error.what();
  } catch (...) {
    return "autre erreur";
  }
  return "accepté";
}

bool cites(const std::string& message, std::string_view word) {
  return message != "accepté" && message != "autre erreur" &&
         message.find(word) != std::string::npos;
}

}  // namespace

TEST_CASE("C10 T1.2 - les quatre modes", "[viewer][options][C10]") {
  CHECK(parse({}) == Options{Mode::Window, ""});
  CHECK(parse({"--measure"}) == Options{Mode::Measure, ""});
  CHECK(parse({"--help"}) == Options{Mode::Help, ""});
  CHECK(parse({"--image", "mire.bmp"}) == Options{Mode::Image, "mire.bmp"});
  // Le nom du fichier passe octet pour octet : accents, espaces, dossiers.
  CHECK(parse({"--image", "été à Biome/mire n° 1.bmp"}) ==
        Options{Mode::Image, "été à Biome/mire n° 1.bmp"});
  CHECK(parse({"--image", "./--measure"}) == Options{Mode::Image, "./--measure"});
}

TEST_CASE("C10 T1.2 - argument inconnu refuse et cite", "[viewer][options][C10]") {
  for (const char* const word :
       {"--vitesse", "--Measure", "measure", "scenarios/p0/particles.toml", "été.toml"}) {
    CAPTURE(word);
    for (const Words& words : {Words{word}, Words{"--measure", word}, Words{word, "--help"},
                               Words{"--image", "mire.bmp", word}}) {
      const std::string message = rejection(words);
      CAPTURE(message);
      CHECK(cites(message, word));
    }
  }
}

TEST_CASE("C10 T1.2 - fichier absent ou vide", "[viewer][options][C10]") {
  for (const Words& words : {Words{"--image"}, Words{"--image", ""}}) {
    const std::string message = rejection(words);
    CAPTURE(words.size(), message);
    CHECK(cites(message, "--image"));
  }
}

TEST_CASE("C10 T1.2 - une option ne sert pas de fichier", "[viewer][options][C10]") {
  for (const char* const word : {"--measure", "--help", "--image", "--mire.bmp", "--"}) {
    const std::string message = rejection({"--image", word});
    CAPTURE(word, message);
    CHECK(cites(message, "--image"));
  }
}

TEST_CASE("C10 T1.2 - la premiere faute est dite", "[viewer][options][C10]") {
  for (const Words& words : {Words{"--premier", "--second"}, Words{"--premier", "--image"},
                             Words{"--premier", "--help", "--help"}}) {
    const std::string message = rejection(words);
    CAPTURE(message);
    CHECK(cites(message, "--premier"));
  }
  // Le second mode vient avant l'argument inconnu.
  const std::string message = rejection({"--measure", "--help", "--second"});
  CAPTURE(message);
  CHECK((cites(message, "--measure") || cites(message, "--help")));
  CHECK_FALSE(cites(message, "--second"));
}

TEST_CASE("C10 T1.2 - deux modes refuses", "[viewer][options][C10]") {
  const std::vector<Words> modes{{"--measure"}, {"--help"}, {"--image", "mire.bmp"}};
  for (const Words& first : modes) {
    for (const Words& second : modes) {
      Words words = first;
      words.insert(words.end(), second.begin(), second.end());
      const std::string message = rejection(words);
      CAPTURE(first[0], second[0], message);
      CHECK((cites(message, first[0]) || cites(message, second[0])));
    }
  }
}

TEST_CASE("C10 T1.2 - l aide cite les trois options", "[viewer][options][C10]") {
  const std::string help{help_text()};
  for (const char* const option : {"--measure", "--image", "--help"}) {
    CAPTURE(option);
    CHECK(help.find(option) != std::string::npos);
  }
}
