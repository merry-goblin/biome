# SPDX-License-Identifier: MIT
#
# Déclaration des briques, par couche croissante. Une brique ne peut dépendre
# que de briques déjà déclarées au-dessus d'elle.

# Couche 0 — Fondations
add_subdirectory(core)
add_subdirectory(spatial)
add_subdirectory(sched)
add_subdirectory(metrics)

# Couche 3 — Monde
add_subdirectory(world)
add_subdirectory(command)
add_subdirectory(scenario)

# Couche 4 — Logique des applications
add_subdirectory(viewer)
