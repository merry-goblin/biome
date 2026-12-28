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
- `particles.hpp`, dans `libs/world/include/alife/world/` : `ParticleWorld`, `Setup`, `Parameters`, `Particle`, `Response`, `Rejection`.
- Ordre à chaque instant : les commandes de cet instant (par [[command]], entre deux avancements), puis les systèmes **mesure** (`measurement`), **mouvement** (`movement`) et **échange** (`exchange`). Sans registre, pas de mesure.
- Un réservoir paie les particules ajoutées et reçoit l'énergie des particules retirées : le total ne change jamais, aux arrondis près.
- Il est gardé après le palier 0, pour distinguer une faute de la machine d'une faute de la biologie (question 4 de la fiche).

**Spécification détaillée** : tranche T0.11 de [[Palier 0 - Fondations]].

## Comment marche le monde de particules
*Description pour un développeur ([[ADR-0053 Synthèses techniques et repères dans le code]]). Exemple suivi : le scénario d'acceptation, `scenarios/p0/particles.toml`. Les noms sont ceux d'après [[T0.18 - Noms en anglais, C++ et formats]] ; les phrases restent en français.*

**Pourquoi.** Plus tard, l'énergie ira du soleil aux plantes, puis aux animaux. Une erreur de signe en créerait : des animaux survivraient grâce à une nourriture qui n'existe pas, et l'évolution en serait faussée ([[Flux énergie et matière]]). On vérifie donc la comptabilité, et le calcul à plusieurs threads, sur un monde trivial avant d'y mettre du vivant.

**Données et départ.** 400 particules sur 30 × 30 m, en tore : ce qui sort d'un côté rentre de l'autre. Chacune a un identifiant, une position, une vitesse (chaque axe entre −1 et 1 m/s) et une énergie (0 à 4 J), tirés au sort d'après la graine. Un réservoir garde le reste des 2 000 J.

**Règles.** À chaque instant, dans cet ordre :
1. **Mesure**, toutes les 10 ms.
2. **Mouvement**, toutes les 10 ms, sur chaque axe : `v = (1 − a) × v + a × c`, ramenée entre −`max_speed` et `max_speed`, puis `position = position + v × 0,01 s`. `c` est tiré au sort entre −`max_speed` et `max_speed` ; par défaut, `a` (l'agitation) vaut 0,1 et `max_speed` 1 m/s.
3. **Échange**, toutes les 20 ms, entre deux particules à 1 m ou moins (`exchange_range`). i donne à j :
   `q = exchange_fraction × (Ei − Ej) / (1 + le plus grand des deux nombres de voisines)`, avec `exchange_fraction` à 0,5. Une quantité négative va dans l'autre sens. Toutes les énergies lues sont celles d'avant l'échange.
   *Exemple* : deux particules isolées à 8 J et 4 J ont chacune une voisine ; q = 0,5 × 4 / 2 = 1 J, donc 7 J et 5 J.
   La division empêche une particule très entourée de donner plus qu'elle n'a.

**Événements du scénario.** À 0,505 s, une particule de 300 J est ajoutée, payée par le réservoir. À 1 s, la portée passe à 1,5 m. À 1,5 s, la particule 1 est retirée, et son énergie retourne au réservoir. À 1,75 s, l'agitation passe à 0,5.

**Contrôle.** À chaque mesure, réservoir + particules = 2 000 J, à 10⁻¹² près en relatif : les nombres à virgule arrondissent. Et aucune particule hors du monde. **Ce que cela ne prouve pas** : un monde figé remplirait aussi ces deux critères. Les états de référence et les tests ci-dessous vérifient le mouvement et l'échange.

**Choix de l'architecte.** La note du palier disait « marche aléatoire » et « échange proportionnel à la différence ». Le reste a été choisi en T0.11 : la division par le nombre de voisines (seul choix soumis à Alexandre) ; la vitesse limitée axe par axe, donc jusqu'à 1,41 m/s en diagonale ; les valeurs par défaut ; un échange deux fois moins fréquent que le mouvement ; ni sinus ni exponentielle, pour que Linux et Windows donnent les mêmes chiffres.

**Dans le code** (depuis `biome/`)
```
main.cpp → run_command_line                  lit la commande et le scénario
 └ run_all_seeds                             une graine par thread
    └ run_seed                               charge les événements, avance, juge les critères
       └ Simulation::advance_to              s'arrête à chaque événement daté
          └ ParticleWorld::advance_to
             └ Scheduler                     measurement, movement, exchange, selon leurs périodes
```
| Quoi | Fichier | Fonction |
|---|---|---|
| Règles et contrat, commentés | `libs/world/include/alife/world/particles.hpp` | au-dessus de `advance_to` |
| État : particules triées par identifiant, réservoir, réglages | `libs/world/src/state.hpp` | `State` |
| Assemblage : quels systèmes, à quelles périodes | `libs/world/src/particles.cpp` | constructeur d'`Impl` |
| Mouvement | `libs/world/src/movement.cpp` | `change`, `MovementSystem::apply` |
| Échange | `libs/world/src/exchange.cpp` | `ExchangeSystem::prepare`, `resolve` |
| Réservoir | `libs/world/src/particles.cpp` | `add`, `remove` |
| Contrôle | `libs/world/src/measurement.cpp` | `MeasurementSystem::prepare`, `resolve` |
| Une graine, du début au verdict | `libs/scenario/src/execution.cpp` | `run_seed` |
| Les graines en parallèle | `apps/headless/src/campaign.cpp` | `run_all_seeds` |

- **En parallèle** : un système a trois phases ([[sched]]). `prepare` lit l'état et calcule des intentions, par lots, sur plusieurs threads. `resolve` les applique dans un seul thread, dans un ordre fixe. `apply` écrit par lots, chacun dans ses propres éléments.
- **Pour l'échange** : `prepare` trouve les voisines avec la grille de [[spatial]], puis calcule les quantités, par lots de 64 particules, sans toucher aux énergies ; `resolve` les transfère. Le résultat ne dépend donc pas du nombre de threads.
- **Tests**, dans `libs/world/tests/` : `test_movement.cpp` et `test_exchange.cpp` comparent à des tables calculées à la main (tables M et Q de [[T0.11 - Monde de particules, commandes, rejeu]]) ; `test_reference.cpp` compare le monde, pas à pas, à une version naïve écrite à part (`naive_reference.hpp`), puis à lui-même avec 1, 2, 8 et 16 threads.

**Tests clés.** Principalement des **tests de scénario** (voir [[Stratégie de tests]]), plus des tests d'intégration ciblés sur la résolution des conflits.
