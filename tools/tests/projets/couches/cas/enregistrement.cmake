# SPDX-License-Identifier: MIT
# Interface A, garanties : propriétés globales ALIFE_BRICKS et ALIFE_BRICK_COUCHE_<nom>.
declarer(socle COUCHE 0)
declarer(etage COUCHE 2 DEPENDS socle)
get_property(_briques GLOBAL PROPERTY ALIFE_BRICKS)
get_property(_couche_socle GLOBAL PROPERTY ALIFE_BRICK_COUCHE_socle)
get_property(_couche_etage GLOBAL PROPERTY ALIFE_BRICK_COUCHE_etage)
message(STATUS "ESSAI briques=[${_briques}] socle=[${_couche_socle}] etage=[${_couche_etage}]")
if(TARGET alife::socle AND TARGET alife::etage AND TARGET alife_socle AND TARGET alife_etage)
  message(STATUS "ESSAI cibles=presentes")
endif()
