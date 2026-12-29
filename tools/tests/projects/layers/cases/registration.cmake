# SPDX-License-Identifier: MIT
# Interface A, garanties : propriétés globales ALIFE_BRICKS et ALIFE_BRICK_LAYER_<nom>.
declare(base LAYER 0)
declare(storey LAYER 2 DEPENDS base)
get_property(_bricks GLOBAL PROPERTY ALIFE_BRICKS)
get_property(_base_layer GLOBAL PROPERTY ALIFE_BRICK_LAYER_base)
get_property(_storey_layer GLOBAL PROPERTY ALIFE_BRICK_LAYER_storey)
message(STATUS "ESSAI briques=[${_bricks}] base=[${_base_layer}] storey=[${_storey_layer}]")
if(TARGET alife::base AND TARGET alife::storey AND TARGET alife_base AND TARGET alife_storey)
  message(STATUS "ESSAI cibles=presentes")
endif()
