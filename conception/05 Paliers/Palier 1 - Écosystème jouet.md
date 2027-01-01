---
tags: [palier]
statut: validé le 2026-12-30 ; T1.1 terminée le 2027-01-01 ; T1.2 livrée le 2027-01-01
palier: 1
---
# Palier 1 — Écosystème jouet et visualiseur

Spécification écrite le 2026-12-30, d'après la [[Feuille de route]] (P1). Elle tient compte des réponses données par Alexandre le même jour (« Questions et réponses »). Décisions : ADR 0055 à 0058.

## Synthèse pour Alexandre

**Ce que fait le palier.** Des plantes et des herbivores sont simulés ; une application permet de les regarder vivre et d'agir sur eux. Les plantes rétrécissent quand on les broute, puis repoussent, le jour seulement. Les animaux voient des couleurs, vont vers le vert, broutent, sont aveugles la nuit, font des petits, meurent de faim ou de vieillesse. Leur nombre monte et retombe tous les 23 jours simulés environ, presque une année du calendrier, soit moins d'une minute à pleine vitesse en petit monde (estimation). Un clic montre les réserves d'un animal, ce qu'il voit et ce qu'il décide. Chaque pièce sera remplacée plus tard derrière la même interface.

**Ce que dit mon prototype jetable** (20 graines, 120 jours, 30 × 30 m ; détails et limites : « L'essai »)

| Règles | Graines avec survivants | Remontées de la population | Naissances par graine |
|---|---|---|---|
| Celles retenues : aveugles la nuit | 20 sur 20 | 4 à 6 | 75 à 116 |
| Aveugles jour et nuit | 20 sur 20 | 0 à 3 | 46 à 66 |
| Plantes broutables jusqu'au bout | **0 sur 20** | 0 ou 1 | 7 à 11 |

**Des animaux toujours aveugles survivent aussi** : la persistance ne prouve pas que la vision marche. Le critère CP6 s'en charge.

### Comment ça marche
**Pourquoi.** Avant d'ajouter de la vraie biologie, il faut une énergie comptée juste sur des années simulées et une population qui oscille sans disparaître. Sinon, on ne saura pas si un effondrement vient du modèle ou d'une faute de calcul.

**Départ** (profil `mini`). 990 plantes fixes, placées au hasard (1,1 par m²), à 40 à 80 % de leur maximum. 12 herbivores, réserve à moitié pleine, âgés de 0 à la moitié de leur vie. Trois comptes d'énergie : soleil, chaleur, matière morte. Il est minuit. Un jour dure 240 s du monde, une année 24 jours.

**Règles**, dans leur ordre de passage au même instant. Les 1 à 4 passent toutes les secondes, les autres toutes les 20 ms.
1. **Mesure.**
2. **Pousse** : `ΔB = r × L × B × (1 − B/K) × Δt`, avec B la biomasse, r = 1 par jour, K = 200 kJ. La lumière `L` est nulle la nuit ; de 6 h à 18 h, `L = 12 × x × (1 − x)`, x allant de 0 à 1 : 3 à midi, 1 en moyenne sur 24 h. Rayon visible : 0,25 m × √(B/K). Couleur : du brun au vert selon B/K.
3. **Entretien et mort** : 800 kJ par jour. Réserve à 0 : mort de faim. Durée de vie dépassée (tirée entre 24 et 72 jours) : mort de vieillesse, et le reste va à la matière morte.
4. **Naissance** : à 12 jours et 1 600 kJ au moins, un animal paie 1 000 kJ ; 800 vont au petit, 200 en chaleur.
5. **Corps** : 1 m/s et 3 radians/s au plus. À fond, marcher coûte 400 kJ par jour, tourner ou mordre 40 chacun.
6. **Broutage** : 10 kJ/s pris à la plante sous la bouche (à 10 cm près), dont la moitié assimilée ; le reste va à la matière morte. **Les derniers 10 % d'une plante ne se mangent pas.** Si la demande dépasse ce qui reste, chaque animal reçoit la même proportion de la sienne.
7. **Sens et cerveau B0**, en dernier : 7 rayons sur 120°, portée 5 m, rendent proximité et couleur. **Quand `L` = 0, ils ne rendent rien** ; le goût, lui, reste. Au-dessus de 95 % de 2 000 kJ, le maximum, l'animal s'arrête. Sinon il mord. Tant que la plante sous sa bouche garde plus de 15 % de son maximum, il reste dessus. Ensuite il marche vers le rayon au meilleur produit vert × proximité, sans regarder un vert sous 20 % ; s'il n'y en a pas, il erre au hasard. La nuit, un animal affamé erre donc jusqu'à marcher sur une plante, puis y reste tant qu'elle a du goût ; il broute à la même vitesse que le jour. Le corps obéit au pas suivant.

**Exemple à refaire à la main.** Midi, une plante à 100 kJ, un animal immobile à 1 000 kJ qui broute 1 s.
- Plante : + 1/240 × 3 × 100 × (1 − 100/200) = +0,625, puis −10, soit **90,625 kJ**.
- Animal : +5 assimilés, −800/240 = −3,333 d'entretien, −40/240 = −0,167 pour mordre, soit **1 001,5 kJ**.
- Matière morte +5 ; chaleur +3,5. Total : 1 100,625, soit les 1 100 du départ et les 0,625 du soleil. ✓

L'animal gagne 1,5 kJ/s en broutant et en perd 5,2 en marchant : il doit brouter plus des trois quarts du temps. Trop d'animaux, donc des plantes rases et la faim ; peu d'animaux, donc une prairie qui repousse : de là vient l'oscillation ([[Dynamique plantes-herbivores]]).

**Contrôle.** Plantes + animaux + chaleur + matière morte − soleil = total du départ, aux arrondis près. Cela ne prouve pas qu'une formule est juste, ni qu'un flux est dans le bon compte. Vingt graines réussies ne prouvent pas non plus qu'une extinction est impossible, et rien ici n'est mesuré dans la nature.

**Choix faits sans te demander** : toutes les valeurs ci-dessus (E5 les fixera), et :
- *Plantes* : ni mort, ni semis, ni ombre ; elles peuvent se chevaucher ; rayon et couleur mis à jour chaque seconde, pour ne refaire l'index qu'à ce rythme.
- *Animaux* : ils ne se voient ni ne se heurtent ; un petit naît adulte, sur place, copie exacte, tourné à l'opposé du parent ; la vie tirée au sort évite que toute une génération meure le même jour.
- *Vision* : devant seulement ; une plante cache celles de derrière, et l'animal ne voit pas celle où il se tient. Le passage du jour à la nuit est net : on voit aussi bien à l'aube qu'à midi. Pas d'odorat, qui attend [[fields]] : écart avec ADR-0027.
- *B0* : il cherche toujours à pleine vitesse, mord aussi en marchant, et veut toujours se reproduire. Il lâche à 15 %, avant la limite de 10 %, pour ne pas s'attarder sur des miettes ; il ignore sous 20 %, pour ne pas revenir aussitôt sur la plante qu'il vient de lâcher.
- *Énergie* : le coût de marcher ou de tourner suit le carré de l'effort ; au-delà du maximum de réserve, ce qui est assimilé va à la matière morte, qui ne sert à rien avant le palier 2.
- *Lumière* : jours de 12 h toute l'année ; une parabole, car sans sinus ni exponentielle la CI peut comparer les états finaux ([[ADR-0052 États de référence et campagne sur un ordinateur]], point 3).

**Dans le code** (prévu ; fichiers : « Où ce sera dans le code »)
```
biome-viewer ou biome-headless
 └ EcosystemSimulation::advance_to     s'arrête à chaque commande datée
    └ EcosystemWorld::advance_to       tableaux de plantes et d'animaux, index des plantes
       └ Scheduler                     measurement, growth, physiology, body, grazing, brain
```
En parallèle, par lots : pousse, mouvements, rayons, cerveau. Dans un seul thread, par identifiant : partage, morts, naissances, comptes. Le résultat ne dépend donc pas du nombre de threads.

### Questions et réponses
*Réponses d'Alexandre du 2026-12-30. Les numéros sont ceux des questions posées.*
1. **Comment les herbivores se reproduisent-ils ?** **Seuls** (A), par un petit identique payé en énergie, comme le permet [[ADR-0017 Reproduction animale propre à chaque espèce]].
2. **Si les herbivores s'éteignent ?** **Rien** (A) : c'est un résultat. On peut en rajouter à la main.
3. **Par quoi commence-t-on ?** Choix laissé à Claude : **les outils, puis le visualiseur sur le monde de particules, puis la prairie** (A). On voit quelque chose dès la deuxième tranche.
4. **Que font les animaux la nuit ?** Option nouvelle, d'Alexandre : **ils sont aveugles, et ne dorment pas**. La question du sommeil sera ouverte plus tard, pour son rôle dans l'apprentissage à long terme ([[Questions ouvertes]]).
5. **Quand fait-on E1**, le coût d'un neurone ? Choix laissé à Claude : **entre T1.2 et les réglages E5** (A), car E1 peut corriger la durée du jour, dont ils dépendent.

Sur la CI : le **scénario court ne tourne qu'en Release**, avec 1 et 16 threads. Le reste était excessif ([[ADR-0058 Scénarios courts et longs d'un palier]]).

