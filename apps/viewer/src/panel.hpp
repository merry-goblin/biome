// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include "alife/core/time.hpp"
#include "alife/viewer/frame.hpp"
#include "alife/viewer/time_control.hpp"

namespace alife::viewer {

/// Le petit panneau : date du monde, vitesse demandée et obtenue, images par seconde, nombre de
/// disques dessinés, puis les lignes de `reminder`. `summary` : les dernières images résumées.
/// `fixed` : il ne se replie ni ne se déplace.
///
/// Ses textes évitent les signes que la police intégrée n'a pas : œ, ’, –, —, … et →.
void draw_panel(core::Instant now, const TimeControl& control, const FrameSummary& summary,
                std::size_t disk_count, std::span<const std::string_view> reminder, bool fixed);

}  // namespace alife::viewer
