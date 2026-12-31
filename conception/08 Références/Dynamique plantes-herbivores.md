---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-30
---
# Dynamique plantes-herbivores (référence pour le palier 1)

Fiche demandée pour l'écosystème jouet ([[Feuille de route]], P1 ; [[flora]], [[fauna]], [[interactions]]). Sources consultées le **2026-12-30**. **Aucune valeur n'est proposée** pour le monde jouet : ses réglages viendront d'une exploration.

**Comment lire les statuts.** « Vérifié » : source consultée. Toutes l'ont été à travers un outil qui répond à des questions sur la page ; les numéros de page viennent de lui. « Calcul » : dérivé ici des équations, pas recopié d'une source.

## L'essentiel
1. Une plante à croissance logistique et un herbivore qui se rassasie suffisent à produire des **oscillations**, sans rien ajouter.
2. Plus le milieu est riche, **moins** le système est stable : c'est le paradoxe de l'enrichissement.
3. Avec des individus comptés un par un, le creux d'une oscillation peut toucher zéro. Quatre leviers y remédient : une part de plante non broutable, un peu d'immigration, un monde grand, des déplacements limités.

## Sources
| Id | Source | Lu |
|---|---|---|
| R1 | A. M. de Roos, *Bifurcations in Biological Dynamics: Lecture Notes* (2023), ch. 4, § 4.1 à 4.3 et fig. 4.1. https://staff.fnwi.uva.nl/a.m.deroos/projects/BifurcationTheory/43-HopfPoint-Rosenzweig.html | chapitre |
| R2 | M. L. Rosenzweig, R. H. MacArthur (1963), « Graphical representation and stability conditions of predator-prey interactions », *American Naturalist* 97, 209-223. https://www.journals.uchicago.edu/doi/10.1086/282272 | **non consulté** (modèle d'origine) |
| R3 | M. L. Rosenzweig (1971), « Paradox of enrichment: destabilization of exploitation ecosystems in ecological time », *Science* 171, 385-387. https://experts.arizona.edu/en/publications/paradox-of-enrichment-destabilization-of-exploitation-ecosystems-/ | résumé |
| R4 | I. Noy-Meir (1975), « Stability of grazing systems: an application of predator-prey graphs », *Journal of Ecology* 63, 459-481. https://sciences.ucf.edu/biology/d4lab/wp-content/uploads/sites/23/2024/08/Noy-Meir-1975.pdf | article (copie en partie illisible) |
| R5 | E. González-Olivares, R. Ramos-Jiliberto (2003), « Dynamic consequences of prey refuges in a simple model system… », *Ecological Modelling* 166, 135-146. https://investigadores.anid.cl/en/public_search/work?id=52616 | résumé |
| R6 | T. K. Kar (2005), « Stability analysis of a prey-predator model incorporating a prey refuge », *Commun. Nonlinear Sci. Numer. Simul.* 10, 681-691. https://core.ac.uk/download/357621676.pdf | article |
| R7 | N. R. Smith, B. Meerson, « Extinction of oscillating populations », arXiv:1512.01140. https://ar5iv.arxiv.org/html/1512.01140 | article |
| R8 | V. A. A. Jansen, A. M. de Roos (2000), « The role of space in reducing predator-prey cycles », dans *The Geometry of Ecological Interactions*, Cambridge, 183-201. https://staff.fnwi.uva.nl/a.m.deroos/downloads/pdf_pubs/world/JansenDeRoos2000.pdf | chapitre |
| R9 | M. Holyoak, S. P. Lawler (1996), « Persistence of an extinction-prone predator-prey interaction through metapopulation dynamics », *Ecology* 77, 1867-1879. https://datadryad.org/dataset/doi:10.5061/dryad.p1n86 | résumé |
| R10 | T. Tahara et al. (2018), « Asymptotic stability of a modified Lotka-Volterra model with small immigrations », *Scientific Reports* 8, 7029. https://pmc.ncbi.nlm.nih.gov/articles/PMC5935694/ | article |
| R11 | U. Dobramysl, M. Mobilia, M. Pleimling, U. C. Täuber, « Stochastic population dynamics in spatially extended predator-prey systems », arXiv:1708.07055, § 2.2 à 2.6. https://arxiv.org/pdf/1708.07055 | première moitié |

