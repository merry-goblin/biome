---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-22
---
# Philox et distributions aléatoires (référence pour T0.6)

Fiche demandée pour [[T0.6 - Aléatoire à compteur]] : définition et vecteurs de test de Philox4x32-10, conversions, distributions, tolérances statistiques. Voir [[ADR-0024 Aléatoire à compteur]] et [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]]. Sources consultées le **2026-12-22**.

**Comment lire les statuts**
- « Vérifié » : source consultée, ou calcul refait et contrôlé par un essai décrit en fin de fiche.
- Les fichiers de code (S2 à S4, S8 à S11) ont été lus directement. Les articles et pages web (S1, S5 à S7, S12 à S16) ont été lus à travers un outil qui répond à des questions sur la page, souvent depuis une copie en cache : les faits en sont repris, mais les numéros de page viennent de cet outil.
- Une seule citation littérale dans la fiche (question 3). Le reste est reformulé.

**Notations.** `mulhi` et `mullo` : 32 bits hauts et bas du produit 32 × 32 → 64. ⊕ : ou exclusif. U : uniforme. N : nombre de tirages. σ² : variance. μ4 : moment centré d'ordre 4. ln : logarithme népérien.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | J. K. Salmon, M. A. Moraes, R. O. Dror, D. E. Shaw, « Parallel random numbers: as easy as 1, 2, 3 », SC11, 2011 ; sections 2 à 5 | article (source primaire), copie d'un site de cours | https://users.cs.utah.edu/~hari/teaching/bigdata/random123sc11.pdf |
| S2 | Random123, `include/Random123/philox.h`, commit `9545ff6413f258be2f04c1d319d99aaef7521150` (30 novembre 2021, v1.14.0 + 5 commits) | code de référence des auteurs (licence BSD à 3 clauses) | https://github.com/DEShawResearch/random123 |
| S3 | Random123, `tests/kat_vectors`, même commit | vecteurs de test des auteurs | même dépôt |
| S4 | Random123, `docs/cbrng.dox`, `include/Random123/uniform.hpp`, `include/Random123/boxmuller.hpp`, même commit | documentation et code des auteurs | même dépôt |
| S5 | T. Wartel, D. R. C. Hill, « Assessing the Stochastic Properties of Modern Pseudo-Random Generators for Parallel Computing », arXiv 2605.18227 | prépublication, **non officiel** | https://arxiv.org/pdf/2605.18227 |
| S6 | D. Lemire, « Fast Random Integer Generation in an Interval », DOI 10.1145/3230636 (ACM TOMACS, 2019 : revue et année d'après la demande, non affichées par arXiv) ; lu dans la version arXiv 1805.10941v4 (sections 3 et 4, annexe A) | article (source primaire), version de l'auteur | https://arxiv.org/pdf/1805.10941v4 |
| S7 | Microsoft Learn, « _umul128 » (mise à jour du 2021-08-03) et « Data Type Ranges » (mise à jour du 2024-06-13) | documentation officielle | https://learn.microsoft.com/en-us/cpp/intrinsics/umul128 ; https://learn.microsoft.com/en-us/cpp/cpp/data-type-ranges?view=msvc-170 |
| S8 | D. Lemire, dépôt FastShuffleExperiments, `cpp/rangedrand.h`, branche `master` | code de l'auteur de S6 | https://github.com/lemire/FastShuffleExperiments |
| S9 | NumPy 2.1.0, `numpy/random/src/distributions/distributions.c` et `numpy/random/_common.pxd` | code d'une bibliothèque établie | https://github.com/numpy/numpy/tree/v2.1.0 |
| S10 | libstdc++ de GCC 13, `include/bits/random.tcc` | code d'une bibliothèque établie (miroir) | https://github.com/gcc-mirror/gcc/tree/releases/gcc-13 |
| S11 | microsoft/STL, `stl/inc/__msvc_int128.hpp`, branche `main` (pas la version livrée avec Visual Studio 2022) | code source officiel | https://github.com/microsoft/STL |
| S12 | MathWorld, « Box-Muller Transformation » ; cite G. E. P. Box, M. E. Muller, « A Note on the Generation of Random Normal Deviates », Ann. Math. Stat. 29, 610-611, 1958 | encyclopédie (source secondaire) | https://mathworld.wolfram.com/Box-MullerTransformation.html |
| S13 | L. Devroye, *Non-Uniform Random Variate Generation*, 1986, chapitre X, section 3, p. 502-516 | livre, mis en ligne par l'auteur | https://luc.devroye.org/chapter_ten.pdf |
| S14 | W. Hörmann, « The transformed rejection method for generating Poisson random variables », Insurance: Mathematics and Economics 12(1), 39-45, 1993 | notice bibliographique seule, sans résumé | https://ideas.repec.org/a/eee/insuma/v12y1993i1p39-45.html |
| S15 | MathWorld, « Sample Variance Distribution », équations 1 et 4 | encyclopédie | https://mathworld.wolfram.com/SampleVarianceDistribution.html |
| S16 | [[Précision de sin et cos]] | fiche du projet | — |

**Non consultés** : l'article de Box et Muller (1958), celui de Hörmann (1993), et D. E. Knuth, *The Art of Computer Programming*, vol. 2, § 3.4.1.

## 1. Définition exacte de Philox4x32-10
**Entrées** : compteur de quatre mots de 32 bits (c0, c1, c2, c3), clé de deux mots (k0, k1). **Sortie** : quatre mots de 32 bits.

| Constante | Valeur | Rôle |
|---|---|---|
| M0 | `0xD2511F53` | multiplie c0 |
| M1 | `0xCD9E8D57` | multiplie c2 |
| W0 | `0x9E3779B9` | s'ajoute à k0 |
| W1 | `0xBB67AE85` | s'ajoute à k1 |

**Un tour** (S2, `_philox4x32round`) ; les quatre nouveaux mots se calculent à partir des anciens :
- c0' = mulhi(M1, c2) ⊕ c1 ⊕ k0
- c1' = mullo(M1, c2)
- c2' = mulhi(M0, c0) ⊕ c3 ⊕ k1
- c3' = mullo(M0, c0)

**Clé** : k0 ← k0 + W0 et k1 ← k1 + W1, modulo 2³².

**Enchaînement** : 10 tours. Le premier emploie la clé **telle quelle**. La clé avance **avant chacun des tours 2 à 10**, soit 9 fois. L'avancer aussi après le dernier tour est sans effet sur la sortie.

**Ordre des mots** : la sortie est (c0, c1, c2, c3) après le dixième tour, sans permutation finale. Aucune question de boutisme : tout est défini sur des mots de 32 bits.

**Écart de présentation** : S1 (section 4.3) donne les mêmes multiplicateurs, mais ne donne les constantes de Weyl qu'en 64 bits. Les constantes de 32 bits (moitiés hautes des précédentes, W0 et W1 ci-dessus) et l'affectation exacte des mots viennent du code S2, qui fait foi avec les vecteurs S3.

**Statut : vérifié** (S1, S2, et essai P1).

## 2. Vecteurs de test publiés
Fichier `tests/kat_vectors` (S3), lignes 27 à 29. Mots de 32 bits en hexadécimal, dans l'ordre d'indice croissant (mot 0 à gauche). Colonnes du fichier : compteur, clé, sortie attendue.

| # | Compteur (c0 c1 c2 c3) | Clé (k0 k1) | Sortie (mots 0 à 3) |
|---|---|---|---|
| V1 | `00000000 00000000 00000000 00000000` | `00000000 00000000` | `6627e8d5 e169c58d bc57ac4c 9b00dbd8` |
| V2 | `ffffffff ffffffff ffffffff ffffffff` | `ffffffff ffffffff` | `408f276d 41c83b0e a20bc7c6 6d5451fd` |
| V3 | `243f6a88 85a308d3 13198a2e 03707344` | `a4093822 299f31d0` | `d16cfe09 94fdcceb 5001e420 24126ea1` |

V3 emploie les premiers chiffres hexadécimaux de π. V1 et V2 ont des mots d'entrée tous égaux : **seul V3 détecte une inversion de l'ordre des mots en entrée**.

**Contrôle** (essai P1) : une implémentation indépendante écrite d'après la question 1 et le code Random123 redonnent les trois sorties (et les trois vecteurs à 7 tours du fichier), en `-O0` et en `-O2`. Les deux implémentations coïncident sur 10⁷ couples (compteur, clé), moitié structurés, moitié quelconques.

**Statut : vérifié** (S3, essai P1).

## 3. Qualité statistique et limites
**Nombre de tours**
- S1 : 7 tours suffisent pour passer toutes les batteries ; 10 est la valeur conseillée, avec trois tours de marge.
- S2 est plus prudent que S1 : en novembre 2011, les auteurs ont vu des probabilités suspectes (environ 10⁻⁷) à **7** tours dans des tests plus longs que BigCrush. Ils ne connaissent aucun défaut à partir de 8 tours. Il ne faut donc pas descendre sous 10.

**Batteries** : SmallCrush, Crush et BigCrush (TestU01), sur 89 à 139 façons différentes de parcourir compteurs et clés par générateur (S1, section 2.2.1).

**Période et flux**
- Clé fixée, la fonction est une **bijection** du compteur (S4) : 2¹²⁸ blocs distincts, 2⁶⁴ clés.
- Conséquence : à clé fixée, deux compteurs différents ne donnent jamais le même bloc de 128 bits. Un vrai hasard donnerait des répétitions, mais seulement vers 2⁶⁴ blocs : hors de portée du projet.
- L'empaquetage sans hachage garantit donc l'absence de collision entre tirages d'une même simulation, si chaque champ reste dans sa largeur.

**Entrées structurées (notre cas)**
- La documentation des auteurs traite le cas directement (S4, `cbrng.dox`), à propos des clés « highly correlated or "non-random" » : elles ne dégradent pas la qualité. Elle dit la même chose des parcours très réguliers de compteurs et de clés.
- S1 a testé des compteurs incrémentés avec des pas de 1, 4, 31415, 10⁷, 2¹⁶, 2³², 2⁶⁴ et 2⁹⁶, des compteurs à code de Gray ou à nombre constant de bits à 1, et des suites où seule la clé varie.
- S1 (section 5.1) propose le même usage que le nôtre : identifiant d'objet et pas de temps mis bout à bout dans le compteur, graine de 32 bits dans la clé ou le compteur.
- **Aucune mise en garde publiée trouvée** contre de petits entiers consécutifs avec 10 tours. La recherche a été courte : ce n'est pas une preuve d'absence.

**Vraies limites**
- Réutiliser le même couple (clé, compteur) redonne exactement le même nombre (S1, section 5.1). C'est la seule faute grave possible : deux usages ou deux rangs confondus donnent des tirages identiques.
- Aucun usage cryptographique (S4).
- Passer les tests ne démontre pas l'absence de défaut (S1, section 2).

**Étude indépendante** (S5, non officiel) : sur 2 002 flux de Philox4x32, 1 397 passent tout BigCrush, soit 30,2 % de flux avec au moins une alerte. Avec des alertes hors de [0,001 ; 0,999] (seuil que S5 emploie pour estimer la part du hasard, sans dire clairement que c'est celui de ses comptes), le hasard seul en donnerait environ 27,4 % (chiffre de S5, refait ici : 1 − 0,998¹⁶⁰). MRG32k3a et PCG32 donnent la même proportion (69,7 % et 69,8 % de réussite). Aucun échec franc (p < 10⁻¹⁵). Limites : les clés de cette étude passent par un Mersenne Twister, donc elle n'éprouve pas les petites clés ; le nombre de tours n'y est pas précisé ; ses chiffres se contredisent par endroits.

**Essai maison** (P4) : avec l'empaquetage du palier et les graines 1 à 200, moyennes et variances de sept tirages sont conformes à la théorie, le long d'un flux comme à travers 1 000 entités et 1 000 pas. Ce n'est pas une batterie de tests.

**Statut : vérifié** pour S1 à S4 ; **partiellement vérifié** pour S5.

## 4. Conversion en uniforme
**Formules pour [0, 1)**

| Type | Formule | Valeur maximale | Moyenne exacte | Pas de la grille |
|---|---|---|---|---|
| `float` | (x32 ≫ 8) × 2⁻²⁴ | 1 − 2⁻²⁴ = 0,99999994 | 0,5 − 2⁻²⁵ | 2⁻²⁴ |
| `double` | (x64 ≫ 11) × 2⁻⁵³ | 1 − 2⁻⁵³ = 0,99999999999999989 | 0,5 − 2⁻⁵⁴ | 2⁻⁵³ |

- **Exactitude** : un entier de 24 bits (53 bits) se convertit sans arrondi, et la multiplication par une puissance de deux ne change que l'exposant. Résultat exact, donc identique sur toute plateforme IEEE 754, sans dépendre du mode d'arrondi.
- **Pas d'arrondi à 1** : la valeur maximale est représentable. En revanche, convertir l'entier **entier** puis diviser atteint 1 : `float(0xFFFFFFFF) × 2⁻³²` vaut exactement 1, de même en `double` avec 64 bits (essai P2). C'est l'erreur à éviter.
- **Variance** : (1 − 2⁻²ᵇ)/12 pour b bits, soit 1/12 à 3,6 × 10⁻¹⁵ près en relatif pour b = 24.
- NumPy emploie les mêmes formules (S9, `next_float` et `uint64_to_double`).
- **Un `double` consomme deux mots de 32 bits.** L'ordre (poids faible d'abord ou non) est une convention du projet, à écrire dans la spécification : aucune source ne l'impose.

**Variante (0, 1] pour les logarithmes**
- 1 − u, ou (k + 1) × 2⁻ᵇ : les deux sont **exacts et égaux** (essai P3, exhaustif en `float`). Minimum 2⁻²⁴ ou 2⁻⁵³, maximum 1.
- Random123 (S4, `u01`) emploie une autre variante de (0, 1] : tous les bits, plus un demi-pas, avec arrondi possible à 1. Elle est plus fine près de 0, mais arrondie. À ne pas mélanger avec la nôtre si l'on compare des valeurs.

**Statut : vérifié** (démonstration ci-dessus, S4, S9, essais P2 et P3).

## 5. Entier borné sans biais (Lemire)
But : un entier uniforme dans [0, s), à partir de mots x de L bits, avec 1 ≤ s < 2ᴸ.

**Algorithme** (S6, algorithme 5)
1. Tirer x ; m = x × s, sur 2L bits ; l = m mod 2ᴸ.
2. Si l < s : t = (2ᴸ − s) mod s ; tant que l < t, retirer x et recalculer m et l.
3. Rendre m ÷ 2ᴸ (les L bits hauts).

La valeur t = (2ᴸ − s) mod s vaut 2ᴸ mod s et se calcule en L bits (`(0 − s) % s` en non signé). Le test « l < s » ne sert qu'à éviter la division : le retirer ne change pas le résultat.

**Pourquoi sans biais** : après rejet, chaque valeur de [0, s) provient d'exactement ⌊2ᴸ/s⌋ mots x (S6, lemme 4.1). Contrôlé exhaustivement pour L = 16 (essai P2).

**Rejet et consommation**
- Probabilité de rejet par tirage : (2ᴸ mod s)/2ᴸ. Toujours < s/2ᴸ, et ≤ 1/2.
- Nombre de mots consommés : **variable**, loi géométrique, moyenne 1/(1 − rejet), donc < 2 (S6, sections 3 et 4). Pas de borne absolue.
- s puissance de deux : jamais de rejet.

| s | Rejet, L = 32 | Rejet, L = 64 |
|---|---|---|
| 6 | 9,3 × 10⁻¹⁰ | 2,2 × 10⁻¹⁹ |
| 1 000 | 6,9 × 10⁻⁸ | 3,3 × 10⁻¹⁷ |
| 10⁶ | 2,3 × 10⁻⁴ | 3,0 × 10⁻¹⁴ |
| 2ᴸ⁻¹ + 1 (pire cas) | ≈ 0,5 | ≈ 0,5 |

**Conséquence pour les tests** : avec s = 6, le chemin de rejet n'est presque jamais pris. Pour l'éprouver, prendre s = 2³¹ + 1 (un tirage sur deux rejeté).

**Version 32 bits** : le produit tient dans un entier de 64 bits standard. Aucune question de portabilité. Code de l'auteur : `random_bounded_nearlydivisionless32` (S8).

**Version 64 bits** : il faut un produit 64 × 64 → 128 bits.

| Moyen | Clang (Linux) | MSVC x64 |
|---|---|---|
| `unsigned __int128` | oui (Clang 18, essai P2, accepté avec `-Wpedantic -Werror` ; GCC le refuse avec ces options, sauf `__extension__`) | non : absent des types entiers listés, qui s'arrêtent à 64 bits (S7) |
| `_umul128` (`<intrin.h>`) | non portable | oui, **x64 seulement** : rend les 64 bits bas, écrit les 64 bits hauts par pointeur (S7) |
| `__umulh` | non portable | bits hauts seuls ; la STL de Microsoft s'en sert sur ARM64 (S11) |
| Découpage en quatre produits 32 × 32 | oui | oui |

- La STL de Microsoft emploie elle-même `_umul128` sur x64 (S11).
- Le **découpage en 32 bits** est du C++ standard, le même code partout, sans `#if`. Contrôlé contre `unsigned __int128` sur 10⁸ couples et les cas limites : aucun écart (essai P2).
- Tous les moyens donnent le même entier : le choix ne touche pas le déterminisme.

**Statut : vérifié** (S6, S7, S8, S11, essai P2). L'absence de `__int128` sous MSVC est déduite de la liste des types ; la page ne le dit pas en toutes lettres.

## 6. Box-Muller et exponentielle
**Normale** (S12, d'après Box et Muller 1958) : avec U1 et U2 uniformes et indépendants,
- z1 = √(−2 ln U1) × cos(2π U2)
- z2 = √(−2 ln U1) × sin(2π U2)

z1 et z2 suivent la loi normale centrée réduite et sont **indépendants**. U1 doit être dans (0, 1] (sinon ln 0) ; U2 peut rester dans [0, 1). Résultat général : m + s × z.

**Exponentielle** (inversion) : x = −ln(U)/λ, avec U dans (0, 1]. Moyenne 1/λ, variance 1/λ².

**Valeurs maximales** (U minimal = 2⁻ᵇ ; |z|max = √(2b ln 2) ; λ·x max = b ln 2)

| Uniforme | \|z\| max | Probabilité théorique de dépasser | λ·x max |
|---|---|---|---|
| `float`, 24 bits | 5,768 | 8,0 × 10⁻⁹ (un tirage sur 125 millions) | 16,636 |
| `double`, 53 bits | 8,572 | 1,0 × 10⁻¹⁷ | 36,737 |

La troncature à 24 bits devient visible à l'échelle du projet (des milliards de tirages de bruit) ; celle à 53 bits, jamais.

**Effet de la grille sur la moyenne** : sur 24 bits, la moyenne de −ln U vaut 1 − 5,5 × 10⁻⁷ (formule de Stirling, contrôlée par l'essai P3). Négligeable devant les tolérances de la question 8.

**Cosinus seul ou paire**

| | Uniformes par normale | État à garder |
|---|---|---|
| Cosinus seul | 2 | aucun |
| Paire | 1 | la seconde valeur, ou un tirage par paires |

- La consommation est **fixe**, contrairement aux méthodes de rejet (polaire, ziggourat). C'est la raison donnée par les auteurs de Random123 pour l'associer aux générateurs à compteur (S4, `boxmuller.hpp`).
- Le cosinus seul respecte « aucun état ». En `double`, il consomme 4 mots de 32 bits, soit **exactement un bloc Philox**.

**Zéro négatif** : pour U = 1, ln U = +0, donc −ln(U) vaut **−0** et √(−2 ln U) aussi (essai P3). Sans effet avec `==`, mais les bits diffèrent de +0 : à savoir pour le hacheur d'état de T0.7. Écrire `0 − ln(U)` donne +0.

**Statut : vérifié** pour les formules (S12, source secondaire) et les bornes (calcul, essais P3 et P4). L'article de 1958 n'a pas été lu.

## 7. Poisson pour de petites moyennes
**Méthode multiplicative** (attribuée à Knuth ; S13, lemme 3.3, p. 503-505) : multiplier des uniformes tant que le produit reste supérieur à exp(−λ) ; X = nombre de facteurs − 1.

**Inversion séquentielle** (S13, p. 506) : un uniforme U ; p = exp(−λ), F = p, X = 0 ; tant que U ≥ F : X ← X + 1, p ← p × λ/X, F ← F + p.

| | Multiplicative | Inversion séquentielle |
|---|---|---|
| Uniformes consommés | X + 1, **variable**, moyenne λ + 1 (mesuré : 4,000 pour λ = 3) | **1, toujours** |
| Tours de boucle | λ + 1 en moyenne | λ + 1 en moyenne |
| Opérations | 1 tirage et 1 produit par tour | 1 division, 1 produit et 1 somme par tour |
| Fonction mathématique | exp, une fois | exp, une fois |

**Limites numériques** (calcul)

| Type | exp(−λ) sous-normal | exp(−λ) = 0 |
|---|---|---|
| `double` | λ > 708,4 | λ > 745,1 |
| `float` | λ > 87,3 | λ > 104,0 |

- Au-delà, la multiplicative rend un résultat **faux sans erreur** : le produit finit par s'annuler vers 745, quelle que soit λ.
- Avec un seul uniforme de 24 bits, P(X = 0) = exp(−λ) n'est plus résolu : à λ = 10, il ne représente que 762 valeurs de la grille. L'inversion se fait donc en `double`.
- Avec 53 bits, l'inversion ne dépasse pas X = 45 pour λ = 10 (P(X > 45) < 2⁻⁵³).

> [!warning] Boucle infinie possible dans l'inversion séquentielle
> À cause des arrondis, la somme cumulée F peut **plafonner sous** la plus grande valeur de U. Constaté en `double` pour 13 612 moyennes sur 30 000 (λ de 0,001 à 30, dès λ = 0,015), et aussi souvent en `float` (essai P3). La boucle ne s'arrête alors jamais si U est maximal : cas rarissime, mais réel. Il faut une **borne sur X**, ou l'arrêt quand F ne change plus.

**Quand changer de méthode**

| Source | Seuil | Au-delà |
|---|---|---|
| S13 (Devroye 1986) | aucun seuil chiffré ; les méthodes simples conviennent aux petites λ, l'erreur d'arrondi s'accumule pour les grandes | rejet |
| S9 (NumPy 2.1.0) | λ ≥ 10 | PTRS de Hörmann (S14) |
| S10 (libstdc++ 13) | λ ≥ 12 | rejet |

Sous leur seuil, NumPy et libstdc++ emploient tous deux la méthode **multiplicative**. Le domaine μ ≥ 10 attribué à la méthode de Hörmann n'a été vu que dans le code de NumPy, pas dans l'article.

**Statut : vérifié** pour les deux méthodes, les coûts et les seuils des bibliothèques (S9, S10, S13, calcul, essais P3 et P4) ; **à vérifier** pour le seuil dans l'article de Hörmann et pour l'attribution précise à Knuth.

## 8. Tolérances statistiques pour N = 10⁶
**Formules**
- Écart-type de la moyenne : σ/√N.
- Variance empirique s² (diviseur N − 1) : Var(s²) = [μ4 − σ⁴ (N − 3)/(N − 1)]/N ≈ (μ4 − σ⁴)/N. C'est l'équation 4 de S15, donnée pour le diviseur N, ramenée au diviseur N − 1. À N = 10⁶, l'approximation est juste à 10⁻⁶ près environ, **sauf** quand μ4 = σ⁴ (voir plus bas).

**Moments théoriques**

| Loi | Moyenne | σ² | μ4 |
|---|---|---|---|
| Uniforme [0, 1) | 1/2 | 1/12 | 1/80 |
| Normale (0, 1) | 0 | 1 | 3 |
| Exponentielle (λ) | 1/λ | 1/λ² | 9/λ⁴ |
| Bernoulli (p), q = 1 − p | p | pq | pq(1 − 3pq) |
| Poisson (λ) | λ | λ | λ + 3λ² |
| Entier sur 0…n−1 | (n − 1)/2 | (n² − 1)/12 | (n² − 1)(3n² − 7)/240 |

**Bornes à 5 écarts-types** (valeurs absolues, N = 10⁶)

| Loi | Écart-type de la moyenne | 5σ, moyenne | Écart-type de s² | 5σ, variance |
|---|---|---|---|---|
| Uniforme [0, 1) | 2,887 × 10⁻⁴ | **1,443 × 10⁻³** | 7,454 × 10⁻⁵ | **3,727 × 10⁻⁴** |
| Normale (0, 1) | 1,000 × 10⁻³ | **5,000 × 10⁻³** | 1,414 × 10⁻³ | **7,071 × 10⁻³** |
| Exponentielle (1) | 1,000 × 10⁻³ | **5,000 × 10⁻³** | 2,828 × 10⁻³ | **1,414 × 10⁻²** |
| Bernoulli 0,5 | 5,000 × 10⁻⁴ | **2,500 × 10⁻³** | dégénéré | ne pas tester |
| Bernoulli 0,3 | 4,583 × 10⁻⁴ | **2,291 × 10⁻³** | 1,833 × 10⁻⁴ | 9,165 × 10⁻⁴ |
| Bernoulli 0,1 | 3,000 × 10⁻⁴ | **1,500 × 10⁻³** | 2,400 × 10⁻⁴ | 1,200 × 10⁻³ |
| Bernoulli 0,01 | 9,950 × 10⁻⁵ | **4,975 × 10⁻⁴** | 9,751 × 10⁻⁵ | 4,875 × 10⁻⁴ |
| Poisson 0,1 | 3,162 × 10⁻⁴ | **1,581 × 10⁻³** | 3,464 × 10⁻⁴ | **1,732 × 10⁻³** |
| Poisson 1 | 1,000 × 10⁻³ | **5,000 × 10⁻³** | 1,732 × 10⁻³ | **8,660 × 10⁻³** |
| Poisson 3 | 1,732 × 10⁻³ | **8,660 × 10⁻³** | 4,583 × 10⁻³ | **2,291 × 10⁻²** |
| Poisson 5 | 2,236 × 10⁻³ | **1,118 × 10⁻²** | 7,416 × 10⁻³ | **3,708 × 10⁻²** |
| Poisson 10 | 3,162 × 10⁻³ | **1,581 × 10⁻²** | 1,449 × 10⁻² | **7,246 × 10⁻²** |
| Entier, n = 6 | 1,708 × 10⁻³ | **8,539 × 10⁻³** | 2,494 × 10⁻³ | **1,247 × 10⁻²** |
| Entier, n = 10 | 2,872 × 10⁻³ | **1,436 × 10⁻²** | 7,266 × 10⁻³ | **3,633 × 10⁻²** |
| Entier, n = 100 | 2,887 × 10⁻² | **1,443 × 10⁻¹** | 7,452 × 10⁻¹ | **3,726** |
| Entier, n = 1 000 | 2,887 × 10⁻¹ | **1,443** | 7,454 × 10¹ | **3,727 × 10²** |

Mise à l'échelle : normale (m, s), moyenne × s et variance × s² ; exponentielle (λ), moyenne ÷ λ et variance ÷ λ².

**Cas dégénéré : Bernoulli 0,5 et entier sur 2 valeurs.** μ4 = σ⁴ : la formule approchée donne 0, et la loi de s² n'est plus normale. Pour des tirages 0/1, s² se déduit de la moyenne (s² = N/(N − 1) × x̄(1 − x̄)) : tester la variance n'apporte **rien de plus que tester la moyenne**, quel que soit p.

**Fausses alertes** : 5 écarts-types correspondent à 5,7 × 10⁻⁷ par comparaison (loi normale, bilatéral). Avec une graine fixe, le test est de toute façon **déterministe** : il passe toujours ou échoue toujours. La borne dit seulement qu'un échec signale presque sûrement un défaut, pas un mauvais sort. Changer de graine jusqu'à ce que le test passe lui retire son sens.

**Khi-deux** (quantiles supérieurs ; ddl = nombre de classes − 1 si la loi est entièrement connue)

| ddl | α = 10⁻² | α = 10⁻³ | α = 10⁻⁴ | α = 10⁻⁶ |
|---|---|---|---|---|
| 5 | 15,09 | 20,52 | 25,74 | **35,89** |
| 9 | 21,67 | 27,88 | 33,72 | **44,81** |
| 15 | 30,58 | 37,70 | 44,26 | **56,49** |
| 63 | 92,01 | 103,44 | 113,50 | **131,37** |
| 99 | 134,64 | 148,23 | 160,06 | **180,79** |
| 255 | 310,46 | 330,52 | 347,65 | **377,08** |
| 999 | 1 105,92 | 1 142,85 | 1 173,85 | **1 226,05** |

Une valeur **trop petite** est suspecte aussi (répartition trop régulière) : quantile inférieur à 10⁻⁶ de 45,8 pour 99 ddl, de 161,7 pour 255 ddl. Regrouper les classes d'effectif attendu faible (usage courant : au moins 5 ; non sourcé ici).

**Kolmogorov-Smirnov** (loi continue entièrement connue ; D = plus grand écart entre répartition empirique et théorique ; seuil ≈ √(ln(2/α)/2)/√N)

| α | Coefficient | Seuil sur D, N = 10⁶ |
|---|---|---|
| 10⁻² | 1,6276 | 1,628 × 10⁻³ |
| 10⁻³ | 1,9495 | 1,949 × 10⁻³ |
| 10⁻⁴ | 2,2252 | 2,225 × 10⁻³ |
| 10⁻⁶ | 2,6934 | **2,693 × 10⁻³** |

La grille de 24 bits (pas de 6 × 10⁻⁸) est sans effet sur D. Ce test ne vaut pas pour les lois discrètes (Poisson, entiers, Bernoulli) : y employer le khi-deux.

**Précaution de calcul** : accumuler les sommes en `double`, même pour des tirages `float`. Une somme de 10⁶ termes en `float` ajouterait une erreur d'arrondi qui se confondrait avec un biais.

**Statut : vérifié.** Formule : S15 et calcul. Valeurs : calculées avec SciPy 1.18.1 ; bornes de la moyenne et de la variance confirmées par simulation sur 200 graines (essai P4). Les quantiles n'ont pas été comparés à une table publiée.

## 9. Fonctions mathématiques employées

| Tirage | Fonctions | Sous l'exception d'ADR-0043 (Windows, Debug ≠ Release) ? | Identique Linux/Windows ? |
|---|---|---|---|
| Philox, mots bruts | aucune, calcul entier | non | oui |
| Uniforme `float` et `double` | aucune, conversion exacte | non | oui |
| Entier borné | aucune, calcul entier | non | oui |
| Bernoulli (U < p) | aucune, une comparaison | non | oui |
| Exponentielle | `log` | **oui** | non garanti |
| Normale | `log`, `cos` (et `sin` si paire) | **oui** | non garanti |
| Poisson, les deux méthodes | `exp`, une fois, comme seuil | **oui**, en théorie | non garanti, écarts très rares |

- **Racine carrée** : correctement arrondie selon IEEE 754, elle n'est pas dans l'exception (ADR-0043, point 1).
- **Poisson** : le résultat est un entier. Il ne change que si un uniforme (ou un produit) tombe entre deux valeurs de exp(−λ) distantes d'un ulp ou deux, soit une probabilité de l'ordre de 10⁻¹⁶ par comparaison. Avec la multiplicative, un tel écart **décale aussi le nombre d'uniformes consommés**, donc la suite du flux.
- **Bernoulli** : avec U dans [0, 1), p = 0 ne réussit jamais et p = 1 réussit toujours, exactement.
- L'égalité entre Linux et Windows n'est pas exigée par [[ADR-0025 Déterminisme sur une même plateforme]] ; elle permet seulement des **valeurs attendues exactes** communes dans les tests des quatre premières lignes.
- Pour `log` et `exp`, la non-garantie est étendue depuis S16, qui n'étudie que `sin` et `cos` ; ADR-0043 cite `exp` et `log` dans la même exception.

**Statut : vérifié** pour la répartition (déduite des formules) ; **partiellement vérifié** pour les écarts réels de `log` et `exp` entre bibliothèques, non mesurés.

## Essais
Programmes jetables hors du dépôt (`/home/claude/deps/essais-chercheur/`), Ubuntu, Clang 18.1.3, x86-64. Rien n'a été exécuté sous Windows.

| Essai | Contenu | Résultat |
|---|---|---|
| P1 | vecteurs publiés, implémentation indépendante et Random123 ; comparaison sur 10⁷ couples | 6 vecteurs sur 6 (7 et 10 tours), 0 écart |
| P2 | produit 64 × 64 par découpage ; Lemire exhaustif en 16 bits ; bornes des conversions | 0 écart sur 10⁸ ; 0 anomalie ; maxima conformes |
| P3 | zéro négatif ; plafonnement de l'inversion de Poisson ; moyenne de −ln U sur 24 bits ; exactitude de 1 − u | voir questions 4, 6 et 7 |
| P4 | 200 graines × 10⁶ tirages, sept tirages, deux parcours du compteur (rang seul ; entité et pas) | écarts réduits : moyenne quadratique de 0,91 à 1,12 (attendu 1 ± 0,05), maximum 3,49 ; aucun dépassement de 5 |

## Points incertains
1. **Constantes de Weyl de 32 bits** : non données par l'article S1, prises dans le code. Sans conséquence : les vecteurs publiés les confirment.
2. **Petite graine dans la clé et petits entiers dans le compteur** : aucune mise en garde trouvée et les auteurs disent le cas couvert, mais aucune batterie n'a été lancée sur **notre** empaquetage exact. *Essai* : BigCrush ou PractRand sur le flux entité puis pas puis rang. Utile seulement en cas de doute.
3. **MSVC** : ni `_umul128` ni le découpage n'ont été compilés sous Windows. *Essai* : la CI Windows de la tranche.
4. **Avertissement MSVC sur la négation d'un non signé** (`-s % s`, avertissement C4146, de mémoire) : bloquant avec `/WX` s'il se déclenche. Écrire `(0 − s) % s` l'évite. Non vérifié.
5. **Hörmann 1993, Knuth, Box et Muller 1958** : textes non lus. Les seuils viennent du code de NumPy et de libstdc++, la formule d'une source secondaire.
6. **Écarts de `log` et `exp`** entre Debug et Release sous Windows, et entre plateformes : non mesurés. *Essai* : étendre l'essai M2 de [[Précision de sin et cos]] à ces deux fonctions.
7. **Quantiles du khi-deux et de Kolmogorov-Smirnov** : calculés, non comparés à une table publiée.

## Conséquences pour la fiche de tranche
Sans modifier la fiche ; à reprendre par l'architecte.

**À écrire dans la spécification**
- **Générateur** : la définition de la question 1 et les vecteurs V1 à V3. V3 est indispensable (ordre des mots).
- **Correspondance champs → mots** du compteur (40 + 8 + 48 + 32 = 128 bits) : à fixer par écrit, avec l'ordre des mots. La qualité n'en dépend pas ; les résultats, si. Un vecteur maison par champ (un bit déplacé dans l'entité, l'usage, le pas, le rang) protège contre une régression.
- **Sens du « rang »** : un bloc fournit 4 mots. Dire si le rang numérote des blocs, des mots ou des tirages. Si c'est le numéro du bloc, un flux a 2³² blocs, soit 2³⁴ mots.
- **Limite de durée** : 2⁴⁸ pas font environ 2 230 ans à 250 µs par pas, mais seulement 8,9 ans si le champ portait des microsecondes. Le compteur doit donc porter le **numéro de pas**, comme le dit le palier, et non l'`Instant` de l'esquisse d'interface.
- **Consommation de chaque distribution**, car elle fait partie du résultat observable :

| Tirage | Mots de 32 bits |
|---|---|
| Uniforme `float` | 1 |
| Uniforme `double`, exponentielle `double`, Bernoulli sur `double` | 2 |
| Normale `double`, cosinus seul | 4 (un bloc) |
| Entier borné, 32 bits / 64 bits | 1 / 2, plus les rejets |
| Poisson, inversion en `double` | 2, fixe |
| Poisson, multiplicative en `double` | 2 × (X + 1), variable |

**Recommandations**
- **Normale** : `double`, cosinus seul, sans état. En `float`, |z| serait borné à 5,77.
- **Entier borné** : version 32 bits si les besoins tiennent dans 2³² valeurs (aucune question de portabilité). Sinon, découpage en 32 bits, même code partout.
- **Poisson** : inversion séquentielle en `double`, **avec borne sur X** (voir l'avertissement de la question 7). Elle consomme un nombre fixe d'uniformes, donc un écart éventuel de `exp` ne décale pas la suite. La multiplicative est l'usage courant (NumPy, libstdc++) mais consomme un nombre variable. Refuser explicitement λ négatif, non fini, ou supérieur à une limite ; **λ ≤ 10** est cohérent avec NumPy et libstdc++.
- **Logarithmes** : uniforme de (0, 1] par 1 − u ; décider du signe de zéro (`0 − ln(U)`), utile au hacheur de T0.7.

**Pour les tests**
- Valeurs **exactes** possibles, communes à Linux et Windows : mots bruts, uniformes, entiers bornés, Bernoulli. Pour normale, exponentielle et Poisson : tolérances seulement, ou comparaisons à l'intérieur d'un même binaire.
- Bornes de la question 8 : 5 écarts-types, graine fixe écrite dans le test, sommes en `double`. Ne pas tester la variance de Bernoulli.
- Entier borné : ajouter s = 1, une puissance de deux, et s = 2³¹ + 1 pour passer par le rejet.
- Poisson : ajouter λ = 0 (toujours 0) et, si l'interface le permet, U maximal pour prouver que la boucle s'arrête.
- Uniforme : l'entrée `0xFFFFFFFF…` doit donner une valeur strictement inférieure à 1.