---

## Objectif
Un premier écosystème complet et simple, qu'on regarde vivre et sur lequel on agit. Il fait travailler ensemble les briques du palier 0 et quatre briques nouvelles, avec des interfaces que les paliers suivants garderont. C'est le jalon « première démo » de la [[Feuille de route]], atteint à la fin du palier.

**Hors périmètre** : sol, eau, odeurs, saisons agissantes (palier 2) ; ombre, semis et mort des plantes, sauvegarde (palier 3) ; génétique, corps physique, neurones (paliers 5 et 6) ; carnivores (palier 8).

## L'essai
Prototype jetable, hors du dépôt, pour vérifier que les règles tiennent ensemble. Ce n'est ni le code du palier, ni une validation ; il pourra servir de point de départ à E5.
- **Règles retenues**, 20 graines, 120 jours, `mini`. « Remontée » : la population atteint 22 animaux après être passée à 14 ou moins. Extrêmes relevés à partir du jour 24.

| Variante | Pas du corps | Survie | Animaux, de… à | Remontées | Naissances |
|---|---|---|---|---|---|
| Règles retenues (tableau de la synthèse) | 100 ms | 20 sur 20 | 5 à 32 | 4 à 6 | 75 à 116 |
| Règles retenues, au pas prévu | 20 ms | 20 sur 20 | 4 à 31 | 4 à 6 | 83 à 115 |
| Vision la nuit aussi, pour comparer | 100 ms | 20 sur 20 | 4 à 37 | 6 à 9 | 126 à 156 |

- **Effet de la nuit** : un tiers de naissances en moins (100 par graine en moyenne, contre 145), et un cycle plus long, 23 jours au lieu de 14. La population moyenne change peu : 17 animaux, contre 18.
- **Animaux aveugles** : le cerveau ne reçoit aucun rayon, ni le jour, ni la nuit.
- **Autres passages**, avec les mêmes règles : monde `standard` et bilan d'énergie sur 240 jours, une seule graine chacun ; K doublé et monde de 20 × 20 m, 20 graines chacun.

## Phénomènes observables
[[ADR-0028 Réalisme jugé sur des phénomènes observables]] : chacun a son mécanisme, et un contrôle où ce mécanisme est coupé.

| # | Ce qu'on voit | Mécanisme | Contrôle |
|---|---|---|---|
| PH1 | Les animaux vont vers les plantes vertes | rayons colorés et réflexe d'approche de B0 | vision coupée jour et nuit : ils errent, et naissent moins (essai : 46 à 66 naissances contre 75 à 116) |
| PH2 | Une plante broutée rétrécit, brunit, puis repousse | broutage, puis croissance logistique à partir de la part non broutable | part non broutable à 0 : la prairie ne revient pas, les animaux disparaissent (essai : 20 graines sur 20) |
| PH3 | La pousse s'arrête la nuit | lumière nulle de 18 h à 6 h | lumière constante de même moyenne pour les plantes : la courbe de biomasse n'a plus de marches |
| PH4 | La population oscille sans s'effondrer | retard entre la nourriture, les naissances et les morts de faim | naissances coupées : la population ne fait que baisser, et s'éteint au plus tard à la fin de la plus longue vie |
| PH5 | Deux animaux sur une plante presque vide se la partagent | partage proportionnel | une scène à deux animaux, comparée au calcul à la main |
| PH6 | La nuit, les animaux ne vont plus vers les plantes ; ceux qui tombent sur une plante y restent | rayons vides quand la lumière est nulle ; goût conservé | vision gardée la nuit : ils continuent d'aller vers le vert, et naissent plus (essai : 126 à 156 naissances contre 75 à 116) |

« Enrichir le milieu déstabilise » n'est pas dans la liste. En doublant K, l'essai donne deux fois plus d'animaux (37 en moyenne) et des oscillations relatives plus faibles : de 17 à 58, au lieu de 5 à 32. E5 le regardera, sans que ce soit exigé.

