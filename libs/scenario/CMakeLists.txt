# SPDX-License-Identifier: MIT
alife_add_brick(scenario COUCHE 3 DEPENDS core spatial metrics world command)

# toml++ (find_package à la racine) : privé, donc absent de ce que voient les briques et les
# applications qui emploient celle-ci. Sa cible porte ses propres réglages : n'en ajouter aucun
# (T0.12 ; fiche de référence « TOML - lire un fichier avec tomlplusplus », section 1).
target_link_libraries(alife_scenario PRIVATE tomlplusplus::tomlplusplus)
