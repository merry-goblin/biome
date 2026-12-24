---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-24
---
# Lots déterministes, horloges multiples et tâches de Jolt (référence pour T0.9)

Fiche demandée pour [[T0.9 - Horloges, phases, parallélisme]] (but : [[Palier 0 - Fondations#T0.9 sched : horloges, phases, parallélisme déterministe]] ; origine : constat A7 de l'[[Audit 2026-12-10]] ; décisions : [[ADR-0022 Moteur physique Jolt]], [[ADR-0025 Déterminisme sur une même plateforme]]). Sources consultées le **2026-12-24**.

**Trois appuis, toujours distingués** : la **source** (page ou code consulté, S1 à S17) ; la **démonstration** (argument écrit ici, vérifiable à la lecture) ; l'**essai** (programme jetable L1 à L10, Python 3.13, `double`, hors du dépôt). Aucun essai n'a lancé de vrais threads : ils simulent l'ordre d'exécution.
**Limite de lecture** : les pages ont été lues par un service qui les résume et en sert parfois une copie de quelques semaines. Deux n'ont été lues qu'en partie : S7 (100 000 caractères sur 111 000) et S13 (100 000 sur 314 000).

## L'essentiel
1. **Un résultat partiel par lot, jamais par thread**, rangé au numéro du lot, puis fusionné dans l'ordre des numéros. Avec un seul thread, il faut faire **les mêmes lots** : la boucle simple donne une autre somme.
2. **La taille de lot fait partie de la simulation** : la changer change les derniers bits de toute somme en flottant. Elle ne doit jamais dépendre du nombre de threads (Bevy le fait par défaut).
3. **Le critère « sous-cyclé = direct » est faux sans condition d'ordre.** Si le système du corps passe **après** le système sous-cyclé au même instant, aucun état n'est identique (0 sur 60, essai L8).
4. **Jolt 5.7.0 demande peu au pool** : soumettre une tâche sans attendre, depuis n'importe quel thread, et dire combien de tâches peuvent tourner ensemble. Le reste est dans `JobSystemWithBarrier`.
5. **Boucle parallèle imbriquée** : attendre en bloquant un ouvrier mène à l'interblocage. Le plus simple est l'exécution sur place, avec les mêmes lots.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | Spécification oneAPI 1.4 provisoire, oneTBB, `parallel_deterministic_reduce` | documentation officielle | https://oneapi-spec.uxlfoundation.org/specifications/oneapi/latest/elements/onetbb/source/algorithms/functions/parallel_deterministic_reduce_func |
| S2 | oneTBB, guide, *Controlling Chunking* (branche `master`) | documentation officielle | https://raw.githubusercontent.com/uxlfoundation/oneTBB/master/doc/main/tbb_userguide/Controlling_Chunking_os.rst |
| S3 | oneTBB, guide, *Work Isolation* (branche `master`) | documentation officielle | https://raw.githubusercontent.com/uxlfoundation/oneTBB/master/doc/main/tbb_userguide/work_isolation.rst |
| S4 | Jolt 5.7.0, `Jolt/Core/JobSystem.h` | code source officiel | https://raw.githubusercontent.com/jrouwe/JoltPhysics/v5.7.0/Jolt/Core/JobSystem.h |
| S5 | Jolt 5.7.0, `Jolt/Core/JobSystemWithBarrier.h` | code source officiel | https://raw.githubusercontent.com/jrouwe/JoltPhysics/v5.7.0/Jolt/Core/JobSystemWithBarrier.h |
| S6 | Jolt 5.7.0, `Jolt/Core/JobSystemThreadPool.cpp` | code source officiel | https://raw.githubusercontent.com/jrouwe/JoltPhysics/v5.7.0/Jolt/Core/JobSystemThreadPool.cpp |
| S7 | Jolt 5.7.0, `Docs/Architecture.md`, *Deterministic Simulation* (lu en partie) | documentation officielle | https://raw.githubusercontent.com/jrouwe/JoltPhysics/v5.7.0/Docs/Architecture.md |
| S8 | Jolt 5.7.0, `Jolt/Physics/PhysicsSettings.h` | code source officiel | https://raw.githubusercontent.com/jrouwe/JoltPhysics/v5.7.0/Jolt/Physics/PhysicsSettings.h |
| S9 | vcpkg, `ports/joltphysics/vcpkg.json`, à la *baseline* du dépôt (`cdf9806d`) et sur `master` (copie du 2026-10-07) | dépôt officiel | https://raw.githubusercontent.com/microsoft/vcpkg/cdf9806d2285c3a1894247ee2f53172f75f315e8/ports/joltphysics/vcpkg.json |
| S10 | Box2D 3.1.0, `docs/simulation.md` | documentation officielle | https://raw.githubusercontent.com/erincatto/box2d/v3.1.0/docs/simulation.md |
| S11 | Box2D 3.1.0, `include/box2d/types.h` | code source officiel | https://raw.githubusercontent.com/erincatto/box2d/v3.1.0/include/box2d/types.h |
| S12 | Y. Van Tendeloo, H. Vangheluwe, *An Introduction to Classic DEVS*, arXiv 1701.07697, 2017 (v5, 2018), sections 2.3, 3.1, 3.3, 6.1 | article | https://arxiv.org/pdf/1701.07697 |
| S13 | C. Gomes, C. Thule, D. Broman, P. G. Larsen, H. Vangheluwe, *Co-simulation: State of the art*, arXiv 1702.00686, 2017, sections 3.1 à 3.3 et 4.2 (lu en partie) | article de synthèse | https://arxiv.org/pdf/1702.00686 |
| S14 | Simulink R2026b, bloc *Rate Transition* | documentation officielle | https://www.mathworks.com/help/simulink/slref/ratetransition.html |
| S15 | NEST, *Running simulations* (documentation « stable », version non affichée) | documentation officielle | https://nest-simulator.readthedocs.io/en/stable/nest_behavior/running_simulations.html |
| S16 | Unity Entities 1.3.15, tampons de commandes : usage et rejeu (deux pages) | documentation officielle | https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-entity-command-buffer-playback.html ; même adresse avec `-use.html` |
| S17 | Bevy, `bevy_ecs` 0.20.1, `BatchingStrategy` | documentation officielle | https://docs.rs/bevy_ecs/latest/bevy_ecs/batching/struct.BatchingStrategy.html |

**Non consultés** : les textes originaux de DEVS, cités d'après S12 (Chow et Zeigler, *Parallel DEVS*, 1994, p. 716 à 722 ; Zeigler, Praehofer et Kim, *Theory of Modeling and Simulation*, 2ᵉ éd., 2000) ; Rapier ; la spécification FMI elle-même (S13 la décrit) ; Higham sur l'erreur des sommes ; Giotto et le « temps d'exécution logique » (*Logical Execution Time*).

## 1. Réduction déterministe par lots
- **oneTBB** (S1) : à arguments égaux, les mêmes découpages et les mêmes fusions ont lieu, quels que soient le nombre de threads et la répartition des tâches. Si les fonctions fournies sont déterministes, le résultat se répète.
- oneTBB n'admet que deux partitionneurs, `simple_partitioner` et `static_partitioner`. Les autres s'adaptent au vol de tâches, donc au hasard de l'exécution.
- Son résultat **peut différer de celui d'une boucle séquentielle**. La page ne parle pas des flottants.
- **Box2D 3.1** se dit déterministe d'un nombre de threads à l'autre, en fondant l'ordre de calcul sur l'ordre de **création** des corps (S10).
- **Bevy** calcule par défaut la taille de lot en divisant le nombre d'éléments par le nombre de threads ; `fixed(n)` la fige (S17). Le réglage par défaut est donc un **contre-exemple** pour une somme.

**Conditions pour qu'une somme en flottant ne dépende pas du nombre de threads** (démonstration)
1. Les bornes des lots ne dépendent que du nombre d'éléments et de la taille de lot.
2. L'ordre des éléments est lui-même fixé (tri par identifiant ; jamais un conteneur non ordonné).
3. L'accumulateur appartient au **lot**, pas au thread : la répartition des lots entre threads change à chaque exécution.
4. Un lot est calculé par un seul thread, dans l'ordre, depuis une valeur de départ fixe.
5. Un lot ne lit que l'état figé et ses propres éléments ; jamais le numéro de thread, ni ce qu'un autre lot vient d'écrire.
6. Le partiel est rangé au numéro du lot ; la fusion suit un ordre fixe, après la fin de tous les lots.
7. Tous les threads ont le même réglage du calcul flottant (arrondi, dénormalisés), et le binaire est le même.

**Essais** (100 000 nombres, ordres de grandeur de 10⁻⁶ à 10⁶)

| Essai | Résultat |
|---|---|
| L2 : lots dans un ordre quelconque, fusion par numéro | identique au bit près, 1000 fois sur 1000 |
| L2 : fusion dans l'ordre d'arrivée | 40 valeurs différentes sur 1000 passages |
| L3 : un morceau par thread (1, 2, 8, 16) | 4 valeurs différentes |
| L1 : boucle simple contre lots de 16 à 4096 | 6 valeurs différentes |

**Fusion en chaîne ou en arbre** (n éléments, m lots, s éléments par lot ; démonstration)

| | Chaîne (0, puis 1, puis 2…) | Arbre (deux par deux) |
|---|---|---|
| Déterministe | oui, si l'ordre est fixe | oui, si la forme de l'arbre est fixe |
| Additions subies par un élément | au plus s + m (contre n en boucle simple) | au plus s + log₂ m |
| Travail | m − 1 fusions, sur un thread | m − 1 fusions, parallélisables |

En flottant, les deux donnent des résultats différents (L1). La chaîne suffit tant que fusionner coûte peu devant un lot. Entiers sans débordement et concaténations donnent le même résultat **quelle que soit la taille de lot** ; seuls les flottants y sont sensibles.

**Statut : vérifié** pour oneTBB, Box2D et Bevy ; conditions : démonstration et essais. Rapier : non consulté.

## 2. Taille de lot
- **Règle chiffrée** (S2) : un lot doit durer au moins **100 000 cycles**, soit environ 33 µs à 3 GHz. À 100 cycles par élément, cela fait 1000 éléments.
- **Méthode** (S2) : partir d'une taille trop grande, la diviser par deux tant que le temps baisse, et préférer un peu trop à pas assez.
- **Changer la taille change le résultat.** La garantie de oneTBB vaut à arguments égaux, grain compris (S1). L'essai L1 le confirme : cinq tailles, cinq sommes différentes.
- **Aucune des documentations consultées n'avertit qu'un réglage de performance change le résultat d'une simulation.** C'est une déduction. Dans un système chaotique, l'écart au dernier bit finit par changer les trajectoires, pas les statistiques attendues.
- La taille de lot est donc une constante du modèle, choisie **par système** : quelques cerveaux sous-cyclés peuvent remplir un lot, quand il faut un millier d'éléments légers.

**Statut : vérifié** pour les règles de oneTBB ; conséquence sur la simulation : démonstration et essai.

## 3. Plusieurs périodes
**Ordre des évènements simultanés**

| Cadre | Règle |
|---|---|
| DEVS classique | une fonction `select`, qui fait partie du modèle, désigne un seul modèle parmi ceux qui sont prêts ; on recommence tant qu'il en reste (S12, 3.3) |
| DEVS parallèle | plus de `select` : tous avancent ensemble ; une fonction de confluence traite la collision entre évènement interne et externe, l'interne d'abord par défaut courant (S12, 6.1) |
| Temps « superdense » | un instant est une paire (t, n) : n ordonne les évènements d'un même t (S13, 3.1) |
| Co-simulation, **Jacobi** | chacun lit les valeurs du dernier point de communication ; parallélisable (S13, 4.2) |
| Co-simulation, **Gauss-Seidel** | chacun lit les valeurs déjà mises à jour par ceux qui le précèdent ; l'ordre compte (S13, 4.2) |

**Avant ou après les systèmes rapides ?**
- C'est le choix entre Jacobi (« avant ») et Gauss-Seidel (« après »). Une priorité fixe entre systèmes est un Gauss-Seidel, et joue le rôle de `select` ; les phases « préparer, résoudre, appliquer » sont un Jacobi **à l'intérieur** d'un système.
- Simulink nomme les deux sens (S14) : du rapide vers le lent, un **bloqueur d'ordre zéro** ; du lent vers le rapide, un **retard d'un pas**. Déduction : le lent voit la valeur rapide de l'instant commun, le rapide voit la valeur lente précédente.
- Aucune source consultée ne donne de règle universelle : elle doit être **choisie et écrite**.

**Pièges**
- **Dérive** : 576 000 fois 0,01 s en `double` donne 0,08 µs d'écart (L5). C'est peu, mais assez pour manquer une égalité ou décaler un pas. Le temps entier du projet ([[T0.7 - Temps, calendrier, hash]]) supprime ce piège.
- **Plus petit commun multiple** : 5 s pour des périodes de 250 µs, 10 ms, 1 s et 5 s ; 4 h 38 min si l'une vaut 16 667 µs ; 530 000 ans avec quatre périodes premières entre elles (L7). Ne pas construire de table sur ce cycle : le prochain instant est le minimum des prochains débuts de pas, sans table.
- **Période non multiple d'une autre** : sans danger pour l'ordonnanceur, les systèmes ne se rencontrent qu'aux instants communs. Mais Simulink refuse ces rapports quand on lui demande un transfert à la fois intègre et déterministe (S14), et le sous-cyclage devient impossible.
- **Nombre d'appels** (démonstration) : si les pas exécutés jusqu'à T sont ceux qui **commencent avant** T, leur nombre est T / p arrondi à l'entier supérieur. Inclure le pas qui commence à T en ajoute un quand p divise T : à fixer dans le contrat.

**Statut : vérifié** pour S12 et S14 ; **partiellement vérifié** pour la co-simulation (S13 lu en partie, FMI non consultée) ; articles originaux de DEVS non consultés.

## 4. Sous-cyclage
**Précédent publié** : NEST avance chaque neurone d'un seul tenant sur toute la durée du plus petit délai de transmission, parce que les neurones ne peuvent pas s'influencer pendant ce temps (S15). C'est la même justification que pour le cerveau, dont les entrées ne changent qu'au pas du corps. En co-simulation, on parle de **pas de communication** (H) et de **micro-pas** (h), l'entrée étant, dans le cas le plus simple, tenue constante entre deux communications (S13, 4.2).

**Conditions pour que N pas d'un coup, entité par entité, égalent N pas globaux au bit près** (démonstration, essais L6, L8, L10)
1. La période du corps est un multiple exact de la période fine.
2. **Entrées figées** : rien de ce que lit le système ne change entre deux pas du corps, **y compris au même instant après lui**.
3. **Sorties non lues** en cours de route : aucun système ne lit son état entre deux pas du corps, ni après lui au même instant.
4. **État privé** : une entité ne lit pas l'état fin d'une autre.
5. Rien de global dans la boucle fine : ni somme, ni conflit, ni naissance, ni mort. Une somme commune serait faite dans un autre ordre.
6. **Tirages indexés par le pas fin** (m × N + k), jamais par le pas du corps.
7. Même durée de pas, tirée de la période fine, et non de la période du corps divisée par N.
8. Comparaison faite à un multiple de la période du corps.

| Essai (états identiques) | Résultat |
|---|---|
| L6 : conditions réunies | 50 sur 50 |
| L6 : entrées des voisins relues à chaque pas fin | 0 sur 50 |
| L6 : tirages indexés par le pas du corps | 0 sur 50 |
| L8 : corps **avant** cerveau au même instant | 60 sur 60 |
| L8 : cerveau **avant** corps, même avec la sortie publiée au pas suivant | **0 sur 60** |
| L10 : entrée **et** sortie publiées au début du pas du corps, dans les deux ordres | 60 sur 60 |
| L10 : même cas, plus un lecteur sur une horloge intermédiaire | cumul du lecteur : 0 sur 30 |

**Pourquoi l'ordre compte.** Enregistré directement, le cerveau fait un pas fin à l'instant t, et les suivants après tous les systèmes de cet instant. Sous-cyclé, il les fait tous à l'instant t : il ignore ce que le corps écrit après lui, et le corps lit un cerveau déjà avancé d'un pas du corps entier.

**Statut : vérifié** pour le principe (NEST) ; conditions : démonstration et essais.

## 5. Jolt et Box2D
**Versions.** *Baseline* du dépôt : **Jolt 5.7.0**, version lue ici. La copie de `master` obtenue date d'octobre (5.6.0, révision 1), avant la *baseline* : la version actuelle de vcpkg n'est **pas établie** (S9).

**À implémenter pour `JPH::JobSystem`** (S4, S5)

| Méthode | Avec `JobSystemWithBarrier` | Rôle |
|---|---|---|
| `GetMaxConcurrency` | à écrire | nombre maximal de tâches simultanées |
| `CreateJob`, `CreateJobs` | à écrire | créer une ou plusieurs tâches ; départ immédiat si aucune dépendance |
| `QueueJob`, `QueueJobs` | à écrire | appelées par Jolt quand une tâche peut partir |
| `FreeJob` | à écrire | appelée quand la dernière référence disparaît |
| `CreateBarrier`, `DestroyBarrier`, `WaitForJobs` | fournies | attendre un groupe de tâches |

`CreateJobs`, absente de la demande, est virtuelle pure en 5.7.0 (S4) ; le commentaire de S5 ne la cite pas. Présence en 5.6.0 : non vérifiée.

**Contraintes**
- **Dépendances** : compteur par tâche ; la tâche part quand il atteint zéro, et ne peut plus en recevoir ensuite. Jolt promet un **départ** dans l'ordre où les compteurs atteignent zéro (S4) : une file « premier entré, premier sorti » convient. Les tâches sont comptées par référence : la file doit garder sa propre référence jusqu'à l'exécution (S4).
- **Barrières** : une tâche appartient à une seule barrière ; un seul thread attend une barrière à la fois ; on peut en ajouter pendant l'attente (S4). Le thread qui attend exécute les tâches **de sa barrière** (S5), et Jolt déconseille d'en exécuter d'autres qui touchent à la physique (S4).
- **Limites** : 2048 tâches et 8 barrières proposées pour la physique (S8), 2048 tâches par barrière (S5). Réserve vide : assertion en Debug, puis attente de 100 µs et nouvel essai, sans fin (S6).
- **Appels depuis un ouvrier** : oui (déduction de S4) ; une tâche qui finit libère ses suivantes, donc `QueueJob` part d'un ouvrier.
- **Sans ouvrier** : `JobSystemThreadPool` avec 0 thread ne met rien en file ; tout s'exécute pendant l'attente de la barrière (S6). C'est une façon directe d'appliquer « sans multithread jusqu'au palier 11 » ([[ADR-0022 Moteur physique Jolt]]).
- **Exceptions** : **rien** dans les fichiers lus. À traiter comme interdites.
- **Calcul flottant** : les ouvriers de Jolt créent au démarrage un objet `FPExceptionsEnable` (S6 ; effet exact non lu). Avec un pool partagé, vérifier que chaque lot retrouve le réglage attendu.
- **Déterminisme** : mêmes appels dans le même ordre et même binaire ; l'ordre des écouteurs et des corps actifs n'est pas garanti (S7). La partie lue **n'affirme pas** l'indépendance au nombre de threads.

**Box2D 3.1** (S11) : `enqueueTask` reçoit une fonction, un nombre d'éléments, une taille minimale et un contexte ; elle rend un pointeur, ou un pointeur nul si le travail est déjà fait sur place. `finishTask` attend ce pointeur. Chaque morceau reçoit un **numéro d'ouvrier**, qu'un seul thread peut porter à un moment donné.

**Minimum commun pour le pool** (déduction)
1. Soumettre une fonction et son contexte **sans attendre**, depuis tout thread, ouvrier compris.
2. Départ dans l'ordre de soumission.
3. Connaître le nombre de threads, appelant compris.
4. Connaître un numéro d'ouvrier stable, plus petit que ce nombre (Box2D ; inutile à Jolt).
5. Attendre une tâche ou un groupe (Box2D ; Jolt a ses barrières).

**Statut : vérifié** pour l'interface de Jolt 5.7.0 et de Box2D 3.1.0 ; **à vérifier** pour les exceptions, l'indépendance au nombre de threads et la version actuelle de vcpkg.

## 6. Parallélisme imbriqué
- **oneTBB** : le thread qui attend la boucle interne peut prendre des tâches de la boucle externe. Ses variables propres au thread peuvent changer pendant l'attente, et un interblocage est possible (S3).
- **Jolt** : le thread qui attend n'exécute que les tâches de sa barrière (S5).

| Solution | Avantages | Inconvénients |
|---|---|---|
| Attendre en bloquant | aucun code | **interblocage** dès que tous les ouvriers attendent ; immédiat avec un ouvrier (démonstration) |
| Refuser avec une erreur | erreur visible, contrat simple | une bibliothèque extérieure ne peut pas s'y plier |
| **Exécuter sur place**, mêmes lots | aucun interblocage ; même résultat, qui ne dépend que des lots ; très simple | pas de parallélisme interne |
| Aider, seulement pour sa propre boucle (Jolt ; `isolate` de oneTBB) | parallélisme gardé, pas d'interblocage si les lots n'attendent rien d'autre | plusieurs boucles actives à gérer |
| Aider en prenant n'importe quelle tâche (oneTBB par défaut) | meilleure occupation | pièges de S3 |
| Arène séparée (oneTBB) | isolation complète | surcoût annoncé parfois notable (S3) |

**Statut : vérifié** pour oneTBB et Jolt ; comparaison : en partie démonstration.

## 7. Identifiants des naissances
- **Tampons de commandes** (Unity, S16) : l'enregistrement est parallèle, le rejeu se fait sur un seul thread. L'ordre d'enregistrement dépend des threads : chaque commande porte donc une **clé de tri**, et le rejeu suit les clés croissantes. La clé conseillée est le rang du bloc d'entités dans la requête, stable d'une exécution à l'autre.
- **Clés égales** : leur ordre n'est pas décrit dans les pages lues. Exiger une clé unique (parent, rang de l'enfant).
- **Un tampon par lot, concaténés dans l'ordre des lots** (démonstration, essai L9) : aucun tri n'est nécessaire, et la liste est la même pour cinq tailles de lot. **Les identifiants ne dépendent donc ni des threads ni de la taille de lot**, à condition que les lots soient des intervalles contigus d'une liste ordonnée.
- **Comptage puis somme cumulée** (démonstration) : chaque lot compte ses naissances, un passage séquentiel attribue les plages, les lots écrivent en parallèle. Mêmes identifiants, utile seulement si les naissances sont nombreuses.
- **Compteur atomique partagé** : à proscrire, l'attribution suit l'ordre d'exécution.
- Désigner un nouveau-né avant qu'il ait son identifiant : non documenté dans les pages lues. Forme possible : (lot, rang), résolue en phase séquentielle.

**Statut : vérifié** pour Unity ; variantes : démonstration et essai.

## Points incertains et essais pour trancher
1. **Exceptions dans une tâche de Jolt** : lire `Job::Execute` et `Build/CMakeLists.txt` au palier 11.
2. **Jolt identique avec 1 et N threads** : lire la fin de S7, puis comparer le hash d'une même scène.
3. **Réglage flottant hérité par un nouveau thread**, et état laissé par Jolt : lire la norme C++ (`<cfenv>`), puis essai qui relit le réglage dans chaque ouvrier.
4. **Version de Jolt dans vcpkg** au moment de l'adoption : relire le port, puis cette fiche si `JobSystem.h` a changé.
5. **Taille de lot** : la règle des 100 000 cycles est celle de oneTBB ; la mesurer sur le pool maison.

## Conséquences pour la fiche T0.9
Sans modifier la fiche de tranche ; à reprendre par l'architecte.
1. **Lots** : `pour_chaque_lot` donne le numéro du lot et ses bornes, et reçoit la taille de lot du système. Ni valeur automatique, ni raccourci quand il n'y a qu'un thread, ni numéro de thread donné aux systèmes. Pour les sommes, offrir une réduction toute faite (un partiel par lot, fusion en chaîne) plutôt que laisser chaque système l'écrire.
2. **Taille de lot** : constante du code, déclarée à l'enregistrement, donc couverte par la garantie « même binaire » d'[[ADR-0025 Déterminisme sur une même plateforme]]. Si elle devient réglable, elle entre dans le scénario. La changer impose de refaire les hashes de référence.
3. **Erreurs** : si plusieurs lots échouent, remonter celle du plus petit numéro, après la fin de tous les lots. Le message ne dépend alors plus des threads.
4. **Règle de lecture au même instant**, à écrire : entre systèmes, chacun lit ce que les précédents ont écrit (Gauss-Seidel) ; dans un système, tous les lots lisent l'état d'avant (Jacobi).
5. **Horloges** : dire si `avancer_jusqua(T)` exécute les pas qui commencent à T ; calculer le prochain instant comme un minimum entier, sans table.
6. **Sous-cyclage** : le critère « même résultat que sur l'horloge fine » n'est vrai qu'aux conditions de la question 4. Le test place le système sous-cyclé **après** ceux qui écrivent ses entrées ou lisent ses sorties, ou bien publie entrées et sorties au début du pas du corps ; sans lecteur sur une horloge intermédiaire dans les deux cas. Le contexte fournit le **numéro du pas fin** (tirages) et sa durée.
7. **Pool** : prévoir seulement le minimum commun de la question 5 ; aucun adaptateur Jolt dans T0.9. Plus tard, appeler la physique depuis la phase **séquentielle** : les ouvriers sont libres et rien n'est imbriqué.
8. **Boucle imbriquée** : exécution sur place, mêmes lots, avec un test à 1 thread et à N threads.
9. **Naissances** : un tampon par lot, concaténation, attribution en phase « résoudre ». Testable : mêmes identifiants pour plusieurs nombres de threads **et** plusieurs tailles de lot.
