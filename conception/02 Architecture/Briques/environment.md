---
tags: [brique]
couche: 2
dépend_de: [core, fields]
statut: à spécifier
palier: 1
---
# environment

**But.** Produire les conditions climatiques au fil du temps écologique.

**Versions successives.** Cycle jour/nuit minimal au palier 1, environnement complet au palier 2.

**Responsabilités**
- Variables : rayonnement, température, précipitations, humidité, **vent** ([[ADR-0039 Vent]]).
- Cartes de sol : roche mère, texture et profondeur ([[ADR-0033 Texture et profondeur du sol]]) ; eau de surface et dépressions ([[ADR-0037 Eau de surface et soif]]).
- Régime de perturbations en option : propagation du feu sur le maillage, tempêtes ([[ADR-0036 Feu et tempêtes]]).
- Chaque variable est une **composition** : valeur de base + cycles (jour, année) + bruit stochastique tiré de la graine aléatoire + événements scriptés (sécheresse, vague de froid, changement progressif).
- Alimentation des champs : la pluie fait monter l'eau du sol, l'évaporation la fait baisser, etc.
- pH du sol : carte de roche mère et pouvoir tampon, lessivage en option (palier 2, [[ADR-0031 Acidité du sol]]).

**Invariants**
- Reproductible pour une graine et un scénario donnés.

**Tests clés**
- Période et amplitude des cycles conformes.
- Enchaînement des événements scriptés.
- Bilan d'eau cohérent.

Voir [[Modèle - Environnement]].
