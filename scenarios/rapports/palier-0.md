# Palier 0 : rapport d'acceptation

Établi le 2026-12-27, sur le commit `c891e7f` (branche `tranche/T0.13-acceptation-palier`).

**Conclusion : la simulation passe son examen.** Les cinq critères qui portent sur elle sont remplis, sous Linux et sous Windows, sans aucune graine en défaut. Les deux autres, sur la CI et sur les fiches, sont remplis pour ce qui peut l'être avant la PR. Il reste à constater les six jobs verts de la PR, et à clore la fiche de T0.13.

Linux et Windows donnent les mêmes résultats au dernier chiffre près, dans tous les fichiers. Le projet ne l'exige pas.

Mots employés. *Graine* : le nombre qui fixe un tirage au sort. *État final* (ou *hash*) : un nombre qui résume tout le monde à la fin ; un seul chiffre qui change le change. *Thread* : un fil d'exécution.

## Critères du palier

Tous les constats sont du 2026-12-27. « CI » : les cinq jobs du commit `e7ccb1e`, journaux relus. « Campagne » : `tools/campagne.py` sous Linux, au commit `c891e7f`. « Portable » : deux campagnes sous Windows 11, au commit `e7ccb1e`. Aucun calcul de la simulation n'a changé entre ces deux commits.

| Critère | Ce qui le prouve | Constat | Résultat |
|---|---|---|---|
| Même état final avec 1, 2, 8 et 16 threads | `headless:acceptation` (20 graines, vrai programme) ; `world:C9 T11` (1 000 particules, à chaque pas) ; `sched:C9 T09` | CI : verts sous Linux (`release`, `asan`, `tsan`) et sous Windows (Release, Debug). Refait ici avec le programme de la campagne : 141 fichiers identiques pour les quatre nombres de threads | **rempli** |
| Même état final entre deux exécutions, 20 graines | `headless:acceptation`, contre les états inscrits le 2026-12-26 ; `headless:C13 T12` | Linux : CI et campagne, 20 sur 20. Windows : CI et portable (deux campagnes), 20 sur 20 | **rempli** |
| Rejeu d'un journal de commandes | `command:C15 T11` (5 graines, tore et murs, 60 commandes, état comparé à chaque arrêt) | CI : vert dans les cinq configurations | **rempli** |
| Énergie conservée à chaque pas, 20 graines | critère `energie_totale` du scénario ; `world:C6 T11` (deux tests) | CI : verts. Campagne : 20 graines sur 20, 201 mesures chacune ; plus grand écart 0,000 000 000 004 J sur 2 000 J | **rempli** |
| Index spatial = recherche exhaustive, tore et murs | `spatial:C7 T08` à `spatial:C10 T08` (mondes tirés au sort, tore ou murs) | CI : verts dans les cinq configurations | **rempli** |
| CI verte, garde-fous actifs | les six jobs ; `outils:couches`, `outils:porte_fichiers`, `outils:porte_tests` ; job `style` | CI : cinq jobs verts sur cinq. 396 tests sur 396 en `linux (release)`, 358 sur 358 en `asan` et en `tsan` ; Windows : 353 sur 353 en Release, 391 sur 391 en Debug. Ici, `check_porte2.py fichiers` : aucun fichier gelé changé | **rempli, sauf la PR** : le sixième job, `integrite`, ne tourne que sur elle |
| Agents définis, une tranche complète produite, fiches à jour | `.claude/agents/` ; PR #2 | Sept agents. T0.3 fusionnée le 2026-12-14 (`c15f57b`). Treize fiches portent leur date de fusion ; T0.1, antérieure à la procédure, n'en a pas | **rempli, sauf la fiche de T0.13**, à clore |

## Campagne d'acceptation

« Conforme », code 0, 1 min 24 s, dépôt propre. Scénario `scenarios/p0/particules.toml` : 400 particules pendant deux secondes, 20 graines, 20 états finaux conformes, aucun événement refusé.

**Les séries, regardées pour les 20 graines**

| Ce qu'on attend | Ce qu'on voit |
|---|---|
| Énergie totale plate, à 2 000 J | Plate. L'écart est un arrondi : il est déjà là au départ et ne grandit pas. Il reste 500 fois sous la tolérance |
| Réservoir : −300 J à la mesure de 0,51 s | Exactement −300 J, 20 fois sur 20 : la particule ajoutée à 0,505 s |
| Réservoir : rien d'autre sans raison | Un seul autre changement, à 1,5 s : il reçoit l'énergie de la particule retirée (0,66 à 2,82 J selon la graine) |
| Particules : 400, 401, puis 400 | 400 jusqu'à 0,50 s, 401 de 0,51 à 1,49 s, 400 à partir de 1,50 s |
| Aucune particule hors du monde | 0 à chaque mesure |

**Ce qui surprend, sans être une faute**
- **Les deux critères ne suffiraient pas seuls.** Un monde figé, où rien ne bouge ni ne s'échange, les remplit aussi (essayé). Ce sont les états finaux inscrits et les tests de `world` qui garantissent le mouvement et l'échange.
- **Les particules bougent peu** : 0,12 m en moyenne entre le début et la fin, 0,37 m au plus. Seules 38 finissent de l'autre côté d'un bord, toutes graines réunies. Le confinement est donc peu éprouvé ici ; il l'est surtout par le test `world:C3 T11`, vert en CI.
- **La particule à 300 J ne partage pas toujours.** Elle finit entre 13 et 77 J dans 18 graines, à 194 J pour la graine 13, et garde ses 300 J pour la graine 34. Cette dernière n'a aucune voisine à portée (la plus proche est à 2,27 m, pour une portée de 1,5 m). Un tel isolement est attendu environ une fois sur vingt.

