# SPDX-License-Identifier: MIT
#
# Vérification des arguments de alife_add_brick sans projet (T0.17, interface D,
# critère C3) :
#   cmake -DBIOME_ROOT=<dépôt> "-DTRIAL_ARGUMENTS=LAYER;0;TEST_TIMEOUT;0" -P rejection.cmake
# La brique « patient » est enregistrée d'avance. Le script s'arrête donc
# toujours sur un code : celui de la première vérification en échec, et
# [ALIFE-DUPLICATE], qui suit celle du délai, quand les arguments sont acceptés.
cmake_minimum_required(VERSION 3.25)

list(APPEND CMAKE_MODULE_PATH "${BIOME_ROOT}/cmake")
include(AlifeBrick)

set_property(GLOBAL PROPERTY ALIFE_BRICK_LAYER_patient 0)
alife_add_brick(patient ${TRIAL_ARGUMENTS})
