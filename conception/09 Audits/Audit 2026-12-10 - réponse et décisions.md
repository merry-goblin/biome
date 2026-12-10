---
tags: [audit]
date: 2026-12-10
statut: en attente des décisions d'Alexandre
---
# Audit 2026-12-10 — réponse et décisions

Réponse de Claude (concepteur) à l'[[Audit 2026-12-10]]. Pour chaque constat : ma position et l'action proposée. Les choix qui reviennent à Alexandre sont regroupés à la fin.

## Synthèse
L'audit est juste sur l'essentiel. J'en retiens trois enseignements :
1. **La trajectoire est trop longue avant de voir quelque chose vivre.** Il faut un écosystème jouet tôt, et enrichir ensuite chaque composant derrière son interface.
2. **Le réalisme neuronal ne peut pas être partout à la fois.** Les populations qui évoluent doivent avoir des cerveaux peu coûteux ; les cerveaux détaillés servent au labo neuro et aux expériences d'apprentissage. Il faut aussi une échelle de cerveaux et des fondateurs viables dès le départ.
3. **Plusieurs décisions ont été acceptées sans mesure, et quelques erreurs sont de mon fait** : calcium NMDA incompatible avec le traitement purement événementiel, référence mal employée pour le bruit de canal, port vcpkg de Jolt non vérifié, adresse e-mail dans des fichiers publics, statuts périmés.

Je conteste peu de choses ; je nuance surtout l'abandon du déterminisme entre plateformes (A8).

