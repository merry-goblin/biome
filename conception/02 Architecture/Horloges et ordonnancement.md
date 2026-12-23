---
tags: [architecture, temps]
statut: validé
---
# Horloges et ordonnancement

## Le problème
Un cerveau neurophysiologique impose un pas d'environ **1 ms**. On ne peut pas l'accélérer comme la pousse d'une plante. Si une journée durait vraiment 86 400 s de temps neuronal, l'écologie serait inobservable.

## La solution : deux temps et plusieurs horloges
- **Temps neuronal** : le temps vécu des animaux (neurones, mouvements, perception).
- **Temps écologique** : le temps des plantes, du climat, de la croissance, de la digestion et du vieillissement.
- **Facteur de compression K** : `1 s neuronale = K s écologiques`.
  Exemple : une journée de 86 400 s écologiques vécue en 180 s neuronales donne K = 480.
- K est un **paramètre de simulation**, pas une constante du code.
- Le **calendrier** se règle par la durée d'un jour (en temps neuronal) et le nombre de jours par an. Valeurs initiales : **jour de 4 min (K = 360), année de 24 jours**. Voir [[ADR-0019 Calendrier compressé]].
- Il y a donc **deux facteurs de compression** : K pour le jour, et le **facteur annuel** f_an = 365 / jours par an (≈ 15) pour l'année. La conversion des énergies et des taux biologiques suit [[ADR-0029 Échelle du temps et des processus]].
- **Sous-cyclage** : le cerveau est enregistré sur l'horloge du corps et avance en interne de N pas neuronaux, entité par entité, sans synchronisation entre threads (ses entrées ne changent qu'au pas du corps).

| Horloge | Pas indicatif | Systèmes |
|---|---|---|
| Neuronale | 0,25 à 0,5 ms (1 ms en neurone ponctuel) | [[neuro]] |
| Corps | 10 à 20 ms neuronales (2 à 4 ms avec des corps articulés) | physique ([[biomech]]), sens et motricité de [[fauna]] |
| Physiologie lente | ~1 s neuronale | digestion, faim, croissance et vieillissement des animaux |
| Plantes | quelques secondes neuronales | [[flora]] |
| Champs | ~1 s neuronale | diffusion dans [[fields]] |
| Climat | plus lent encore | [[environment]] |

Conséquence assumée : un animal vit une « journée » en quelques minutes de temps neuronal et doit manger plusieurs fois par jour écologique. Il vit plusieurs saisons et apprend pendant des heures de temps neuronal, ce qui est plausible biologiquement. Voir [[ADR-0003 Compression du temps écologique]].

## Pré-croissance de la végétation
Sans animaux, aucun neurone ne tourne : la simulation avance au rythme de l'horloge des plantes, en quelques minutes par siècle simulé. Un scénario fait d'abord pousser la végétation seule, sauvegarde l'instantané, puis introduit les animaux.

## Accélération
Le bouton « accélérer » ne change rien aux modèles : il fait tourner la boucle aussi vite que le matériel le permet, sans attendre l'horloge murale. Le mode sans interface ([[Applications]]) tourne toujours à vitesse maximale.

## Déterminisme et parallélisme
- **Temps compté en microsecondes entières** (64 bits), jamais en flottant.
- **Le pas n d'une horloge commence à n × période**, sans décalage : toutes les horloges commencent un pas à l'instant 0 ([[T0.7 - Temps, calendrier, hash]]).
- **Double tampon** : on lit l'état `t` et on écrit l'état `t+1`.
- **Parallélisme par lots d'entités**, avec un ordre de fusion fixé par identifiant d'entité.
- **Résolution des conflits** en phase séquentielle ou par partage proportionnel, toujours dans un ordre stable.
- **Un flux aléatoire par entité, par usage et par pas**, dérivé aussi de la graine globale ([[ADR-0024 Aléatoire à compteur]]). Le résultat ne dépend donc pas de l'ordre d'exécution des threads. Un usage appartient à un seul système, donc à une seule horloge : deux horloges peuvent avoir le même numéro de pas sans confondre leurs tirages.
- Un test vérifie que le hash de l'état après N pas est identique avec 1, 2, 8 et 16 threads. Voir [[Stratégie de tests]].
