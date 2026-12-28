# SPDX-License-Identifier: MIT
# Interface A, garanties : propriétés globales ALIFE_BRICKS et ALIFE_BRICK_COUCHE_<nom>.
declare(socle COUCHE 0)
declare(etage COUCHE 2 DEPENDS socle)
get_property(_bricks GLOBAL PROPERTY ALIFE_BRICKS)
get_property(_base_layer GLOBAL PROPERTY ALIFE_BRICK_COUCHE_socle)
get_property(_storey_layer GLOBAL PROPERTY ALIFE_BRICK_COUCHE_etage)
message(STATUS "ESSAI briques=[${_bricks}] socle=[${_base_layer}] etage=[${_storey_layer}]")
if(TARGET alife::socle AND TARGET alife::etage AND TARGET alife_socle AND TARGET alife_etage)
  message(STATUS "ESSAI cibles=presentes")
endif()
