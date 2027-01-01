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

}  // namespace

void draw_panel(core::Instant now, const TimeControl& control, const FrameSummary& summary,
                std::size_t disk_count, std::span<const std::string_view> reminder) {
  const float margin = ImGui::GetFontSize();
  ImGui::SetNextWindowPos({margin, margin}, ImGuiCond_FirstUseEver);
  if (ImGui::Begin("Biome", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    line("Date du monde : " + decimal(core::to_duration(now).value(), 2) + " s");
    line(control.paused() ? "Pause" : "Vitesse : " + speed_text(control.speed()));
    line("Vitesse obtenue : × " + decimal(summary.world_speed, 2));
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