## Briques

### Créées ou changées
| Brique | Couche | Dépend, à ce palier, de | Contenu |
|---|---|---|---|
| [[environment]] (nouvelle) | 2 | core | lumière d'un instant, d'après le calendrier et la date de départ |
| [[flora]] (nouvelle) | 2 | core | plante, repousse, rayon et couleur visibles |
| [[fauna]] (nouvelle) | 2 | core, spatial | animal, sens, interface du cerveau, B0, énergie, naissance |
| [[interactions]] (nouvelle) | 3 | core, flora, fauna | demandes de broutage et partage |
| [[world]] | 3 | les précédentes, plus sched et metrics | `EcosystemWorld`, à côté du monde de particules, qui ne change pas |
| [[command]] | 3 | core, metrics, world | une `Simulation` par type de monde ; journal dans un fichier |
| [[scenario]] | 3 | core, spatial, metrics, world, command | `world.type = "ecosystem"`, dates en jours, profils |
| `viewer` (nouvelle) | 4 | core, spatial, metrics, world, command, scenario | logique du visualiseur, sans SDL |
| `biome-viewer` (programme) | 4 | viewer, SDL3, Dear ImGui, ImPlot | fenêtre de l'application et dessin |

Les briques de couche 2 donnent des **fonctions de calcul** ; les systèmes, qui savent quand et dans quel ordre, sont dans `world`.

### Où ce sera dans le code
Depuis `biome/`, prévu.

| Quoi | Fichier | Fonction ou type |
|---|---|---|
| Lumière du jour | `libs/environment/include/alife/environment/daylight.hpp` | `daylight` |
| Plante et repousse | `libs/flora/include/alife/flora/plant.hpp` | `Plant`, `grow` |
| Animal, entretien, naissance | `libs/fauna/include/alife/fauna/herbivore.hpp` | `Herbivore`, `metabolize`, `give_birth` |
| Sens et cerveau | `libs/fauna/include/alife/fauna/brain.hpp` | `Senses`, `Activations`, `Brain`, `ReflexBrain` |
| Partage d'une plante | `libs/interactions/include/alife/interactions/grazing.hpp` | `share_grazing` |
| Comptes d'énergie | `libs/world/src/energy_ledger.hpp` | `EnergyLedger` |
| Assemblage et ordre des systèmes | `libs/world/include/alife/world/ecosystem.hpp` | `EcosystemWorld` |

### Citées par les notes, pas créées
| Brique | Palier | En attendant | Pourquoi l'interface tiendra |
|---|---|---|---|
| [[fields]] | 2 | pas d'odorat ni de sol | `Senses` gagnera des entrées ; un cerveau qui ne les lit pas ne change pas |
| [[genetics]] | 3 | réglages d'espèce dans une structure (`PlantTraits`, `HerbivoreTraits`) | le génome produira cette même structure |
| [[metabolism]] | 3 | `EnergyLedger`, privé à `world` | flora et fauna rendent déjà leurs flux au lieu de les appliquer en silence |
| [[neuro]], [[neurodev]] | 5, 6 | B0 dans `fauna` | même `Brain` : des sens en entrée, des activations en sortie |
| [[bodydev]], [[biomech]] | 6 | disque qui tourne et avance | le corps reçoit des activations, pas des positions |
| [[persist]] | 3 | rejeu depuis le départ | sans objet ici |

Les notes de brique gardent leurs dépendances « cibles » ; chacune dira les réelles à la clôture de sa tranche.

### Le cerveau, remplaçable
Esquisse ; l'en-tête exact sera fixé en T1.5.
```cpp
struct RaySample { float proximity; std::array<float, 3> color; };   // 0 : rien ; 1 : contact
struct Senses { std::array<RaySample, 7> rays; float taste; float reserve_fraction; };
struct Activations { float thrust; float turn; float bite; float reproduce; };
class Brain { public: virtual Activations think(const Senses&, core::RandomStream&) = 0; };
```
- Le cerveau ne voit ni le monde, ni les plantes : il reçoit des couleurs et un goût, jamais « nourriture » ([[ADR-0018 Sens et actions initiaux]]).
- `taste` est le vert de ce qui est mordu. Il suit la biomasse à chaque pas, alors que la couleur vue de loin date d'une seconde au plus. B0 lâche une plante à 0,15 et ignore un vert sous 0,2 (règle 7).
- **La nuit** : `world` calcule la lumière avec `environment` et la donne en paramètre à la fonction de `fauna` qui remplit `Senses`. Si elle est nulle, les 7 rayons ont une proximité et une couleur à 0 ; `taste` et `reserve_fraction` ne changent pas. `fauna` ne dépend donc pas d'`environment`, et B0 n'a aucune règle pour la nuit : il erre parce qu'il ne voit rien.
- La reproduction est aussi une activation. B0 la demande toujours ; le corps vérifie l'âge et les réserves.
- Un neurone ajoutera un état propre à chaque animal, et l'horloge fine déjà prévue par `sched`. B0 n'a besoin ni de l'un ni de l'autre. T1.5 dira si l'appel se fait animal par animal ou par lot.

### L'énergie, sans `metabolism`
Règles complètes : [[ADR-0056 Règles et énergie du monde jouet]]. En bref : chaque calcul rend ses flux, avec leur source et leur destination ; `world` les additionne dans trois comptes ; la mesure recompte les stocks et compare. Une quantité prise qui n'a pas été notée se voit donc à la mesure suivante.
Bilans en `double`. Un prélèvement est borné par ce qui est disponible : dans mon premier essai, un arrondi a rendu une plante négative et sa racine carrée a tout arrêté.

### Ordre, horloges, threads
| Priorité | Système | Période | Phases |
|---|---|---|---|
| 0 | `measurement` | 1 s | sommes par lots |
| 10 | `growth` | 1 s | par lots, puis index des plantes dans un seul thread |
| 20 | `physiology` | 1 s | coûts par lots ; morts puis naissances dans un seul thread, par identifiant |
| 30 | `body` | 20 ms | par lots |
| 40 | `grazing` | 20 ms | demandes par lots ; partage dans un seul thread ; prélèvements |
| 90 | `brain` | 20 ms | par lots |

- Le cerveau passe en dernier ([[ADR-0048 Ordre des systèmes et lots de taille fixe]], point 8).
- **Conflit de broutage** : demande totale D, disponible A. Si D ≤ A, chacun a sa demande ; sinon, chacun a sa demande × A/D. L'ordre des identifiants fixe seulement l'ordre des additions.
- Identifiants des petits : attribués dans l'ordre des parents.
- **Aléatoire** : placement, errance et durée de vie ont chacun leur usage ; `Reproduction` s'ajoute à `core::Usage`.

