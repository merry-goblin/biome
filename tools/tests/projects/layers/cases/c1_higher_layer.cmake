# SPDX-License-Identifier: MIT
# C1 : low (couche 0) dépend de high (couche 1).
declare(high LAYER 1)
declare(low LAYER 0 DEPENDS high)
