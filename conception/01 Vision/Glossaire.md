---
tags: [vision, glossaire]
---
# Glossaire

Les noms « Code : » sont ceux à employer en C++ et dans les formats ([[ADR-0054 Noms en anglais dans le code]]). Tous les noms : [[Noms français-anglais]].

| Terme | Définition |
|---|---|
| **2,5D** | Monde 3D dont l'essentiel se passe sur une surface (le sol) : c'est le cas d'un biome terrestre. |
| **Ablation** | Expérience de contrôle où l'on désactive un mécanisme (par exemple la plasticité synaptique) pour mesurer ce qu'il apporte. |
| **Agent** | Rôle confié à une IA, avec sa consigne propre et sans le contexte de la conversation : un fichier par rôle dans `.claude/agents/`. L'orchestrateur, session principale, n'en est pas un au sens de ces règles. Voir [[Agents et orchestration]]. |
| **ADR** | *Architecture Decision Record*. Note courte qui consigne une décision, son contexte et ses conséquences. Voir [[Décisions]]. |
| **Advection** | Transport d'une grandeur par un courant : ici, les odeurs portées par le vent. |
| **Autofécondation** | Reproduction d'une plante avec son propre pollen, quand aucun partenaire compatible n'est en fleur à portée. |
| **Bilan** | Réponse d'un critère sur toutes les graines, puis du scénario. Code : `Summary`, `CriterionSummary` ; pour une seule graine, le constat : `Finding`. |
| **Branche `docs/`** | Branche d'une correction de documentation faite hors d'une tranche : PR, entrée de journal, jamais de décision sans ADR. Voir [[ADR-0044 Changements de documentation hors tranche]]. |
| **Brique** | Bibliothèque indépendante avec un but unique, ses propres tests et une interface publique. Voir [[Catalogue des briques]]. |
| **Caduque, persistante** | Plante qui perd ses feuilles à la mauvaise saison (caduque) ou qui les garde (persistante). Voir [[ADR-0034 Économie et phénologie des feuilles]]. |
| **Calcicole, calcifuge** | Plante qui préfère un sol calcaire (calcicole) ou qui le fuit et préfère un sol acide (calcifuge). Voir [[ADR-0031 Acidité du sol]]. |
| **Calendrier** | Durée d'un jour en temps neuronal et nombre de jours par an. Voir [[ADR-0019 Calendrier compressé]]. Code : `Calendar` ; saison : `Season`. |
| **Campagne** | Série de mesures lancée à la main sur un ordinateur : compiler, rejouer les scénarios, chronométrer, rapporter. Pour le palier 0 : `tools/campaign.py`. Voir [[ADR-0052 États de référence et campagne sur un ordinateur]]. Code : *campaign* ; une ligne de l'historique : `Measurement`. |
| **Champ** | Grandeur continue dans l'espace (eau du sol, nutriments, odeurs…), calculée sur un maillage grossier. Voir [[Espace 2D et champs]]. Code : `field`, réservé à la brique `fields` ; le champ d'un événement est un `EventField`. |
| **Choix de pilotage** | Choix d'Alexandre qui organise le travail : ordre et moment des tranches, statuts, passage d'une phase à l'autre, destinations de dette. Consigné dans le journal et la note du palier, sans ADR. Voir [[ADR-0044 Changements de documentation hors tranche]], point 5. |
| **Commande** | Action datée demandée au monde (ajouter, retirer, régler), appliquée exactement à sa date. Seule voie pour le modifier. Voir [[ADR-0050 Commandes datées, journal et rejeu]]. Code : `Command` (`AddParticle`, `RemoveParticle`, `SetParameter`). La ligne de commande du terminal est la *command line* (`run_command_line`). |
| **Commit de la porte** | Commit des tests validés à la porte, inscrit dans le champ `porte2_commit` de la fiche de tranche. La CI vérifie qu'aucun fichier du périmètre gelé n'a changé depuis. Voir [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]]. Code : *gate commit*. |
| **Compartiment** | Morceau de neurone (soma ou portion de dendrite) avec son propre voltage, son calcium et ses populations de canaux. |
| **Critère** | Exigence écrite dans un scénario : une série mesurée, une condition (au moins, au plus, constant à), à une date ou à tout instant, et la part des graines qui doit la remplir. Voir [[ADR-0051 Format des scénarios et des verdicts]]. Code : `Criterion` ; conditions `at_least`, `at_most`, `equal_to`. |
| **DEB** | Théorie des budgets énergétiques dynamiques : cadre du métabolisme (réserves, structure, entretien, reproduction). |
| **Décision** | Choix d'Alexandre qui fixe une règle durable du projet : architecture, modèle, règle de méthode, périmètre. Toute décision a un ADR. À distinguer d'un choix de pilotage. Voir [[ADR-0044 Changements de documentation hors tranche]], point 5. |
| **Départ** | Recette d'une simulation (graine, forme du monde, réglages), et non une copie de son état. Avec le journal, il suffit au rejeu. Code : `Setup`. |
| **Écart** | Vecteur du plus court chemin d'un point à un autre. Code : `displacement`. Entre deux nombres : *difference*. |
| **Échange** | Dans le monde de particules, don d'énergie entre deux particules proches. Code : *exchange* ; la part échangée : `exchange_fraction`. |
| **Échelle de cerveaux** | Niveaux de cerveau B0 (réflexes) à B4 (astrocytes, neuromodulateurs), derrière la même interface. Voir [[ADR-0027 Échelle de cerveaux et amorçage]]. |
| **Économie des feuilles** | Compromis entre feuilles fines, bon marché et brèves, et feuilles épaisses, coûteuses et durables. Voir [[ADR-0034 Économie et phénologie des feuilles]]. |
| **Effectif** | Nombre de canaux ou de récepteurs d'un type donné dans un compartiment ou une synapse. |
| **Encodage génératif** | Génome qui décrit des règles de construction (graphe de types de segments) plutôt que le corps lui-même : symétries et répétitions en découlent. |
| **Engorgement** | Sol saturé d'eau, où les racines manquent d'air. Voir [[ADR-0033 Texture et profondeur du sol]]. |
| **Espèce** | Groupe d'individus qui peuvent se reproduire entre eux. Ce n'est pas une étiquette du code : les espèces sont détectées après coup. Voir [[ADR-0032 Espèces fondatrices et pollinisation]]. |
| **État de référence** | État final (hash) attendu d'un scénario de palier pour chaque graine, inscrit dans le dépôt, un fichier par système. Voir [[ADR-0052 États de référence et campagne sur un ordinateur]]. |
| **Événement** | Fait daté noté par les métriques, ou action datée d'un scénario. Code : `Event` ; tous les événements d'un type : `EventLog`. |
| **Facteur annuel** | f_an = 365 / jours par an : compression de l'année, en plus de celle du jour (K). Voir [[ADR-0029 Échelle du temps et des processus]]. Code : `AnnualFactor`. |
| **Facteur de compression** | Rapport entre temps écologique et temps neuronal. Voir [[Horloges et ordonnancement]]. Code : K est le `KFactor`. |
| **Fenêtre** | Intervalle de temps qui résume plusieurs mesures d'une série. Code : `Window`. |
| **Fiche d'expérience** | Note de la voie d'exploration : hypothèse, protocole, résultat, décision. Voir [[Expériences]]. |
| **Fixation de l'azote** | Capture de l'azote de l'air par des bactéries associées aux racines de certaines plantes. Voir [[ADR-0035 Azote en cycle ouvert]]. |
| **Flux aléatoire** | Suite de tirages propre à une entité, un usage et un pas. Code : `RandomStream` ; un tirage : *draw*. |
| **Forme de vie** | Stratégie végétale (herbacée annuelle, vivace clonale, arbuste, arbre) : une région de l'espace génétique. Une forme compte plusieurs espèces. |
| **Gain (du parallélisme)** | Combien de fois un calcul va plus vite avec plusieurs threads qu'avec un seul. |
| **Graine aléatoire** | *Seed* du générateur pseudo-aléatoire. À ne pas confondre avec les **semences** des plantes. Code : `seed`. Une semence de plante s'écrira toujours `plant_seed`, jamais `seed` seul. |
| **Horloge** | Fréquence à laquelle un système est mis à jour (neurones, corps, plantes, climat). Code : *clock* ; sa période : `period`. |
| **Identifiant d'entité** | Numéro stable et jamais réemployé. Code : `EntityId`. |
| **Index spatial** | Structure qui retrouve vite ce qui est proche. Code : `SpatialIndex` ; `index` seul désigne un rang dans une suite, `number` un numéro. |
| **Inscription** | Déclaration d'un système à l'ordonnanceur. Code : `Registration` ; la fonction : `add`. |
| **Instant** | Date de la simulation, en microsecondes. Code : `Instant`. |
| **Jalon** | Résultat visible annoncé par la [[Feuille de route]] à la fin d'un palier (par exemple la « première démo » à la fin du palier 1). Ce n'est pas un niveau de découpage. |
| **Jeu de graines** | Liste nommée de graines aléatoires, partagée par plusieurs scénarios (`scenarios/seeds/reference_20.toml`). Code : *seed set*. |
| **Journal des commandes** | Liste des commandes que le monde a reçues, refus compris, avec leur date et la réponse. À ne pas confondre avec le [[Journal de conception]]. Code : `journal`, une ligne est une `JournalEntry`. |
| **Lessivage** | Perte de nutriments emportés par l'eau qui traverse le sol. |
| **Lot** | Morceau de taille fixe d'une boucle parallèle. Code : `Chunk` ; le découpage : `Partition`. |
| **Mare temporaire** | Eau de surface qui s'assèche à la saison sèche. Voir [[ADR-0037 Eau de surface et soif]]. |
| **Livrée, terminée** | Statuts d'une tranche. **Livrée** : clôture faite, PR à fusionner. **Terminée** : PR fusionnée par Alexandre, ce qui vaut porte 3. La première branche ouverte après la fusion l'inscrit ; d'ici là, l'historique de `main` sur GitHub fait foi ([[ADR-0044 Changements de documentation hors tranche]], point 7). Voir [[Palier 0 - Fondations]]. |
| **Matière morte** | Nécromasse et déchets. Stock qui restitue des nutriments au sol. |
| **Mesure** | Valeur datée. Code : `Sample` ; la ranger dans une série : `record`. |
| **Morphologie** | Forme du corps : segments, dimensions, articulations, muscles, position des capteurs. Génétique. |
| **Nature d'une tranche** | Outillage, fondations, modèle ou exploration. Elle fixe le nombre de portes et ce qu'Alexandre reçoit. Voir [[Méthode de développement]], « Natures de tranche et portes ». |
| **Neuromodulateur** | Substance diffuse (dopamine, sérotonine…) qui module l'excitabilité et la plasticité d'une région. |
| **Nombre (compte)** | Code : suffixe `_count` (`chunk_count`). |
| **Norme de réaction** | Règle génétique qui associe un phénotype à un environnement (« si l'ombre dépasse X, allonger la tige de Y »). |
| **Orchestrateur** | Rôle qui enchaîne les étapes d'une tranche : il lance les agents, leur transmet les livrables, rappelle les portes, et il est le seul à committer. Procédure : `.claude/skills/tranche/SKILL.md`. Hors tranche, la session principale tient ce rôle ([[Méthode de développement]], « Travail hors tranche »). Voir [[Agents et orchestration]]. |
| **Ordonnanceur** | Ce qui appelle les systèmes à leurs périodes. Code : `Scheduler`. |
| **Palier** | Étape majeure de la feuille de route, validée par des tests de scénario. Voir [[Feuille de route]]. |
| **Paramètre, réglages** | Ce qu'on règle dans le monde (`parameter`) ; ce qu'on fixe à la construction (*settings*). |
| **Pas** | Durée d'un saut d'une horloge. Code : `Step` ; son numéro : `StepNumber` ; un pas plus fin : *substep*. |
| **Périmètre gelé** | Fichiers qui ne doivent plus changer après le commit de la porte (tests, scénarios, fichiers CMake, `tools/`, `.github/`, `.claude/`…), sauf les exceptions déclarées à la porte. Voir [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]]. Code : *frozen* (`is_frozen`) ; une exception à la porte : *exemption*. |
| **pH du sol** | Acidité du sol, de 3,5 (très acide) à 8,5 (calcaire). Règle la tolérance des plantes et la décomposition. Voir [[ADR-0031 Acidité du sol]]. |
| **Phase (A, B, C)** | Degré d'automatisation du pilotage des tranches : A, manuel (Alexandre déclenche chaque étape) ; B, orchestré (Alexandre n'intervient qu'aux portes) ; C, parallèle. Voir [[Agents et orchestration]], « Montée en puissance ». |
| **Phases** | Les trois temps d'un système : préparer, résoudre, appliquer. Code : `prepare`, `resolve`, `apply`. |
| **Phénomène observable** | Comportement attendu dans le biome, attribué à un mécanisme par une expérience de contrôle. Voir [[ADR-0028 Réalisme jugé sur des phénomènes observables]]. |
| **Plan de corps** | Description d'un corps (segments, articulations, capteurs, actionneurs) produite par `bodydev` à partir du génome. |
| **Plante de berge, plante aquatique** | Plante qui supporte un sol gorgé d'eau (berge) ou de l'eau libre (aquatique). Voir [[ADR-0040 Espèces aquatiques]]. |
| **Plasticité phénotypique** | Capacité d'un même génome à produire des formes différentes selon l'environnement. |
| **Plasticité synaptique** | Modification durable de l'efficacité d'une synapse. |
| **Pollinisation** | Choix du père d'une semence : une plante voisine compatible, en fleur, dans le rayon de pollinisation. Voir [[ADR-0032 Espèces fondatrices et pollinisation]]. |
| **Population de canaux** | Ensemble des canaux d'un même type dans un compartiment, décrit par un effectif et une fraction ouverte commune. |
| **Porte** | Point de validation humaine dans le cycle d'une tranche ; leur nombre dépend de la nature de la tranche. Voir [[ADR-0026 Méthode révisée après audit]]. Code : *gate* (`check_gate.py`). |
| **PR** | *Pull request* : demande de fusion d'une branche dans `main` sur GitHub. Une par tranche, ou par branche `docs/` ; la fusion d'une PR de tranche par Alexandre vaut porte 3. |
| **Pré-croissance** | Phase où la végétation pousse seule, très vite, avant l'introduction des animaux. |
| **Profil** | Jeu de paramètres cohérent (`mini`, `standard`, `grand`) fixant taille du monde et effectifs. |
| **Rayon** | D'un disque : `radius`. Lancé depuis un point : *ray*. |
| **Refus** | Commande que le monde ne fait pas. Code : `Rejection` ; la réponse du monde : `Response`. |
| **Registre de mesures** | Toutes les séries et tous les événements d'une exécution. Code : `Registry`. |
| **Rejet** | Nouvel individu végétal produit par reproduction végétative (stolon, drageon), génétiquement identique au parent. |
| **Rejeu** | Nouvelle simulation du même départ à qui l'on soumet le journal : même résultat au bit près, sur une même plateforme. Code : *replay*. |
| **Réservoir** | Énergie du monde qui n'est dans aucune particule. Code : `reservoir`. |
| **Roche mère** | Roche sous le sol ; fixe le pH vers lequel le sol revient et son pouvoir tampon. |
| **Scénario** | Expérience écrite d'avance dans un fichier : d'où part le monde, ce qui lui arrive et quand, combien de temps, avec quelles graines, et ce qu'on exige. Mode d'emploi : `scenarios/README.md`. Voir [[scenario]]. Code : `Scenario`. |
| **Scénario témoin** | Scénario qui vérifie le programme `biome-headless` lui-même, et non le monde. Il y en a deux : l'un n'a que des critères remplis ; l'autre contient exprès des critères impossibles à remplir. Un programme qui répondrait toujours « réussi » se verrait grâce au second. Code : *selfcheck* (`scenarios/selfcheck/`). |
| **Série** | Courbe d'une grandeur dans le temps. Code : `Series` ; la liste des séries : `series_list`. |
| **Synapse tripartite** | Synapse avec un neurone présynaptique, un neurone postsynaptique et un astrocyte. |
| **Système** | Règle appelée à sa période. Code : `System`. |
| **Temps écologique** | Temps des plantes, du climat, de la croissance et du vieillissement. |
| **Temps neuronal** | Temps « vécu » des animaux : neurones, mouvements, perception. |
| **Test de fidélité** | Test qui vérifie qu'un modèle reproduit un comportement de référence connu (courbe, loi). |
| **Test de scénario** | Simulation complète sans interface, sur plusieurs graines aléatoires, jugée sur des critères statistiques. |
| **Texture du sol** | Parts de sable, de limon et d'argile ; décide de l'eau retenue, du drainage et de la richesse. Voir [[ADR-0033 Texture et profondeur du sol]]. |
| **Tore** | Monde sans bords : ce qui sort d'un côté revient de l'autre. Code : `Topology::Torus` ; l'autre forme, les murs : `Topology::Walls`. |
| **Trace d'éligibilité** | Marque temporaire laissée sur une synapse, consolidée seulement si un neuromodulateur arrive à temps. |
| **Tranche** | Plus petite unité de livraison : une capacité testable, une PR. Code : *slice* ; sa fiche : *note* (`find_note`). |
| **Trouée** | Ouverture dans la canopée après la chute d'un arbre ; la lumière y atteint le sol. |
| **Verdict** | Réponse « réussi » ou « échoué », pour chaque critère puis pour le scénario. Un événement refusé par le monde fait aussi échouer. Code : `passed` (réussi) ; échoué : `code_failed`. |
| **Vitesse** | Vecteur : `velocity`. Grandeur ou borne : `speed` (`max_speed`). |
| **Voie d'exploration** | Travail de prototypage et de calibrage hors cérémonie (`sandbox/`), dont on tire ensuite les tranches de production. |
| **Zoochorie** | Dispersion des graines par les animaux. Voir [[ADR-0038 Fruits et dispersion par les animaux]]. |
