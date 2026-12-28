# SPDX-License-Identifier: MIT
# Interface A : vérifications 4 et 5 enchaînées dépendance par dépendance
# (haut viole la règle des couches avant que fantome ne soit examinée).
declare(haut COUCHE 2)
declare(bas COUCHE 1 DEPENDS haut fantome)
