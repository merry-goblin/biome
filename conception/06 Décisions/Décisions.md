---
tags: [pilotage, adr]
---
# Décisions (ADR)

| ADR | Titre | Statut |
|---|---|---|
| [[ADR-0001 Langage et build]] | C++20, CMake, vcpkg, SDL3 + Dear ImGui | Acceptée |
| [[ADR-0002 Espace 2D continu et champs maillés]] | Représentation de l'espace | Acceptée |
| [[ADR-0003 Compression du temps écologique]] | Deux temps, plusieurs horloges | Acceptée |
| [[ADR-0004 Réalisme neurophysiologique fonctionnel]] | Niveau de modélisation du cerveau | Acceptée |
| [[ADR-0005 Plantes évolutives activables]] | Évolution génétique des plantes | Acceptée |
| [[ADR-0006 Briques indépendantes]] | Découpage en bibliothèques et graphe acyclique | Acceptée |
| [[ADR-0007 Déterminisme et reproductibilité]] | Rejeu à l'identique (modifiée par ADR-0025, précisée par ADR-0048) | Acceptée |
| [[ADR-0008 Tests écrits avant le code par un agent distinct]] | Méthode de production du code (complétée par ADR-0026) | Acceptée |
| [[ADR-0009 Dépôt GitHub et licence MIT]] | Hébergement, CI, licence, qui pousse (complétée par ADR-0044) | Acceptée |
| [[ADR-0010 Outillage de tests et format des scénarios]] | Catch2 v3, RapidCheck, TOML (précisée par ADR-0051) | Acceptée |
| [[ADR-0011 Taille du monde paramétrable et profils]] | Profils mini, standard, grand (modifiée par ADR-0046) | Acceptée |
| [[ADR-0012 Topologie du monde]] | Tore par défaut, murs en option (modifiée par ADR-0046) | Acceptée |
| [[ADR-0013 Formes de vie végétales et reproduction végétative]] | Un modèle, plusieurs formes ; rejets clonaux | Acceptée |
| [[ADR-0014 Neurone à compartiments réduits et canaux comptés]] | Soma + dendrites, populations de canaux (niveau B3) | Acceptée sous réserve de mesure |
| [[ADR-0015 Précision numérique mixte]] | float pour l'état rapide, double pour les bilans | Acceptée sous réserve de mesure |
| [[ADR-0016 Neuromodulateurs génériques et progressifs]] | Dopamine d'abord (B1-B2), puis NA, ACh, 5-HT (B4) | Acceptée |
| [[ADR-0017 Reproduction animale propre à chaque espèce]] | Mode de reproduction génétique | Acceptée |
| [[ADR-0018 Sens et actions initiaux]] | Vision en couleurs, odorat, « mordre » unique | Acceptée |
| [[ADR-0019 Calendrier compressé]] | Jour de 4 min, année de 24 jours (précisée par T0.7 : numérotation, départ, saisons) | Acceptée sous réserve de mesure |
| [[ADR-0020 Corps articulés et muscles]] | Corps articulés, muscles antagonistes, marche (palier 11) | Acceptée |
| [[ADR-0021 Trajectoire vers la 3D]] | 2D prête pour la 3D, passage au palier 10 | Acceptée |
| [[ADR-0022 Moteur physique Jolt]] | Jolt dès le palier 6, sans multithread, verrouillé en 2D puis libre en 3D | Acceptée |
| [[ADR-0023 Morphologie génétique]] | Corps paramétrique, puis graphe génératif à la Karl Sims | Acceptée |
| [[ADR-0024 Aléatoire à compteur]] | Philox : tirages sans état, indépendants de l'ordre (précisée par T0.6 : numéro de pas ; par T0.8 : coûts mesurés) | Acceptée |
| [[ADR-0025 Déterminisme sur une même plateforme]] | Plus d'exigence entre plateformes ; T0.5 supprimée (précisée par ADR-0048 et ADR-0052) | Acceptée |
| [[ADR-0026 Méthode révisée après audit]] | Cérémonie selon la nature, PR GitHub, garde-fous réels, voie d'exploration (modifiée par ADR-0041, ADR-0042, ADR-0053 et ADR-0059, complétée par ADR-0044) | Acceptée |
| [[ADR-0027 Échelle de cerveaux et amorçage]] | Cerveaux B0 à B4, fondateurs conçus à la main, plafonds par profil | Acceptée |
| [[ADR-0028 Réalisme jugé sur des phénomènes observables]] | Fidélité des mécanismes et phénomènes dans le biome | Acceptée |
| [[ADR-0029 Échelle du temps et des processus]] | Deux unités de temps, bilans en temps écologique | Acceptée |
| [[ADR-0030 Métabolisme DEB et allométrie]] | Théorie DEB et lois d'échelle | Proposée |
| [[ADR-0031 Acidité du sol]] | pH du sol dynamique : roche mère, tolérance des plantes, litière acide | Acceptée |
| [[ADR-0032 Espèces fondatrices et pollinisation]] | Plusieurs espèces par forme de vie, pollinisation, détection des espèces | Acceptée |
| [[ADR-0033 Texture et profondeur du sol]] | Carte de sol : réserve d'eau, drainage, lessivage, enracinement, humus | Acceptée |
| [[ADR-0034 Économie et phénologie des feuilles]] | Spectre économique des feuilles, caduques et persistantes | Acceptée |
| [[ADR-0035 Azote en cycle ouvert]] | Fixation biologique et pertes ; bilan de N au lieu d'une constante | Acceptée |
| [[ADR-0036 Feu et tempêtes]] | Régime de perturbations en option : feu, tempêtes, trouées | Acceptée |
| [[ADR-0037 Eau de surface et soif]] | Mares temporaires dès P2, soif des animaux au palier 6 | Acceptée |
| [[ADR-0038 Fruits et dispersion par les animaux]] | Pulpe, couleur des fruits mûrs, graines déposées par les animaux | Acceptée |
| [[ADR-0039 Vent]] | Vent uniforme : odeurs, graines, pollen, feu, rendu visuel | Acceptée |
| [[ADR-0040 Espèces aquatiques]] | Plantes de berge et aquatiques au palier 3 ; faune aquatique après le palier 11 | Acceptée |
| [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]] | Fichiers gelés après la porte, exceptions validées à la porte, tests comparés par nom (T0.3) | Acceptée |
| [[ADR-0042 Garde-fous et procédure après T0.3]] | Décisions de T0.3 sans ADR ; blocages du rédacteur élargis, chemins Windows, réglages à la racine, porte refaite avant l'implémentation, réponses anticipées et consignes écrites (T0.14) | Acceptée |
| [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]] | Sous Windows, écart Debug/Release admis pour les seules fonctions mathématiques ; bibliothèque C fixée, CI Windows en Debug et en Release (T0.15) | Acceptée |
| [[ADR-0044 Changements de documentation hors tranche]] | Documentation hors tranche (branche `docs/<nom>`, PR, journal) ; décision et choix de pilotage ; départ de `main` à jour ; porte 3 inscrite par la première branche après la fusion | Acceptée |
| [[ADR-0045 Sobriété et durée des tests]] | Tests sobres hors des fondations, budget de 10 s par brique lu à la porte, limite de 60 s par test vérifiée en CI, garde-fous une fois par plateforme (T0.17) | Acceptée |
| [[ADR-0046 Taille minimale du monde en tore]] | Côté > 2 × (plus grande portée + plus grand rayon), limites annoncées et vérifiées à la création de l'index (T0.8, modifie ADR-0012) | Acceptée |
| [[ADR-0047 Coût des benchmarks comparé au commit de la porte]] | Nombre d'instructions, porte contre tête dans le job `integrite`, hausse de plus de 10 % refusée ; temps réel et dérive en T0.13 (T0.8) (précisée par ADR-0052) | Acceptée |
| [[ADR-0048 Ordre des systèmes et lots de taille fixe]] | À instant égal, les systèmes passent l'un après l'autre et chacun voit ce que les précédents ont écrit ; lots de taille fixe, qui font partie de la simulation ; le cerveau sous-cyclé passe en dernier (T0.9) | Acceptée |
| [[ADR-0049 Format des mesures et des sorties]] | CSV à virgules et schéma à côté ; séries en 4 096 fenêtres au plus, qui fusionnent deux à deux ; événements tous gardés ; aucun résultat écrasé (T0.10) (noms en anglais : ADR-0054) | Acceptée |
| [[ADR-0050 Commandes datées, journal et rejeu]] | Une commande datée s'applique exactement à sa date, avant les pas de cet instant ; impossible, elle est sans effet et notée ; départ + journal refont la simulation ; le monde ne se lit qu'en lecture seule (T0.11) | Acceptée |
| [[ADR-0051 Format des scénarios et des verdicts]] | Scénario TOML où rien n'est ignoré, unité dans le nom des clés, `monde.type` ; critères sur une série, bornes comprises ; un dossier de résultats complet ou absent, `verdict.toml`, codes de sortie 0, 1, 2, 4 ; brique `scenario` (T0.12, précise ADR-0010) (noms en anglais : ADR-0054) | Acceptée |
| [[ADR-0052 États de référence et campagne sur un ordinateur]] | États finaux des scénarios de palier inscrits dans le dépôt, par système, refaits seulement si la porte l'a annoncé ; temps réel d'une simulation entière mesuré à la main, ralentissement signalé et non jugé ; historique hors de git (T0.13) | Acceptée |
| [[ADR-0053 Synthèses techniques et repères dans le code]] | Rubrique « Comment ça marche » dans la synthèse : pourquoi, règles et formules, exemple chiffré, limites du contrôle, choix faits sans demander, repères dans le code ; lire le code reste facultatif (modifie ADR-0026) | Acceptée |
| [[ADR-0054 Noms en anglais dans le code]] | Noms du code et des formats en anglais, textes et commentaires en français ; existant renommé par T0.18 (C++) et T0.19 (`tools/`), sans changer un calcul (précise ADR-0049 et ADR-0051) | Acceptée |
| [[ADR-0055 Une simulation par type de monde]] | `BasicSimulation<World, Command>` : une version par monde, règles d'ADR-0050 écrites une seule fois (palier 1) | Acceptée |
| [[ADR-0056 Règles et énergie du monde jouet]] | Palier 1 : reproduction solitaire payée en énergie, part non broutable, partage proportionnel, registre de flux dans `world`, pas d'immigration, animaux aveugles la nuit, aucune fonction mathématique à l'arrondi non fixé | Acceptée |
| [[ADR-0057 Visualiseur séparé et facultatif]] | Bibliothèque `viewer` sans SDL, testée partout ; programme `biome-viewer` mince, compilé sur option (palier 1) | Acceptée |
| [[ADR-0058 Scénarios courts et longs d'un palier]] | Le court vérifie le calcul en CI, en Release seulement, avec états de référence ; le long juge le modèle, en campagne (précise ADR-0052) (précision proposée par ADR-0061) | Acceptée |
| [[ADR-0059 Pouvoirs de décision, phases et conversation par défaut]] | Palier terminé sur déclaration d'Alexandre ; précision ou changement d'une spécification validée ; retour en phase A ; conversation par défaut | Acceptée |
| [[ADR-0060 Recette imgui modifiée dans le dépôt]] | Copie de la recette vcpkg `imgui`, pour n'ajouter que 3 paquets sous Linux au lieu de 70 ; pas de fenêtre sous Linux (T1.2, précise ADR-0057) | Acceptée |
| [[ADR-0061 Plusieurs scénarios courts par palier]] | Au moins un scénario court par palier, un de plus s'il vérifie ce qu'aucun autre ne couvre ; `p1/calendar.toml` dès T1.3, gardé en T1.6 (précise ADR-0058) | Proposée |

Statuts possibles : proposée, acceptée, acceptée sous réserve de mesure (le critère de confirmation est écrit dans l'ADR), remplacée. Un ADR accepté que d'autres complètent ou modifient garde son statut et son texte : un encadré en tête renvoie à ces ADR, et sa ligne ci-dessus le signale (« complétée par », « modifiée par » ; [[ADR-0044 Changements de documentation hors tranche]], point 9).

Nouvelle décision : copier `_gabarits/Gabarit ADR`, numéroter à la suite, ajouter une ligne ici.
