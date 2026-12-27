---
tags: [méthode, tests]
statut: validé (révisé le 2026-12-11 après l'audit)
---
# Stratégie de tests

Deux familles répondent à deux questions :
- **Le code est-il correct ?** Niveaux 1 et 2, et le niveau 6 pour la performance.
- **Le modèle et la simulation sont-ils réussis ?** Niveaux 3, 4 et 5.

## Les six niveaux
| Niveau | Question | Exemples | Quand |
|---|---|---|---|
| **N1 Unitaire** | Cette fonction fait-elle ce qui est attendu ? | intersection rayon/disque, mutation bornée | à chaque commit |
| **N2 Propriétés et invariants** | Une loi est-elle toujours respectée, sur des entrées aléatoires ? | conservation de l'énergie et de N ; aucune valeur négative ; index spatial = recherche exhaustive ; **déterminisme** (hash identique quel que soit le nombre de threads) ; sauvegarde puis rechargement transparents | à chaque commit |
| **N3 Fidélité des modèles** | Le modèle reproduit-il un comportement de référence connu ? | diffusion = gaussienne analytique ; courbe fréquence-courant d'un neurone ; dépression synaptique de Tsodyks-Markram ; fenêtre de plasticité sous protocoles d'appariement ; étiolement à l'ombre. Les références neuronales sont des traces générées avec Brian2 ou NEST et versionnées | à chaque commit |
| **N4 Scénario écologique** | La simulation complète atteint-elle les critères du palier ? | « une monoculture atteint un équilibre de biomasse en moins de N jours dans 95 % des graines » | fumée à chaque PR ; nocturne sur le PC fixe ; campagne d'acceptation par palier |
| **N5 Expérience comportementale** | Un mécanisme apporte-t-il ce qu'on attend ? | **ablation** : animaux avec plasticité contre sans plasticité dans un environnement variable ; la différence doit être significative | nocturne et campagne d'acceptation |
| **N6 Performance** | Respecte-t-on les budgets ? | coût par neurone-pas, requêtes spatiales, temps par jour simulé | à chaque PR de tranche en **nombre d'instructions**, contre le commit de la porte, hausse de plus de 10 % refusée ([[ADR-0047 Coût des benchmarks comparé au commit de la porte]]) ; en temps réel par la campagne, sur un ordinateur d'Alexandre ([[ADR-0052 États de référence et campagne sur un ordinateur]]) |

## Trois étages d'exécution
| Étage | Durée | Où | Contenu |
|---|---|---|---|
| **Fumée** | moins de 10 min | CI, à chaque PR | scénarios courts, lancés par ctest (étiquette `fumee`) ; en profil `mini` quand les profils existeront. Au palier 0 : les deux [[Glossaire\|scénarios témoins]] |
| **Nocturne** | moins d'une nuit | PC d'Alexandre, `tools/campagne.py`, lancé à la main | scénarios des paliers, temps réel d'une simulation entière, historique des mesures |
| **Acceptation de palier** | heures à jours | PC fixe, campagne lancée à la main | critères du palier, rapport versionné dans `scenarios/rapports/` |

**La campagne** (T0.13) : `python tools/campagne.py`, mode d'emploi dans `tools/README.md`. Au palier 0, elle dure une à deux minutes une fois les dépendances compilées. Empêcher la veille et programmer un lancement attendent le palier 1. L'acceptation du palier 0 : `scenarios/rapports/palier-0.md`.

Pas de runner GitHub auto-hébergé : sur un dépôt public, du code proposé par n'importe qui pourrait s'exécuter sur la machine ([[ADR-0026 Méthode révisée après audit]]).

## États de référence
Les états finaux des scénarios de palier sont inscrits dans `scenarios/reference/`, un fichier par système, et comparés en CI. Une différence est une régression, sauf si la tranche l'a annoncée à sa porte. Règles et limites : [[ADR-0052 États de référence et campagne sur un ordinateur]] ; format : `scenarios/README.md`.

## Sobriété et durée
La règle : [[ADR-0045 Sobriété et durée des tests]]. En pratique :
- **Budget par brique** : mesuré sous Linux, dans l'espace de travail des agents, et écrit dans la section 2 de la fiche.
- **Limite par test de brique** : 60 s ; `DELAI_TESTS` pour en demander plus (`tools/README.md`, « Tests »).
- **Garde-fous** : en CI, une fois par plateforme. Commandes et moment de les lancer en local : `CLAUDE.md`.
- **Chercher la cause d'un échec** : après un passage complet, `Testing/Temporary/LastTest.log` est inutilisable (`outils:porte_tests` et `outils:durees` le réécrivent) ; lire la sortie à l'écran.

## Règles pour les tests de simulation (N4, N5)
- **Plusieurs graines aléatoires** : un jeu de référence fixe. Un critère s'exprime en proportion, jamais sur une exécution unique. Le nombre de graines dépend du coût du scénario : 20 pour un scénario court, moins pour une campagne longue.
- **Un plan statistique par critère**, écrit avant la campagne : test utilisé, seuil, puissance visée. Pour une ablation, **plan apparié** : les mêmes graines dans les deux bras, et les mêmes poids initiaux pour les animaux avec et sans plasticité.
- **Pas de tests aléatoirement instables** : avec des graines fixes, le résultat est déterministe. Un test qui change de verdict signale un vrai changement de comportement.
- **Contrôles et ablations** : pour attribuer un effet à un mécanisme, on compare toujours avec ce mécanisme désactivé, toutes choses égales par ailleurs, et avec le cerveau de référence B0 ([[ADR-0027 Échelle de cerveaux et amorçage]]).
- **Les critères sont écrits avant l'implémentation du palier**, et leurs seuils chiffrés **après l'exploration** qui les éclaire. Ils sont versionnés dans `scenarios/` ; les modifier passe par une porte.
- **Les critères écologiques** (prédateurs, coexistence) se jugent en profil `standard` ou `grand`, jamais en `mini`.
- **Exécutions de référence** : les métriques clés d'un scénario sont figées. Une dérive au-delà d'une tolérance alerte, même si les critères restent verts.

## Exemple de fichier de scénario
TOML ([[ADR-0010 Outillage de tests et format des scénarios]], précisée par [[ADR-0051 Format des scénarios et des verdicts]]). Le format, clé par clé, et un exemple complet : `scenarios/README.md`, qui fait foi.
```toml
[scenario]
nom = "exemple"
duree_s = 5
graines = "reference_20"

[monde]
type = "particules"
taille_m = [30, 30]
energie_totale_j = 1000

[[criteres]]
metrique = "energie_totale"
condition = "constant_a"
valeur = 1000
tolerance_relative = 1e-12
```
Les dates en jours, les profils, le climat et les conditions d'équilibre n'existent pas encore : une telle clé est refusée ([[Feuille de route]], P1).

## Outillage retenu
- **Catch2 v3** : tests N1 à N3, avec une syntaxe en sections lisible comme une spécification et des micro-benchmarks intégrés.
- **RapidCheck** : tests de propriétés N2, avec une **graine fixe** pour tous les tests (posée par `alife_add_brick`), affichée en cas d'échec. Les propriétés en flottant précisent leurs tolérances.
- **Graine de Catch2** : fixe aussi (`BIOME_GRAINE_CATCH2`, 20261209 par défaut, entier de 0 à 2³² − 1 ; `--rng-seed=<graine>` posé par `alife_add_brick`) ; `Randomness seeded to: <graine>` apparaît dans la sortie de chaque cas (T0.15). Les valeurs tirées par Catch2 ne sont jamais figées dans un test : elles diffèrent d'une version de Catch2 à l'autre.
- **CI Windows** : le job `windows` compile et teste en Release puis en Debug ; le test `outils:debug_release` compare Debug et Release (calcul du projet, fonctions mathématiques hors MSVC, valeurs exactes de `sin` et `cos` en ±0) ([[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]]).
- **Google Benchmark** : budgets N6, si les micro-benchmarks de Catch2 ne suffisent pas. En CI, mesure en nombre d'instructions (cachegrind) : les runners partagés sont trop instables pour mesurer un temps.
- **app-headless** : exécute N4 et N5 et produit un rapport (verdicts et tableaux ; les courbes se tracent depuis les CSV, puis viendront avec le visualiseur). Voir [[Applications]]. Pour l'étage nocturne, `tools/campagne.py` l'appelle.
- **Sanitizers** : ASan, UBSan et TSan sous Linux/Clang. TSan est indispensable pour le parallélisme.
- **Couverture** : llvm-cov, à titre indicatif (pas d'objectif chiffré imposé).
