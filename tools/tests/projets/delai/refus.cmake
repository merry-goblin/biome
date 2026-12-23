# SPDX-License-Identifier: MIT
#
# Vérification des arguments de alife_add_brick sans projet (T0.17, interface D,
# critère C3) :
#   cmake -DBIOME_RACINE=<dépôt> "-DESSAI_ARGUMENTS=COUCHE;0;DELAI_TESTS;0" -P refus.cmake
# La brique « patiente » est enregistrée d'avance. Le script s'arrête donc
# toujours sur un code : celui de la première vérification en échec, et
# [ALIFE-DOUBLON], qui suit celle du délai, quand les arguments sont acceptés.
cmake_minimum_required(VERSION 3.25)

list(APPEND CMAKE_MODULE_PATH "${BIOME_RACINE}/cmake")
include(AlifeBrick)

set_property(GLOBAL PROPERTY ALIFE_BRICK_COUCHE_patiente 0)
alife_add_brick(patiente ${ESSAI_ARGUMENTS})
