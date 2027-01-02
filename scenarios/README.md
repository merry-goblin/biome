# Scénarios

Un scénario est une expérience écrite d'avance dans un fichier TOML : d'où part le monde, ce qui lui arrive et quand, combien de temps il tourne, avec quelles graines aléatoires, et **ce qu'on exige de lui**. `biome-headless` l'exécute et rend un verdict (mode d'emploi : `apps/headless/README.md`).

| Dossier | Contenu |
|---|---|
| `seeds/` | jeux de graines nommés, partagés par les scénarios |
| `p0/`, puis `p1/`… | scénarios **courts** d'un palier : quelques secondes de calcul, lancés par la CI, qui compare leurs états finaux |
| `p1/long/`… | scénarios **longs** d'un palier : ils jugent le modèle, sur des jours ou des années simulés. Seule une campagne les lancera (à partir de la tranche T1.8) ; les tests vérifient seulement qu'ils se lisent sans faute |
| `reference/` | états finaux attendus des scénarios de palier, système par système (« États de référence ») |
| `selfcheck/` | deux scénarios témoins, qui vérifient `biome-headless` lui-même : `pass.toml`, dont tous les critères sont remplis, doit donner « réussi » ; `fail.toml`, qui contient exprès des critères impossibles à remplir, doit donner « échoué » |
| `speed/` | scénarios chronométrés par `tools/campaign.py`, qui ne jugent pas le monde |
| `rapports/` | rapports de campagne versionnés (seul dossier qui n'est pas gelé après une porte) |

Deux scénarios de ces dossiers n'ont jamais le même `name`.

Les clés, leurs valeurs et les métriques sont en anglais ; les textes restent en français (ADR-0054), et le dossier `rapports/` garde son nom. Un scénario d'avant la tranche T0.18, écrit avec des clés en français (`nom`, `duree_s`, `[monde]`…), est refusé : les messages citent les noms inconnus, avec leur ligne. Ancien et nouveau nom de chacun : partie « Formats » de `conception/08 Références/Noms français-anglais.md`.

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
- **L'unité est à la fin du nom** de la clé : `_s` secondes, `_days` jours, `_m` mètres, `_m_s` mètres par seconde, `_j` joules. `start_day`, en jours, fait exception.
- **Le temps** est celui du monde (« neuronal »), compté depuis le début de la simulation. En secondes : six décimales au plus, 10⁹ s au plus. En jours : voir « Temps en jours ».
- **Un nombre réel** s'écrit `4`, `4.0` ou `4e0`, jamais avec une virgule : c'est le même nombre. Au-delà d'une quinzaine de chiffres, il est arrondi au plus proche, même écrit sans point (`9007199254740993` devient 9007199254740992). **Un nombre entier** s'écrit sans point, et n'est jamais arrondi. `nan` et `inf` sont refusés partout.
- **Bornes comprises**, sauf mention.
- Le fichier est en UTF-8, en TOML 1.0 : une table `{ … }` tient sur une ligne, sans virgule finale.

## Temps en jours
Un jour du monde dure 240 s, une année 24 jours (ADR-0019). Trois clés en secondes ont leur pareille en jours :

| En secondes | En jours | Si aucune des deux n'est écrite |
|---|---|---|
| `scenario.duration_s` | `scenario.duration_days` | erreur, qui cite `duration_s` |
| `events.time_s` | `events.time_days` | erreur, qui cite `time_s` |
| `criteria.at_s` | `criteria.at_days` | critère jugé à tout instant |

- **L'une ou l'autre, jamais les deux** : les deux à la fois sont une erreur, qui cite la clé en jours. D'un bloc à l'autre, on peut les mélanger.
- **Conversion** : 1 jour = 240 000 000 microsecondes. `0.25` fait 60 s, `1.5` fait 360 s. Le résultat doit être un nombre entier de microsecondes : toujours vrai avec sept décimales au plus. Un tiers de jour ne s'écrit donc pas exactement : `0.3333333` fait 79,999992 s.
- **Bornes** : 4 000 000 jours au plus.
- **Une date se compte depuis le début de la simulation**, pas depuis minuit ni depuis le début de l'année, quel que soit `start_day`.
- Les périodes du monde (`movement_period_s`…) restent en secondes.

**Date de départ** : `scenario.start_day`, en jours depuis le début de l'année, de 0 compris à 24 non compris. `0` : minuit, premier jour du printemps ; `0.25` : 6 h du matin, le même jour ; `6` : minuit, premier jour de l'été. Même règle de conversion. Avec `start_day = 0.25`, l'instant `time_days = 1` tombe à 6 h, le lendemain. Le monde de particules ne lit pas le calendrier : pour lui, cette clé ne change que la date affichée par `biome-viewer`, jamais un résultat.

## Clés, pour tout monde
| Clé | Valeur | Par défaut | Sens |
|---|---|---|---|
| `scenario.name` | minuscules sans accent, chiffres, `_` ; une lettre d'abord ; 64 caractères au plus ; pas un nom réservé par Windows (`con`, `prn`, `aux`, `nul`, `com1` à `com9`, `lpt1` à `lpt9`) | obligatoire | nom du dossier de résultats |
| `scenario.duration_s` ou `scenario.duration_days` | durée, plus que 0 | obligatoire, l'une des deux | l'état final est mesuré et jugé |
| `scenario.start_day` | jours, de 0 compris à 24 non compris | 0 | date du calendrier au début de la simulation |
| `scenario.seeds` | nom d'un jeu, ou liste d'entiers de 0 à 2⁶³ − 1, tous différents, au moins un | obligatoire | une simulation par graine |
| `world.type` | `"particles"`, le seul pour l'instant | obligatoire | décide des clés de `world`, `initial_population` et `events` |
| `events.time_s` ou `events.time_days` | date, de 0 à la durée | obligatoire, l'une des deux | instant exact où l'événement a lieu ; à date égale, ordre du fichier |
| `events.type` | voir plus bas | obligatoire | |
| `criteria.metric` | nom d'une série mesurée par le monde | obligatoire | |
| `criteria.condition` | `"at_least"`, `"at_most"` ou `"equal_to"` | obligatoire | voir « Critères » |
| `criteria.value` | réel | obligatoire | |
| `criteria.relative_tolerance` | réel de 0 à 1, pour `equal_to` seulement | 0 | |
| `criteria.at_s` ou `criteria.at_days` | date d'une mesure, de 0 à la durée | à tout instant | ne juge que cette mesure |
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

- Sans `at_s` ni `at_days`, **toutes** les mesures comptent, de la date 0 à la fin comprise.
- Une mesure qui n'est pas un nombre (NaN), signe d'un calcul faux, fait échouer.
- Un événement que le monde refuse (retirer une particule qui n'existe pas) fait échouer le scénario, quels que soient ses critères.

## Clés du monde de particules (`type = "particles"`)
Un monde factice, sans biologie, qui sert à vérifier la machine (`libs/world/include/alife/world/particles.hpp`).

| Clé | Valeur | Par défaut |
|---|---|---|
| `world.size_m` | `[largeur, hauteur]`, chacune de 0,001 à 1 000 000 | obligatoire, sauf avec `profile` |
| `world.profile` | `"mini"` (30 × 30 m), `"standard"` (100 × 100 m) ou `"large"` (250 × 250 m) | aucun |
| `world.topology` | `"torus"` (tore : ce qui sort d'un côté rentre par l'autre) ou `"walls"` (murs : les particules y rebondissent) | `"torus"` |
| `world.total_energy_j` | de 0 à 10¹⁰⁰ ; particules et réservoir | obligatoire |
| `world.max_speed_m_s` | de 0 à 1 000 000 | 1 |
| `world.agitation` | de 0 à 1 | 0,1 |
| `world.exchange_range_m` | de 0 à 1 000 000 | 1 |
| `world.exchange_fraction` | de 0 à 1 | 0,5 |
| `world.movement_period_s` | durée, plus que 0 ; la durée du scénario en est un multiple | 0,01 |
| `world.exchange_period_s` | durée, plus que 0 | 0,02 |
| `initial_population.count` | entier de 0 à 1 000 000 | obligatoire dans sa section |
| `initial_population.max_energy_j` | de 0 à 10¹⁰⁰ ; `count` × `max_energy_j` ne dépasse pas `total_energy_j` | obligatoire dans sa section |

Sans section `initial_population`, le monde commence vide.

**Profil** (ADR-0011) : il donne la taille du monde, à la place de `size_m`. Écrire l'un ou l'autre : les deux sont une erreur, qui cite `profile` ; aucun des deux, une erreur qui cite `size_m`. Pour les particules, un profil ne donne que la taille : leur nombre et leur énergie restent à écrire.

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

- **Qui compare** : la CI, à chaque passage, pour tous les scénarios courts (« Scénarios courts en CI ») ; `tools/campaign.py`, sur un ordinateur.
- **Un scénario long n'a pas de table** (ADR-0058).
- **Un fichier par système** : un même résultat sous Linux et sous Windows n'est pas exigé (ADR-0025), seulement constaté, en comparant les deux fichiers.
- **Un état a changé, et la tranche ne l'avait pas annoncé** : c'est une régression. On ne touche pas à la référence, on cherche la cause.
- **La tranche change la simulation exprès** : elle l'annonce à sa porte, avec les deux fichiers de référence parmi ses `porte2_exceptions`, et Alexandre le valide. Après l'implémentation, le test échoue et affiche la table obtenue : la recopier dans le fichier de son système. Celle de Windows se lit dans le journal de la CI.
- **Quels scénarios** : seulement ceux dont le calcul n'emploie que des opérations à l'arrondi fixé par la norme (+ − × ÷, racine carrée, reste d'une division, conversions). C'est le cas des particules. Un monde qui appelle `sin` ou `exp` changerait d'état à chaque mise à jour de la bibliothèque C, sans qu'aucune erreur soit commise : pas de table pour lui (ADR-0052).

## Scénarios courts en CI
Chaque fichier `p<n>/<fichier>.toml` a son test ctest, sans rien à déclarer :
- `p0/particles.toml` : `headless:acceptation`, dans toutes les configurations, avec 1, 2, 8 et 16 threads ;
- tout autre : `headless:scenario_p<n>_<fichier>`, **en Release seulement** (ADR-0058), avec 1 et 16 threads. Il exige un scénario réussi, le même verdict octet pour octet avec les deux nombres de threads, et les états de référence du système.

Un test réservé à Release est ignoré **sans un mot** si ctest ne sait pas quelle configuration il teste : passer par un preset (`ctest --preset release`), ou ajouter `-C Release`. Le garde-fou `outils:scenarios_courts` vérifie que chaque scénario court est bien dans la liste des deux presets Release.

Ajouter un scénario court, c'est donc ajouter son fichier, et sa table dans les deux fichiers de `reference/`.

## Étages d'exécution
Voir `conception/04 Méthode/Stratégie de tests.md`.

| Étage | Quand | Quoi |
|---|---|---|
| Fumée | à chaque PR, avec les tests | les témoins ; les scénarios courts de chaque palier ; la lecture de tous les scénarios du dépôt |
| Campagne | à la main, sur un ordinateur : `python tools/campaign.py` | tous les scénarios courts, la vitesse, l'historique (`tools/README.md`) |
| Acceptation de palier | à la fin d'un palier | une campagne, et son rapport dans `rapports/` |
