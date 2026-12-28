# Scénarios

Un scénario est une expérience écrite d'avance dans un fichier TOML : d'où part le monde, ce qui lui arrive et quand, combien de temps il tourne, avec quelles graines aléatoires, et **ce qu'on exige de lui**. `biome-headless` l'exécute et rend un verdict (mode d'emploi : `apps/headless/README.md`).

| Dossier | Contenu |
|---|---|
| `seeds/` | jeux de graines nommés, partagés par les scénarios |
| `p0/`, puis `p1/`… | scénarios d'acceptation d'un palier : ce qu'il doit savoir faire, avec ses vingt graines |
| `reference/` | états finaux attendus des scénarios de palier, système par système (« États de référence ») |
| `selfcheck/` | deux scénarios témoins, qui vérifient `biome-headless` lui-même : `pass.toml`, dont tous les critères sont remplis, doit donner « réussi » ; `fail.toml`, qui contient exprès des critères impossibles à remplir, doit donner « échoué » |
| `vitesse/` | scénarios chronométrés par `tools/campagne.py`, qui ne jugent pas le monde |
| `rapports/` | rapports de campagne versionnés (seul dossier qui n'est pas gelé après une porte) |

Deux scénarios de ces dossiers n'ont jamais le même `name`.

Les clés, leurs valeurs et les métriques sont en anglais ; les textes restent en français (ADR-0054), et les dossiers `vitesse/` et `rapports/` gardent leur nom pour l'instant. Un scénario d'avant la tranche T0.18, écrit avec des clés en français (`nom`, `duree_s`, `[monde]`…), est refusé : les messages citent les noms inconnus, avec leur ligne. Ancien et nouveau nom de chacun : partie « Formats » de `conception/08 Références/Noms français-anglais.md`.

## Exemple
```toml
[scenario]
name = "exemple"
duration_s = 5
seeds = "reference_20"          # ou une liste : [1, 2, 3]

[world]
type = "particles"
size_m = [30, 30]
total_energy_j = 1000

[initial_population]
count = 200
max_energy_j = 4

[[events]]                      # autant de blocs que d'événements
time_s = 2.5
type = "add_particle"
position_m = [15, 15]
energy_j = 3

[[events]]
time_s = 4
type = "set_parameter"
parameter = "agitation"
value = 0.5

[[criteria]]                    # autant de blocs que de critères
metric = "total_energy"
condition = "equal_to"
value = 1000
relative_tolerance = 1e-12

[[criteria]]
metric = "particles"
condition = "at_least"
value = 201
at_s = 3
min_seed_fraction = 0.95
```

## Règles générales
- **Rien n'est ignoré.** Une clé inconnue, une valeur du mauvais type ou hors de ses bornes est une erreur, citée avec sa ligne ; toutes sont dites d'un coup.
- **L'unité est à la fin du nom** de la clé : `_s` secondes, `_m` mètres, `_m_s` mètres par seconde, `_j` joules.
- **Le temps** est celui du monde (« neuronal »), en secondes depuis le début. Une durée ou une date est un nombre entier de microsecondes : six décimales au plus, 10⁹ s au plus. Il n'y a pas encore de date en jours, ni de date de départ : aucun monde ne lit le calendrier.
- **Un nombre réel** s'écrit `4`, `4.0` ou `4e0`, jamais avec une virgule : c'est le même nombre. Au-delà d'une quinzaine de chiffres, il est arrondi au plus proche, même écrit sans point (`9007199254740993` devient 9007199254740992). **Un nombre entier** s'écrit sans point, et n'est jamais arrondi. `nan` et `inf` sont refusés partout.
- **Bornes comprises**, sauf mention.
- Le fichier est en UTF-8, en TOML 1.0 : une table `{ … }` tient sur une ligne, sans virgule finale.

## Clés, pour tout monde
| Clé | Valeur | Par défaut | Sens |
|---|---|---|---|
| `scenario.name` | minuscules sans accent, chiffres, `_` ; une lettre d'abord ; 64 caractères au plus ; pas un nom réservé par Windows (`con`, `prn`, `aux`, `nul`, `com1` à `com9`, `lpt1` à `lpt9`) | obligatoire | nom du dossier de résultats |
| `scenario.duration_s` | durée, plus que 0 | obligatoire | l'état final est mesuré et jugé |
| `scenario.seeds` | nom d'un jeu, ou liste d'entiers de 0 à 2⁶³ − 1, tous différents, au moins un | obligatoire | une simulation par graine |
| `world.type` | `"particles"`, le seul pour l'instant | obligatoire | décide des clés de `world`, `initial_population` et `events` |
| `events.time_s` | date, de 0 à la durée | obligatoire | instant exact où l'événement a lieu ; à date égale, ordre du fichier |
| `events.type` | voir plus bas | obligatoire | |
| `criteria.metric` | nom d'une série mesurée par le monde | obligatoire | |
| `criteria.condition` | `"at_least"`, `"at_most"` ou `"equal_to"` | obligatoire | voir « Critères » |
| `criteria.value` | réel | obligatoire | |
| `criteria.relative_tolerance` | réel de 0 à 1, pour `equal_to` seulement | 0 | |
| `criteria.at_s` | date d'une mesure, de 0 à la durée | à tout instant | ne juge que cette mesure |
| `criteria.min_seed_fraction` | réel, plus que 0 et au plus 1 | 1 | part des graines qui doivent remplir le critère |

Les sections `scenario` et `world` et un critère au moins sont obligatoires ; `initial_population` et `events` sont facultatifs.

**Jeu de graines** : `seeds = "reference_20"` désigne le fichier `seeds/reference_20.toml`, cherché à côté du scénario, puis dans chaque dossier parent. Il contient une seule clé, `seeds = [ … ]`. Même forme de nom que `scenario.name`.

## Critères
Une série de mesures est jugée graine par graine, puis la proportion de graines décide.

| Condition | Remplie par une graine si, pour chaque mesure jugée |
|---|---|
| `at_least` (au moins) | mesure ≥ `value` |
| `at_most` (au plus) | mesure ≤ `value` |
| `equal_to` (constant à) | \|mesure − `value`\| ≤ `relative_tolerance` × \|`value`\| ; sans tolérance, égalité exacte |

- Sans `at_s`, **toutes** les mesures comptent, de la date 0 à la fin comprise.
- Une mesure qui n'est pas un nombre (NaN), signe d'un calcul faux, fait échouer.
- Un événement que le monde refuse (retirer une particule qui n'existe pas) fait échouer le scénario, quels que soient ses critères.

## Clés du monde de particules (`type = "particles"`)
Un monde factice, sans biologie, qui sert à vérifier la machine (`libs/world/include/alife/world/particles.hpp`).

| Clé | Valeur | Par défaut |
|---|---|---|
| `world.size_m` | `[largeur, hauteur]`, chacune de 0,001 à 1 000 000 | obligatoire |
| `world.topology` | `"torus"` (tore : ce qui sort d'un côté rentre par l'autre) ou `"walls"` (murs : les particules y rebondissent) | `"torus"` |
| `world.total_energy_j` | de 0 à 10¹⁰⁰ ; particules et réservoir | obligatoire |
| `world.max_speed_m_s` | de 0 à 1 000 000 | 1 |
| `world.agitation` | de 0 à 1 | 0,1 |
| `world.exchange_range_m` | de 0 à 1 000 000 | 1 |
| `world.exchange_fraction` | de 0 à 1 | 0,5 |
| `world.movement_period_s` | durée, plus que 0 ; `duration_s` en est un multiple | 0,01 |
| `world.exchange_period_s` | durée, plus que 0 | 0,02 |
| `initial_population.count` | entier de 0 à 1 000 000 | obligatoire dans sa section |
| `initial_population.max_energy_j` | de 0 à 10¹⁰⁰ ; `count` × `max_energy_j` ne dépasse pas `total_energy_j` | obligatoire dans sa section |

Sans section `initial_population`, le monde commence vide.

Deux arrondis à connaître, tous deux ceux du monde :
- **Longueurs, positions et vitesses** y sont gardées avec 7 chiffres environ. Une position est arrondie, puis jugée : sur un côté de 8 m, `7.9999999999` devient 8, donc dehors en tore ; `8.0000000001` devient 8 aussi, donc permis entre des murs.
- **`count` × `max_energy_j`** se compare à `total_energy_j` tel que la machine le calcule : 3 particules de `0.1` dépassent `0.3`, d'un cheveu. Laisser un peu de marge, ou choisir des nombres ronds.

| `events.type` | Autres clés |
|---|---|
| `add_particle` | `position_m` : `[x, y]` dans le monde (en tore, le côté lui-même est dehors) ; `velocity_m_s` : `[x, y]`, chacune de −1 000 000 à 1 000 000, `[0, 0]` par défaut ; `energy_j` : de 0 à 10¹⁰⁰, payée par le réservoir |
| `remove_particle` | `particle` : son numéro, entier de 1 à 2⁶³ − 1 ; celles du départ sont numérotées à partir de 1, les suivantes à la suite |
| `set_parameter` | `parameter` : `"max_speed_m_s"`, `"agitation"`, `"exchange_range_m"` ou `"exchange_fraction"` ; `value` : mêmes bornes que la clé de `world` |

Séries mesurées, à chaque `movement_period_s` : `total_energy` (J, réservoir et particules), `reservoir_energy` (J), `particles` (leur nombre), `particles_outside_world` (nombre de particules hors du monde, toujours 0 si le mouvement est juste).

## États de référence
Le **hash final** d'une graine résume tout l'état du monde à la fin : un seul chiffre qui change le change. `reference/hashes-linux.toml` et `reference/hashes-windows.toml` disent celui qu'on attend, pour chaque graine de chaque scénario de palier. Si l'un d'eux change, la simulation n'est plus la même, au dernier chiffre près, même si tous ses critères sont encore remplis.

```toml
# Un commentaire dit quand, avec quel compilateur et quelle bibliothèque C ces états ont été obtenus.
[p0_particles]
1 = "0x0123456789abcdef"
2 = "0x…"
```
Une seule table par scénario, sous son `name` ; une ligne par graine, toujours dans une table. Rien d'autre qu'une ligne vide ou un commentaire entier.

- **Qui compare** : la CI, à chaque passage (test `headless:acceptation`) ; `tools/campagne.py`, sur un ordinateur.
- **Un fichier par système** : un même résultat sous Linux et sous Windows n'est pas exigé (ADR-0025), seulement constaté, en comparant les deux fichiers.
- **Un état a changé, et la tranche ne l'avait pas annoncé** : c'est une régression. On ne touche pas à la référence, on cherche la cause.
- **La tranche change la simulation exprès** : elle l'annonce à sa porte, avec les deux fichiers de référence parmi ses `porte2_exceptions`, et Alexandre le valide. Après l'implémentation, le test échoue et affiche la table obtenue : la recopier dans le fichier de son système. Celle de Windows se lit dans le journal de la CI.
- **Quels scénarios** : seulement ceux dont le calcul n'emploie que des opérations à l'arrondi fixé par la norme (+ − × ÷, racine carrée, reste d'une division, conversions). C'est le cas des particules. Un monde qui appelle `sin` ou `exp` changerait d'état à chaque mise à jour de la bibliothèque C, sans qu'aucune erreur soit commise : pas de table pour lui (ADR-0052).

## Étages d'exécution
Voir `conception/04 Méthode/Stratégie de tests.md`.

| Étage | Quand | Quoi |
|---|---|---|
| Fumée | à chaque PR, avec les tests | les témoins ; `p0/particles.toml` avec 1, 2, 8 et 16 threads |
| Campagne | à la main, sur un ordinateur : `python tools/campagne.py` | tous les scénarios de palier, la vitesse, l'historique (`tools/README.md`) |
| Acceptation de palier | à la fin d'un palier | une campagne, et son rapport dans `rapports/` |