## 1. Le modèle de Rosenzweig-MacArthur
Écrit ici avec nos mots, plante P et herbivore H (R1 : proie F, prédateur C) :

    dP/dt = r·P·(1 − P/K) − a·P·H / (1 + a·h·P)
    dH/dt = ε·a·P·H / (1 + a·h·P) − μ·H

| Symbole | Sens | Unité (exemple) |
|---|---|---|
| P, H | densités de plante et d'herbivores | J/m², individus/m² |
| r | vitesse de repousse | 1/s |
| K | biomasse maximale, la **richesse** du milieu | J/m² |
| a | surface explorée par herbivore et par unité de temps | m²/s |
| h | temps pour manger une unité de plante | s/J |
| ε | herbivores produits par unité mangée | individus/J |
| μ | mortalité des herbivores | 1/s |

La réponse a·P/(1 + a·h·P) est « de type II » : proportionnelle à P quand la plante est rare, plafonnée à 1/h quand elle abonde.

**Équilibre** (R1) : P* = μ / (a·(ε − μ·h)), et H* = (r/a)·(1 − P*/K)·(1 + a·h·P*). **P* ne dépend ni de r ni de K** : enrichir le milieu nourrit plus d'herbivores, sans laisser plus de plante.

**Trois régimes quand K augmente** (seuils : calcul, cohérent avec les figures de R1) :

| Richesse | Résultat |
|---|---|
| ε ≤ μ·h, ou K < K₁ avec K₁ = P* | les herbivores disparaissent, la plante monte à K |
| K₁ < K < K₂ avec K₂ = (ε + μ·h) / (a·h·(ε − μ·h)) | coexistence stable, souvent avec des oscillations qui s'amortissent |
| K > K₂ | l'équilibre est instable : **oscillations entretenues** (cycle limite) |

Lecture graphique : l'équilibre est stable quand P* se trouve à droite du sommet de la courbe d'équilibre de la plante, situé en (K − 1/(a·h))/2. Enrichir pousse ce sommet au-delà de P*.

**Exemple pour tester une formule, pas pour régler le monde** (paramètres de R1, fig. 4.1) : r = 0,5 ; a = 5 ; h = 3 ; ε = 0,5 ; μ = 0,1 donnent P* = K₁ = 0,1 et K₂ ≈ 0,267. R1 montre une extinction des herbivores à K = 0,08, une coexistence stable à 0,15 et 0,25, un cycle à 0,30.

**Paradoxe de l'enrichissement** (R3) : dans six modèles d'exploitation, apporter plus de ressource déstabilise l'équilibre. Le danger vient de l'amplitude : les creux passent près de zéro.

**Statut : vérifié** pour les équations, l'équilibre et les régimes ; **calcul** pour K₁, K₂ et la lecture graphique ; **à vérifier** : la forme exacte dans R2.

## 2. Ce qui change avec des individus dans l'espace
**Petites populations.** Sans immigration, une population comptée en individus finit par s'éteindre ; la question est quand. Pour ce modèle rendu aléatoire, en régime de cycle, le temps moyen avant extinction croît **exponentiellement** avec la taille N du système (R7, fig. 6). La voie la plus probable y est : la proie disparaît, puis le prédateur suit (R7). Agrandir le monde allonge donc beaucoup la persistance.

**Part de plante non broutable.**
- Noy-Meir traite notre cas, plante logistique et troupeau. Sans réserve non broutable, le surpâturage peut éteindre la végétation ; avec elle, il reste un état bas mais vivant (R4, p. 464). Si le nombre d'herbivores varie, le système oscille alors dans un cycle au lieu de s'éteindre (R4, p. 472).
- Pour une plante logistique c'est vital : à P = 0, la repousse r·P·(1 − P/K) est nulle, donc **une plante mangée entièrement ne repousse jamais** (calcul).
- Une proportion protégée m revient à remplacer a par a·(1 − m) : K₁ et K₂ sont divisés par (1 − m) (calcul). La stabilité gagne, mais un refuge trop grand affame les herbivores. R5 décrit la même suite : cycles, puis équilibre stable, puis disparition du prédateur.
- **Désaccord** : qu'un refuge stabilise toujours est une simplification contestée, et une proportion fixe n'a pas le même effet qu'une quantité fixe (R6, qui cite Taylor et Maynard Smith).

**Immigration.** Une petite arrivée constante, de proies ou de prédateurs, suffit à stabiliser des modèles de type Lotka-Volterra, y compris avec une réponse de type II ; une émigration les déstabilise (R10). L'étude ne porte **pas** sur le modèle avec plante logistique. En pratique, l'immigration répare aussi une extinction : elle peut donc **masquer** un écosystème non viable.

