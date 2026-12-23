---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-23
---
# SplitMix64 et hacheur 64 bits (référence pour T0.7)

Fiche demandée pour [[T0.7 - Temps, calendrier, hash]] : mélange SplitMix64, hash d'une suite de mots, bits des flottants, conversions entre microsecondes et secondes, débordements d'entiers. Voir [[ADR-0025 Déterminisme sur une même plateforme]] et [[ADR-0019 Calendrier compressé]]. Sources consultées le **2026-12-23**.

**Comment lire les statuts**
- « Vérifié » : source consultée, démonstration donnée ici, ou calcul contrôlé par un essai (H1 à H9, décrits en fin de fiche).
- Toutes les pages web ont été lues à travers un outil qui répond à des questions sur la page, souvent depuis une copie en cache. Les faits en sont repris, reformulés.
- **Garanti** : démontré, sans exception. **Probable** : vrai sauf collision, de probabilité chiffrée.

**Notations.** Tout calcul de hash est sur 64 bits non signés, modulo 2⁶⁴. ⊕ : ou exclusif. ≫ : décalage à droite. γ : `0x9E3779B97F4A7C15`. h : état du hacheur. m : mot de 64 bits ajouté. ulp : écart entre deux flottants voisins.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | S. Vigna, `splitmix64.c`, 2015 | code de référence, versé au domaine public | https://prng.di.unimi.it/splitmix64.c |
| S2 | G. L. Steele Jr., D. Lea, C. H. Flood, « Fast Splittable Pseudorandom Number Generators », OOPSLA 2014, p. 453 et suivantes ; sections 2.2, 3 (p. 464-465, figure 16) et 4 (p. 466) | article (source primaire), site d'un auteur | https://gee.cs.oswego.edu/dl/papers/oopsla14.pdf |
| S3 | D. Stafford, « Better Bit Mixing », 2011 | billet de l'auteur des constantes (source primaire, non relue par des pairs) | https://zimbry.blogspot.com/2011/09/better-bit-mixing-improving-on.html |
| S4 | Rosetta Code, « Pseudo-random numbers/Splitmix64 » | **non officiel** | https://rosettacode.org/wiki/Pseudo-random_numbers/Splitmix64 |
| S5 | `rand_xoshiro` 0.8.1, `src/splitmix64.rs` (projet Rand, licences MIT et Apache 2.0) | tests d'une bibliothèque établie, valeurs tirées de S1 | https://docs.rs/crate/rand_xoshiro/0.8.1/source/src/splitmix64.rs |
| S6 | Boost.ContainerHash, notes et référence, branche `develop` | documentation officielle, lue sur un **miroir** tiers | https://gitmirror.hak8or.com/boost/container_hash/raw/branch/develop/doc/hash/notes.adoc ; même dossier, `reference.adoc` |
| S7 | RFC 9923, « The FNV Non-Cryptographic Hash Algorithm », février 2026 ; sections 1.4, 2, 5 | document de l'IETF ; première partie lue (jusque avant 8.3) | https://www.rfc-editor.org/rfc/rfc9923.html |
| S8 | N3980, « Types Don't Know # », WG21, 2014 | proposition au comité C++ (non adoptée dans C++20) | https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n3980.html |
| S9 | Documentation de Rust, type `f32`, « NaN bit patterns » | documentation officielle d'un autre langage, qui compile aussi par LLVM | https://doc.rust-lang.org/std/primitive.f32.html |
| S10 | Intel SDM, vol. 1, section 4.8.3.5 et tableau 4-7 (p. 4-16) | documentation officielle, lue sur un **miroir** tiers | https://xem.github.io/minix86/manual/intel-x86-and-64-manual-vol1/o_7281d5ea06a5b67a-100.html |
| S11 | Microsoft Learn, « C/C++ language conformance » (page datée du 2026-09-01) | documentation officielle | https://learn.microsoft.com/en-us/cpp/overview/visual-cpp-language-conformance?view=msvc-170 |
| S12 | cppreference, `std::round`, `std::lround`, `std::llround` | documentation de référence, non normative | https://en.cppreference.com/w/cpp/numeric/math/round |
| S13 | Brouillon de la norme C++, [conv.fpint], paragraphes 1 et 2 | brouillon courant (pas le texte de C++20) | https://eel.is/c++draft/conv.fpint |

