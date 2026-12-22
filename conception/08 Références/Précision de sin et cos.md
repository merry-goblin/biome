---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-15
---
# Précision de sin et cos (référence d'outil pour T0.4)

Fiche demandée par le point ouvert QO2 de [[T0.4 - Géométrie, unités, identifiants]] : précision de `std::sin` et `std::cos`, utilisés par `rotation_z` (critères C2 et C9, table des tolérances). Elle porte sur deux bibliothèques mathématiques, pas sur un modèle scientifique. Toutes les sources ont été consultées le **2026-12-15**. L'outil de consultation a servi certaines pages depuis une copie en cache (datée de septembre à décembre 2026). Les fichiers de la glibc sont lus à l'étiquette `glibc-2.39` : ils sont figés.

> [!note] Essais renommés
> Les essais de cette fiche s'appelaient E1 à E4 jusqu'au 2026-12-21. Ils sont devenus M1 à M4 pour ne pas les confondre avec les explorations E1 à E4 de la [[Feuille de route]].

**Périmètre**
- Linux : glibc 2.39, celle d'Ubuntu 24.04 (paquet `libc6` 2.39-0ubuntu8.x, S7), sur x86-64 ; Clang 18 avec libstdc++.
- Windows : Visual Studio 2022 (générateur `Visual Studio 17 2022`), x64, Universal CRT (UCRT). L'UCRT est un composant de Windows (S10) : sa version dépend de la machine, pas de Visual Studio.

