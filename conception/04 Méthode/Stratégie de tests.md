---
tags: [méthode, tests]
statut: proposé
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
| **N3 Fidélité des modèles** | Le modèle reproduit-il un comportement de référence connu ? | diffusion = gaussienne analytique ; courbe fréquence-courant d'un neurone ; dépression synaptique de Tsodyks-Markram ; fenêtre de type STDP qui émerge de la règle calcique ; étiolement à l'ombre | à chaque commit |
| **N4 Scénario écologique** | La simulation complète atteint-elle les critères du palier ? | « une monoculture atteint un équilibre de biomasse en moins de N jours dans 95 % des graines » | version courte à chaque PR ; complète chaque nuit |
| **N5 Expérience comportementale** | Un mécanisme apporte-t-il ce qu'on attend ? | **ablation** : animaux avec plasticité contre sans plasticité dans un environnement variable ; la différence doit être significative | chaque nuit, et à chaque palier |
| **N6 Performance** | Respecte-t-on les budgets ? | coût par neurone-pas, requêtes spatiales, temps par jour simulé | à chaque PR (machine stable) |

## Règles pour les tests de simulation (N4, N5)
- **Plusieurs graines aléatoires** : un jeu de référence fixe (par exemple 20 graines). Un critère s'exprime en proportion (« dans au moins 18 graines sur 20 »), jamais sur une exécution unique.
- **Pas de tests aléatoirement instables** : avec des graines fixes, le résultat est déterministe. Un test qui change de verdict signale un vrai changement de comportement.
- **Contrôles et ablations** : pour attribuer un effet à un mécanisme, on compare toujours avec ce mécanisme désactivé, toutes choses égales par ailleurs.
- **Les critères sont écrits avant l'implémentation du palier** et versionnés dans `scenarios/`. Les modifier passe par la porte 1.
- **Exécutions de référence** : les métriques clés d'un scénario sont figées. Une dérive au-delà d'une tolérance alerte, même si les critères restent verts.

## Exemple de fichier de scénario (TOML, voir [[ADR-0010 Outillage de tests et format des scénarios]])
```toml
[scenario]
nom = "palier2_monoculture_ombre"
profil = "mini"
graines = "reference_20"
duree_jours = 120

[monde]
taille_m = [30, 30]
topologie = "tore"
climat = "tempere_stable"

[population_initiale]
plantes = { espece = "herbacee_a", nombre = 200, repartition = "uniforme" }

[[evenements]]
jour = 60
type = "ombre_artificielle"
zone = { centre = [50, 50], rayon_m = 20 }

[[criteres]]
metrique = "biomasse_totale"
condition = "equilibre_avant_jour"
valeur = 50
proportion_graines_min = 0.95

[[criteres]]
metrique = "hauteur_moyenne_zone_ombre / hauteur_moyenne_hors_zone"
condition = "superieur_a"
valeur = 1.2
au_jour = 120
proportion_graines_min = 0.9
```

## Outillage retenu
- **Catch2 v3** : tests N1 à N3, avec une syntaxe en sections lisible comme une spécification et des micro-benchmarks intégrés.
- **RapidCheck** : tests de propriétés N2.
- **Google Benchmark** : budgets N6, si les micro-benchmarks de Catch2 ne suffisent pas.
- **app-headless** : exécute N4 et N5 et produit un rapport (verdicts, courbes).
- **Sanitizers** : ASan, UBSan et TSan sous Linux/Clang. TSan est indispensable pour le parallélisme.
- **Couverture** : llvm-cov, à titre indicatif (pas d'objectif chiffré imposé).
