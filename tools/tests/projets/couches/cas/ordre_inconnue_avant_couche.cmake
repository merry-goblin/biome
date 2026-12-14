# SPDX-License-Identifier: MIT
# Interface A : vérifications 4 et 5 enchaînées dépendance par dépendance
# (fantome est examinée avant haut).
declarer(haut COUCHE 2)
declarer(bas COUCHE 1 DEPENDS fantome haut)