**Non consultés** : IEEE 754 (payante) ; clauses de la norme C++ sur le débordement signé et la division ; Abseil et `std::hash`. La page de Debian qui porte les tests de Boost sur SplitMix64 a refusé l'accès (contrôle anti-robot) : S4 et S5 la remplacent.

## 1. SplitMix64 : algorithme et vecteurs
**Générateur** (S1), état x de 64 bits :
1. x ← x + γ, avec γ = `0x9E3779B97F4A7C15`
2. rendre **mélange(x)**

**Mélange** (le « finaliseur ») :
1. z ← (z ⊕ (z ≫ 30)) × `0xBF58476D1CE4E5B9`
2. z ← (z ⊕ (z ≫ 27)) × `0x94D049BB133111EB`
3. rendre z ⊕ (z ≫ 31)

**Origine**
- Le générateur vient de S2. γ est l'entier impair le plus proche de 2⁶⁴/φ (nombre d'or) : contrôlé (H1).
- Les constantes du mélange sont la variante 13 (« Mix13 ») de Stafford (S3), réglage du finaliseur de MurmurHash3.
- **Écart entre sources** : dans S2, la sortie de 64 bits emploie les constantes de MurmurHash3 (décalages 33, 33, 33) et la variante 13 ne sert qu'à fabriquer les incréments. Le code S1 emploie la variante 13 pour la sortie. « SplitMix64 » désigne aujourd'hui S1 : **S1 fait foi**, avec les vecteurs ci-dessous.

**Licence** : S1 est versé au domaine public, sans garantie. Compatible avec la licence MIT du projet ; citer l'origine en commentaire suffit.

**Vecteurs publiés**

| Graine | Premières sorties | Source |
|---|---|---|
| 1234567 | 6457827717110365317, 3203168211198807973, 9817491932198370423, 4593380528125082431, 16408922859458223821 | S4 |
| 1477776061723855037 | 1985237415132408290, 2979275885539914483, 13511426838097143398 (50 valeurs dans la source, 3 relevées) | S5 |

**Recalcul** (H1) : ces 8 valeurs sont retrouvées par un script Python et par un programme C++ indépendants, ainsi que le dénombrement sur 100 000 tirages de la graine 987654321 donné par S4. La k-ième sortie vaut mélange(graine + kγ) : ces vecteurs testent donc **directement le mélange**.

Valeurs recalculées, sans source publiée consultée : graine 0 → `E220A8397B1DCDAF`, `6E789E6AA1B965F4`, `06C45D188009454F`, `F88BB8A8724C81EC`, `1B39896A51A8749B`.

**Statut : vérifié.**

## 2. Propriétés du mélange
**Bijection de 64 bits vers 64 bits : garanti.** Le mélange compose cinq étapes, toutes inversibles :
- z ⊕ (z ≫ k), avec k ≥ 1 : les k bits hauts sont inchangés, et chaque bit plus bas se retrouve à partir des bits déjà connus ;
- multiplication par une constante **impaire** : elle a un inverse modulo 2⁶⁴.

Inverses des deux constantes : `0x96DE1B173F119089` et `0x319642B2D24D8EC3`. Le mélange inverse, écrit en Python, redonne l'entrée sur 200 000 tirages et aux bornes (H1). S2 (p. 464) énonce la même propriété pour ses mélanges.

**Image de 0 : 0.** Ni le décalage ni la multiplication ne font quitter 0. S6 le relève aussi pour son propre mélange, de même forme. C'est la raison d'ajouter γ avant de mélanger.

