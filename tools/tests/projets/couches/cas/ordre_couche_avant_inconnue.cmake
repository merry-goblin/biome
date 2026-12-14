# SPDX-License-Identifier: MIT
# Interface A : vérifications 4 et 5 enchaînées dépendance par dépendance
# (haut viole la règle des couches avant que fantome ne soit examinée).
declarer(haut COUCHE 2)
declarer(bas COUCHE 1 DEPENDS haut fantome)
