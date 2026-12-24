# SPDX-License-Identifier: MIT
alife_add_brick(sched COUCHE 0 DEPENDS core)

# Threads du système, employés par src/ (T0.9 ; fiche de référence « Threads standard et
# ThreadSanitizer », section 3). PUBLIC : une bibliothèque statique ne se lie pas elle-même, c'est
# l'exécutable final qui reçoit la dépendance. Sans effet avec la glibc de la CI ni avec MSVC, où
# les threads font partie de la bibliothèque C ; nécessaire ailleurs.
find_package(Threads REQUIRED)
target_link_libraries(alife_sched PUBLIC Threads::Threads)
