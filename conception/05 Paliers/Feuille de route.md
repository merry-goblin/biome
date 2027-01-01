---
tags: [pilotage, paliers]
statut: validé (révisée le 2026-12-11 après l'audit)
---
# Feuille de route

Révisée après l'[[Audit 2026-12-10]] et les décisions d'Alexandre ([[Audit 2026-12-10 - réponse et décisions]]). Complétée le même jour par l'acidité du sol et les espèces fondatrices, à la suite de ses remarques ([[ADR-0031 Acidité du sol]], [[ADR-0032 Espèces fondatrices et pollinisation]]), puis le 2026-12-12 par la texture du sol, l'économie des feuilles, l'azote, le feu et les tempêtes, l'eau de surface, les fruits, le vent et les espèces aquatiques ([[ADR-0033 Texture et profondeur du sol]] à [[ADR-0040 Espèces aquatiques]]).

## Principe d'ordonnancement
Trois critères se combinent :
1. **Ce qui se voit d'abord** : un écosystème qu'on regarde vivre dès le palier 1, puis un biome végétal riche avant de pousser l'apprentissage des animaux.
2. **La difficulté et l'incertitude** : ce qui est difficile et mal connu est **exploré tôt, en petit** (voie d'exploration, [[ADR-0026 Méthode révisée après audit]]), mais construit seulement quand on en a besoin.
3. **Les dépendances** : chaque palier remplace un composant derrière son interface ; rien n'est jeté.

Chaque palier a des **phénomènes attendus** ([[ADR-0028 Réalisme jugé sur des phénomènes observables]]) et des **critères d'acceptation**, dont les seuils chiffrés sont fixés après exploration. Les campagnes d'acceptation tournent hors CI, sur le PC fixe d'Alexandre.

```mermaid
flowchart LR
  P0[P0 Fondations] --> P1[P1 Écosystème jouet]
  P1 --> P2[P2 Environnement]
  P2 --> P3[P3 Flore plastique]
  P3 --> P4[P4 Biome végétal]
  P0 -.-> E1[E1 Coût neuronal]
  E1 -.-> E2[E2 Cerveau B1 en labo]
  E2 --> P5[P5 Labo neuro B1-B2]
  P4 --> P6[P6 Herbivores évolutifs]
  P5 --> P6
  P6 --> P7[P7 Apprentissage]
  P7 --> P8[P8 Carnivores]
  P8 --> P9[P9 Cerveaux B3-B4]
  P9 --> P10[P10 Passage en 3D]
  P10 --> P11[P11 Corps articulés et marche]
```
Les explorations (en pointillé) avancent en parallèle de la voie principale.

**Jalon « première démo »** : fin du palier 1. On regarde vivre un écosystème simple dans le visualiseur.

## P0 — Fondations
**Critères remplis** le 2026-12-28. Deux tranches d'outillage ont été ajoutées avant le palier 1, T0.18 et T0.19 : les noms du code passent en anglais ([[ADR-0054 Noms en anglais dans le code]]). T0.18 est terminée (2026-12-28), T0.19 aussi (2026-12-29). Spécification détaillée : [[Palier 0 - Fondations]]. Dépôt, CI, garde-fous, agents, `core`, `spatial`, `sched`, `metrics`, squelettes de `world` et `command`, `app-headless`. Validation sur un monde de particules factices.

## P1 — Écosystème jouet et visualiseur
Le premier écosystème, volontairement simple, qui fait travailler toutes les briques ensemble. Chaque composant sera remplacé plus tard derrière la même interface.

Spécification validée le 2026-12-30 : [[Palier 1 - Écosystème jouet]].

