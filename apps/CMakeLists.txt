# SPDX-License-Identifier: MIT
#
# Applications (couche 4). À venir : app-neurolab au palier 5.
add_subdirectory(headless)

# Visualiseur, sur demande (ADR-0057) : il apporte SDL3, Dear ImGui et ImPlot.
if(BIOME_BUILD_VIEWER)
  add_subdirectory(viewer)
endif()
