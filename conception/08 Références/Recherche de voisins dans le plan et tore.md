---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-23
---
# Recherche de voisins dans le plan et tore (référence pour T0.8)

Fiche demandée pour [[T0.8 - Index spatial et topologie]] (but : [[Palier 0 - Fondations#T0.8 spatial : index horizontal et topologie]] ; décision : [[ADR-0012 Topologie du monde]]). Elle porte sur des algorithmes et sur l'arithmétique en `float`. Sources consultées le **2026-12-23**.

**Trois appuis, toujours distingués**
- **Source** : article ou manuel consulté.
- **Démonstration** : argument écrit ici, vérifiable à la lecture.
- **Essai** : programme jetable (B1 à B11), Clang 18.1.3, `-O2 -ffp-contract=off`, x86-64. Un essai n'est pas une source.

**Notations.** L : côté du monde (m). s : côté réel d'une cellule, L / n. n : nombre de cellules par axe. r : rayon de la requête. R : rayon d'un disque. ulp(x) : écart entre deux `float` voisins autour de x ; ulp(250) = 2⁻¹⁶ m, soit 15 µm. fl(·) : résultat arrondi en `float`.

## L'essentiel
1. **« Côté ≥ 2 × portée » ne suffit pas pour le rayon** : un disque touché a son centre jusqu'à portée + R. Il faut **L > 2 × (portée + plus grand rayon)**. Sinon : 2,3 % d'impacts faux en essai.
2. **L'invariance par translation est fausse en `float` quelconque**, et **exacte au bit près** si positions, translation et côté sont multiples d'un pas p = 2ᵏ avec L ≤ 2²³ × p. Pour 250 m : p ≥ 2⁻¹⁵ m (0,03 mm).
3. **« Exactement le résultat exhaustif » a un sens si les deux recherches appliquent la même formule**, dans le même ordre d'opérations. L'index ne doit que choisir les cellules, **avec une marge**.
4. **Un nuage aléatoire ne détecte pas** un voisin perdu par arrondi : 0 cas sur 72 millions. Il faut des cas construits.
5. **Une cellule peut être visitée deux fois** même quand L ≥ 2 × portée.
6. **La règle publiée « un anneau de plus » pour les k plus proches est fausse** : contre-exemple en section 6.

## Sources

| Id | Source | Consultée | URL |
|---|---|---|---|
| S1 | GROMACS, *Reference manual*, « Periodic boundary conditions », éq. 13 et 14 | oui | https://manual.gromacs.org/current/reference-manual/algorithms/periodic-boundary-conditions.html |
| S2 | D. Goldberg, « What Every Computer Scientist Should Know About Floating-Point Arithmetic », *ACM Computing Surveys*, 1991 (réédition Oracle) ; « The IEEE Standard », « Operations » ; « The Details », « Rounding Error », théorème 11 | oui (deux tiers de la page) | https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html |
| S3 | S. Green, *Particle Simulation using CUDA*, NVIDIA, 2010 (v1.3), p. 5 à 7 | oui | https://developer.download.nvidia.com/assets/cuda/files/particles.pdf |
| S4 | J. Amanatides, A. Woo, « A Fast Voxel Traversal Algorithm for Ray Tracing », Eurographics 1987 | oui (texte de l'auteur) | https://www.eecs.yorku.ca/~amana/research/grid.pdf ; notice : https://diglib.eg.org/handle/10.2312/egtp19871000 |
| S5 | E. Haines, J. Günther, T. Akenine-Möller, « Precision Improvements for Ray/Sphere Intersection », *Ray Tracing Gems*, 2019, chap. 7, p. 87 à 94 | oui (équations en partie illisibles à l'extraction) | https://doi.org/10.1007/978-1-4842-4427-2_7 |
| S6 | G. Mei, N. Xu, L. Xu, « Improving GPU-accelerated Adaptive IDW Interpolation Algorithm Using Fast kNN Search », arXiv 1601.05904, sections 3.2 et 4.1 | oui | https://arxiv.org/pdf/1601.05904 |
| S7 | M. Chalela et al., « GriSPy: A Python package for Fixed-Radius Nearest Neighbors Search », arXiv 1912.09585 | oui | https://arxiv.org/pdf/1912.09585 |
| S8 | M. P. Allen, D. J. Tildesley, *Computer Simulation of Liquids* | **non** : à vérifier | — |
| S9 | N. J. Higham, *Accuracy and Stability of Numerical Algorithms* ; J.-M. Muller et al., *Handbook of Floating-Point Arithmetic* | **non** : à vérifier | — |

Pages de S4 dans les actes : non vérifiées.

## 1. Image minimale
**Formule**, par axe, avec a et b dans [0, L) :

d = b − a ; si d ≥ L/2, d ← d − L ; sinon si d < −L/2, d ← d + L.

- **Condition** : chaque particule n'interagit que par son image la plus proche ; la portée doit être **strictement** inférieure à la moitié du plus petit côté (S1, éq. 13).
- **Ce que la condition apporte vraiment** (démonstration). L'image minimale par axe donne toujours la plus petite distance, même au-delà de L/2 : chaque axe se minimise séparément. La condition garantit autre chose, que l'élément n'a **qu'une** image à portée. Elle compte donc quand la **direction** intervient (cône, rayon) ; le disque et les k plus proches restent justes sans elle.
- **À exactement L/2**, les deux images sont à la même distance dans deux directions opposées. Avec `d > L/2` ou `std::remainder`, le signe dépend de la position : a = 0, b = 125, L = 250 donnent + 125 ; translatés de 200, − 125 (essai B1). La forme **demi-ouverte** ci-dessus donne − 125 dans les deux cas.
- **Autres formes** : `std::remainder(d, L)` et `d − L × nearbyint(d / L)` ont donné les mêmes valeurs que la comparaison (avec `>`) sur 8 millions de paires et deux côtés (B1). La comparaison est la plus simple ; elle suppose les positions dans [0, L).

**Exactitude de la différence**
- **Sterbenz** : si b/2 ≤ a ≤ 2b, alors b − a est exact (S2, théorème 11).
- **Hors de ce cas**, la différence peut être arrondie. Essai B1, L = 250 :

| Paires | Différences exactes |
|---|---|
| toutes | 70,5 % |
| conditions de Sterbenz | 100 % |
| proches (5 m au plus), sans passer le raccord | 99,7 % |
| proches, **à travers le raccord** | **1,5 %** ; erreur au plus 7,6 µm, soit ulp(L)/2 |

- **Repli dans [0, L), piège classique** : `fmod(x, L)`, puis `+ L` si le reste est négatif, rend **exactement L** pour x = −10⁻⁹ (B2). La position sort alors du domaine.

**Statut : vérifié** (S1, S2) ; référence d'Allen et Tildesley **à vérifier**.

## 2. Invariance par translation en `float`
**En général, elle est fausse.** Essai B3, 50 000 points sur 250 × 250 m, disque de 5 m, 20 000 requêtes, avant et après une translation avec repli :

| Coordonnées et translation | Requêtes dont une distance change | Requêtes dont l'ensemble change |
|---|---|---|
| quelconques | 15 249 (76 %) | 2 |
| multiples de 2⁻¹⁵ m | **0** | **0** |

**Condition suffisante d'exactitude** (démonstration). Soit p = 2ᵏ. Si les positions, la translation et L sont multiples de p, et si **L ≤ 2²³ × p** :
1. Un multiple de p de valeur absolue au plus 2²⁴ × p est représentable en `float` (24 bits de mantisse).
2. x + t < 2L ≤ 2²⁴ × p : la somme est représentable. Or IEEE 754 demande le résultat exact, puis arrondi (S2) : un résultat représentable est donc rendu sans erreur. Même argument pour x + t − L.
3. Les positions translatées restent multiples de p, dans [0, L). Les différences et leur repli par ± L sont exacts pour la même raison.
4. La translation ajoute à b − a un multiple de L ; l'image minimale demi-ouverte est donc **la même, bit pour bit**. Tout ce qui se calcule ensuite à partir de ces différences (carrés, sommes, racines, tris) est identique, **même arrondi**.

**Essai B4** : 50 translations de suite, paires à L/2 comprises, dix millions de comparaisons par ligne.

| L | Pas | L / p | Écarts |
|---|---|---|---|
| 250 | 2⁻¹⁵ | 2²²·⁹⁷ | 0 |
| 256 | 2⁻¹⁵ | 2²³ | 0 |
| 250 | 2⁻¹⁶ | 2²³·⁹⁷ | 81 % |
| 30 | 2⁻¹⁸ | 2²²·⁹¹ | 0 |
| 30 | 2⁻¹⁹ | 2²³·⁹¹ | 81 % |

La limite 2²³ est donc la bonne. Un pas plus gros (2⁻¹⁰ m, environ 1 mm) convient à tous les mondes jusqu'à 8 192 m et crée des distances égales, qui exercent le tri par identifiant.

**Statut : vérifié** pour S2 ; démontré et essayé pour la condition. Higham et Muller **à vérifier**.

## 3. Grille uniforme
- **Construction** : numéro de cellule linéaire, tri des particules par cellule, début et fin de chaque cellule dans un tableau (S3, p. 6 ; S6). Deux entiers par cellule suffisent (S6). Le tri par comptage donne le même tableau en un passage et garde l'ordre d'entrée dans une cellule (démonstration : il est stable).
- **Taille de cellule** : Green prend le diamètre des particules, et visite les 27 cellules voisines en 3D (S3, p. 5), soit 9 dans le plan pour r ≤ s. GriSPy choisit le nombre de cellules par mesure et ne donne pas de règle (S7). **Pas de règle universelle** : la visite couvre (2m + 1)² cellules, avec m = ⌈r / s⌉.
- **Doublons sur un petit tore** : si 2m + 1 > n, une même colonne est visitée deux fois. **« L ≥ 2 × portée » ne l'empêche pas** (B5) :

| L | Cellule | r | n | m | Visites d'une même colonne |
|---|---|---|---|---|---|
| 250 | 5 | 5 | 50 | 1 | 1 |
| 20 | 5 | 10 | 4 | 2 | **2** |
| 10 | 5 | 5 | 2 | 1 | **2** |
| 10 | 10 | 5 | 1 | 1 | **3** |

  Parade : si 2m + 1 ≥ n sur un axe, visiter une fois chacune des n colonnes.
- **Cellule hors grille** : avec `int(v * (n / L))`, une position juste sous L peut donner la cellule n. 1 156 cas sur 10 000 couples (n, L) essayés (B6). Borner à n − 1.
- **Voisin perdu par arrondi** (B7). Cellules de 5 m, bornes calculées par fl(c − r) et fl(c + r) :
  - exemple complet : x = 14,9999981 ; c = 47,4957657 ; r = 32,4957657. L'exhaustif **accepte** x (distance calculée : r), mais fl(c − r) = 15 exactement, donc la cellule de x n'est pas visitée ;
  - points construits au bord des cellules : 157 936 pertes sur 55,5 millions quand r va jusqu'à 40 m ; aucune quand r ≤ 4,9 m, plus petit que la cellule ;
  - **tirage uniforme, r de 5 à 40 m : aucune perte sur 72 millions** ;
  - avec une **marge de 4 ulp(L)** ajoutée à r pour choisir les cellules : aucune perte.
- **Pourquoi une marge de cet ordre suffit** (démonstration, à une constante près) : une distance acceptée dépasse r d'au plus ulp(L)/2 (différence arrondie) plus quelques 2⁻²⁴ × r (carrés) ; les bornes sont arrondies à ulp(L)/2 près. Le calcul de la cellule est croissant : il n'ajoute pas de perte s'il est **le même** pour les points et pour les bornes.

**Statut : vérifié** pour la construction ; **démontré et essayé** pour les défauts. Aucune source consultée ne décrit les doublons.

## 4. Traversée de la grille par un rayon
**Algorithme** (S4) : `tMax` par axe est la valeur de t à la prochaine frontière de cellule, `tDelta` l'écart de t entre deux frontières, `step` vaut ± 1. À chaque tour, on avance sur l'axe dont `tMax` est le plus petit.
- **Objet à cheval sur plusieurs cellules** : un impact ne compte que si son t ne dépasse pas la sortie de la cellule courante (S4). Un numéro de rayon noté dans l'objet évite de le tester deux fois (S4) ; cette écriture est **incompatible avec des requêtes `const` en parallèle**.
- **Départ hors de la grille** : partir du point d'entrée (S4). Sans objet sur un tore.
- S4 ne parle **ni des égalités ni des erreurs d'arrondi**.

**Pièges** (démonstrations et essais)
- **Disques rangés par leur seul centre** (B8, cellules de 5 m, portée de 40 m) : un disque déborde de sa cellule et peut être touché depuis la voisine. Impacts faux : 0,02 % pour R = 0,1 ; 1,2 % pour R = 0,5 ; **13 % pour R = 2**. Il faut visiter les cellules à moins de R du rayon, et n'arrêter que si l'impact précède tout ce qui reste à visiter, voisinage compris.
- **Rayon parallèle à un axe** : distance / 0 donne l'infini, ce qui convient. Mais **0 / 0 donne NaN** si le départ est aussi sur une frontière. `tMaxX < tMaxY` est alors toujours faux : si le NaN est sur Y, la boucle avance sur Y sans fin.
- **Cumul d'arrondis** : `tMax += tDelta` diffère du calcul direct dans 79 % des cas après 50 cellules, jusqu'à 0,22 mm le long de l'axe (B9). Recalculer `tMax` par un produit, ou prendre une marge.
- **Tore** : replier le numéro de cellule, pas la position du rayon. Tester chaque disque par l'image minimale depuis l'origine, sous la condition de la section 5.
- **Autre voie, sans traversée** : énumérer les cellules du rectangle qui contient le segment, élargi de R, et garder le plus petit t. Plus de cellules visitées, aucun des pièges ci-dessus. Coût non mesuré.

**Statut : vérifié** pour l'algorithme ; démontré et essayé pour les pièges.

## 5. Intersection rayon-disque
f = origine − centre ; d = direction ; a = d·d ; b′ = −f·d ; c = f·f − R².

- **Forme naïve** : Δ = b′² − a·c. En `float`, f·f − R² perd R quand le centre est loin (S5, p. 89 et 90).
- **Forme stable** (S5, p. 90 à 92) : Δ = R² − |f + (b′/a) d|², c'est-à-dire R² moins le carré de la distance du centre à la droite. Démonstration : |f + (b′/a) d|² = f·f − b′²/a, donc a × Δ = b′² − a·c.
- **Racines** : q = b′ + signe(b′) × √(a × Δ), puis t₀ = c / q et t₁ = q / a (S5, p. 91 et 92). Les facteurs a sont illisibles à l'extraction ; ils sont retrouvés par le calcul ci-dessus.
- **Essai B10**, centres de 20 à 120 m, droites passant à 2R au plus du centre :

| R | Verdicts faux, forme naïve | Verdicts faux, forme stable |
|---|---|---|
| 0,02 | **21 %** | 0,002 % |
| 0,1 | 1,0 % | 0,0003 % |
| 0,5 | 0,05 % | 0,0001 % |

- **Origine dans le disque** : c < 0 (S5, p. 93). Le livre choisit alors l'autre racine, la sortie. **Pour un œil, « premier disque touché » demande une convention** : t = 0, ou disque ignoré (soi-même).
- **Centre derrière et origine dehors** : b′ < 0 et c > 0, pas d'impact (S5, p. 93).
- **Tangence** : Δ = 0, une seule racine. Le verdict n'est pas fiable au dernier bit, dans aucune forme : ne pas l'exiger d'un test, sauf sur des valeurs exactes en `float`.
- **Direction** : (cos, sin) en `float` n'a pas exactement la norme 1. Garder a dans les formules, ou écrire dans le contrat qu'on le suppose égal à 1.

**Condition sur le tore** (démonstration). Si l'impact a t ≤ portée, le centre est à portée + R au plus. Il n'a qu'une image à cette distance si **L > 2 × (portée + R)**. Exemple : L = 20, portée 10, R = 1, centre réel 10,9 m devant. L'impact est à 9,9 m, mais l'image minimale est 9,1 m **derrière** : raté. Essai B11, L = 20, portée 10, R = 1 : 2 716 impacts faux sur 116 073 (2,3 %).

**Statut : vérifié** pour S5, sous réserve des facteurs a ; démontré et essayé pour la condition.

## 6. k plus proches voisins
**Principe** : visiter la cellule du centre, puis des anneaux croissants (S6 ; S7 procède par couronnes de rayon croissant).

**Désaccord avec une source.** S6 arrête la recherche au premier anneau où k points sont trouvés, **plus un anneau**, et le justifie par un exemple. **C'est insuffisant.** Contre-exemple (cellules de 1 m, k = 1) :
- centre (10,01 ; 10,01) ; A (10,99 ; 10,99), même cellule, à 1,386 m ;
- B (8,9 ; 10,01), deux cellules plus loin, à **1,110 m**. L'arrêt après un anneau de plus rend A ; la réponse est B.

**Critère correct** (démonstration). Après les anneaux 0 à m, tout point non visité est à D = m × s + o au moins, où o est la distance du centre au bord le plus proche de sa cellule. On s'arrête quand la distance du k-ième candidat est **strictement** inférieure à D. L'inégalité est stricte : à distance égale, un point non visité d'identifiant plus petit doit passer devant. En `float`, retirer à D la marge de la section 3.

| Critère (30 000 requêtes, 200 points) | Requêtes fausses |
|---|---|
| arrêt dès que k points sont trouvés | 17,1 % |
| un anneau de plus (S6) | 0,033 % |
| distance du prochain anneau | **0** |

- **Tore** : ne jamais visiter une colonne deux fois ; quand toutes les cellules sont vues, s'arrêter.
- **Moins de k éléments** admis par le filtre : la recherche doit finir et rendre ce qui existe.
- Le défaut de S6 est rare : un test sur quelques centaines de nuages peut ne pas le voir. Prendre le contre-exemple comme test.

**Statut : vérifié** pour le principe ; critère d'arrêt démontré et essayé, contre S6.

## 7. Cône
v = élément − origine (image minimale) ; u = direction unitaire ; α = demi-angle.

- **Produit scalaire** : v·u ≥ cos(α) × |v|. Vrai pour tout α de 0 à 180°, **sans élever au carré** : au carré, il faudrait traiter à part les signes, car cos(α) < 0 au-delà de 90°.
- **`atan2`** : demande de replier la différence d'angles, et un appel par élément. Désaccord entre les deux formes : 1 cas sur 4 millions, au bord.
- **α = 180°** : le produit scalaire en `float` **exclut 15,8 %** des points situés exactement derrière, parce que v·u passe juste sous −|v|. Il faut un cas à part : α ≥ π donne le disque.
- **α = 90°** : cos(π/2) en `float` vaut −4,4 × 10⁻⁸, pas 0. Un point exactement de côté est inclus.
- **Point confondu avec l'origine** : 0 ≥ 0, donc inclus quel que soit le cône. Avec `atan2(0, 0) = 0`, il ne serait inclus que pour certaines directions. À fixer par contrat.
- **Exactement à L/2 en tore** : direction ambiguë (section 1). Forme demi-ouverte, ou portée strictement inférieure à L/2.
- Sous Windows, cos et sin peuvent différer entre Debug et Release ([[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]]) : un élément au bord du cône peut changer de côté.

**Statut** : démontré et essayé ; **aucune source publiée consultée**, à vérifier.

## Points incertains et essais pour trancher
1. **Marge de 4 ulp(L)** : essayée pour L = 250, s = 5, r ≤ 40. À rejouer avec les côtés et cellules des profils du projet.
2. **Traversée ou rectangle élargi** pour le rayon : compter les instructions des deux dans `sandbox/`.
3. **Équations 9 et 10 de S5** : lire le PDF à l'œil pour confirmer les facteurs a.
4. **MSVC** : aucun essai. L'argument de la section 2 ne dépend que d'IEEE 754, avec `/fp:precise`.

## Conséquences pour la fiche T0.8
Sans modifier la fiche de tranche ; à reprendre par l'architecte.

**Pour que « résultat de la recherche exhaustive » soit vrai et testable**
- Écrire **la formule** de chaque verdict, dans l'ordre des opérations, en `float` : différence, image minimale demi-ouverte, d² = dx·dx + dy·dy. L'exhaustif du test applique la même formule à tous les éléments. Il ne s'agit **pas** de géométrie exacte.
- Fixer **la comparaison** : `d2 <= r * r` et `sqrt(d2) <= r` diffèrent. Pour d² juste au-dessus de r², la seconde accepte dans 53 % des cas.
- Fixer **la clé de tri** : d² ou distance. Entre 25 et 26 m², 60 % des d² voisins ont la même racine en `float` : trier par d² puis publier la distance peut montrer deux distances égales avec des identifiants en désordre.
- Dire que l'index élargit son choix de cellules d'une marge, sans élargir le verdict, et visite chaque cellule une seule fois.
- **Tests construits**, en plus des nuages : exemple de la section 3 (voisin perdu), petits mondes de la section 3 (doublons), contre-exemple de la section 6, disque débordant (section 4), point confondu, α = 180°.

**Pour que « translater ne change rien » soit vrai et testable**
- Écrire la condition : positions, translation et côté multiples d'un pas 2ᵏ, L ≤ 2²³ × pas. Comparaison alors **bit à bit**, distances comprises. Hors de cette condition, le critère est faux ; ne pas le remplacer par une tolérance sur les ensembles.
- Image minimale demi-ouverte, sinon le cône et le rayon échouent à L/2.
- C'est une propriété des tests : dans une simulation, les positions ne sont pas sur ce pas.

**Contraintes à vérifier à la construction ou à l'appel**
- Rayon : **L > 2 × (portée + plus grand rayon)**, et non 2 × portée comme l'écrivent le palier et ADR-0012. L'index connaît le plus grand rayon à la reconstruction, pas à la construction : dire **quand** le monde est refusé. L'esquisse d'interface n'a d'ailleurs **aucun paramètre de portée déclarée**.
- Cône : L ≥ 2 × portée suffit avec la forme demi-ouverte ; strict sinon.
- Domaine : positions dans [0, L), L exclu ; dire qui replie, et que le repli ne rend jamais L.
- Direction nulle, k = 0, portée nulle, valeurs non finies : à préciser.

**Questions que la rubrique du palier laisse ouvertes**
- Le disque et le cône testent-ils le **centre** ou le **bord** de l'élément (`Element` a un rayon) ? Si c'est le bord, la recherche de cellules s'élargit du plus grand rayon.
- Un rayon qui part de l'intérieur d'un disque le touche-t-il à t = 0 ? L'animal se voit-il lui-même ?
- À t égal, le rayon départage-t-il par l'identifiant, comme les autres requêtes ?