**Avalanche** (inverser un bit d'entrée change chaque bit de sortie une fois sur deux). Écarts publiés par S3, qui ne définit pas précisément son « erreur » :

| Mélange | Erreur maximale, 4,85 millions de clés peu variées | Erreur maximale, 10⁸ clés aléatoires |
|---|---|---|
| Finaliseur de MurmurHash3 | 0,00597 | 0,000212 |
| Variante 13 | **0,00079** | 0,000176 |

La variante 13 est la meilleure de S3 sur les clés peu variées (compteurs, motifs simples), qui sont notre cas.

**Statut : vérifié** (démonstration, S2, S3, H1).

## 3. Hash d'une suite de mots
**Principe de la garantie.** Soit h ← F(h, m). Si F est bijective en m à h fixé, **et** bijective en h à m fixé, alors deux suites de **même longueur** qui diffèrent par **un seul mot** ont des hashes différents, sans exception : l'état diffère juste après ce mot, et chaque mot commun suivant conserve la différence.

| Construction | Même longueur, un mot différent | Mots nuls | Avalanche mesurée (H2) |
|---|---|---|---|
| **A** : mélange(h ⊕ m) | **garanti** | état 0 et mot 0 redonnent 0 : exige un état initial non nul ; un mot égal à l'état ramène à 0 | conforme au hasard |
| **B** : mélange(h + γ + m) | **garanti** | aucun blocage : seul le mot −γ (`0x61C8864680B583EB`) laisse l'état 0 inchangé | conforme au hasard |
| **C** : mélange(h ⊕ mélange(m + γ)) | **garanti** | comme B | conforme au hasard |
| **Boost ≥ 1.81** : mélange(h + `0x9E3779B9` + m), autre mélange | **garanti** : même forme que B | comme B, avec une autre constante | non mesurée ; S6 l'exige bonne |
| **Ancien Boost** : h ⊕ (m + `0x9E3779B9` + (h ≪ 6) + (h ≫ 2)) | **non** : pas bijective en h | corrigé par la constante | mauvaise |
| **FNV-1a par octets** | garanti si **un seul octet** diffère ; **non** pour un mot entier | état 0 et octets nuls redonnent 0 (S7, « sticky state ») | mauvaise |
| **FNV-1a par mots de 64 bits** | garanti | comme ci-dessus | très mauvaise |

Pour A, B et C : somme, ⊕ et mélange sont chacun bijectifs en h et en m.

**Défauts constatés ou publiés**
- **Ancien Boost** : sur 32 bits, avec un mot nul, l'étape n'atteint que 68,7 % des états (H3, exhaustif) : une différence peut donc disparaître plus loin. Sur des suites de 3 petits entiers, presque tous les hashes sont en collision (H2). S6 raconte aussi son défaut d'origine : sans la constante, toute suite de zéros donnait 0.
- **FNV-1a par octets** : en version 32 bits, les 2³² mots de 4 octets ne donnent que 44,8 % de hashes distincts (H8, exhaustif). S7 (section 1.4) signale une faible diffusion : les bits bas de la sortie ne dépendent que des bits bas de l'entrée.
- **FNV-1a par mots** : le bit 63 n'influence que le bit 63. **Changer le signe de deux `double` redonne exactement le même hash** : 19 900 paires sur 19 900 (H2). À proscrire pour un état fait de flottants.

**Ordre d'ajout** : significatif pour toutes ces constructions, mais « deux mots échangés donnent un autre hash » est **probable**, pas garanti (deux mots changent). Une somme ou un ⊕ de hashes n'y serait pas sensible.

**Zéros répétés (B, état initial 0)** : l'étape « mot nul » est une permutation des états ; partie de 0, elle ne se répète qu'en repassant par 0. Aucun retour en 2³⁴ étapes (H3) : **garanti**, toutes les suites de 0 à 2³⁴ zéros ont des états distincts.

**Longueurs différentes, préfixes** : **aucune garantie**. Exemple exact avec B, état initial 0 : la suite vide et la suite [−γ] donnent toutes deux 0. Mélanger à la fin le nombre n de mots, résultat = mélange(h + γ + n), sépare ce cas et garde la garantie à longueur égale ; entre longueurs différentes, le résultat reste seulement probable.

**Ce qui n'est que probable** (hash de 64 bits supposé idéal)

| Situation | Probabilité de collision |
|---|---|
| Deux états donnés qui diffèrent par **deux mots ou plus** (cas réel d'une divergence) | 2⁻⁶⁴ ≈ 5,4 × 10⁻²⁰ par comparaison |
| Au moins une collision parmi 10⁶ hashes | 2,7 × 10⁻⁸ |
| Parmi 10⁹ hashes | 2,7 % |
| Parmi 5,1 × 10⁹ hashes | 50 % |

Borne des anniversaires : ≈ n²/2⁶⁵. Elle concerne l'emploi du hash comme clé unique. Les tests de déterminisme comparent des **paires** : c'est la première ligne qui compte.

**Aucune résistance à un adversaire** : tout est inversible, une collision se fabrique avec deux mots voisins. Sans objet ici.

**Vitesse** (H9, mesure indicative, Clang 18 `-O2`, Xeon 2,1 GHz) : A 5,3 ns, B 5,7 ns, C 6,1 ns, FNV-1a par octets 11,4 ns par mot. La vitesse ne départage pas A, B et C.

**Recommandation** : **B**, état initial 0, avec le nombre de mots mélangé dans le résultat. Raisons : garantie stricte sur le critère du palier ; pas de blocage sur les zéros ; même forme que Boost aujourd'hui ; et l'ajout d'un mot m à l'état h est **exactement** la première sortie de SplitMix64 pour la graine h + m, donc vérifiable avec les vecteurs publiés. A exige un état initial non nul, sans rien apporter. C coûte un second mélange, sans garantie de plus.

**Statut : vérifié** (démonstrations, S6, S7, H2, H3, H8). Aucune batterie publiée (SMHasher) n'a été trouvée ni lancée sur B exactement.

## 4. Types et frontières
**Le risque** : si les données sont **tassées** (octets mis bout à bout), deux entiers de 32 bits (a, b) et l'entier de 64 bits a + 2³² b donnent le même flux. Même ambiguïté entre deux listes voisines : [1, 2] [3] et [1] [2, 3].

**Bibliothèques établies**

| | Type distingué ? | Longueur d'un conteneur |
|---|---|---|
| Boost (S6) | non : un entier est converti en `size_t`, donc 5 donne le même mot en 32 et en 64 bits (conséquence de la règle, non promise). `float` et `double` : bits bruts, donc différents, sauf −0 ramené à +0 | non ajoutée |
| N3980 (S8) | pas d'étiquette de type ; octets de la taille du type | **ajoutée**, après les éléments (à cause des listes sans taille connue) ; nécessaire pour séparer un conteneur vide d'un conteneur absent |

**Conséquence.** La règle **« une valeur ajoutée = un mot de 64 bits, jamais de tassage »** supprime l'ambiguïté de frontière entre types : deux entiers de 32 bits font deux mots, un entier de 64 bits un seul. Restent :
- **même valeur, types différents** : `int32` 5 et `int64` 5 donnent le même hash ; `1.0f` et l'entier 1 065 353 216 aussi. Sans effet sur un test de déterminisme, où les deux exécutions ajoutent les mêmes types dans le même ordre. Une étiquette par valeur doublerait le nombre de mots sans rien détecter de plus ;
- **listes de longueur variable** : l'appelant doit ajouter la **taille avant les éléments**. Le compte final n des mots ne sépare pas [1, 2] [3] de [1] [2, 3].

**Passage au mot de 64 bits** (injectif pour chaque type, donc la garantie tient) : entier signé → extension du signe (−1 donne `FFFFFFFFFFFFFFFF`) ; entier non signé et bits d'un `float` → complétés par des zéros. Tout est arithmétique : l'ordre des octets de la machine n'intervient pas.

**Pièges de portabilité** (H4)
- Surcharges `int64_t` et `uint64_t` seules : un `long long` rend l'appel **ambigu sous Linux**, où `int64_t` est `long`. Un modèle limité aux entiers l'évite.
- `long double` : 16 octets sous Linux, dont des octets de remplissage indéterminés ; `bit_cast` refusé en `constexpr`. À exclure. De même pour les octets bruts d'une structure (remplissage).

**Statut : vérifié** pour Boost, N3980 et les essais ; Abseil et `std::hash` non consultés.

## 5. Bits des flottants
**`std::bit_cast`**
- MSVC : pris en charge depuis Visual Studio 2019 16.7 (S11), donc dans Visual Studio 2022 ; note 20 de la page non lue.
- Clang 18 et GCC 13 avec libstdc++ 13 : présent (`__cpp_lib_bit_cast` = 201806), et **constexpr** pour `float` et `double` (H4, assertions statiques).

| Cas | Bits (`double`) | Conséquence |
|---|---|---|
| +0 et −0 | `0000000000000000`, `8000000000000000` | égaux avec `==`, **hashes différents** |
| Sous-normaux | aucun traitement spécial ; le plus petit vaut 1 | copie et `bit_cast` exacts (H5). Les modes matériels qui les remplacent par zéro ne sont pas actifs par défaut sous Linux (H5), et le « fast math » est interdit |
| NaN | nombreux motifs possibles | voir ci-dessous |

**NaN : les bits du résultat ne sont pas fiables.**
- S9 (LLVM) : signe non déterminé, charge utile choisie parmi plusieurs possibilités ; le résultat peut changer avec la version et les options du compilateur, et entre calcul à la compilation et à l'exécution.
- S10 : en SSE, avec deux NaN en entrée, c'est celui du **premier opérande** qui sort. Or le compilateur peut échanger les opérandes de a + b.
- **Constaté** (H5, options du projet `-ffp-contract=off -fno-fast-math`) :

| Expression | Clang 18 `-O0` | Clang 18 `-O2` | GCC 13 `-O0` | GCC 13 `-O2` |
|---|---|---|---|---|
| 0/0, opérandes connus à la compilation | `FFF8…0` | **`7FF8…0`** | `FFF8…0` | `FFF8…0` |
| 0/0 à l'exécution | `FFF8…0` | `FFF8…0` | `FFF8…0` | `FFF8…0` |
| b + a, deux NaN | celui de b | **celui de a** | celui de b | **celui de a** |

**Conséquence pour le hash de déterminisme**
- **Même binaire** (garantie d'ADR-0025) : mêmes instructions, mêmes opérandes, donc mêmes bits de NaN. Pas de fausse alerte.
- **Debug contre Release** : fausse alerte possible dès qu'un NaN existe. Mais un NaN dans l'état est déjà un défaut du modèle.
- **Normaliser** (tout NaN → un seul motif, −0 → +0) évite ces alertes, mais **contredit le critère** « changer un seul bit change le hash », et masque une vraie différence : −0 et +0 divergent ensuite par 1/x ou `atan2`. S8 et S6 ramènent −0 à +0 pour une autre raison : chez eux, deux valeurs égales doivent avoir le même hash.
- Recommandation : **bits bruts, sans normalisation**. Détecter les NaN est l'affaire d'un contrôle séparé.
- [[T0.6 - Aléatoire à compteur]] a déjà évité les −0 dans `exponentielle`.

**Statut : vérifié** pour `bit_cast` et les essais sous Linux ; **partiellement vérifié** pour les NaN (IEEE 754 non lue, MSVC non essayé).

## 6. Microsecondes et secondes
**Plages.** Jour : 240 000 000 µs. Année simulée (24 jours) : 5 760 000 000 µs.

| Borne | Durée neuronale | Années simulées |
|---|---|---|
| 2³² s = 4,294967296 × 10¹⁵ µs | 136 ans | 745 654 |
| 2⁵³ µs = 9 007 199 254 740 992 | 285 ans | 1,56 million |
| 2⁶³ − 1 µs (maximum de l'entier) | 292 271 ans | 1,6 milliard |

Tout entier jusqu'à 2⁵³ µs est exact en `double`. Un `float` en secondes n'a plus la microseconde au-delà de 2²⁴ µs = 16,8 s : le `double` s'impose.

**µs → secondes**
- **Division par 10⁶** : 10⁶ et n (jusqu'à 2⁵³) sont exacts, et la division IEEE 754 n'arrondit qu'une fois : résultat **correctement arrondi**. Contrôle par fractions exactes : 0 écart sur 300 000 (H6). Au-delà de 2⁵³, la conversion de n arrondit déjà : un quart de résultats non optimaux.
- **Multiplication par 10⁻⁶** : 10⁻⁶ n'est pas représentable, d'où deux erreurs. Le résultat diffère de la division dans **29 % des cas** sur n = 1 à 2 × 10⁸, dès n = 5 µs. À proscrire (même règle que `vers_neuronale`, T0.4).

**Aller-retour µs → secondes → µs** : s = n/10⁶, puis arrondi au plus proche de s × 10⁶.
- **Exact pour tout n ≤ 2³² s (136 ans neuronaux) : garanti.** *Démonstration* : la division s'écarte d'au plus ulp(s)/2 ; multiplié par 10⁶ = 0,954 × 2²⁰, cet écart vaut au plus 0,477 ulp(n) ou 0,954 ulp(n), selon la position de n entre deux puissances de 2. Le produit arrondi est donc à un ulp(n) de n au plus. Pour n < 2⁵¹, ulp(n) ≤ 0,25 : l'arrondi redonne n. De 2⁵¹ µs à 2³² s, on est dans le cas 0,477 : le produit redonne n exactement.
- **Au-delà, faux par endroits** : premier échec à 4 294 967 296 000 011 µs, puis 24 % d'échecs jusqu'à 2⁵² µs (H6).
- **Tronquer au lieu d'arrondir est faux tout de suite** : 1,5 % d'erreurs sur 1 à 2 × 10⁸.

**Secondes → entier : hors plage**
- Conversion directe d'un `double` vers un entier : troncature, et comportement **indéfini** si la valeur tronquée n'est pas représentable (S13, paragraphe 1). NaN et infinis compris.
- Contrôle correct **avant** conversion : x ≥ −2⁶³ **et** x < 2⁶³. Les deux bornes sont exactes en `double`, et un NaN échoue. **Piège** : « x ≤ INT64_MAX » est faux, car INT64_MAX converti en `double` vaut 2⁶³ (H4).
- UBSan (`-fsanitize=undefined`, Clang 18) détecte cette conversion (H4).

**`std::llround` et `std::round`** (S12)
- Demis arrondis en s'éloignant de zéro, quel que soit le mode d'arrondi.
- Hors plage ou NaN, `llround` : pas de comportement indéfini, mais valeur propre à l'implémentation (ici −2⁶³, H4). Le contrôle de plage reste nécessaire.
- **Pas `constexpr` en C++20**, seulement depuis C++23. Clang 18 refuse ; GCC 13 accepte par extension (H4) : ne pas s'y fier.
- `lround` rend un `long`, de 32 bits sous Windows : ne pas l'employer.
- **Forme `constexpr` équivalente** : t = troncature de x ; r = x − t (exact) ; ajouter 1 si r ≥ 0,5, retrancher 1 si r ≤ −0,5. Aucun écart avec `llround` sur 10⁸ tirages et 8 millions de demis et de quarts (H6).
- La forme naïve « partie entière de x + 0,5 » est **fausse** : 0,49999999999999994 donne 1, et 4503599627370497 donne …498 (H6).

**Statut : vérifié** (démonstration, S12, S13, H4, H6). MSVC non essayé.

## 7. Entiers de 64 bits
**Débordement**
- Non signé : calcul modulo 2⁶⁴, défini. C'est ce qu'emploie le hacheur. `-fsanitize=undefined` reste muet dessus (H4, H9).
- Signé : **indéfini**. Clang et GCC le refusent dans une expression constante, et UBSan l'arrête (H4). Ne jamais tester après coup : tester **avant** l'opération.

**Détection portable**, sans fonction propre à un compilateur (Max et Min : bornes du type)

| Opération | Sans débordement si et seulement si |
|---|---|
| a + b | b ≥ 0 : a ≤ Max − b ; b < 0 : a ≥ Min − b |
| a − b | b ≥ 0 : a ≥ Min + b ; b < 0 : a ≤ Max + b |
| a × k, k > 0 (cas du calendrier) | Min / k ≤ a ≤ Max / k |
| a × b, signes quelconques | a ou b nul ; a > 0, b > 0 : a ≤ Max / b ; a > 0, b < 0 : b ≥ Min / a ; a < 0, b > 0 : a ≥ Min / b ; a < 0, b < 0 : b ≥ Max / a |

Contrôle (H7) : exhaustif sur 8 bits, puis 10⁸ couples et cas limites sur 64 bits contre les fonctions intégrées de Clang : **0 erreur**, UBSan muet.

**Division** : en C++, quotient tronqué **vers zéro**, reste du signe du dividende : −7 / 2 = −3, −7 % 2 = −1 (H4). Un instant de −1 µs tomberait donc au jour 0, comme l'instant 0.
- Division euclidienne (diviseur d > 0) : q = a / d, r = a % d ; si r < 0, alors r ← r + d et q ← q − 1. Contrôlé exhaustivement sur 8 bits (H7).
- Autre débordement : Min / −1 (refusé dans une expression constante, H4). Sans objet si le diviseur est positif.

**Piège du calendrier** : `24 * 240'000'000` calculé en `int` déborde (5,76 × 10⁹ > 2³¹) : écrire les constantes en 64 bits.

**Statut : partiellement vérifié** : formules contrôlées ; clauses de la norme non lues, comportement constaté sur Clang 18 et GCC 13.

## Essais
Programmes jetables hors du dépôt (`/home/claude/essai-chercheur/`), Ubuntu, x86-64, Clang 18.1.3, GCC 13.3.0, Python 3.13.18. **Rien n'a été exécuté sous Windows.**

| Essai | Contenu | Résultat |
|---|---|---|
| H1 | vecteurs publiés, mélange inverse, γ ; Python, et C++ (Clang et GCC, `-O0` et `-O2`) | tout conforme |
| H2 | six constructions : suites de zéros ; avalanche sur 20 000 suites de 4 mots ; collisions sur 2 × 3,4 × 10⁷ suites structurées ; signes de deux `double` | A, B, C : 0 collision, avalanche au niveau du bruit (écart moyen 0,0028, attendu 0,0028) |
| H3 | 2³⁴ mots nuls avec B ; ancien Boost exhaustif sur 32 bits | pas de retour à 0 ; 68,7 % d'images |
| H4 | `bit_cast`, `llround`, débordements et conversions en expression constante, UBSan, surcharges | voir questions 4 à 7 |
| H5 | bits des NaN, zéros et sous-normaux, `-O0`, `-O2`, `-O3` | voir question 5 |
| H6 | µs ↔ s : 2 × 10⁸ valeurs consécutives, 5 × 10⁷ tirages dans chacune de six plages, voisinage de 2³² s | voir question 6 |
| H7 | débordements et division euclidienne | 0 erreur |
| H8 | FNV-1a 32 bits, mots de 4 octets, exhaustif | 44,8 % de hashes distincts |
| H9 | vecteurs maison de B, Python contre C++ ; vitesse | identiques |

## Points incertains
1. **MSVC** : ni le mélange, ni `bit_cast`, ni les NaN n'ont été essayés sous Windows. *Essai* : la CI Windows de la tranche, Debug et Release.
2. **Avertissements MSVC** (de mémoire) : C4146 (négation d'un non signé) et C4307 (débordement dans une constante) pourraient bloquer avec `/WX`. Écrire 0 − x au lieu de −x évite le premier. *Essai* : la CI Windows.
3. **Qualité de B** : contrôlée par nos essais seulement. *Essai* : SMHasher, inutile sauf doute.
4. **Norme C++20** : [conv.fpint] lue dans le brouillon courant ; débordement signé et division non lus.
5. **IEEE 754** : non lue ; le comportement des NaN s'appuie sur S9, S10 et l'essai H5.
6. **Boost et Intel** : lus sur des miroirs tiers.

## Conséquences pour la fiche de tranche
Sans modifier la fiche ; à reprendre par l'architecte.

**À écrire dans la spécification**
- **Hacheur** : construction, état initial et étape finale, écrits au bit près. Avec la recommandation : h₀ = 0 ; ajout : h ← mélange(h + γ + m), n ← n + 1 ; résultat : mélange(h + γ + n).
- **Garanti ou probable** : le critère « un seul bit » est **garanti** (même nombre de mots) ; « l'ordre est significatif » est seulement **probable** : le dire dans le contrat.
- **Conversion en mot** pour chaque type admis, et types refusés (`long double`, pointeurs, structures brutes).
- **Règle pour l'appelant** : taille avant les éléments ; ordre de parcours fixe ; jamais d'ajout depuis plusieurs threads (l'ordre changerait le hash).
- **NaN et −0** : bits bruts, donc −0 ≠ +0.
- **Indépendance de la plateforme** : à données égales, le hacheur donne la même valeur partout. Ce sont les états qui peuvent différer (ADR-0025).
- **Calendrier** : tout en entiers (jour, année, reste) ; une seule division flottante à la fin pour l'heure du jour. Son maximum, 239 999 999 / 240 000 000, reste strictement inférieur à 1.
- **Secondes** : n / 10⁶, jamais × 10⁻⁶ ; au retour, contrôle de plage puis arrondi au plus proche ; domaine garanti jusqu'à 2³² s. Dire ce que devient une durée qui n'est pas un nombre entier de µs (arrondie ou refusée).
- **Instants négatifs** : les interdire, ou imposer la division euclidienne.
- **`constexpr`** : possible partout, sauf avec `std::llround` ; la forme équivalente de la question 6 le permet.

**Pour les tests**
- Mélange : les 8 valeurs publiées, mélange(0) = 0.
- Un bit : inverser chacun des 64 bits, à chaque position d'une suite. Jamais d'échec par malchance, puisque c'est garanti.
- Signe de **deux** `double` changé : élimine FNV par mots. Suites de zéros de longueurs différentes : élimine A avec un état initial nul.
- Aller-retour : bornes d'un jour et d'une année, 2³² s ; et n = 4 294 967 296 000 011 comme premier cas hors garantie.
- Valeurs maison de B (H9 ; deux implémentations indépendantes, **non publiées**) :

| Mots ajoutés | État h | mélange(h + γ + n) |
|---|---|---|
| aucun | `0000000000000000` | `E220A8397B1DCDAF` |
| 0 | `E220A8397B1DCDAF` | `2A98F501AF37E97F` |
| 0, 0 | `A706DD2F4D197E6F` | `9328BE5EFF96922F` |
| 1 | `910A2DEC89025CC1` | `86D6FD953217AE03` |
| 1, 2 | `BCD9DBB49673066B` | `8BC440364068FD88` |
| 2, 1 | `E06DD043328BD285` | `A6AC6A00E3F501CC` |
| 1, 2, 3 | `6AE515C1C0AC7E37` | `C392F828762921E5` |
| entier −1 | `E4D971771B652C20` | `68631D79EEAD940D` |
| `double` 1.0 | `88D7C35BBBF3EDED` | `2B0CFCD4C718A206` |
| `float` 1.0 | `FD695A1B70DC1235` | `6A585FF5F4917992` |
| `double` −0.0 | `481EC0A212A9F3DB` | `86F5205CBB1ECA52` |
| 1234567 | `599ED017FB08FC85` | `71AF1D0689CCA354` |
| −γ | `0000000000000000` | `910A2DEC89025CC1` |
