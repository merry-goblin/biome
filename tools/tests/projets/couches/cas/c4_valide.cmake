# SPDX-License-Identifier: MIT
# C4 : dépendances vers une couche inférieure et vers la même couche, déclarées avant.
declarer(socle COUCHE 0)
declarer(voisin COUCHE 0 DEPENDS socle)
declarer(etage COUCHE 1 DEPENDS socle voisin)
declarer(pair COUCHE 1 DEPENDS etage)
declarer(sommet COUCHE 4 DEPENDS pair socle)