### Comment `Simulation` pilote deux mondes
Report de T0.11, tranché par [[ADR-0055 Une simulation par type de monde]]. `Simulation` devient un modèle C++, `BasicSimulation<World, Command>`. Le code des dates, du journal et du rejeu reste unique. `Simulation` reste le nom de celle des particules, donc les tests du palier 0 ne changent pas ; `EcosystemSimulation` est la nouvelle.

## Les vitesses tiennent-elles ensemble ?
Calendrier d'[[ADR-0019 Calendrier compressé]] : 1 jour = 4 min, 1 an = 24 jours.

| Processus | Calcul | En jours | En temps du monde |
|---|---|---|---|
| Brouter une plante pleine, seul | de 200 à 30 kJ, à 10 kJ/s : B0 la lâche à 15 %, avant la limite de 10 % (20 kJ) | 0,07 | 17 s |
| Mourir de faim, réserve à moitié, en marchant et en mordant dans le vide | 1 000 / 5,17 | 0,8 | 3 min 13 |
| Mourir de faim, réserve à moitié, immobile | 1 000 / 3,33 | 1,25 | 5 min |
| Plante de 10 à 50 % | ln 9 / r | 2,2 | 9 min |
| Plante de 10 à 90 % | 2 × ln 9 / r | 4,4 | 18 min |
| Entre deux petits, au mieux | 1 000 kJ à 1,5 kJ/s | 2,8 | 11 min |
| Devenir adulte | ½ an, comme dans ADR-0019 | 12 | 48 min |
| **Cycle de la population** | observé dans l'essai | **environ 23** (19 à 28 selon la graine) | **environ 1 h 30** |
| Vie | 1 à 3 ans, comme dans ADR-0019 | 24 à 72 | 1 h 36 à 4 h 48 |

L'ordre est le bon : la faim agit avant la repousse, la repousse avant une génération, et un animal vit un à trois cycles. Le cycle dure presque une année (24 jours), mais rien dans ce monde ne dépend de la saison : c'est une coïncidence.

**Une bizarrerie à connaître.** [[ADR-0029 Échelle du temps et des processus]] fait manger les animaux au rythme du **jour** et pousser les plantes au rythme de l'**année**, accéléré par f_an = 365/24 ≈ 15,2. Notre r de 1 par jour correspond donc à 0,066 par jour réel. Conséquence : un mètre carré nourrit environ 15 fois plus d'animaux que dans la réalité. C'est voulu par cet ADR. On ne comparera donc jamais nos densités à celles d'une vraie prairie. Les valeurs de K, de r et de l'entretien n'ont pas de source : elles sont réglées.

**Équilibre attendu.** Au mieux, la prairie produit r × K / 4 = 50 kJ par plante et par jour, soit 49 500 kJ. Un animal a pris 1 911 kJ par jour dans l'essai. Cela donne 26 animaux au plus ; l'essai en montre 17 en moyenne. En `standard`, une graine en montre environ 210, plus que les 50 à 150 d'[[ADR-0011 Taille du monde paramétrable et profils]], donnés comme indicatifs : E5 dira s'il faut changer les règles ou ces effectifs.

## Coût de calcul
**Ce qu'on compte** : un « animal-pas », c'est-à-dire 20 ms de la vie d'un animal (bouger, mordre, 7 rayons, cerveau). Il y en a 240 / 0,02 = 12 000 par jour.

**Combien coûte un animal-pas ?** Deux estimations.
- *Haute, d'après le palier 0.* `speed_crowd` fait 50 000 × 25 = 1,25 million de recherches de voisines en 6,20 s, sur un thread du portable : 4,96 µs chacune. Une recherche compte 15 722 instructions (`scenarios/rapports/palier-0.md`), soit environ 3,2 par nanoseconde. Un rayon en compte 21 583 256 / 10 000 = 2 158 ; sept rayons, 15 100. Cela donne **4,7 µs**. C'est pessimiste : ces rayons-là portaient à 20 m, les nôtres à 5.
- *Basse, d'après l'essai* : 1,3 à 2 µs, plantes comprises, sur la machine des agents. Je retiens **2 µs**. À la revue de T0.19, une machine des agents a mis 5,2 à 5,4 s sur `speed_crowd`, un peu moins que le portable. Le vrai code fera plus de contrôles que l'essai : la vérité est sans doute entre les deux.

**Durée, sur un thread du portable**

