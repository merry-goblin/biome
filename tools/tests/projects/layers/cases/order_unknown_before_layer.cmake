# SPDX-License-Identifier: MIT
# Interface A : vérifications 4 et 5 enchaînées dépendance par dépendance
# (ghost est examinée avant high).
declare(high LAYER 2)
declare(low LAYER 1 DEPENDS ghost high)
