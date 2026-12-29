# SPDX-License-Identifier: MIT
# C4 : dépendances vers une couche inférieure et vers la même couche, déclarées avant.
declare(base LAYER 0)
declare(neighbor LAYER 0 DEPENDS base)
declare(storey LAYER 1 DEPENDS base neighbor)
declare(peer LAYER 1 DEPENDS storey)
declare(top LAYER 4 DEPENDS peer base)