## Position constat par constat
| # | Gravité | Position | Action proposée |
|---|---|---|---|
| A1 | Critique | **Retenu** | Insérer un palier « écosystème jouet » juste après P0, avec un visualiseur ; chaque palier suivant remplace un composant. Herbivores à cerveau de test dès que la flore existe. |
| A2 | Critique | **Retenu, à arbitrer** (Q1) | Découpler richesse neuronale et taille des populations ; budget de calcul explicite par palier ; campagnes d'acceptation hors CI. Nuance : l'apprentissage au cours de la vie et des fondateurs conçus à la main réduisent ce que l'évolution doit trouver seule. |
| A3 | Critique | **Retenu** | Échelle de cerveaux B0 à B4 derrière la même interface, chaque niveau devant battre le précédent sur une batterie comportementale ; fondateurs conçus à la main ; récompense fixe tant que l'apprentissage n'est pas démontré. |
| A4 | Majeur | **Retenu** | ADR « Mise à l'échelle des processus » ; types distincts pour la seconde neuronale et la seconde écologique dans `core` ; admettre que les durées annuelles des plantes se calibrent plutôt qu'elles ne se sourcent. |
| A5 | Majeur | **Retenu (erreurs de ma part)** | Avant P4 : ADR sur le calcium (par compartiment + étiquette d'éligibilité par synapse) ; corriger les références (Shouval et al. 2002 ; bruit sur la conductance) ; fiche « ce que le modèle ne prétend pas ». Dire clairement que la règle calcique est une règle écrite, placée plus bas que la règle hebbienne. |
| A6 | Majeur | **Retenu** | Exploration de mesure (1 à 2 semaines) juste après P0 sur un noyau neuro minimal ; budget de synapses par neurone ; plafonds durs ; statut « acceptée sous réserve de mesure » pour ADR-0014, 0015, 0019. |
| A7 | Majeur | **Retenu** | Intégrer à la spécification de T0.9 : sous-cyclage du cerveau, double tampon limité à l'état partagé, point d'extension pour le pool de threads de la physique, identifiants des naissances attribués en phase séquentielle. |
| A8 | Majeur | **Retenu pour Jolt, nuancé pour le reste** (Q4) | Jolt : port vcpkg en surcouche ou physique maison d'abord (voir A18). Entre plateformes : garantir le déterminisme sur une même plateforme ; vérifier l'identité Linux/Windows par un job nocturne informatif. Nuance : l'identité entre plateformes a un usage concret ici, puisque les agents travaillent sous Linux et Alexandre sous Windows : rejouer exactement chez moi un comportement vu chez lui. C'est à lui de peser ce bénéfice contre le coût (T0.5). |
| A9 | Majeur | **Retenu** | Hooks `PreToolUse` dans les définitions d'agents (tests, scénarios et CMake intouchables par l'implémenteur ; `src/` illisible pour le rédacteur) ; PR GitHub par tranche avec `main` protégée et contrôles obligatoires ; job CI qui vérifie l'intégrité des tests depuis la porte 2 et que leur nombre ne diminue pas. |
| A10 | Majeur | **Retenu** (Q6) | Moduler la cérémonie : une seule porte « spécification et tests » pour l'outillage et les fondations ; trois portes pour les modèles, avec une synthèse d'une page et 3 à 5 questions fermées. Passage en phase B après deux tranches réussies. |
| A11 | Majeur | **Retenu** | Voie d'exploration à côté de la voie de production : dossier `sandbox/`, fiches d'expérience dans le vault, seuils d'acceptation fixés après exploration ; éventuel agent « expérimentateur ». |
| A12 | Majeur | **Retenu** | Immigration comme paramètre permanent et mesuré ; hétérogénéité spatiale et refuges ; métriques de stabilité ; critères écologiques en profil `standard` au moins ; carnivores à cerveau de test avant des carnivores évolutifs. |
| A13 | Majeur | **Retenu** | Adopter la théorie des budgets énergétiques dynamiques (DEB) pour `metabolism`, avec les lois d'échelle de la théorie métabolique ; à inscrire avant P2. |
| A14 | Majeur | **Retenu** | Trois étages (fumée par PR, nocturne sur machine personnelle, campagnes d'acceptation versionnées) ; plan statistique par critère ; benchmarks de CI en nombre d'instructions. |
| A15 | Mineur | **Retenu** | Graine RapidCheck fixée par `alife_add_brick` (T0.3). |
| A16 | Mineur | **Retenu** | Empaquetage des bits de Philox spécifié dans T0.6. |
| A17 | Mineur | **Retenu** | Options flottantes propagées à tout le projet ; avertissements de conversion (T0.3). |
| A18 | Mineur | **Retenu** (Q7) | Physique minimale maison pour les capsules en 2D, Jolt au palier 9 ; ou Jolt mono-thread si on le garde dès P5. Dans tous les cas, l'état physique entre dans `persist`. |
| A19 | Mineur | **Retenu** (Q10) | Astrocytes en dernier niveau de l'échelle de cerveaux, signalés comme hypothèse scientifique débattue. |
| A20 | Mineur | **Retenu** | Brique `interactions` séparée de `world`. |
| A21 | Mineur | **Retenu** | Comparaison float/double sur neurone isolé et sur statistiques de réseau. |
| A22 | Mineur | **Retenu** | Hygiène de la CI dans T0.3 : permissions minimales, actions épinglées, délais, version de Clang explicite, hash vcpkg à un seul endroit. |
| A23 | Mineur | **À décider** (Q11) | Garder un seul mode documenté à terme. |
| A24 | Mineur | **Retenu (erreur de ma part)** (Q12) | Utiliser l'adresse `noreply` de GitHub pour les commits et retirer l'adresse des fichiers. |
| A25 | Mineur | **Retenu** | TOML pour scénarios et paramètres ; format adapté aux structures imbriquées pour les génomes. |
| A26 | Mineur | **Retenu** | Ne plus investir dans la préparation de la 3D au-delà de `Vec3` et de l'axe Z vers le haut, tant que P6 n'est pas atteint. |
| A27 | Suggestion | **Retenu** | Traces de référence générées avec Brian2 ou NEST pour les tests de fidélité neuronaux. |
| A28 | Suggestion | Plus tard | Tests de mutation sur les fondations, une fois le palier 1 atteint. |
| A29 | Suggestion | **Retenu si l'identité entre plateformes est gardée** | Porter une implémentation éprouvée et la tester exhaustivement en float ; seulement les fonctions nécessaires. |
| A30 | Suggestion | **Retenu** | Le chercheur complète les références de la flore, de l'environnement, du métabolisme et de l'évolution. |
| A31 | Suggestion | **Retenu** | Goût à la bouche : signal immédiat au moment de la morsure. |
| A32 | Suggestion | **Retenu** | Visualiseur dès la fin de P0 ; pile de rendu capable de 3D (API GPU de SDL3). |
| A33 | Suggestion | **Retenu** | Fiche du chercheur sur Polyworld ; cerveau de test gardé comme référence permanente des ablations. |
| A34 | Suggestion | À surveiller | Box3D : non vérifié de mon côté ; à réévaluer avant le palier 9. |

Les 23 incohérences internes (§ 4 de l'audit) sont toutes à corriger. Je propose de le faire en une seule passe de remise en cohérence du vault, après les décisions ci-dessous.

## Décisions qui reviennent à Alexandre
Pour chacune, ma recommandation par défaut. Il suffit de répondre par le numéro et « d'accord », ou de corriger.

| # | Question | Ma recommandation |
|---|---|---|
| Q1 | Priorité entre réalisme écologique, réalisme neuronal et émergence visible de l'apprentissage | **Voir l'apprentissage émerger d'abord** : premiers animaux à cerveau simple, enrichissement progressif ; le réalisme neuronal complet reste l'objectif, atteint par étapes mesurées. |
| Q2 | Temps disponible par semaine, et délai souhaité pour voir un premier animal se nourrir | À indiquer par Alexandre ; je proposerai une date cible de première démo en conséquence. |
| Q3 | Matériel (cœurs, carte graphique, machine allumée la nuit) | À indiquer par Alexandre ; détermine le budget de calcul et les campagnes nocturnes. |
| Q4 | Identité bit à bit entre Windows et Linux : vrai besoin ? | **Déterminisme garanti sur une même plateforme ; identité entre plateformes vérifiée la nuit, à titre informatif.** Si Alexandre tient au rejeu exact de ses observations dans mon environnement, garder l'exigence et porter une bibliothèque mathématique éprouvée (A29). |
| Q5 | Phase d'amorçage (fondateurs conçus à la main, récompense câblée en dur au départ) | **Oui.** |
| Q6 | Lire soi-même les tests C++ à la porte 2, ou une porte unique « spécification et tests » pour les tranches à faible risque | **Porte unique pour l'outillage et les fondations**, trois portes pour les modèles, toujours avec une synthèse et des questions fermées. |
| Q7 | Paliers 9 et 10 (3D, marche) : engagement ou aspiration ? | **Aspiration** : on ne prépare plus rien de spécifique au-delà de `Vec3`, et on reporte Jolt au palier 9. |
| Q8 | Comment juger que le réalisme est atteint : mécanismes présents, ou comportements observés ? | **Par des comportements observés**, chacun expliqué par un mécanisme identifiable. |
| Q9 | Fusionner via des PR GitHub, porte 3 dans l'interface web ? | **Oui** : `main` protégée, CI obligatoire, fusion par Alexandre. |
| Q10 | Astrocytes et canaux comptés : essentiels tout de suite, ou en fin de parcours ? | **En fin de parcours**, une fois l'apprentissage démontré avec des cerveaux plus simples. |
| Q11 | Mode d'exécution des agents à terme | **Claude Code sur le PC d'Alexandre** dès la fin du rodage (garde-fous réels par hooks), la conversation restant possible pour la conception. |
| Q12 | Adresse e-mail dans les commits et les fichiers publics | **Passer à l'adresse `noreply` de GitHub** et la retirer des fichiers. L'adresse personnelle figure déjà dans les commits poussés ; les réécrire est possible mais impose de forcer le push : à éviter sauf si Alexandre y tient. |

## Suite proposée
1. Alexandre répond aux questions Q1 à Q12.
2. Révision de la feuille de route et du palier 0 en conséquence (porte 1 du palier 0 rouverte pour les tranches concernées : T0.3, T0.5, T0.6, T0.9, et ajout du visualiseur).
3. Correction des agents et de la procédure (hooks, cérémonie modulée, PR) : c'est la porte 3 de T0.2.
4. Passe de remise en cohérence du vault.
