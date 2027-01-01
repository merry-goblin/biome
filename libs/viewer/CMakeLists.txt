# SPDX-License-Identifier: MIT
#
# Logique du visualiseur (ADR-0057), sans SDL ni Dear ImGui : compilée et testée partout.
alife_add_brick(viewer LAYER 4 DEPENDS core spatial world command)