**Espace et déplacements.**
- Quand les prédateurs se déplacent peu, les densités globales restent presque constantes ; quand ils sont bien mélangés, on retrouve les cycles du modèle sans espace (R8, p. 185-186, d'après de Roos et collègues, 1991).
- Mécanisme : les régions oscillent chacune à son rythme et leurs écarts se compensent (R8, p. 186-187). Sur réseau, l'amplitude globale décroît comme l'inverse de la racine carrée de la taille (R11, § 2.3).
- Expérience avec deux protistes (R9) : flacons isolés de 30 mL, prédateur perdu en 19 jours en moyenne ; même volume total d'un seul tenant, 70 jours ; flacons reliés, les deux espèces encore là à 130 jours, fin de l'essai.

**Statut : vérifié** (R4, R7, R8, R10, R11 consultés ; R5, R9 par leur résumé), sauf les lignes « calcul ».

## 3. Ce qui gouverne la stabilité, ce qu'un test peut vérifier
| Levier dans le monde jouet | Paramètre | Effet attendu |
|---|---|---|
| Biomasse maximale et densité des plantes | K | plus = plus d'herbivores, mais plus d'oscillations |
| Vitesse, portée de perception | a | plus = moins de plante laissée, moins stable |
| Durée d'une bouchée, digestion | h | crée le plafond, donc les cycles ; trop long, l'herbivore ne vit plus |
| Énergie tirée d'une bouchée, coût d'une naissance | ε | plus = moins stable |
| Coût de la vie, âge maximal | μ | plus = plus stable, jusqu'à l'extinction des herbivores |
| Vitesse de repousse | r | n'agit ni sur P* ni sur K₂ ; règle H* et le rythme |
| Part non broutable | m | évite la mort des plantes ; amortit |
| Immigration | — | amortit ; à compter à part |
| Taille du monde, mobilité | N, déplacement | plus grand et moins mélangé = plus régulier |

Les effets de a, h, ε et μ sur la stabilité se lisent sur K₂ (calcul).

**Tests possibles**
- *Exacts* : une plante seule suit la courbe logistique P(t) = K / (1 + (K/P₀ − 1)·e^(−r·t)) ; rien n'est brouté sous la part protégée ; énergie prélevée = énergie reçue + pertes.
- *Limites* : sans herbivore, les plantes vont à K ; sans plante, les herbivores meurent tous dans le délai prévu par leurs réserves.
- *Sens de variation*, sur plusieurs graines et avec la même liste dans les deux bras : enrichir augmente l'amplitude relative ; réduire le monde raccourcit la persistance ; supprimer la part protégée aggrave les extinctions.
- *Persistance* : dans une part fixée des graines, il reste des herbivores après N jours, **immigration coupée ou comptée**.
- *Quelque chose se passe* : broutage cumulé, naissances et morts au-dessus d'un plancher, contre le monde figé qui réussirait tout (leçon du palier 0).

**À ne pas exiger** : une période ou une amplitude tirée des formules, des cycles réguliers (un grand monde peu mélangé peut n'en montrer aucun à l'échelle globale), ni la valeur exacte de K₂.

## Ce que le modèle ne prétend pas
- Le monde jouet n'est **pas** une simulation de ces équations : elles supposent des densités continues et un mélange parfait. Elles donnent des sens de variation, pas des valeurs.
- La plante-disque à repousse logistique et la part non broutable sont des **conventions** du palier 1, remplacées au palier 3.
- Il n'y a pas de trace de référence versionnée : si l'architecte veut comparer à ces équations, les intégrer à part suffit (Brian2 et NEST n'y servent pas).

## Points incertains
1. R2, l'article fondateur, n'a pas été lu ; les équations viennent du cours R1.
2. L'effet de l'immigration n'est pas sourcé pour une plante logistique : à explorer.
3. La correspondance entre les réglages du monde (vitesse, vision, bouchée) et a, h, ε est approximative : à mesurer dans le monde si on veut s'en servir.
4. L'article de de Roos et collègues (1991, *Proc. R. Soc. B* 246, 117-122) n'est connu que par R8.
5. K₁, K₂ et l'effet de m sont calculés ici : à refaire par le relecteur avant d'en tirer un test.