- Plantes : disques à repousse logistique ([[flora]], version minimale).
- Herbivores : corps simple, cerveau **B0** (réflexes), énergie simplifiée ([[fauna]], version minimale ; [[ADR-0027 Échelle de cerveaux et amorçage]]).
- Cycle jour/nuit minimal ([[environment]], version minimale).
- Brique [[interactions]] : broutage, résolution des conflits.
- Report de T0.10, confirmé par Alexandre le 2026-12-25 : revoir avec de vrais comptes la mémoire des événements de [[metrics]], non bornée ([[ADR-0049 Format des mesures et des sorties]]).
- Reports de T0.11 (hors périmètre validé à la porte ; [[T0.11 - Monde de particules, commandes, rejeu]]) : écrire le journal des commandes dans un fichier ; choisir comment `Simulation` pilotera le vrai monde (une `Simulation` par monde, ou une interface commune).
- Reports de T0.12 (hors périmètre validé à la porte ; [[T0.12 - Scénarios et app-headless]], section 1) : date de départ d'un scénario, avec le premier système qui lit le calendrier (report de T0.7) ; dates et durées en jours ; profils `mini`, `standard`, `grand` ; condition `equilibre_avant`, à définir après exploration ; critère sur un événement, au premier besoin ; écrire le journal ou l'état final dans un fichier.
- Reports de T0.13 (hors périmètre validé à la porte ; [[T0.13 - Acceptation du palier]], section 1) : quand une campagne durera des heures, empêcher la veille, la programmer, lui donner une heure limite et des statistiques sur l'historique ([[Campagne de nuit sous Windows]]) ; dire ce qu'il faut de plus aux états de référence d'un monde qui emploie des fonctions mathématiques ([[ADR-0052 États de référence et campagne sur un ordinateur]], point 3).
- Leçons de l'acceptation du palier 0 (`scenarios/rapports/palier-0.md`) : un monde figé remplirait les deux critères du scénario, donc un critère du palier 1 doit exiger que quelque chose se passe ; l'énergie n'a été jugée que sur deux secondes simulées, une dérive lente est à chercher sur de longues durées.
- Dette de T0.13, destinations confirmées par Alexandre le 2026-12-28 ([[T0.13 - Acceptation du palier#6. Clôture (greffier)]]) : R5 avec le premier nouveau scénario de palier ; R6, R8 (b), (c), (e), R9 et R11 à la première tranche du palier 1 qui rouvre `tools/campaign.py`. R6, R8 (b), (c), (e), R9 et R11 : livrés par [[T1.1 - Outils, dette et CI]] (2026-12-31).
- Dette de T0.19, destinations confirmées par Alexandre le 2026-12-29 ([[T0.19 - Noms en anglais, les outils#6. Clôture (greffier)]]) : à la première tranche du palier 1 qui rouvre `tools/`, les noms R1 à R5 et le job `integrite` à faire échouer quand le nom de la branche est vide ; à la même, le retrait de la reprise de l'historique (celui du portable, le seul qui existait, est repris). Les trois : livrés par T1.1.
- Dette de T1.1, destinations confirmées par Alexandre le 2027-01-01 ([[T1.1 - Outils, dette et CI#6. Clôture (greffier)]]) : à T1.3, un nom de test (`tools/tests/test_options.py`) et deux limites de `check_gate.py`, avec une exception au périmètre gelé à déclarer à la porte ; à T1.8, les deux suggestions de la revue sur les tests de la campagne ; sans suite, les lignes datées du rapport du palier 0.
- Dette de T1.2, destinations confirmées par Alexandre le 2027-01-02 ([[T1.2 - Visualiseur sur le monde de particules#6. Clôture (greffier)]]) : à T1.3, qui rouvre la brique `viewer`, le calcul de la mesure à tester, quatre limites de tests, la date du panneau (passage aux jours) et le test de la mire à rendre obligatoire ; à T1.7, la mise en veille de l'écran ; sans suite, deux points.
- **Visualiseur** (`app-viewer`) : SDL3 avec son API GPU (capable de 3D plus tard) et Dear ImGui ; contrôle du temps, inspection d'un organisme, courbes de population, outils d'intervention de base. La fenêtre, le monde de particules et le contrôle du temps : livrés par [[T1.2 - Visualiseur sur le monde de particules]] (terminée le 2027-01-02).

**Phénomènes attendus** : les herbivores se dirigent vers les plantes et les broutent ; les plantes repoussent ; les populations oscillent sans s'effondrer.
**Critères** : une population d'herbivores persiste N jours ; conservation de l'énergie ; déterminisme.

## P2 — Environnement et champs
[[fields]], [[environment]] complète (variables climatiques, cycles, bruit, événements), eau et nutriments du sol, **pH du sol et roche mère** ([[ADR-0031 Acidité du sol]]), **texture et profondeur du sol** ([[ADR-0033 Texture et profondeur du sol]]), **mares** ([[ADR-0037 Eau de surface et soif]]), **vent** et transport des odeurs ([[ADR-0039 Vent]]), lessivage et dépôt d'azote ([[ADR-0035 Azote en cycle ouvert]]), cycle de la matière morte. Palier chargé : il sera découpé en plusieurs tranches à sa spécification.
**Phénomènes attendus** : cycles des saisons visibles ; une sécheresse fait baisser l'eau du sol puis elle se reconstitue ; la litière s'accumule sur sol acide ; le sable sèche plus vite que l'argile ; une mare se remplit puis s'assèche à la saison sèche ; les odeurs s'étirent sous le vent.
**Critères** : diffusion conforme à la solution analytique ; bilans d'eau et de nutriments fermés.

## P3 — Flore plastique
[[flora]] complète, [[metabolism]] selon la théorie DEB ([[ADR-0030 Métabolisme DEB et allométrie]]), [[genetics]] (génome des espèces fondatrices, sans évolution), [[persist]]. Trois formes de vie : herbacée annuelle, vivace clonale, arbuste ([[ADR-0013 Formes de vie végétales et reproduction végétative]]), avec **deux ou trois espèces fondatrices par forme**, qui diffèrent par leur tolérance à l'ombre, à la sécheresse et au pH ([[ADR-0032 Espèces fondatrices et pollinisation]]) ; feuilles caduques ou persistantes ([[ADR-0034 Économie et phénologie des feuilles]]) ; au moins une espèce fixatrice d'azote ([[ADR-0035 Azote en cycle ouvert]]) ; tolérance à l'engorgement ([[ADR-0033 Texture et profondeur du sol]]) ; graines portées par le vent ([[ADR-0039 Vent]]) ; une espèce de berge ou aquatique ([[ADR-0040 Espèces aquatiques]]).
**Phénomènes attendus** : étiolement à l'ombre ; plus de racines en sol sec ; la vivace forme des taches par ses rejets ; l'arbuste ombrage les herbacées ; sur un gradient de pH, les espèces se répartissent en bandes ; sous les caducs, la lumière revient en hiver et des herbacées de printemps en profitent ; sur sol pauvre, la fixatrice s'installe la première ; des ceintures de végétation entourent les mares, plantes de berge sur les bords et plantes aquatiques là où l'eau reste.
**Critères** : équilibres de biomasse ; réponses plastiques dans le sens attendu ; conservation.

## P4 — Biome végétal : arbres, évolution, succession
L'arbre (au moins deux espèces) ; l'évolution génétique des plantes activée ([[ADR-0005 Plantes évolutives activables]]) ; pollinisation et période de floraison, pollen porté par le vent ; acidité de la litière ; humus ([[ADR-0033 Texture et profondeur du sol]]) ; feu et tempêtes en option de scénario ([[ADR-0036 Feu et tempêtes]]) ; défenses ; pré-croissance rapide de la végétation ; espèces détectées et affichées dans le visualiseur.
**Phénomènes attendus** : succession herbacées → arbustes → arbres après une perturbation ; sous sécheresse prolongée, l'investissement racinaire augmente au fil des générations, mais pas quand l'évolution est désactivée ; sous les plantes à litière acide, le sol s'acidifie et le sous-bois change ; des populations voisines sur des sols contrastés divergent ; après un feu, la succession repart et le paysage devient une mosaïque ; les trouées ouvertes par les tempêtes se referment.
**Jalon** : un biome végétal riche et intéressant à regarder, avant de pousser l'apprentissage des animaux.

## Explorations en parallèle (voie d'exploration)
| # | Exploration | Quand | Ce qu'elle tranche |
|---|---|---|---|
| E1 | **Coût réel d'un neurone** : noyau minimal (AdEx, vésicules, NMDA, calcium), mesure par neurone et par événement sur le PC fixe | dès la fin de P0 | confirme ou corrige [[ADR-0014 Neurone à compartiments réduits et canaux comptés]], [[ADR-0015 Précision numérique mixte]], [[ADR-0019 Calendrier compressé]] et les profils |
| E2 | **Un cerveau B1 apprend-il ?** Batterie comportementale en labo (prototype, Brian2 possible) | avant P5 | la règle à trois facteurs fonctionne en boucle fermée |
| E3 | **Calcium NMDA par synapse** : par compartiment plus étiquette d'éligibilité, ou autre | avant B2 (P5) | ADR sur le calcium, référencée (Shouval et collègues, 2002) |
| E4 | **Calibrage écologique** : effectifs, immigration, refuges | pendant P6 à P8 | seuils des critères écologiques |

## P5 — Labo neuro : cerveaux B1 et B2
[[neuro]] et `app-neurolab`. B1 puis B2 (vésicules, AMPA/NMDA, plasticité calcique, dopamine). Batterie comportementale. Traces de référence générées avec Brian2 ou NEST.
**Phénomènes attendus** : la décharge baisse quand les vésicules s'épuisent ; une fenêtre de type STDP apparaît sous les protocoles d'appariement ; un circuit apprend une association récompensée, et ne l'apprend pas sans dopamine.
**Critères** : tests de fidélité ; B2 fait au moins aussi bien que B1 sur la batterie.

## P6 — Herbivores évolutifs
[[neurodev]], [[bodydev]] (capsule paramétrique), [[biomech]] (Jolt, sans multithread ; à son arrivée, vérifier le réglage du calcul flottant des threads, qu'il modifie : [[Lots déterministes et tâches de Jolt]], section 5), [[fauna]] complète. Deux ou trois espèces fondatrices conçues à la main, cerveau B1, récompense câblée en dur ; goût à la bouche ; **soif** et points d'eau ([[ADR-0037 Eau de surface et soif]]).
**Phénomènes attendus** : les herbivores trouvent leur nourriture ; la forme du corps dérive sous une pression de sélection connue ; la flore n'est pas éradiquée ; les animaux vont boire, plus souvent quand il fait chaud.
**Critères** : persistance de la population en profil `standard` ; amélioration de l'alimentation au fil des générations.

## P7 — Apprentissage au cours de la vie
Cerveau B2 pour les individus focaux ; environnement variable ; **fruits** et dispersion des graines par les animaux ([[ADR-0038 Fruits et dispersion par les animaux]]) ; ablations.
**Phénomènes attendus** : un herbivore évite une plante toxique après quelques bouchées ; son efficacité d'alimentation augmente au cours de sa vie ; sans plasticité, ou avec B0, il fait moins bien ; il apprend la couleur des fruits mûrs et retient où sont les mares.
**Critères** : différences d'ablation significatives selon un plan statistique écrit à l'avance (mêmes graines dans les deux bras).

## P8 — Carnivores et stabilité de l'écosystème
Une ou deux espèces de carnivores, d'abord à cerveau B0, puis évolutifs ; immigration permanente et mesurée ; hétérogénéité spatiale et refuges ; métriques de stabilité.
**Phénomènes attendus** : oscillations proies/prédateurs ; comportements de fuite chez les herbivores ; les prédateurs fréquentent les abords de l'eau et approchent plus souvent face au vent.
**Critères** : coexistence des trois niveaux trophiques en profil `standard` ou `grand`.

## P9 — Cerveaux B3 et B4
Compartiments dendritiques et canaux comptés (B3), puis astrocytes et neuromodulateurs supplémentaires (B4), chacun devant battre le niveau précédent sur la batterie comportementale.
**Phénomènes attendus** : plateaux NMDA déclenchés par des entrées groupées sur une branche ; régulation homéostatique par les effectifs de canaux.
**Critères** : fixés à la spécification du palier.

## P10 — Passage en 3D
Relief, gravité, ombrage selon la direction du soleil, vision en élévation, visualiseur 3D ([[ADR-0021 Trajectoire vers la 3D]]). La préparation se limite d'ici là aux positions en 3D et à l'axe Z vers le haut.
**Phénomènes attendus et critères** : fixés à la spécification du palier.

## P11 — Corps articulés évolutifs et marche
Morphologie en graphe génératif, muscles antagonistes, générateurs de rythme, labo de locomotion ([[ADR-0020 Corps articulés et muscles]], [[ADR-0023 Morphologie génétique]]). Sélection explicite autorisée dans le labo de locomotion pour amorcer la marche. Point d'extension du pool de threads de [[sched]] pour le moteur physique, reporté de T0.9 ([[Lots déterministes et tâches de Jolt]], section 5).
**Phénomènes attendus et critères** : fixés à la spécification du palier.

## Au-delà du palier 11
Faune aquatique : nage, chaînes alimentaires de l'eau, amphibiens ([[ADR-0040 Espèces aquatiques]]). Non planifiée ; rien dans les choix actuels ne l'empêche.

## Outils d'intervention
Ils grandissent avec le visualiseur à partir de P1 (modifier l'environnement, ajouter ou retirer des organismes, bifurquer une simulation), toujours via [[command]] ; ils ne forment plus un palier à part.
