---
tags: [brique]
couche: 3
dépend_de: [core, spatial, fields, sched, metrics, genetics, metabolism, neuro, neurodev, bodydev, biomech, environment, flora, fauna, interactions]
statut: en cours
palier: 0
---
# world

**But.** Composer l'écosystème. C'est la seule brique qui connaît l'ensemble.

**Responsabilités**
- Registre des entités, création et destruction.
- Enregistrement des systèmes dans [[sched]].
- Appel de [[interactions]] (ombrage, broutage, prédation, résolution des conflits).
- Cycle matière morte → nutriments.
- Émission des métriques.

**Invariants**
- Invariants globaux de [[Flux énergie et matière]].
- Déterminisme.

**Livré au palier 0** ([[T0.11 - Monde de particules, commandes, rejeu]]) : le **monde de particules**, factice et sans biologie, qui vérifie le déterminisme, la conservation et le rejeu. Il ne dépend que de `core`, `spatial`, `sched` et `metrics` ; la liste en tête de note est la cible.
- `particules.hpp`, dans `libs/world/include/alife/world/` : `MondeParticules`, `Depart`, `Parametres`, `Particule`, `Reponse`, `Refus`.
- Ordre à chaque instant : les commandes de cet instant (par [[command]], entre deux avancements), puis les systèmes **mesure**, **mouvement** et **échange**. Sans registre, pas de mesure.
- Un réservoir paie les particules ajoutées et reçoit l'énergie des particules retirées : le total ne change jamais, aux arrondis près.
- Il est gardé après le palier 0, pour distinguer une faute de la machine d'une faute de la biologie (question 4 de la fiche).

**Spécification détaillée** : tranche T0.11 de [[Palier 0 - Fondations]].

## Comment marche le monde de particules
*Description pour un développeur ([[ADR-0053 Synthèses techniques et repères dans le code]]). Exemple suivi : le scénario d'acceptation, `scenarios/p0/particules.toml`. Les noms du code, en français, changeront avec T0.18.*

**Pourquoi.** Plus tard, l'énergie ira du soleil aux plantes, puis aux animaux. Une erreur de signe en créerait : des animaux survivraient grâce à une nourriture qui n'existe pas, et l'évolution en serait faussée ([[Flux énergie et matière]]). On vérifie donc la comptabilité, et le calcul à plusieurs threads, sur un monde trivial avant d'y mettre du vivant.

**Données et départ.** 400 particules sur 30 × 30 m, en tore : ce qui sort d'un côté rentre de l'autre. Chacune a un identifiant, une position, une vitesse (chaque axe entre −1 et 1 m/s) et une énergie (0 à 4 J), tirés au sort d'après la graine. Un réservoir garde le reste des 2 000 J.

**Règles.** À chaque instant, dans cet ordre :
1. **Mesure**, toutes les 10 ms.
2. **Mouvement**, toutes les 10 ms, sur chaque axe : `v = (1 − a) × v + a × c`, ramenée entre −`vitesse_max` et `vitesse_max`, puis `position = position + v × 0,01 s`. `c` est tiré au sort entre −`vitesse_max` et `vitesse_max` ; par défaut, `a` (l'agitation) vaut 0,1 et `vitesse_max` 1 m/s.
3. **Échange**, toutes les 20 ms, entre deux particules à 1 m ou moins (`portee_echange`). i donne à j :
   `q = part_echangee × (Ei − Ej) / (1 + le plus grand des deux nombres de voisines)`, avec `part_echangee` à 0,5. Une quantité négative va dans l'autre sens. Toutes les énergies lues sont celles d'avant l'échange.
   *Exemple* : deux particules isolées à 8 J et 4 J ont chacune une voisine ; q = 0,5 × 4 / 2 = 1 J, donc 7 J et 5 J.
   La division empêche une particule très entourée de donner plus qu'elle n'a.

**Événements du scénario.** À 0,505 s, une particule de 300 J est ajoutée, payée par le réservoir. À 1 s, la portée passe à 1,5 m. À 1,5 s, la particule 1 est retirée, et son énergie retourne au réservoir. À 1,75 s, l'agitation passe à 0,5.

**Contrôle.** À chaque mesure, réservoir + particules = 2 000 J, à 10⁻¹² près en relatif : les nombres à virgule arrondissent. Et aucune particule hors du monde. **Ce que cela ne prouve pas** : un monde figé remplirait aussi ces deux critères. Les états de référence et les tests ci-dessous vérifient le mouvement et l'échange.

**Choix de l'architecte.** La note du palier disait « marche aléatoire » et « échange proportionnel à la différence ». Le reste a été choisi en T0.11 : la division par le nombre de voisines (seul choix soumis à Alexandre) ; la vitesse limitée axe par axe, donc jusqu'à 1,41 m/s en diagonale ; les valeurs par défaut ; un échange deux fois moins fréquent que le mouvement ; ni sinus ni exponentielle, pour que Linux et Windows donnent les mêmes chiffres.

**Dans le code** (depuis `biome/`)
```
main.cpp → executer_commande       lit la commande et le scénario
 └ simuler_les_graines            une graine par thread
    └ executer_graine             charge les événements, avance, juge les critères
       └ Simulation::avancer_jusqua          s'arrête à chaque événement daté
          └ MondeParticules::avancer_jusqua
             └ Ordonnanceur       mesure, mouvement, échange, selon leurs périodes
```
| Quoi | Fichier | Fonction |
|---|---|---|
| Règles et contrat, commentés | `libs/world/include/alife/world/particules.hpp` | au-dessus de `avancer_jusqua` |
| État : particules triées par identifiant, réservoir, réglages | `libs/world/src/etat.hpp` | `Etat` |
| Assemblage : quels systèmes, à quelles périodes | `libs/world/src/particules.cpp` | constructeur d'`Interne` |
| Mouvement | `libs/world/src/mouvement.cpp` | `changer`, `SystemeMouvement::appliquer` |
| Échange | `libs/world/src/echange.cpp` | `SystemeEchange::preparer`, `resoudre` |
| Réservoir | `libs/world/src/particules.cpp` | `ajouter`, `retirer` |
| Contrôle | `libs/world/src/mesure.cpp` | `SystemeMesure::preparer`, `resoudre` |
| Une graine, du début au verdict | `libs/scenario/src/execution.cpp` | `executer_graine` |
| Les graines en parallèle | `apps/headless/src/campagne.cpp` | `simuler_les_graines` |

- **En parallèle** : un système a trois phases ([[sched]]). `preparer` lit l'état et calcule des intentions, par lots, sur plusieurs threads. `resoudre` les applique dans un seul thread, dans un ordre fixe. `appliquer` écrit par lots, chacun dans ses propres éléments.
- **Pour l'échange** : `preparer` trouve les voisines avec la grille de [[spatial]], puis calcule les quantités, par lots de 64 particules, sans toucher aux énergies ; `resoudre` les transfère. Le résultat ne dépend donc pas du nombre de threads.
- **Tests**, dans `libs/world/tests/` : `test_mouvement.cpp` et `test_echange.cpp` comparent à des tables calculées à la main (tables M et Q de [[T0.11 - Monde de particules, commandes, rejeu]]) ; `test_reference.cpp` compare le monde, pas à pas, à une version naïve écrite à part (`reference_naive.hpp`), puis à lui-même avec 1, 2, 8 et 16 threads.

**Tests clés.** Principalement des **tests de scénario** (voir [[Stratégie de tests]]), plus des tests d'intégration ciblés sur la résolution des conflits.
