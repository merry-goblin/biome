---
tags: [brique]
couche: 3
dépend_de: [core, spatial, fields, flora, fauna]
statut: à spécifier
palier: 1
---
# interactions

**But.** Calculer les effets que les organismes ont les uns sur les autres, sans que `world` devienne une brique fourre-tout ([[Audit 2026-12-10]], A20).

**Responsabilités**
- Ombrage entre plantes (palier 3 ; repousse simple au palier 1).
- Broutage : une morsure d'herbivore prélève de la biomasse végétale.
- Prédation (palier 8) : une morsure de carnivore inflige des dommages.
- Feu et tempêtes (palier 4, en option) : dommages aux plantes et aux animaux, chutes d'arbres ([[ADR-0036 Feu et tempêtes]]).
- Boire (palier 6) : une morsure sur l'eau libre prélève de l'eau de surface ([[ADR-0037 Eau de surface et soif]]).
- Fruits (palier 7) : une morsure prend d'abord les fruits mûrs ; les graines avalées sont déposées plus loin avec les excréments ([[ADR-0038 Fruits et dispersion par les animaux]]).
- **Protocole des intentions** : les organismes déclarent leurs intentions en phase de préparation ; `interactions` les résout dans un ordre stable (par identifiant) en phase de résolution, avec partage proportionnel quand plusieurs organismes visent la même ressource.

**Hors périmètre.** La composition du monde et la boucle de simulation (c'est [[world]]).

**Invariants**
- Conservation : ce qui est prélevé sur un organisme est exactement ce qui est reçu par un autre, ou part dans la matière morte.
- Résultat indépendant du nombre de threads.

**Tests clés**
- Deux herbivores sur une même plante : partage conforme à la règle, quel que soit l'ordre de traitement.
- Bilans de conservation sur des scènes aléatoires.

**Versions successives.** Version minimale au palier 1 (broutage), ombrage complet au palier 3, feu et tempêtes au palier 4, boire au palier 6, fruits au palier 7, prédation au palier 8.
