// SPDX-License-Identifier: MIT
#include "application.hpp"

#include <iostream>
#include <span>
#include <stdexcept>
#include <string>

#include "alife/viewer/frame.hpp"
#include "alife/viewer/options.hpp"
#include "alife/viewer/worlds.hpp"
#include "gpu.hpp"
#include "live_view.hpp"
#include "measure.hpp"
#include "test_card_image.hpp"
#include "window.hpp"

namespace alife::viewer {

namespace {

/// Le monde de départ, jusqu'à la fermeture de la fenêtre.
void watch_world() {
  Window window;
  LiveView view{window, starting_world(), LiveView::Use::Commands};
  view.run([](const FrameTimes&) { return true; });
}

void run(const Options& options) {
  switch (options.mode) {
    case Mode::Help:
      std::cout << help_text();
      break;
    case Mode::Window:
      watch_world();
      break;
    case Mode::Scenario:  // squelette (T1.3)
      throw std::runtime_error("ouvrir un scénario : non implémenté");
    case Mode::Measure:
      std::cout << measure_smoothness();
      break;
    case Mode::Image: {
      const std::string gpu = draw_test_card(options.image);  // rien n'est affiché s'il échoue
      std::cout << "Carte : " << gpu << '\n';
      break;
    }
  }
}

}  // namespace

int run_application(std::span<const char* const> arguments) {
  try {
    run(parse_options(arguments));
    return code_passed;
  } catch (const OptionsRejected& rejected) {
    std::cerr << "biome-viewer : " << rejected.what() << "\nAide : biome-viewer --help\n";
    return code_rejected;
  } catch (const NoGpu& error) {
    std::cerr << "biome-viewer : aucune carte graphique utilisable : " << error.what() << '\n';
    return code_no_gpu;
  }
}

}  // namespace alife::viewer