**Notations.** ε = `std::numeric_limits<T>::epsilon()`. L'erreur d'une fonction se mesure en ulp du résultat exact. Pour un résultat normal y, 1 ulp ≤ ε × |y|. Voir aussi [[ADR-0025 Déterminisme sur une même plateforme]].

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | Manuel de la GNU C Library, version 2.39, page « Errors in Math Functions » : texte d'introduction et tableau des colonnes `ix86` et `x86_64` | documentation officielle | https://sourceware.org/glibc/manual/2.39/html_node/Errors-in-Math-Functions.html |
| S2 | Fichier `NEWS` de la glibc à l'étiquette `glibc-2.39`, section 2.36, liste des bogues corrigés | journal officiel des versions | https://raw.githubusercontent.com/bminor/glibc/glibc-2.39/NEWS |
| S3 | glibc 2.39, `sysdeps/ieee754/dbl-64/s_sin.c` (`sin` et `cos` en `double`) | code source officiel (miroir GitHub) | https://raw.githubusercontent.com/bminor/glibc/glibc-2.39/sysdeps/ieee754/dbl-64/s_sin.c |
| S4 | glibc 2.39, `sysdeps/ieee754/flt-32/s_sinf.c` et `s_cosf.c` | code source officiel (miroir GitHub) | https://raw.githubusercontent.com/bminor/glibc/glibc-2.39/sysdeps/ieee754/flt-32/s_sinf.c (et `s_cosf.c`) |
| S5 | glibc 2.39, `sysdeps/x86_64/fpu/multiarch/` : `s_sin.c`, `s_sin-fma.c`, `s_sinf.c`, `s_sinf-fma.c`, `ifunc-avx-fma4.h`, `ifunc-fma.h`, `Makefile` | code source officiel (miroir GitHub) | https://raw.githubusercontent.com/bminor/glibc/glibc-2.39/sysdeps/x86_64/fpu/multiarch/ |
| S6 | glibc 2.39, `include/stdc-predef.h` | code source officiel (miroir GitHub) | https://raw.githubusercontent.com/bminor/glibc/glibc-2.39/include/stdc-predef.h |
| S7 | Paquet `libc6` d'Ubuntu 24.04 (noble) | archive officielle d'Ubuntu | https://packages.ubuntu.com/noble/libc6 |
| S8 | Microsoft Learn, « Math and floating-point support » (mise à jour du 2025-04-21) | documentation officielle | https://learn.microsoft.com/en-us/cpp/c-runtime-library/floating-point-support |
| S9 | Microsoft Learn, « sin, sinf, sinl » et « cos, cosf, cosl », sections *Return value* et *Remarks* (mise à jour du 2025-07-09) | documentation officielle | https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/sin-sinf-sinl ; https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/cos-cosf-cosl |
| S10 | Microsoft Learn, « C runtime (CRT) and C++ standard library (STL) .lib files », tableau des `.lib` de l'UCRT (mise à jour du 2024-02-02) | documentation officielle | https://learn.microsoft.com/en-us/cpp/c-runtime-library/crt-library-features |
| S11 | Microsoft Learn, « Predefined macros » (mise à jour du 2026-05-12) | documentation officielle | https://learn.microsoft.com/en-us/cpp/preprocessor/predefined-macros |
| S12 | C. Miller, « MSVC C++23: constexpr cmath with LLVM Libc », C++ Team Blog, 2026-09-10 | blog officiel de l'éditeur | https://devblogs.microsoft.com/cppblog/msvc-c23-constexpr-cmath-with-llvm-libc/ |
| S13 | C. Miller, M. Jones, T. Ly, « Bringing Correctly Rounded Math to Production with LLVM-libc », C++ Team Blog, 2026-09-16 | blog officiel de l'éditeur (billet invité) | https://devblogs.microsoft.com/cppblog/bringing-correctly-rounded-math-to-production-with-llvm-libc/ |
| S14 | Dépôt microsoft/STL, `stl/inc/cmath`, branche `main` (pas la version livrée avec Visual Studio 2022) | code source officiel | https://github.com/microsoft/STL/blob/main/stl/inc/cmath |
| S15 | libstdc++ de GCC 13, `include/c_global/cmath` | code source officiel (miroir GitHub) | https://github.com/gcc-mirror/gcc/blob/releases/gcc-13/libstdc%2B%2B-v3/include/c_global/cmath |
| S16 | ISO/IEC 9899:2011 (C11), projet final WG14 N1570 : 5.2.4.2.2 §6 (p. 29), F.1 (p. 507), F.10.1.5 et F.10.1.6 (p. 519) | norme (projet final) | https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf |
| S17 | CMake, variable `CMAKE_MSVC_RUNTIME_LIBRARY` (documentation « latest » ; variable introduite en 3.15) | documentation officielle | https://cmake.org/cmake/help/latest/variable/CMAKE_MSVC_RUNTIME_LIBRARY.html |
| S18 | B. Gladman, V. Innocente, J. Mather, P. Zimmermann, « Accuracy of Mathematical Functions in Single, Double, Double Extended, and Quadruple Precision », version du 15 février 2024 (GNU libc 2.39 ; MSVC 2022 avec l'UCRT du Windows SDK 10.0.22621), tables 1, 3, 4 et 8 | article (prépublication, HAL hal-03141101), **non officiel** | https://homepages.loria.fr/PZimmermann/papers/glibc239-20240215.pdf |
| S19 | Mêmes auteurs, même titre, version d'août 2025 (GNU libc 2.42 ; même UCRT) | article (prépublication), **non officiel** | https://homepages.loria.fr/PZimmermann/papers/glibc242.pdf |
| S20 | Launchpad, bogue Ubuntu n° 2076653, « sincos does not give same values as separate sin and cos » (Ubuntu 22.04, glibc 2.35) | **non officiel** (rapport d'utilisateur) | https://bugs.launchpad.net/ubuntu/+source/glibc/+bug/2076653 |
| S21 | H. Finkel, réponse sur la liste llvm-dev, « [FP] Constant folding math library functions », 2019-04-17 | **non officiel** (liste de diffusion des développeurs) | https://lists.llvm.org/pipermail/llvm-dev/2019-April/131850.html |

Non consultés : IEEE 754-2019 (§ 9.2, opérations recommandées ; texte payant) ; la fiche du bogue 29193 de la glibc et le message de son correctif (accès refusé par le site).

Citations brèves : une par source au plus, le reste est reformulé.

## 1. Erreur maximale de sin, cos, sinf et cosf

**Fonction appelée.** `std::sin(double)` appelle `sin`. `std::sin(float)` appelle `sinf` : libstdc++ passe par `__builtin_sinf` (S15) ; la STL de Microsoft par `_CSTD sinf` (S14, branche `main` ; la version livrée avec Visual Studio 2022 n'a pas été lue). De même pour `cos` et `cosf`.

**glibc 2.39, x86-64**
- Manuel (S1), colonne `x86_64` : `sin` 1, `cos` 1, `sinf` 1, `cosf` 1 ulp (`sincos` 1). Sens de ces nombres (S1) : « The table lists the maximum error for each function which is exposed by one of the existing tests in the test suite. » C'est un maximum constaté par les tests, en ulp entiers, pas une borne démontrée. La glibc ne vise pas l'arrondi correct de ces fonctions ; son objectif est un résultat à « quelques ulp » du résultat exact (S1).
- Code source : l'en-tête de `s_sin.c` annonce environ 0,55 ulp pour `sin` et `cos` (S3 : « computes sin(x) or cos(x) with ~0.55 ULP »). Les commentaires des branches donnent au plus 0,548 ulp pour `sin` et 0,51 ulp pour `cos`. `sinf` et `cosf` : 0,5607 ulp dans le pire cas (S4).
- Mesure indépendante (S18, table 3 et table 1) : 0,516 ulp pour `sin` et pour `cos` (plus grande erreur trouvée par recherche aléatoire : c'est une borne inférieure du maximum réel) ; 0,561 ulp pour `sinf` et `cosf` (test exhaustif de tous les `float` : c'est le maximum exact). Pires cas trouvés (S18, table 4) : `sin` en x = −0x1.f8b791cafcdefp+4 (≈ −31,5, hors du domaine) ; `cos` en x = −0x1.7120161c92674p+0 (≈ −1,44, dans le domaine).
- Variantes selon le processeur : la glibc choisit à l'exécution (mécanisme `ifunc`) une variante de chaque fonction (S5). Pour `sin` et `cos` : `fma` si FMA et AVX2, sinon `fma4`, sinon `avx`, sinon `sse2`. Pour `sinf` et `cosf` : `fma` si FMA et AVX2, sinon `sse2`. Les variantes `fma` compilent le même source avec d'autres options (S5 : `CFLAGS-s_sin-fma.c = -mfma -mavx2`). Ni S1 ni S18 ne disent quelle variante a été mesurée.
- Domaine [−2π, 2π] : aucune source ne donne d'erreur propre à cet intervalle. Les maxima globaux ci-dessus s'y appliquent.

**Statut : vérifié** (S1, S3, S4, S5, S18).

**UCRT (Visual Studio 2022, x64)**
- Pages `sin` et `cos` (S9) : aucune indication de précision. Seule mention : une perte de signification pour |x| ≥ 2⁶³.
- Page générale (S8) : les fonctions ne sont pas correctement arrondies. « Dans la plupart des cas », le résultat est à ±1 ulp du résultat correctement arrondi, mais « il peut y avoir des cas de plus grande inexactitude ». Soit environ 1,5 ulp au plus du résultat exact dans la plupart des cas, sans borne garantie. Les résultats peuvent varier selon le processeur. Une version plus récente de l'UCRT peut améliorer la précision.
- Blog de l'équipe MSVC (S12) : « the UCRT math functions have known mathematical inaccuracies ». Les résultats dépendent de la version de Windows et de l'architecture.
- Aucune valeur propre à `sinf` et `cosf` dans la documentation.
- Mesure indépendante (S18, S19), colonne « MSVC 2022 », UCRT du Windows SDK 10.0.22621 (Windows 11) : `sin` 0,799 ulp, `cos` 0,897 ulp (bornes inférieures du maximum) ; `sinf` et `cosf` 0,530 ulp (exhaustif). Pires cas (S18, table 8) : `sin` en x = −0x1.11b624b546894p+9 (≈ −547, hors du domaine) ; `cos` en x = −0x1.9200634d4471fp-1 (≈ −0,785, dans le domaine, près de −π/4). Dans la table 3 de S18, les lignes `sin` et `cos` ont 12 nombres pour 13 colonnes ; la table 8 confirme les valeurs attribuées à MSVC.
- Ces mesures valent pour une version de l'UCRT. Celle qui tourne chez Alexandre dépend de sa version de Windows (`ucrtbase.dll`, en Release) et du Windows SDK installé (`ucrtbased.dll`, en Debug) (S10).

**Statut : partiellement vérifié.** Documentation : pas de borne garantie (« ±1 ulp du résultat correctement arrondi dans la plupart des cas »). Mesure : moins de 0,9 ulp, pour une seule version de l'UCRT.

## 2. Valeurs exactes en 0

**Norme C (S16).** F.10.1.6 : `sin(±0)` renvoie ±0. F.10.1.5 : « cos(±0) returns 1. » Ces règles ne s'imposent qu'à une implémentation qui définit `__STDC_IEC_559__` (F.1). Hors de ces cas particuliers, la précision des fonctions de `<math.h>` est définie par l'implémentation (5.2.4.2.2 §6) ; l'annexe F n'exige pas l'arrondi correct de `sin` et `cos`. C++ reprend ces fonctions de la bibliothèque C.

**glibc 2.39 : oui.**
- La glibc définit `__STDC_IEC_559__` à 1, sauf si le compilateur indique qu'il ne suit pas IEC 60559 (`__GCC_IEC_559` nul, cas de `-ffast-math` sous GCC). S6 : « glibc's intent is to support the IEC 559 math functionality, real and complex ».
- Code (S3, S4), commun à toutes les variantes `ifunc` (S5) : `sin` renvoie son argument lui-même quand |x| < 2⁻²⁶, donc +0 donne +0 et −0 donne −0 ; `cos` renvoie `1.0` quand |x| < 2⁻²⁷ ; `sinf` renvoie son argument quand |x| < 2⁻¹² ; `cosf` renvoie `1.0f` quand |x| < 2⁻¹².

**Statut : vérifié** (S3, S4, S5, S6, S16).

**UCRT : non documenté.**
- Les pages `sin` et `cos` (S9) ne citent que NaN et ±∞ parmi les entrées particulières. Rien sur ±0.
- La page des macros prédéfinies de MSVC (S11) ne cite pas `__STDC_IEC_559__`. Les pages consultées ne revendiquent pas l'annexe F ; S8 annonce seulement toutes les fonctions exigées par C99.
- Les mesures publiées ne tranchent pas. S18 ne vérifie pas le signe de zéro et écarte les résultats nuls de ses statistiques. De plus, 0,530 ulp n'exclut pas que `cosf(0)` vaille le `float` juste inférieur à 1 (1 − 2⁻²⁴) : avec la définition de l'ulp de S18 (ulp(1) = 2⁻²³ en `float`), cet écart vaut 0,5 ulp.
- Les implémentations courantes renvoient x et 1 pour un argument minuscule. Le résultat attendu est très probable, mais rien de publié ne l'établit.

**Statut : à vérifier** (essai M1).

## 3. Mêmes résultats bit à bit sous Linux et sous Windows ?

**Réponse : non. Rien ne le garantit, et des écarts sont établis ou très probables.**
- Aucune des deux bibliothèques n'arrondit correctement (S1, S8). Deux fonctions non correctement arrondies, d'algorithmes différents, ne donnent pas les mêmes bits partout.
- `float` : les deux mesures exhaustives (S18) donnent des maxima différents, 0,561 ulp (glibc) et 0,530 ulp (UCRT). `sinf` de la glibc et `sinf` de l'UCRT diffèrent donc sur au moins un `float` ; de même pour `cosf`. Rien ne dit si c'est dans [−2π, 2π].
- `double`, dans le domaine : en x = −0x1.9200634d4471fp-1, `cos` de l'UCRT s'écarte de 0,897 ulp du résultat exact (S18). La glibc annonce environ 0,55 ulp au plus (S3). Si cette annonce est juste, les deux résultats ne peuvent pas coïncider. À confirmer par l'essai M3.
- Même une seule bibliothèque ne garantit rien d'une machine à l'autre :
  - glibc : la variante dépend du processeur (S5). Indice que les variantes ne sont pas équivalentes bit à bit : la glibc 2.35 donnait des résultats différents pour `sincos` et pour `sin`/`cos` appelés séparément (S2 : « [29193] math: sincos produces a different output than sin/cos », corrigé en 2.36). Exemple chiffré (S20, non officiel) : en x = 1.2475784324341769870869711667182855308055877685546875, `cos` donne 0x1.453e098c304bp-2 et `sincos` 0x1.453e098c304afp-2. La cause n'a pas pu être lue.
  - UCRT : résultats variables selon la version de Windows, le processeur, et entre Debug et Release. S8 : « you might get different results for these functions on different operating system versions or between debug and release builds ». Microsoft propose de lier l'UCRT statiquement pour obtenir des résultats constants (S8).
- Seules les valeurs en 0 peuvent être attendues identiques sur les deux systèmes, et seulement si le point 2 se vérifie sous Windows.
- Pour mémoire : MSVC 14.52 (compilateur 19.52) propose `/Zc:cmath`, expérimental et désactivé par défaut. Il remplace les fonctions mathématiques de l'UCRT par celles de LLVM-libc, qui visent l'arrondi correct, à la compilation comme à l'exécution (S12, S13). Le projet ne l'utilise pas.

**Statut : vérifié** pour l'absence de garantie (S1, S8, S12). **Partiellement vérifié** pour l'existence d'écarts dans [−2π, 2π] : déduite de S3 et S18, à constater par l'essai M3.

## 4. Conséquences pour les tolérances de C9 et l'identité exacte de C2

Calculs du chercheur, à relire : modèle standard d'arrondi (u = ε/2), premier ordre en ε, domaine D de la fiche de tranche. k désigne l'erreur de `sin` et `cos`, en ulp.

**Éléments du calcul**
- Coefficients : |ĉ − cos θ| ≤ kε|cos θ| et |ŝ − sin θ| ≤ kε|sin θ|. La matrice [[ĉ, −ŝ], [ŝ, ĉ]] est une rotation multipliée par ρ = √(ĉ² + ŝ²), avec |ρ − 1| ≤ kε. Elle s'écarte de la rotation exacte d'au plus kε (norme 2).
- Arrondis de `rotation_z` (deux produits et une somme par composante) : écart ≤ (1 + √2)u × ‖v‖ ≈ 1,21ε × ‖v‖.
- `norme` : erreur relative ≤ ε en 2D, ≤ 1,25ε en 3D.
- Somme d'angles α + β, avec |α + β| ≤ 2π : son arrondi vaut au plus u × 2π = πε, d'où un écart ≤ πε × ‖v‖.

**Estimations**

| Propriété | Tolérance de la fiche | Estimation | Avec k = 1 | k toléré |
|---|---|---|---|---|
| Norme (C9) | 16ε × ‖v‖ | (k + 3,7)ε × ‖v‖ | 4,7ε | ≈ 12 |
| Composition (C9) | 32ε × ‖v‖ | (3k + 6,8)ε × ‖v‖ | 9,8ε | ≈ 8 |
| Retour (C9) | 32ε × ‖v‖ | (2k + 2,4)ε × ‖v‖ | 4,4ε | ≈ 14 |
| Quarts et demi-tours (C2) | 4ε par composante | ≤ 0,74ε (composantes nulles) ; ≤ kε (composantes ±1) | ≤ ε | ≈ 4 |

- Composition : trois rotations (3kε + 3 × 1,21ε) et l'arrondi de α + β (πε).
- Retour : deux rotations. Si la bibliothèque est symétrique (`cos(−θ) == cos(θ)`, `sin(−θ) == −sin(θ)`), le produit des deux matrices vaut ρ² fois l'identité. Sinon la borne reste 2kε.
- Ces estimations sont inférieures aux « bornes théoriques » de la fiche de tranche (6,5ε ; 12ε ; 6ε), qui sont donc prudentes. La fiche ne dit pas si ses 12ε comptent l'arrondi de α + β ; l'estimation ci-dessus le compte.

**Quarts et demi-tours (C2).** Valeurs exactes des composantes attendues nulles (calcul à la main, à confirmer par l'essai M3) :

| Valeur | `double` | `float` |
|---|---|---|
| cos de π/2 arrondi | +6,12 × 10⁻¹⁷ (≈ 0,28ε) | −4,37 × 10⁻⁸ (≈ 0,37ε) |
| sin de π arrondi | +1,22 × 10⁻¹⁶ (≈ 0,55ε) | −8,74 × 10⁻⁸ (≈ 0,73ε) |

Ces écarts viennent de l'arrondi de π dans `std::numbers::pi_v<T>`, pas de la bibliothèque. Les composantes attendues ±1 portent l'erreur de la bibliothèque (≤ kε). Les produits par 0 et par 1 et les sommes avec 0 qui suivent sont exacts. La borne « < ε » de la fiche de tranche est confirmée pour k ≤ 1.

**Identité exacte à l'angle 0 (C2).** Si `cos(0) == 1` et `sin(0) == 0` exactement, `rotation_z(v, 0)` calcule `{x × 1 − y × 0, x × 0 + y × 1}`. Chaque composante non nulle est rendue exactement. Mais une composante nulle peut changer de signe :
- x = −0 et y < 0 : x' = (−0) − (−0) = +0 ;
- x > 0 et y = −0 : y' = (+0) + (−0) = +0.

L'identité tient donc pour `==`, qui confond −0 et +0, pas bit à bit. Sous Linux : confirmée (point 2). Sous Windows : suspendue à l'essai M1.

**Conclusion.** Les tolérances de C9 (16ε, 32ε) et de C2 (4ε) suffisent largement. Elles absorbent jusqu'à environ 8 ulp d'erreur de `sin` et `cos` (cas le plus serré : la composition). En face : au plus 1 ulp documenté pour la glibc, environ 1,5 ulp « dans la plupart des cas » documenté pour l'UCRT, moins de 0,9 ulp mesuré pour les deux. L'identité exacte de C2 tient sous Linux. Sous Windows, elle repose sur des valeurs en 0 non documentées.

**Statut : partiellement vérifié.** Calcul du chercheur, non relu, sur des entrées vérifiées (glibc) ou partiellement vérifiées (UCRT). Identité en 0 sous Windows : à vérifier (M1).

## Points incertains (récapitulatif)
1. **UCRT en 0** : `sin(±0) == ±0` (signe compris) et `cos(±0) == 1`, en `float` et en `double`. Non documenté. **Essai M1** : sous Windows, en `win-debug` puis en `win-release`, afficher les bits (`std::bit_cast`) de `std::sin` et `std::cos` en +0 et en −0, en `float` et en `double`, avec des arguments que le compilateur ne peut pas connaître (lus dans une variable `volatile`). Attendu : `0x0000000000000000`, `0x8000000000000000`, `0x3FF0000000000000` en `double` ; `0x00000000`, `0x80000000`, `0x3F800000` en `float`. Le test C2 joue ce rôle s'il tourne sous Windows. *Suite (clôture de T0.15, 2026-12-21)* : cet essai est repris par le bloc 3 de `outils:debug_release` ([[T0.15 - Dette des garde-fous]], critère C13), joué en Debug et en Release par la CI Windows ; son résultat sous MSVC se constate sur la PR (C16) et n'est pas consigné ici.
2. **UCRT, Debug et Release** : écarts annoncés par Microsoft (S8), non chiffrés. **Essai M2** : calculer `sin` et `cos` d'une liste fixe d'angles (par exemple un million d'angles répartis dans [−2π, 2π], en `float` et en `double`) en `win-debug` et en `win-release` ; écrire les bits dans un fichier ; comparer octet par octet. Refaire avec l'UCRT liée statiquement (`/MTd`, `/MT`).
3. **Linux et Windows** : écarts dans [−2π, 2π] déduits, non constatés. **Essai M3** : la même liste d'angles sous Linux (`debug`) et sous Windows ; y ajouter x = −0x1.9200634d4471fp-1 (`cos`, `double`) et les angles π/2 et π de C2. Attendu : quelques écarts d'un ulp.
4. **Erreur de l'UCRT installée chez Alexandre** : seule l'UCRT du Windows SDK 10.0.22621 a été mesurée (S18, S19). **Essai M4** : comparer à une référence correctement arrondie (MPFR, ou CORE-MATH) ; exhaustif en `float` sur [−2π, 2π], par échantillon en `double` ; noter les versions de `ucrtbase.dll` et de `ucrtbased.dll`.
5. **Évaluation à la compilation** : en Release, un appel `std::sin(constante)` peut être évalué par le compilateur. LLVM le fait avec la bibliothèque mathématique de la machine de compilation (S21 : « LLVM uses host routines for constant-folding math functions » ; non officiel, 2019, non vérifié pour Clang 18) : même résultat qu'à l'exécution sur la même machine. MSVC sans `/Zc:cmath` : non documenté dans les pages consultées. **Essai E5** : compiler en `win-release` une fonction qui appelle `rotation_z` avec un angle constant ; lire l'assembleur (`/FAs`) : appel de `sin`/`cos` ou constante ; comparer la valeur à celle de M1 ou M3.
6. **Variantes `ifunc` de la glibc** : deux machines Linux (par exemple le poste d'Alexandre et le runner de la CI) peuvent exécuter des variantes différentes (S5). Écarts possibles, non mesurés. Sans effet sur ADR-0025 (même machine). **Essai** : M3 sur deux machines, l'une avec FMA et AVX2, l'autre sans.

## Conséquences pour la fiche T0.4
Sans modifier la fiche ; à reprendre par l'architecte.

**Confirmé**
- Tolérances de C9 (16ε, 32ε) : **suffisantes**. La marge vaut au moins 5 fois l'erreur documentée de `sin` et `cos` (jusqu'à ≈ 8 ulp tolérés, cas de la composition). Rien à changer.
- Tolérance de 4ε de C2 (quarts et demi-tours) et borne théorique « < ε » : **confirmées** (au plus 0,73ε, plus l'erreur de la bibliothèque sur les composantes ±1).
- Identité exacte de C2 à l'angle 0 sous Linux : **confirmée** (glibc 2.39).
- Les comparaisons bit à bit de la fiche se font à l'intérieur d'un même binaire (C4, et `horizontal(rotation_z(en_3d(v, z), θ)) == rotation_z(v, θ)` de C2) : **c'est le bon choix**. Aucune valeur de `sin` ou `cos` autre qu'en 0 ne peut être attendue identique sous Linux et sous Windows.

**À préciser**
- Hypothèse des « Bornes théoriques » : « `std::sin` et `std::cos` supposés exacts à 1 ulp près (QO2) ». Juste pour la glibc (au plus 1 ulp, S1). Pour l'UCRT, Microsoft ne garantit rien : ±1 ulp du résultat correctement arrondi « dans la plupart des cas » (≈ 1,5 ulp du résultat exact) ; moins de 0,9 ulp mesuré. Formulation possible : « erreur de quelques ulp au plus (documentée ou mesurée sous 1,5 ulp ; les tolérances en absorbent environ 8) », avec un lien vers cette fiche.
- « Identité exacte » à l'angle 0 (C2) : à définir comme l'égalité `==` des composantes. Bit à bit, une composante −0 peut devenir +0 (point 4). Le rédacteur de tests compare avec `==`, ou ne met pas de −0 dans ce cas.
- Identité exacte à l'angle 0 sous Windows : elle dépend de valeurs non documentées de l'UCRT (point incertain 1). Si le test échoue sous Windows, la cause est la bibliothèque, pas le code. Décision à prévoir : garder l'exigence exacte (et la constater par le test) ou la passer en tolérance.
- Angles constants de C2 (π/2, π, et l'identité avec `en_3d` et `horizontal`) : en Release, un compilateur peut évaluer `sin` et `cos` à la compilation pour un appel et pas pour l'autre (point incertain 5). Sans effet sous Clang et Linux d'après S21 ; non documenté sous MSVC. Pour l'identité exacte avec `en_3d` et `horizontal`, des angles inconnus du compilateur (lus dans une variable `volatile`, ou générés) écartent ce risque.
- Composition (C9) : la borne théorique de 12ε gagnerait à citer l'arrondi de α + β (jusqu'à πε pour |α + β| ≤ 2π). Il est du même ordre que l'erreur des trois appels de `sin` et `cos`.

**Infirmé, hors C2 et C9**
- Section 1 de la fiche : les calculs sur les vecteurs donnent des « résultats identiques au bit près en Debug et en Release ». Sous Windows, Microsoft prévient que l'UCRT peut donner des résultats différents entre Debug et Release (S8).
- Le projet ne fixe pas `CMAKE_MSVC_RUNTIME_LIBRARY` (ni `CMakePresets.json`, ni `cmake/AlifeOptions.cmake`). CMake prend alors `MultiThreaded$<$<CONFIG:Debug>:Debug>DLL` (S17) : `/MDd` et `ucrtbased.dll` en Debug, `/MD` et `ucrtbase.dll` en Release (S10).
- Pour `rotation_z`, seule fonction de T0.4 qui appelle `sin` et `cos`, l'égalité Debug = Release n'est donc pas garantie sous Windows. Aucun critère de T0.4 ne compare Debug et Release : aucun test n'échoue pour autant.
- Le point dépasse T0.4 : il touche la règle d'ADR-0025 selon laquelle « les builds Debug et Release d'une même plateforme donnent les mêmes résultats », pour tout usage de `sin`, `cos`, `exp`… sous Windows. Piste de Microsoft : lier l'UCRT statiquement (S8). Mais `/MT` et `/MTd` lient deux bibliothèques distinctes (`libucrt.lib`, `libucrtd.lib`, S10), dont l'égalité n'est pas documentée (essai M2). Toute correction touche `cmake/` ou `CMakePresets.json` (périmètre gelé) : à traiter par une tranche d'outillage ou un amendement d'ADR-0025, pas par T0.4.
