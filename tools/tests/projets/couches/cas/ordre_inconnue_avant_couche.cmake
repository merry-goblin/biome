# SPDX-License-Identifier: MIT
# Interface A : vérifications 4 et 5 enchaînées dépendance par dépendance
# (fantome est examinée avant haut).
declare(haut COUCHE 2)
declare(bas COUCHE 1 DEPENDS fantome haut)
