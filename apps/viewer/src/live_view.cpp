// SPDX-License-Identifier: MIT
#include "live_view.hpp"

#include <SDL3/SDL.h>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <optional>
#include <span>
#include <string_view>

#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/viewer/camera.hpp"
#include "alife/viewer/disks.hpp"
#include "alife/viewer/frame.hpp"
#include "alife/viewer/time_control.hpp"
#include "alife/world/particles.hpp"
#include "panel.hpp"
#include "scene.hpp"
#include "window.hpp"

namespace alife::viewer {

namespace {

using std::chrono::microseconds;

/// Pas demandés par la flèche droite, et avec Maj (fiche T1.2, question 3).
constexpr std::int64_t single_step = 1;
constexpr std::int64_t many_steps = 100;

/// Images par seconde et vitesse obtenue sont résumées sur cette durée.
constexpr microseconds summary_period{500'000};

/// Attente entre deux tours quand rien n'est dessiné : rien d'autre ne ralentirait la boucle.
constexpr Uint32 idle_delay_ms = 10;

// Au plus 25 caractères par ligne : à la taille de départ, le panneau tient alors à gauche du monde
// sans le cacher. Les chiffres de draw_panel s'y tiennent aussi, sauf la date à partir de 10 000 s.
constexpr std::array<std::string_view, 7> command_reminder{
    "Espace : pause, reprise", "Flèche droite : un pas", "Maj + droite : 100 pas",
    "Haut, bas : vitesse",     "Molette : approcher",    "Glisser : déplacer la vue",
    "C : cadrer le monde"};
constexpr std::array<std::string_view, 2> measurement_reminder{"Mesure en cours",
                                                               "Fermeture automatique"};

microseconds real_time() {
  return std::chrono::duration_cast<microseconds>(
      std::chrono::steady_clock::now().time_since_epoch());
}

core::Vec2<float> from_imgui(ImVec2 v) noexcept {
  return {v.x, v.y};
}

}  // namespace

LiveView::LiveView(Window& window, const world::Setup& setup, Use use)
    : window_{window},
      use_{use},
      simulation_{setup, 1},
      world_size_{setup.space.size()},
      full_energy_{setup.max_initial_energy},
      control_{setup.movement_period},
      camera_{setup.space.size(), {1.0F, 1.0F}} {}  // la taille de l'image se lit à chaque image

TimeControl& LiveView::control() noexcept {
  return control_;
}

std::size_t LiveView::disk_count() const noexcept {
  return disks_.size();
}

bool LiveView::run(const FrameObserver& observer) {
  const RealClock clock = real_time;
  std::optional<FrameTimes> shown;  // la dernière image montrée ; sa durée n'est pas encore connue
  microseconds start = clock();
  while (window_.process_events()) {
    const microseconds now = clock();
    const microseconds elapsed = now - start;
    start = now;
    if (shown) {
      shown->total = elapsed;
      record(*shown);
      if (!observer(*shown)) {
        return true;
      }
      shown.reset();
    }

    if (!window_.is_drawable()) {  // le monde continue, sans image
      advance_frame(control_, simulation_, elapsed, clock);
      SDL_Delay(idle_delay_ms);
      continue;
    }

    window_.begin_frame();
    camera_.resize(from_imgui(ImGui::GetIO().DisplaySize));
    if (use_ == Use::Commands) {
      follow_commands();
    }
    FrameTimes times;
    const std::int64_t world_before = simulation_.world().now().microseconds();
    times.simulation = advance_frame(control_, simulation_, elapsed, clock);
    times.world_microseconds = simulation_.world().now().microseconds() - world_before;

    const microseconds preparation_start = clock();
    draw();
    times.preparation = clock() - preparation_start;

    if (window_.show_frame()) {
      shown = times;
    } else {
      SDL_Delay(idle_delay_ms);
    }
  }
  return false;
}

void LiveView::follow_commands() {
  const ImGuiIO& io = ImGui::GetIO();
  if (!io.WantCaptureKeyboard) {
    if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) {
      control_.toggle_pause();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) {  // répété tant que la touche est tenue
      control_.request_steps(simulation_.world().now(), io.KeyShift ? many_steps : single_step);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, false)) {
      control_.faster();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, false)) {
      control_.slower();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_C, false)) {
      camera_.fit();
    }
  }

  // Le déplacement reçu dans l'image du clic l'a précédé : il ne compte pas. Un glissement commencé
  // hors du panneau continue s'il passe dessus.
  if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
    dragging_ = !io.WantCaptureMouse;
  } else if (dragging_) {
    camera_.drag(from_imgui(io.MouseDelta));
  }
  dragging_ = dragging_ && ImGui::IsMouseDown(ImGuiMouseButton_Left);

  if (!io.WantCaptureMouse && io.MouseWheel != 0.0F && ImGui::IsMousePosValid()) {
    camera_.zoom(static_cast<double>(io.MouseWheel), from_imgui(io.MousePos));
  }
}

void LiveView::draw() {
  prepare_disks(simulation_.world().particles(), full_energy_, camera_, disks_);
  draw_scene(*ImGui::GetBackgroundDrawList(), camera_, world_size_, disks_);
  const bool measuring = use_ == Use::Measurement;
  const std::span<const std::string_view> reminder =
      measuring ? std::span<const std::string_view>{measurement_reminder}
                : std::span<const std::string_view>{command_reminder};
  draw_panel(simulation_.world().now(), control_, summary_, disks_.size(), reminder, measuring);
  ImGui::Render();
}

void LiveView::record(const FrameTimes& times) {
  recent_.push_back(times);
  recent_total_ += times.total;
  if (recent_total_ >= summary_period) {
    summary_ = summarize(recent_);
    recent_.clear();
    recent_total_ = {};
  }
}

}  // namespace alife::viewer
