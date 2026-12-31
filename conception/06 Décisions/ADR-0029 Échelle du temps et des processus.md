---
tags: [adr]
statut: acceptée
date: 2026-12-11
---
# ADR-0029 Échelle du temps et des processus

> [!note] Acceptée par Alexandre le 2026-12-11, à la porte de la révision du palier 0
> La phrase « À valider avec la révision du palier 0 », ci-dessous, date de la rédaction : la validation est faite ([[Journal de conception]], 2026-12-11).

Complète [[ADR-0019 Calendrier compressé]]. Issue de l'[[Audit 2026-12-10]] (constat A4). À valider avec la révision du palier 0 (elle touche les types de `core`).

## Contexte
Le calendrier comprime le temps **deux fois** : le jour (K = 360 : un jour dure 4 min de temps neuronal) et l'année (24 jours au lieu de 365 : un facteur annuel f_an ≈ 15). Rien ne disait comment convertir une énergie dépensée en temps neuronal dans le bilan écologique, ni comment utiliser des taux biologiques tirés de la littérature.

## Décision
1. **Deux unités de temps distinctes dans `core`** : `SecondeNeuronale` et `SecondeEcologique`. Les additionner ne compile pas ; la conversion passe par K, explicitement.
2. **Tous les bilans d'énergie et de matière sont tenus en temps écologique.** Un coût calculé en temps neuronal (cerveau, mouvement) est converti en multipliant par K : une seconde neuronale d'activité représente K secondes d'activité dans la journée de l'animal. La part de l'énergie dépensée par le cerveau reste ainsi réaliste par rapport à l'entretien.
3. **Chaque processus a une horloge de référence** (neuronale, jour ou année) déclarée dans sa note de modèle :
   | Processus | Référence | Mise à l'échelle |
   |---|---|---|
   | Neurones, mouvement, perception | temps neuronal | aucune |
   | Digestion, faim, entretien des animaux | jour | taux journaliers réels |
   | Croissance, reproduction, vieillissement des plantes | année | taux journaliers × f_an, pour qu'une année simulée produise la croissance d'une année réelle |
   | Croissance et vieillissement des animaux | année | idem |
   | Processus neuronaux lents (mise à l'échelle synaptique, régulation des canaux) | temps neuronal, accéléré | facteur d'accélération déclaré et réglable |
4. **Les paramètres qui dépendent de ces facteurs sont calibrés, pas seulement sourcés** : la fiche de référence donne la valeur réelle, la note de modèle donne la valeur mise à l'échelle et la règle utilisée.
5. **Test d'invariance** : changer la durée du jour en gardant l'année ne change pas les bilans annuels au-delà d'une tolérance.

## Conséquences
- (+) Les bilans restent cohérents ; les valeurs de la littérature restent utilisables par une règle explicite.
- (−) Une journée de plante est « accélérée » d'un facteur 15 : on juge la flore à l'échelle de la saison et de l'année, pas de la journée.
