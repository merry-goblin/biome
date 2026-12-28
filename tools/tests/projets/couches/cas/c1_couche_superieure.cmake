# SPDX-License-Identifier: MIT
# C1 : bas (couche 0) dépend de haut (couche 1).
declare(haut COUCHE 1)
declare(bas COUCHE 0 DEPENDS haut)
