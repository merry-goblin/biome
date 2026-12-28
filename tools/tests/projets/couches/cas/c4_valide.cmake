# SPDX-License-Identifier: MIT
# C4 : dépendances vers une couche inférieure et vers la même couche, déclarées avant.
declare(socle COUCHE 0)
declare(voisin COUCHE 0 DEPENDS socle)
declare(etage COUCHE 1 DEPENDS socle voisin)
declare(pair COUCHE 1 DEPENDS etage)
declare(sommet COUCHE 4 DEPENDS pair socle)