Constaté sur des variantes du scénario, faites à part et non conservées. Une autre, entre des murs au lieu du tore, remplit aussi les deux critères.

## Linux et Windows

D'accord, et pas seulement sur les états finaux : les 141 fichiers du scénario (séries, événements, verdict) ont la même empreinte sous Linux, avec Clang 18.1.3, et dans les deux campagnes du portable, avec MSVC 19.51.36256.0. Seul `rapport.md` est exclu, parce qu'il contient la date.

Empreinte (SHA-256) : `49579f5de28efe21adfcf5a78170569bf7b396d0759dbf7c0b8b3d89c4870c95`

## Vitesse : le point de départ

Scénario `scenarios/vitesse/foule.toml`, 50 000 particules, meilleur temps de cinq lancements. Portable : AMD Ryzen 5 PRO 4650U, 12 processeurs logiques, Windows 11 (10.0.26100).

| Threads | Campagne de 15:04 | Campagne de 15:10 | Écart | Gain (15:10) |
|---|---|---|---|---|
| 1 | 6,71 s | 6,20 s | −7,6 % | 1,00 |
| 2 | 3,29 s | 3,27 s | −0,6 % | 1,90 |
| 6 | 1,47 s | 1,47 s | +0,3 % | 4,22 |
| 12 | 1,11 s | 1,12 s | +0,5 % | 5,55 |

- **Bon point de départ avec 2, 6 et 12 threads** : moins de 1 % d'écart.
- **À prendre avec prudence avec un seul thread.** La première campagne a sans doute été gênée : ses temps sont plus dispersés, et son gain de 2,04 avec deux threads dépasse le maximum théorique. La référence n'en souffre pas, car elle garde le meilleur des trois premières campagnes. Mais une campagne aussi gênée que celle-là afficherait +8,2 %, tout près du seuil de 10 %.
- **Conseil** : faire la troisième campagne, qui fixe la référence, sur un ordinateur au repos et branché. Ne pas croire un ralentissement vu une seule fois avec un seul thread.

Campagne d'acceptation, sur la machine Linux des agents (2 processeurs, partagée) : 6,44 s avec un thread, 3,54 s avec deux, gain de 1,82. À ne pas comparer au portable.

### Troisième campagne du portable (2026-12-28)

« Conforme », code 0, 1 min 21 s, au commit `c41e546`, mêmes 141 fichiers. Elle fixe la référence de vitesse, le meilleur temps des trois premières.

| Threads | Référence | Troisième campagne | Écart |
|---|---|---|---|
| 1 | 6,20 s | 6,53 s | +5,4 % |
| 2 | 3,27 s | 3,48 s | +6,6 % |
| 6 | 1,47 s | 1,55 s | +5,9 % |
| 12 | 1,11 s | 1,12 s | +0,7 % |

Écarts calculés en millisecondes, avant l'arrondi des temps.

Aucun calcul n'avait changé : c'est la variation propre du portable. Une alerte à plus de 10 % se confirme par une seconde campagne.

## Coût des benchmarks : le point de départ

Nombre d'instructions exécutées. « CI » : job `integrite` de la PR #14 (2026-12-26). « Ici » : refait le 2026-12-27 au commit `c891e7f`, trois fois pour les quatre cas qui diffèrent, avec le même résultat.

| Brique | Cas | CI | Ici |
|---|---|---|---|
| `core` | 100 000 flux ouverts puis un mot | 21 900 015 | identique |
| `core` | 100 000 tirages `entier` | 8 550 010 | identique |
| `core` | 100 000 tirages `mot` | 6 650 012 | identique |
| `core` | 100 000 tirages `normale` | 48 636 664 | 48 636 812 |
| `core` | 100 000 tirages `uniforme` | 15 100 011 | identique |
| `spatial` | 10 reconstructions | 86 967 417 | 86 967 416 |
| `spatial` | 1 000 disques de 5 m | 15 722 187 | 15 847 759 (+0,8 %) |
| `spatial` | 10 000 rayons de 20 m | 21 583 256 | 21 583 253 |
| `sched` | 100 000 instants de quatre systèmes | 36 174 485 | identique |
| `sched` | 1 000 boucles de 1 000 lots | 50 213 068 | identique |

Six comptes sur dix sont identiques. Les quatre autres diffèrent de 0,8 % au plus. Ils sont pourtant égaux, à l'unité près, à ceux relevés sur la machine des agents en T0.8 : l'écart vient donc de la machine, pas du code. **Pour suivre une dérive, comparer toujours CI à CI.** Le job `integrite` de la PR confirmera la colonne « CI ».

## Pas vérifié

- **La PR** : six jobs verts, dont `integrite` (aucun test disparu, coût des benchmarks).
- **La dernière version de `tools/campagne.py` sous Windows.** Le portable et la CI ont essayé celle de `e7ccb1e` ; un message et le nom d'un fichier provisoire ont changé depuis.
- **Le PC fixe** : aucune campagne. Elle n'est pas exigée pour fusionner.
- **Les séries de Windows, lues une par une** : l'accord repose sur l'empreinte calculée sur le portable, et sur le `verdict.toml` de la seconde campagne, comparé ici octet pour octet.
- **Les longues durées.** Deux secondes simulées ne disent rien d'une dérive de l'énergie sur des heures. À regarder au palier 1.
