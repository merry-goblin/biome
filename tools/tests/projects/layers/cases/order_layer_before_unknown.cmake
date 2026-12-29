# SPDX-License-Identifier: MIT
# Interface A : vérifications 4 et 5 enchaînées dépendance par dépendance
# (high viole la règle des couches avant que ghost ne soit examinée).
declare(high LAYER 2)
declare(low LAYER 1 DEPENDS high ghost)
