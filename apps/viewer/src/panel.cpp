// SPDX-License-Identifier: MIT
#include "panel.hpp"

#include <cstddef>
#include <imgui.h>
#include <span>
#include <string>
#include <string_view>

#include "alife/core/time.hpp"
#include "alife/viewer/frame.hpp"
#include "alife/viewer/time_control.hpp"
#include "text.hpp"

namespace alife::viewer {

namespace {

void line(std::string_view text) {
  ImGui::TextUnformatted(text.data(), text.data() + text.size());
}

/// Deux décimales, puis aucune à partir de × 100 : la ligne garde 25 caractères au plus. Le seuil
/// est celui de la valeur affichée : 99,996 s'écrirait « 100,00 ».
std::string reached_speed(double speed) {
  return "Vitesse obtenue : × " + decimal(speed, speed < 99.995 ? 2 : 0);
}

}  // namespace

void draw_panel(core::Instant now, const TimeControl& control, const FrameSummary& summary,
                std::size_t disk_count, std::span<const std::string_view> reminder, bool fixed) {
  const float margin = ImGui::GetFontSize();
  ImGui::SetNextWindowPos({margin, margin}, ImGuiCond_FirstUseEver);
  const ImGuiWindowFlags fixed_flags =
      fixed ? ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove : ImGuiWindowFlags_None;
  if (ImGui::Begin("Biome", nullptr, ImGuiWindowFlags_AlwaysAutoResize | fixed_flags)) {
    line("Date du monde : " + decimal(core::to_duration(now).value(), 2) + " s");
    line(control.paused() ? "Pause" : "Vitesse : " + speed_text(control.speed()));
    line(reached_speed(summary.world_speed));
    line("Images par seconde : " + decimal(summary.frames_per_second, 0));
    line("Durée médiane : " + decimal(summary.median_ms, 1) + " ms");
    line("Disques dessinés : " + std::to_string(disk_count));
    ImGui::Separator();
    for (const std::string_view text : reminder) {
      line(text);
    }
  }
  ImGui::End();
}

}  // namespace alife::viewer
