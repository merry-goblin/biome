---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-25
---
# TOML : lire un fichier avec toml++ (référence d'outil pour T0.12)

Fiche demandée pour [[T0.12 - Scénarios et app-headless]] (but : [[Palier 0 - Fondations#T0.12 Scénarios et app-headless]] ; choix de la bibliothèque : [[ADR-0010 Outillage de tests et format des scénarios]]). L'écriture des nombres est traitée dans [[CSV et nombres en texte]], les chemins sous Windows dans [[Écrire des fichiers avec la bibliothèque standard]] et [[Programme en ligne de commande sous Linux et Windows]]. Sources consultées le **2026-12-25**.

**Versions : il y en a deux.** Le conteneur a **3.4.0** (paquet Ubuntu) ; la CI et le PC d'Alexandre ont **3.5.1** (vcpkg, au commit `cdf9806d` de `vcpkg.json`). Les essais (M1 à M8, liste avant les conséquences) ont été faits avec **les deux**, sous Clang 18.1.3 et libstdc++ 13.3. **Rien n'a été exécuté avec MSVC.**

## L'essentiel
1. **Les deux versions ne disent pas la même chose.** Même numéro de ligne presque toujours, mais messages et colonnes différents, et 3.5.1 accepte TOML 1.1. Un test ne doit vérifier que **la ligne**, jamais le texte ni la colonne donnés par toml++.
2. **toml++ s'arrête à la première erreur de syntaxe.** Les erreurs de contenu (clé inconnue, mauvais type) sont à la charge du projet, qui peut toutes les citer : chaque clé et chaque valeur connaît sa ligne.
3. **Une table se parcourt par ordre alphabétique**, pas dans l'ordre du fichier. Trier par position avant d'afficher.
4. **`value<double>()` et `value<int>()` convertissent en silence** (`1` en `1.0`, `true` en `1`). Tester `is_integer()` ou `is_floating_point()`, puis employer `value_exact`.
5. **Les réels sont lus au plus proche**, sans effet de la « locale » (3,3 millions de valeurs, aucun écart).
6. **Lire soi-même le fichier**, puis analyser le texte : `parse_file` attend un chemin en UTF-8, et 3.4.0 prend un dossier pour un scénario vide.
7. Sous Windows, toml++ sera **la première DLL** du projet.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | microsoft/vcpkg, commit `cdf9806d2285c3a1894247ee2f53172f75f315e8` : `versions/baseline.json`, `ports/tomlplusplus/` | code source officiel | https://github.com/microsoft/vcpkg/tree/cdf9806d2285c3a1894247ee2f53172f75f315e8/ports/tomlplusplus |
| S2 | Même commit : `triplets/x64-linux.cmake`, `triplets/x64-windows.cmake`, `scripts/buildsystems/vcpkg.cmake`, ports `catch2`, `rapidcheck`, `vcpkg-tool-meson` | code source officiel | même dépôt |
| S3 | marzer/tomlplusplus, étiquette `v3.5.1` (archive de même empreinte SHA-512 que celle exigée par S1) et `v3.4.0` | code source officiel | https://github.com/marzer/tomlplusplus/tree/v3.5.1 |
| S4 | `CHANGELOG.md` de toml++, sections v3.5.0 et v3.5.1 | journal officiel des versions | https://github.com/marzer/tomlplusplus/blob/v3.5.1/CHANGELOG.md |
| S5 | Paquet Ubuntu `libtomlplusplus-dev` 3.4.0+ds-0.2build1 | paquet installé | `/usr/include/toml++`, `/usr/lib/x86_64-linux-gnu/cmake/tomlplusplus` |
| S6 | C++20, brouillon N4861, [charconv.from.chars] | brouillon | https://www.ece.uvic.ca/~frodo/cppbook/cppdraft/n4861/charconv.from.chars |
| S7 | P4168R0, défauts de `from_chars` pour les réels, 2026 | proposition au comité C++ | https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4168r0 |
| S8 | Microsoft Learn, `/external` | documentation officielle | https://learn.microsoft.com/en-us/cpp/build/reference/external-external-headers-diagnostics?view=msvc-170 |

S6 à S8 ont été lues par un service qui résume les pages. **Non lus** : la spécification de TOML elle-même (1.0 et 1.1), le site de documentation de toml++. Une compilation par le vrai port vcpkg n'a pas été faite.

## 1. Version, cible CMake, mode de compilation

| | Conteneur (S5) | CI Linux (S1, S2) | CI Windows (S1, S2) |
|---|---|---|---|
| Version | 3.4.0 | 3.5.1 | 3.5.1 |
| Forme | bibliothèque compilée `.so` | compilée, statique | compilée, **DLL** |
| Macros posées par la cible | `TOML_HEADER_ONLY=0`, `TOML_SHARED_LIB=1` | `TOML_HEADER_ONLY=0` | `TOML_HEADER_ONLY=0`, `TOML_SHARED_LIB=1` |

- **Le même CMake partout** : `find_package(tomlplusplus CONFIG REQUIRED)`, puis `target_link_libraries(… PRIVATE tomlplusplus::tomlplusplus)`. La cible porte les macros : **n'en écrire aucune** dans un `CMakeLists.txt`.
- ADR-0010 parle d'une bibliothèque « en en-têtes seuls ». C'est possible, mais ce n'est pas ce que livrent ces deux paquets.
- `find_package` marche à la racine comme dans le dossier de la brique, même si une application lie ensuite cette brique (M7, CMake 3.28).
- `alife_add_brick` n'accepte que des briques dans `DEPENDS` : ajouter la ligne `target_link_libraries` après l'appel.
- **DLL sous Windows** : Catch2 et RapidCheck y sont toujours statiques (S2). La copie de la DLL à côté des exécutables est faite par vcpkg, voir [[Programme en ligne de commande sous Linux et Windows#5. Lancer l'exécutable depuis un test]].

**Statut : vérifié** (code des ports lu, essais Linux) ; **à vérifier** : la DLL en CI Windows.

## 2. Erreurs de syntaxe
**Avec les exceptions** (réglage par défaut, à garder) : `toml::parse` rend une `toml::table` ou lève `toml::parse_error`, qui dérive de `std::runtime_error`. On y lit `source().begin.line`, `source().begin.column` et `description()`.

**Sans exceptions** (`TOML_EXCEPTIONS=0`) : `parse` rend un résultat à tester. Les bibliothèques des deux paquets sont compilées avec exceptions : l'édition de liens échoue (M6). À écarter.

Exemples (M1), positions `ligne:colonne` :

| Texte fautif | 3.4.0 | 3.5.1 |
|---|---|---|
| `nom =` puis fin de ligne | 2:7 `expected value, saw '\n'` | idem |
| `nom = particules` | 2:7 `could not determine value type` | idem |
| `taille = 1,5` | 2:11 `expected a comment or whitespace, saw ','` | 2:11 `expected a comment or line break, saw ','` |
| guillemet non fermé | 2:11, caractère de contrôle interdit | idem, texte complété |
| `graine` écrit deux fois | 4:**10** `cannot redefine existing integer 'graine'` | 4:**1**, même texte |
| 2⁶³ | 2:**24** `… is not representable in 64 bits` | 2:**5** `… as a signed 64-bit integer` |

Les messages commencent par « Error while parsing … : », en anglais.

**Même ligne dans les deux versions ?** (M2) Un scénario de 29 lignes abîmé au hasard 200 000 fois : 1 076 désaccords, tous de trois causes.
- **Octet non UTF-8 au début d'une ligne** (532) : 3.4.0 cite la ligne d'avant.
- **Table en ligne `{ … }` non refermée** (472) : 3.4.0 cite sa ligne ; 3.5.1, qui accepte les retours à la ligne, cite un endroit plus bas, ou accepte.
- **Échappement `\e`** (72) : refusé par 3.4.0, accepté par 3.5.1.

Sur les 87 165 textes refusés par les deux, le **message** diffère 25 972 fois.

**Un seul problème par lecture** : l'analyse s'arrête au premier. C'est toujours le premier du fichier pour la syntaxe.

**Statut : vérifié** pour les deux versions sous Linux.

## 3. Positions des valeurs valides
Chaque nœud a `source()` (début et fin), et chaque clé aussi (`cle.source()`, pendant le parcours d'une table). Mêmes positions dans les deux versions (M3, M5).

| Élément | Position |
|---|---|
| clé, valeur | sa ligne et sa colonne exactes |
| table `[monde]` | la ligne de son en-tête |
| élément `[[criteres]]` | la ligne de son propre `[[criteres]]` |
| tableau `criteres` entier | du premier en-tête au dernier |
| élément d'un tableau `[1, 2]` | sa ligne, même si le tableau en occupe plusieurs |
| `a` créé par `[a.b]` | la ligne de `[a.b]` ; celle de `[a]` si `[a]` est écrit ensuite |
| `x` créé par `x.y = 1` | la ligne de `x.y = 1` |
| racine | 1:1 |

- **Clé absente** : citer la table qui devait la contenir. Section absente : pas de ligne utile, dire « section `monde` absente » (la racine donne la ligne 1).
- **Colonnes** : comptées en caractères Unicode, à partir de 1.
- **Ne pas afficher une position avec `<<`** : 3.4.0 écrit `line 3, column 7 of 'essai.toml'`, 3.5.1 y ajoute la fin (M3). Composer le texte depuis `begin.line`.
- Une erreur de **fichier** (absent, illisible) porte la ligne **0** (M5).

**Statut : vérifié** pour les deux versions sous Linux.

## 4. Types et conversions
**Entiers** : signés, 64 bits. Hexadécimal, octal, binaire, `+12`, `1_000` acceptés ; `007`, `-0x1`, `1__0` et tout dépassement refusés avec leur ligne, `0xFFFFFFFFFFFFFFFF` compris (M1). **Une graine ou un hash de 64 bits ne tient donc pas toujours dans un entier TOML.**

**Réels** : `inf`, `nan` et leurs formes signées acceptés ; `NaN`, `Infinity`, `.5`, `5.`, `1e400` refusés. `1e-400` est lu **0 sans erreur**. `-nan` est lu sans son signe, `-0.0` le garde (M1, M3).

**`1` et `1.0` sont de types différents** (M3) :

| Dans le fichier | `is_integer` | `is_number` | `value<double>` | `value_exact<double>` | `value<int64_t>` | `value_exact<int64_t>` |
|---|---|---|---|---|---|---|
| `1` | oui | oui | 1 | vide | 1 | 1 |
| `1.0` | non | oui | 1 | 1 | **1** | vide |
| `1.5` | non | oui | 1,5 | 1,5 | vide | vide |
| `9007199254740993` | oui | oui | vide | vide | exact | exact |
| `true` | non | non | vide | vide | **1** | vide |
| `"1"` | non | non | vide | vide | vide | vide |

- `value<T>` rend « vide » plutôt qu'une valeur fausse : pas de perte silencieuse, mais des **types mélangés**. Elle rend aussi « vide » si la clé manque : absence et mauvais type se confondent, d'où un contrôle séparé.
- **Piège de 3.4.0** : `value<int64_t>()` sur `1e300` est un comportement indéfini, qui **arrête le programme** avec le preset `asan` (M8). Corrigé en 3.5.0 (S4). `value_exact` n'a pas ce défaut.

**Doublons** : clé répétée, table `[monde]` définie deux fois, `[criteres]` puis `[[criteres]]` : erreurs dans les deux versions. `[a.b]` puis `[a]` est permis (M1).

**TOML 1.1, accepté par 3.5.1 seulement** (S4, M1) : retour à la ligne et virgule finale dans `{ … }`, échappements `\e` et `\x41`, heure sans secondes. Aucun réglage repéré pour l'interdire.

**Statut : vérifié** pour les deux versions sous Linux.

## 5. Exactitude des réels
**Lecture** (M4) : 1 million de motifs de bits quelconques, 1 million de décimaux courts, 1 million de nombres à 26 chiffres, 300 000 milieux exacts entre deux `double`. **Aucun écart** avec `std::from_chars`, dans les deux versions. Une « locale » globale à virgule ne change rien.
- **3.5.1** : `std::from_chars` si la bibliothèque l'a (libstdc++ depuis GCC 11, STL de MSVC depuis 16.4), sinon `strtod` (S3). La norme demande l'arrondi au plus proche (S6).
- **3.4.0** avec Clang : flux de caractères à « locale » classique (S5).
- **MSVC** : même code que ci-dessus pour 3.5.1, donc même valeur attendue ; non essayé. Pour un nombre trop petit, S7 signale des écarts entre bibliothèques ; toml++ rattrape ce cas par `strtod` (S3).

**Écriture par toml++ : à éviter.** Elle est exacte, mais 3.4.0 écrit `0.10000000000000001` là où 3.5.1 écrit `0.1` (M4), et les clés sortent par ordre alphabétique. Un `verdict.toml` comparé octet pour octet s'écrit avec les fonctions du projet ([[CSV et nombres en texte]]).

**Statut : vérifié** sous Linux ; **partiellement vérifié** pour MSVC (code lu).

## 6. Ordre de parcours
- **Table** : ordre des octets des clés, donc majuscules avant minuscules, quel que soit l'ordre du fichier. Déterministe.
- **Tableau**, `[[criteres]]` compris : ordre du fichier.
- **Citer les clés inconnues dans l'ordre du fichier** : les ramasser toutes, puis trier par `source().begin`, qui se compare avec `<` (M5).

**Statut : vérifié.**

## 7. Lire depuis un fichier
**`parse_file` est à éviter.**
- Elle attend le chemin **en UTF-8**, qu'elle convertit elle-même sous Windows (S3). Lui passer `chemin.string()`, qui est en page ANSI, casse les accents (déduction).
- Un **dossier** ou un flux non ouvert donne une **table vide sans erreur** en 3.4.0, une erreur en 3.5.1 (M5, S4).

**Forme sûre** : ouvrir avec le `std::filesystem::path`, en binaire ; vérifier ; lire tout ; `toml::parse(texte, nom)`, où `nom` est un `std::string_view` ou un `std::string` en UTF-8 (un littéral nu ne compile pas en 3.4.0, M1). Le nom ne sert qu'aux messages.
- **Vérifier `is_regular_file` d'abord.** Sous Linux, un dossier s'ouvre sans erreur ; lu par itérateurs de flux, il **lève une exception** même sans l'avoir demandé ; lu par `read`, il met `badbit` (M5).
- **BOM UTF-8** : ignoré, positions justes. **CRLF** : numéros de ligne justes ; dans une chaîne sur plusieurs lignes, CRLF devient LF. **CR seul** : refusé (M1, M5).
- **UTF-8 invalide, UTF-16** : refusés avec une ligne, y compris dans un commentaire (M1). Un fichier enregistré en ANSI avec un accent est donc refusé.
- **Clé accentuée sans guillemets** : refusée.

**Statut : vérifié** sous Linux ; **à vérifier** sous Windows.

## 8. Compilation et outils
- **Avertissements** : aucun avec les options du projet, même en incluant toml++ par `-I` ordinaire (M6). CMake l'inclut de toute façon par `-isystem` (M7) ; sous MSVC, `<…>` est externe par `/external:anglebrackets`.
- **MSVC** : `/external:W0` ne couvre pas certains avertissements du générateur de code, numérotés C47xx (S8). toml++ en a eu un, C4702, corrigé en 3.5.0 (S4). Il venait de l'analyseur, qui n'est pas compilé dans nos fichiers en mode bibliothèque : **ne pas forcer `TOML_HEADER_ONLY=1`**.
- **Temps par fichier** qui inclut `toml.hpp` (M6, processeur, secondes) :

| | Debug, 3.4.0 / 3.5.1 | `-O2 -g`, 3.4.0 / 3.5.1 |
|---|---|---|
| bibliothèque compilée | 0,6 / 1,2 | 0,7 / 1,1 |
| en-têtes seuls | 1,5 / 1,8 | 3,2 / 4,0 |

  Pour comparer : 0,3 s pour les en-têtes standard seuls.
- **ASan, UBSan, TSan** : aucun défaut avec 3.5.1. Avec 3.4.0, deux défauts signalés par UBSan : celui de la section 4, et un sur une clé accentuée, visible seulement en mode en-têtes (M8).
- **clang-tidy 18** avec le `.clang-tidy` du projet : rien à signaler, 6 à 7 s par fichier (M6).

**Statut : vérifié** sous Linux ; **à vérifier** : `/W4 /WX`.

## 9. Limites et robustesse

| Cas (M5) | 3.4.0 | 3.5.1 |
|---|---|---|
| tableaux `[ [ … ] ]` ou tables `{ … }` imbriqués | 256 niveaux au plus | 128 au plus |
| clé pointée `a.b.c…` | non borné ; **plantage** à 200 000 niveaux | 128 au plus |
| réel | 128 caractères au plus | idem |
| 100 000 clés (1,7 Mo) | 75 ms | 70 ms |
| 20 000 `[[criteres]]` | 27 ms | 15 ms |
| chaîne de 10 Mo | 176 ms | 13 ms |

- Entrées aléatoires pendant 80 s sous ASan et UBSan, 786 574 textes, 3.5.1 : aucun défaut (M8).
- **Aucune limite de taille** de fichier. Un scénario est écrit par l'utilisateur, pas reçu d'un inconnu : une borne simple (1 Mo, par exemple) suffit.

**Statut : vérifié** sous Linux.

## Points incertains et essais pour trancher
1. **Windows** : DLL trouvée par les tests, `/W4 /WX`, exceptions à travers la DLL. La première exécution de CI de la tranche le dira.
2. **Réels sous MSVC** : une table commune « texte → bits » dans les tests, la même sur les deux systèmes.
3. **3.5.1 dans le conteneur** : possible sans vcpkg (M7), voir ci-dessous.

## Essais
Dossier `/home/claude/essais-chercheur/`, hors du dépôt, non versionné ; `clang++-18 -std=c++20`.
- **M1** `toml/m1.cpp` : 48 textes, justes ou fautifs. **M2** `toml/m2.cpp`, `m2b.cpp` : 200 000 textes abîmés, lus par les deux versions.
- **M3** `toml/m3.cpp` : positions, types. **M4** `toml/m5.cpp` : 3,3 millions de réels, « locale » à virgule.
- **M5** `toml/m6.cpp`, `toml/prof.cpp`, `toml/fin.cpp`, `cli/lit.cpp` : tables implicites, fichiers, tailles, imbrication, tri par position.
- **M6** `toml/mini.cpp`, `noex.cpp`, `tidy.cpp` : avertissements, temps, exceptions, clang-tidy.
- **M7** `cmk/`, `b351/`, `inst351/` : `find_package` avec les options du projet ; 3.5.1 construite par CMake.
- **M8** M1, M3 et M5 sous sanitizers ; `toml/exact.cpp`, `toml/fuzz.cpp`.

## Conséquences pour T0.12
Sans modifier la fiche de tranche ; à reprendre par l'architecte.

**Lecture**
- Une fonction « texte et nom → scénario ou erreurs », sans fichier, que les tests appellent directement ; une petite fonction à part lit le fichier.
- `toml.hpp` inclus dans un ou deux `.cpp`, jamais dans un en-tête public : temps de compilation, et aucune dépendance imposée aux autres briques.
- Une erreur du projet a trois champs : fichier, ligne, message en français. Pour la syntaxe, le texte anglais de toml++ peut suivre, à titre de détail.
- Erreurs de contenu : **toutes**, triées par ligne. Erreur de syntaxe : une seule.

**Format**
- Décider si `valeur = 1` est admis là où un réel est attendu. Recommandé : oui, car `duree_jours = 120` et `taille_m = [30, 30]` sont naturels ; mais jamais `1.0` pour un entier, ni `true` pour un nombre.
- **Refuser `nan` et `inf`** partout où ils n'ont pas de sens : cela règle aussi le report R1 de T0.11.
- Graines : entiers de 0 à 2⁶³ − 1, ou texte. Hash : texte hexadécimal, ce que T0.13 prévoyait de vérifier.
- N'employer que TOML 1.0 dans `scenarios/` : `{ … }` sur une seule ligne, sans virgule finale.

**Tests**
- Vérifier la ligne et le message **du projet** ; de toml++, seulement la ligne. Éviter les trois cas de désaccord de la section 2.
- Cas utiles : clé en double, crochet oublié, `1,5`, CRLF, BOM, octet non UTF-8 au milieu d'une ligne, deux clés inconnues dans l'ordre inverse de l'alphabet.

**Outillage** (pour l'orchestrateur)
- Aligner le conteneur sur la CI : construire 3.5.1 par CMake avec `tomlplusplus_BUILD_LIB=ON` et l'installer dans `/home/claude/deps/install`, où est déjà RapidCheck. Essayé dans un dossier à part : le paquet Ubuntu est alors ignoré (M7).