| Monde | Animaux (moyenne de l'essai) | Un cycle de 23 jours | 120 jours (environ 5 cycles) | 20 graines de 120 jours |
|---|---|---|---|---|
| `mini`, 30 × 30 m | 17,2 | 10 à 22 s | 50 s à 1 min 55 | 17 à 39 min |
| `standard`, 100 × 100 m | environ 210 | 1 min 55 à 4 min 30 | 10 à 24 min | 3 h 20 à 7 h 55 |

**Avec tous les threads du portable** : le palier 0 a mesuré un gain de 5,55 avec 12 threads. Les graines étant indépendantes, je suppose le même gain : **3 à 7 min en `mini`, 35 min à 1 h 25 en `standard`**.

**Ryzen 5 2600** (PC fixe) : il a aussi 6 cœurs et 12 threads, mais aucune campagne n'y a tourné. Je ne peux donc que supposer : entre 0,8 et 1,3 fois la durée du portable, soit au pire 1 h 55 pour 20 graines en `standard`. **Une campagne `speed_crowd` sur ce PC remplacera cette hypothèse** ; elle est demandée avec E1.

**Conséquences**
- Une acceptation de 120 jours, 20 graines, en `standard` tient dans une soirée. N = 120 jours est donc une proposition raisonnable : 5 ans, plus que la plus longue vie.
- En CI, seulement un scénario court, trop court pour montrer un cycle : la CI vérifie le calcul, la campagne juge l'écologie.
- Dans le visualiseur, sur un thread, `mini` peut aller 200 fois plus vite que le temps du monde (estimation haute du coût), et `standard` environ 20 fois.
- **Mémoire des événements** : en `mini`, 120 jours donnent environ 100 naissances et autant de morts. En `standard`, une graine en donne 1 800 en tout, donc moins de 1 Mo à 48 octets chacun. La mémoire non bornée de [[metrics]] n'est pas un problème, **à condition de ne jamais noter un événement par bouchée**.

### Le scénario court en CI
Règle : [[ADR-0058 Scénarios courts et longs d'un palier]]. Il attrape un changement involontaire du calcul ; il ne juge pas l'écologie.

**Dimension : 1 jour, 2 graines, `mini`**, avec 1 et 16 threads, **en Release seulement** (`release` sous Linux, `win-release`). Un départ ordinaire ne donnerait en un jour ni naissance, ni mort. Ce scénario a donc le sien : 20 animaux, réserves de 0 à 100 %, plantes de 10 à 20 %, vies de 1 à 3 jours, maturité à 6 h. Dans l'essai, les deux graines ont alors 4 et 6 naissances, 7 et 3 morts de faim, 3 et 6 morts de vieillesse.

**Durée** : 250 000 animaux-pas par graine, 4 passages (2 graines × 2 nombres de threads), à 2 à 4,7 µs : 2 à 5 s de calcul. `biome-headless` fait les deux graines à la fois : **1 à 2,5 s d'attente** sous Linux, estimées. Windows en Release n'est pas chiffré ; la limite est de 120 s.

**Comment T1.3 l'exclut du Debug et des sanitizers**
- Le test est déclaré avec `add_test(… CONFIGURATIONS Release)`. ctest l'écarte alors de `debug`, `win-debug` (`Debug`), `asan` et `tsan` (`RelWithDebInfo`). Dans le job `windows`, les étapes Release et Debug ont chacune leur preset de test : aucune étape de `ci.yml` ne change.
- **Un piège, constaté sur un petit projet** (CMake 3.28, Ninja) : sans configuration demandée, ctest ignore ce test **sans rien dire**, même dans une construction Release. Or le preset de test `release` n'en demande pas. Il faut lui ajouter `"configuration": "Release"` dans `CMakePresets.json`.
- Un garde-fou de `tools/tests/` vérifie que le test est bien dans la liste des deux presets Release, et absent des autres. Sans lui, le contrôle pourrait disparaître en silence.
- `apps/headless/CMakeLists.txt` et `CMakePresets.json` sont gelés : ils changent **avant** la porte de T1.3.
- Le scénario des particules du palier 0 garde ses tests actuels, dans toutes les configurations : ils existent et prennent quelques secondes.

**Budget** d'[[ADR-0045 Sobriété et durée des tests]] : 10 s par brique, jugées en `debug` sous Linux. Le scénario court n'y tourne pas : `headless` reste à ses 7,6 s du palier 0, et **le budget est tenu**. En `release`, `headless` passe de 5 s à 6 à 7,5 s.

**Ce qui surveille encore les threads en Debug et sous sanitizers** : un seul test de `world`, 200 animaux pendant 2 s du monde, en plein jour, avec 1 et 16 threads. Il reste utile pour deux raisons : c'est le seul passage du code parallèle de l'écosystème sous ThreadSanitizer, et le scénario court n'a qu'une vingtaine d'animaux, trop peu pour occuper 16 threads. Il coûte 20 000 animaux-pas par passage, soit environ 0,2 s en Release pour les deux, et 1 à 3 s dans la configuration la plus lente (estimation, facteur 6 à 14).

## Le visualiseur
Décision : [[ADR-0057 Visualiseur séparé et facultatif]]. Faits d'outil : [[Visualiseur - SDL3, Dear ImGui, ImPlot]].

- **Technologie** : SDL3 avec son API GPU, Dear ImGui, ImPlot. Les disques se dessinent avec les listes d'ImGui, sans shader à écrire. Un monde `standard` a 11 000 plantes, plus que les « quelques milliers » jugés réalistes par la fiche : ne dessiner que ce qui est visible, puis mesurer en T1.2.
- **Deux morceaux.** La bibliothèque `viewer`, sans SDL : caméra, clic vers organisme, contrôle du temps, commandes émises, préparation des disques. Le programme `biome-viewer`, mince : fenêtre de l'application, clavier, dessin.
- **Le temps.** À chaque image, le visualiseur demande `advance_to` par petits bouts, jusqu'à la vitesse voulue ou jusqu'à épuiser son budget de temps. Avancer en une ou plusieurs fois donne le même résultat (ADR-0050) : regarder ne change rien.
- **Agir** : ajouter ou retirer un organisme, changer un réglage. Chaque clic est une commande datée, écrite au journal ; un refus s'affiche.

| Testable en CI | Jugé par Alexandre |
|---|---|
| toute la bibliothèque `viewer`, dans toutes les configurations | fluidité, lisibilité, couleurs |
| compilation et liens du programme, sous Linux et sous Windows | affichage sur les vraies cartes graphiques |
| journal d'une session rejoué par `biome-headless` : même hash | phénomènes PH1 à PH6 |
| *à essayer en T1.2* : une image dessinée sans carte graphique, puis relue | |

**Fichiers gelés à changer** : `vcpkg.json`, `CMakeLists.txt` (racine), `apps/CMakeLists.txt`, `apps/viewer/CMakeLists.txt` (nouveau), et `.github/workflows/ci.yml`, **déposé par Alexandre** : paquets système sous Linux, option qui active le visualiseur dans `linux (release)` et `windows`, clé du cache. Aucun nouveau job : `outils:ci` fixe la liste des quatre, et la protection de `main` nomme leurs contrôles.
Un piège : les jobs Linux partagent une clé de cache tirée de `vcpkg.json`. Si `asan`, sans SDL, l'écrit le premier, `linux (release)` recompilera SDL à chaque fois. La clé doit donc dire si le visualiseur est demandé.
`CMakePresets.json` changera aussi si on ajoute un preset avec visualiseur ; à décider en T1.2.

## Critères d'acceptation
« E5 » : seuil **fixé après exploration**. La valeur de l'essai est donnée pour information, ce n'est pas un seuil. Sauf mention : profil `standard`, 20 graines, N jours, aucune immigration.

| # | Critère | Métrique | Seuil | Proportion de graines |
|---|---|---|---|---|
| CP1 | Des herbivores vivent encore après N jours | `herbivores` ≥ 1 à tout instant | N : E5 (proposé : 120) | E5 (essai en `mini` : 20 sur 20) |
| CP2 | **Il se passe quelque chose** : on naît, on meurt, on mange | `births_total`, `deaths_total`, `grazed_energy_total` à la fin | planchers : E5 | 100 % |
| CP3 | La population oscille | `herbivore_rebounds` : fois où elle repasse au-dessus d'un seuil haut après être passée sous un seuil bas | seuils et nombre : E5 (essai en `mini`, 14 et 22 animaux : 4 à 6) | E5 |
| CP4 | Les plantes repoussent | `plant_rebounds`, défini de même sur la biomasse | E5 | E5 |
| CP5 | L'énergie est conservée sur toute la durée | `energy_balance_error`, écart relatif à (total du départ + soleil), à chaque mesure | E5 (essai : 2 × 10⁻¹⁰ après 240 jours) | 100 % |
| CP6 | La vision sert | `births_total`, mêmes graines, animaux ordinaires contre animaux aveugles jour et nuit | écart et test statistique : E5, écrits avant la campagne | E5 |
| CP7 | La part non broutable est ce qui sauve la prairie | extinction quand elle vaut 0 | E5 (essai en `mini` : 20 sur 20) | E5 |
| CP8 | Aucune quantité négative, aucun animal hors du monde | `lowest_energy` ≥ 0, `herbivores_outside_world` = 0 | exact | 100 % |
| CP9 | Même résultat avec 1 et 16 threads, et entre deux exécutions | hash final du scénario court (1 jour, 2 graines), en Release sous Linux et sous Windows ; test de `world` à 200 animaux, dans toutes les configurations | identique | 100 % |
| CP10 | Les états de référence sont tenus, sous Linux et sous Windows | hash des 2 graines du scénario court, en Release | identique à la table du système | 100 % |
| CP11 | Une session du visualiseur se rejoue sans lui | hash après rejeu du journal | identique | une session au moins, avec trois commandes ou plus |
| CP12 | Le visualiseur est fluide sur le portable | images par seconde, en `mini` et en `standard` | fixé après la mesure de T1.2 | — |
| CP13 | Alexandre voit PH1 à PH6 | fiche d'observation, un oui ou un non par phénomène | six oui | — |
| CP14 | CI verte, fiches à jour, le palier 0 inchangé | six jobs ; états de référence de `p0_particles` | identiques | — |
| CP15 | La nuit, un animal ne voit rien mais garde le goût | test de `fauna` : même scène, lumière à 3 puis à 0 | rayons identiques au calcul à la main, puis tous à 0 ; goût inchangé | — |

CP2, CP3 et CP6 échouent tous sur un monde figé : c'est la leçon du palier 0.

## Tranches prévues
Une tranche par discussion. Une brique nouvelle, avec son `CMakeLists.txt` et ses squelettes, se déclare **avant** la porte.

```mermaid
flowchart LR
  D[Branche docs] --> T1[T1.1 Outils]
  T1 --> T2[T1.2 Visualiseur]
  T2 --> T3[T1.3 Deux mondes, jours]
  T3 --> T4[T1.4 Prairie]
  T4 --> T5[T1.5 Herbivores]
  T5 --> T6[T1.6 Population]
  T6 --> T7[T1.7 Regarder et agir]
  T7 --> T8[T1.8 Acceptation]
  T2 -.-> E1[E1 Coût d'un neurone]
  E1 -.-> E5a[E5 1re partie]
  T4 -.-> E5a
  E5a -.-> T5
  T6 -.-> E5b[E5 2e partie]
  E5b -.-> T8
```

- [x] **T1.1 Outils : dette et CI** — *outillage, 1 porte.* Dépend de la branche `docs/` du tableau suivant.
  Contenu : dette de `tools/`, job `integrite`, nettoyage de la campagne, rapport du palier 0.
  *Ce que tu essaies* : `python tools/campaign.py` sur le portable et sur le PC fixe.
  **Terminée** le 2027-01-01 (PR #21, commit de fusion `a6e8c14`) ; fiche [[T1.1 - Outils, dette et CI]]. Critères C1 à C11 atteints, C11 sur le portable ; la campagne du PC fixe reste à faire quand il peut (E1 la demande aussi). Les neuf lignes T1.1 de « Reports et dettes » sont traitées, avec en plus les défauts E1 et E2 de la campagne.
- [ ] **T1.2 Le visualiseur, sur le monde de particules** — *fondations, 1 porte.* Dépend de T1.1.
  Contenu : brique `viewer`, programme `biome-viewer`, caméra, pause, pas à pas, vitesse ; dépendances et CI ; essai de dessin sans carte graphique ; mesure de fluidité avec 11 000 disques.
  *Ce que tu vois* : les 400 billes qui bougent, et le temps que tu arrêtes et accélères.
  **Livrée** le 2027-01-01 (commit `db045b1`), PR à ouvrir ; fiche [[T1.2 - Visualiseur sur le monde de particules]]. Critères C1 à C13 atteints sous Linux ; C14 sous Linux seulement (Windows et `integrite` à voir sur la PR) ; C15 (mesure et regard d'Alexandre) à faire avant la fusion. L'essai de dessin sans carte graphique est resté dans la tranche.
- [ ] **T1.3 Deux mondes, et le temps en jours** — *fondations, 1 porte.* Dépend de T1.2.
  Contenu : ADR-0055 ; `duration_days`, `time_days`, `at_days` ; date de départ ; profils ; scénarios courts et longs (ADR-0058), avec la comparaison de tous les scénarios courts en CI (R5) ; un test ctest par scénario, en Release seulement pour les nouveaux, avec son garde-fou (« Le scénario court en CI »).
  *Ce que tu essaies* : ouvrir un scénario dans le visualiseur (`biome-viewer <scénario.toml>`).
- [ ] **T1.4 La prairie et le jour** — *modèle, 3 portes.* Dépend de T1.3.
  Contenu : `environment`, `flora`, `EcosystemWorld` avec ses plantes et ses comptes d'énergie.
  *Ce que tu vois* : une prairie qui verdit le jour et s'arrête la nuit ; une plante retirée ou ajoutée d'une commande.
- [ ] **T1.5 Des herbivores qui voient et broutent** — *modèle, 3 portes.* Dépend de T1.4 et de E5 (1re partie).
  Contenu : `fauna` (corps, sens, `Brain`, B0, énergie), `interactions`, mort de faim. Pas encore de naissance. La nuit : lumière en paramètre des sens, avec le test CP15, et un second : un animal sans rayon reste sur une plante qu'il goûte, et erre sinon.
  *Ce que tu vois* : PH1, PH2, PH5 et PH6. La population ne fait que baisser, et c'est normal.
- [ ] **T1.6 Naître, vieillir, osciller** — *modèle, 3 portes.* Dépend de T1.5.
  Contenu : naissances, durée de vie, métriques de population, scénario court du palier (1 jour, 2 graines, départ choisi, 1 et 16 threads, Release) et ses états de référence ; test de `world` à 200 animaux ; durées mesurées, écrites dans la fiche.
  *Ce que tu vois* : le nombre d'animaux qui monte et retombe (PH4). L'écosystème est complet ; le jalon « première démo » reste la fin du palier, avec T1.7 et T1.8.
- [ ] **T1.7 Regarder de près et agir** — *fondations, 1 porte.* Dépend de T1.6.
  Contenu : inspecteur d'une plante et d'un animal, courbes, outils d'intervention, journal dans un fichier et son rejeu.
  *Ce que tu essaies* : cliquer un animal, en ajouter dix, puis rejouer ta session.
- [ ] **T1.8 Acceptation du palier** — *fondations, 1 porte.* Dépend de T1.7 et de E5 (2e partie).
  Contenu : scénarios longs avec leurs seuils, campagne qui dure des heures et qui lance aussi les scénarios longs (`campaign.py` ne cherche aujourd'hui que `scenarios/p*/*.toml`), rapport du palier.
  *Ce que tu essaies* : lancer la campagne le soir, lire le rapport le lendemain, remplir la fiche d'observation.

Si T1.2 devient trop grosse à sa spécification, l'essai de dessin sans carte graphique en sort et devient une exploration.

## Reports et dettes : où va chaque élément
« Docs » : une branche `docs/` courte, **avant T1.1** ([[ADR-0044 Changements de documentation hors tranche]]). Faite le 2026-12-31 (`docs/clarte-methode`, [[Journal de conception]]) ; les choix de C9 à C11 sont dans [[ADR-0059 Pouvoirs de décision, phases et conversation par défaut]].

| Élément | Origine | Destination |
|---|---|---|
| Mémoire des événements de `metrics`, non bornée | T0.10 | **sans suite** : moins de 2 000 événements par graine en `standard` (section « Coût de calcul »). T1.6 vérifie le compte et interdit un événement par bouchée. À rouvrir au palier 6 |
| Journal des commandes dans un fichier | T0.11 | T1.7 |
| Comment `Simulation` pilote le vrai monde | T0.11 | T1.3, ADR-0055 |
| Date de départ d'un scénario | T0.7, T0.12 | T1.3 (la clé), T1.4 (premier système qui la lit) |
| Dates et durées en jours | T0.12 | T1.3 |
| Profils `mini`, `standard`, `grand` | T0.12 | T1.3 (la clé), T1.4 et T1.5 (les effectifs) |
| Condition `equilibre_avant` | T0.12 | **sans suite au palier 1** : ce monde oscille, il n'a pas d'équilibre. À reprendre au palier 3, dont un critère est un équilibre de biomasse |
| Critère sur un événement | T0.12 | **sans suite** : des séries cumulées (`births_total`) suffisent. À rouvrir au premier besoin réel |
| Écrire le journal ou l'état final dans un fichier (scénario) | T0.12 | journal : T1.7 ; état final : **sans suite**, c'est le travail de [[persist]] au palier 3 |
| Campagne longue : empêcher la veille, programmer, heure limite, statistiques | T0.13 | T1.8 |
| États de référence d'un monde à fonctions mathématiques | T0.13 | **sans objet au palier 1** : ce monde n'en emploie aucune (ADR-0056). La question passe au premier monde qui en aura besoin, sans doute au palier 2 |
| Leçon : exiger que quelque chose se passe | rapport du palier 0 | CP2, CP3, CP6 ; T1.6 et T1.8 |
| Leçon : dérive lente de l'énergie | rapport du palier 0 | CP5 ; E5, puis T1.8 |
| R5 : la CI ne compare que `p0_particles` | T0.13 | T1.3, juste avant le premier nouveau scénario de palier (T1.6) |
| R6 : défauts de la campagne que les tests ne voient pas | T0.13 | T1.1, avec E1 et E2, deux défauts hors de R6 (réponse 3 A) |
| R8 (b), (c), (e) : précisions sur la campagne | T0.13 | T1.1 |
| R9 (reste) et R11 : textes de `tools/README.md` | T0.13 | T1.1 |
| R1 à R5 : noms trompeurs dans les tests des outils | T0.19 | T1.1 |
| `integrite` finit vert quand le nom de la branche est vide | T0.19 | T1.1 : refus dans `check_gate.py` seul, rien à déposer (réponse 2 A) |
| Retrait de la reprise de l'ancien historique | T0.19 | T1.1 : code, tests `T19`, lignes du mode d'emploi. Des tests disparaissent, donc **avant** la porte |
| Troisième campagne à reporter dans `scenarios/rapports/palier-0.md` | T0.13 | T1.1 (table prête dans la fiche de T0.13, « Porte 3 ») |
| Commentaire de `pool.hpp` : la date 2.27 vient du suivi de Red Hat, pas du rapport de la glibc | T0.9 | T1.1 : un commentaire, aucun calcul |
| En-tête d'ADR-0029 : « à valider », alors qu'il est accepté | relecture | Docs : un encadré daté, sans réécrire l'ADR |
| Audit, C2 : exceptions au périmètre gelé, outillage seul ou toute tranche | clarté | Docs, **avant T1.2** qui en a besoin : aligner `CLAUDE.md` et la méthode sur ADR-0041, qui dit « une tranche » |
| Audit, C6 : quelle note fait foi | clarté | Docs (les ADR modifiés sont déjà marqués) |
| Audit, C7 : l'orchestrateur, ce qu'il peut et quand il s'arrête | clarté | Docs |
| Audit, C8 : colonne « tenu par » des interdits | clarté | Docs |
| Audit, C9 : qui propose, qui décide | clarté | Docs ; toute ligne qui serait une règle nouvelle est soumise à Alexandre |
| Audit, C10 : ce que change chaque phase, retour en arrière | clarté | Docs ; les critères de passage sont un choix d'Alexandre |
| Audit, C11 : conversation ou Claude Code | clarté | Docs ; le critère est un choix d'Alexandre |
| Audit, D8 : motif de branche reconnu par `integrite` | documentation | T1.1 (`tools/README.md`) ; le reste est déjà dans ADR-0044 |
| Audit, D11 : endroits où écrire « terminée » | documentation | Docs : une note sur la date de T0.2. Les consignes du greffier et de l'orchestrateur sont déjà alignées |
| `stage` pour une étape de liens (`tools/tests/test_options.py`) | T1.1 | T1.3 |
| Rapport du palier 0 : « Pas vérifié » et le conseil « faire la troisième campagne », datés du 2026-12-27 | T1.1 | **sans suite** : rapport daté |
| `integrite` finit vert sur un nom mal formé, comme `tranche/T1.1` | T1.1 | T1.3 |
| `check_gate.py files --note ""` : message incomplet | T1.1 | T1.3 |
| Revue de T1.1, R1 et R2 : un test de la campagne peut passer sans rien vérifier ; trois défauts voisins invisibles | T1.1 | T1.8 |
| Revue de T1.2, R1 : `Measurement`, calcul sans test dans `apps/viewer` | T1.2 | proposé : T1.3 |
| Revue de T1.2, R7 à R10 : quatre limites de tests gelés | T1.2 | proposé : T1.3 |
| La date du panneau dépasse à partir de 10 000 s | T1.2 | proposé : T1.3, qui passe aux jours |
| Rendre le test de la mire obligatoire | T1.2 | proposé : T1.3, si la PR montre « Passed » sous Windows |
| Revue de T1.2, R12 : l'écran ne s'éteint pas tant que `biome-viewer` tourne | T1.2 | proposé : T1.7 |
| Revue de T1.2, R11 : tampon de commandes laissé après une erreur de la carte | T1.2 | proposé : **sans suite**, le programme s'arrête |
| `integrite` compile sans visualiseur | T1.2 | proposé : **sans suite**, le fichier du test est gelé |

Les destinations de la dette de T1.1 ont été confirmées par Alexandre à sa porte 3, le 2027-01-01 ([[T1.1 - Outils, dette et CI#6. Clôture (greffier)]]). Les destinations « proposé » de T1.2 attendent la confirmation d'Alexandre à sa porte 3 ([[T1.2 - Visualiseur sur le monde de particules#6. Clôture (greffier)]]).

## Explorations
| # | Quand | Ce qu'elle tranche |
|---|---|---|
| **E1**, coût réel d'un neurone | après T1.2, avant E5 (réponse 5) ; sur le PC fixe, avec une première campagne `speed_crowd` | confirme ou corrige la durée du jour (ADR-0019), la précision (ADR-0015) et les profils ; donne aussi la vitesse réelle du PC fixe. Ne bloque aucune tranche, sauf si la durée du jour change |
| **E5, 1re partie** : le monde jouet en prototype | entre T1.4 et T1.5, dans `sandbox/` ; mon essai peut servir de point de départ | valeurs de départ de T1.5 et T1.6 : r, K, part non broutable, vitesse de broutage (10 kJ/s, jour et nuit), entretien, seuil de naissance ; pas de 20 ms ou plus long ; effet de chaque réglage, un à la fois |
| **E5, 2e partie** : le vrai monde | après T1.6, par `biome-headless` | les seuils marqués « E5 » : N, proportions, planchers, seuils des remontées, tolérance d'énergie, plan statistique de CP6 ; `mini` contre `standard` |

E5 prend un numéro nouveau : E4 reste le calibrage écologique des paliers 6 à 8. Les graines qui servent à régler ne servent pas à juger : l'acceptation emploie d'autres graines que E5.

## Risques et parades
| Risque | Parade |
|---|---|
| Le vrai monde ne se comporte pas comme l'essai | E5, 2e partie, avant tout seuil ; les règles sont des paramètres de scénario |
| On règle le monde jusqu'à ce que les critères passent | graines de réglage et graines de jugement séparées ; contrôles CP6 et CP7 |
| La persistance cache un comportement cassé, comme des animaux aveugles | CP2, CP3, CP6, et tes yeux (CP13) |
| Une petite population s'éteint par hasard (dans un essai à 20 × 20 m : 1 graine sur 20) | acceptation en `standard` ; `mini` sert à la CI et au développement |
| SDL alourdit la CI ou refuse de compiler | visualiseur facultatif, dans deux jobs seulement ; clé de cache distincte ; T1.2 arrive tôt |
| Rien ne se dessine en CI | la logique est testée sans SDL ; le reste est regardé par Alexandre |
| Trop de disques pour le visualiseur | n'afficher que le visible ; mesure en T1.2 ; image de disque, puis shader si besoin |
| Une dérive de l'énergie sur des années simulées | CP5 à chaque mesure, scénario long |
| T1.5 trop grosse : `fauna` et `interactions` ensemble | la couper à sa spécification : corps et sens, puis broutage |
| On sur-conçoit les interfaces pour des briques qui n'existent pas | seule `Brain` est abstraite ; le reste est fait de structures simples |
| Le temps d'Alexandre : trois tranches à trois portes | aucune autre tranche de modèle ; explorations sans porte |

## Noms nouveaux
Règle : [[ADR-0054 Noms en anglais dans le code]].

| Français | Anglais dans le code |
|---|---|
| écosystème (type de monde) | `EcosystemWorld`, `type = "ecosystem"` |
| simulation d'un écosystème | `EcosystemSimulation` |
| simulation, modèle commun | `BasicSimulation` |
| plante ; ses réglages | `Plant` ; `PlantTraits` |
| biomasse ; biomasse maximale | `biomass` ; `max_biomass` |
| vitesse de repousse | `regrowth_rate` |
| part non broutable | `ungrazable_fraction` |
| herbivore ; ses réglages | `Herbivore` ; `HerbivoreTraits` |
| réserve d'énergie | `reserve` |
| entretien | `upkeep` |
| part assimilée | `assimilation_efficiency` |
| maturité ; durée de vie | `maturity_age` ; `lifespan` |
| naissance ; morts de faim, de vieillesse | `birth` ; `starvation`, `old_age` |
| sens ; rayon de vision | `Senses` ; `RaySample` |
| goût | `taste` |
| activations (sorties du cerveau) | `Activations` : `thrust`, `turn`, `bite`, `reproduce` |
| cerveau ; cerveau réflexe B0 | `Brain` ; `ReflexBrain` |
| portée ; ouverture de la vision | `vision_range` ; `vision_angle` |
| broutage ; demande ; partage | `grazing` ; `GrazingRequest` ; `share_grazing` |
| lumière du jour | `daylight` |
| comptes d'énergie | `EnergyLedger` |
| soleil reçu ; chaleur ; matière morte | `sunlight` ; `heat` ; `dead_matter` |
| écart du bilan d'énergie | `energy_balance_error` |
| remontée (de la population, des plantes) | `herbivore_rebounds`, `plant_rebounds` |
| pousse ; physiologie ; corps (systèmes) | `growth` ; `physiology` ; `body` |
| profil | `profile` : `mini`, `standard`, `large` (« grand ») |
| durée, date d'événement, date de critère en jours | `duration_days`, `time_days`, `at_days` |
| date de départ, en jours depuis le début de l'année | `start_day` (0,25 : 6 h du matin, le premier jour) |
| visualiseur ; programme | `viewer` ; `biome-viewer` |
| contrôle du temps ; caméra ; sélection | `TimeControl` ; `Camera` ; `selection` |
| scénario court ; long | `short` ; `long` |
