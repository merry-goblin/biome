---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-24
---
# CSV et nombres en texte (référence d'outil pour T0.10)

Fiche demandée pour [[T0.10 - Séries, événements, export]] (but : [[Palier 0 - Fondations#T0.10 metrics : séries, événements, export]] ; brique : [[metrics]]). Elle porte sur le **contenu** des fichiers. Leur écriture sur le disque est traitée dans [[Écrire des fichiers avec la bibliothèque standard]]. Sources consultées le **2026-12-24**.

**Versions.** Essais (C1 à C6, liste avant les conséquences) : Clang 18.1.3, en-têtes libstdc++ 13.3.0, `libstdc++.so` 14.2.0, pandas 3.0.5, Python 3.13, LibreOffice 24.2.7 en ligne de commande. **Rien n'a été essayé avec MSVC ni avec Excel.** Code de MSVC lu à l'étiquette `vs-2022-17.14`.

**Limite de lecture** : les pages web passent par un service qui les résume, parfois depuis une copie. « Déduction » et « de mémoire » signalent ce qu'aucune source lue n'énonce.

## L'essentiel
1. **Un seul CSV ne peut pas convenir à la fois aux outils d'analyse et au double-clic dans un Excel français.** Virgules et points décimaux suivent la RFC 4180 et se lisent partout, sauf par double-clic. Excel sait les importer par son menu *Données*.
2. **`std::to_chars` est le bon outil** : texte le plus court qui se relit au bit près, sans « locale ». Aucun écart sur 50 millions de `double`.
3. **Ne pas employer la forme sans format, `to_chars(d, f, x)`** : la norme vient de changer son résultat (100000 s'écrit `1e+05` aujourd'hui, `100000` demain). Même changement pour `std::format("{}", x)`. Donner un format explicite, `std::chars_format::general`.
4. **NaN n'a pas le même texte partout** : `nan` ou `-nan` avec libstdc++, `nan`, `nan(ind)` ou `nan(snan)` avec MSVC. `nan(ind)` fait basculer toute une colonne de pandas en texte. Le projet doit écrire lui-même ce cas.
5. **Des lignes `#` en tête du fichier gênent tous les lecteurs par défaut.** Un fichier de schéma posé à côté ne gêne personne.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | RFC 4180, « Common Format and MIME Type for CSV Files », Y. Shafranovich, octobre 2005, sections 2 et 3 (statut *Informational*) | document de l'IETF | https://www.rfc-editor.org/rfc/rfc4180.txt |
| S2 | Support Microsoft, « Importer ou exporter des fichiers texte (.txt ou .csv) » | documentation officielle | https://support.microsoft.com/fr-fr/Excel/get-started/import-or-export-text-txt-or-csv-files |
| S3 | Support Microsoft, « Excel specifications and limits » | documentation officielle | https://support.microsoft.com/en-us/office/excel-specifications-and-limits-1672b34d-7043-467e-8e27-269d656771c3 |
| S4 | Support Microsoft, « Opening CSV UTF-8 files correctly in Excel » | documentation officielle | https://support.microsoft.com/en-us/excel/opening-csv-utf-8-files-correctly-in-excel |
| S5 | Support Microsoft, « Définir des paramètres régionaux ou une région pour les données (Power Query) » | documentation officielle | https://support.microsoft.com/fr-fr/Excel/set-a-locale-or-region-for-data-power-query |
| S6 | Table Schema, version 2 (Frictionless, Data Package) | spécification officielle du projet | https://datapackage.org/standard/table-schema/ |
| S7 | W3C, « CSV on the Web: A Primer », 25 février 2016, sections 5 et 6 (note non normative) | document du W3C | https://www.w3.org/TR/tabular-data-primer/ |
| S8 | Norme C++, brouillon courant, [charconv.to.chars], paragraphes 2, 3, 7, 10 | brouillon (pas le texte de C++20) | https://eel.is/c++draft/charconv.to.chars |
| S9 | cppreference, `std::to_chars` | documentation de référence, non normative | https://en.cppreference.com/w/cpp/utility/to_chars |
| S10 | P3505R4, « Fix the default floating-point representation in `std::format` », V. Zverovich, 2026 | proposition au comité C++ | https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p3505r4 |
| S11 | cppreference, prise en charge de C++17 | documentation de référence | https://en.cppreference.com/w/cpp/compiler_support/17 |
| S12 | microsoft/STL, `vs-2022-17.14`, `charconv` (fin du fichier lue, pas `xcharconv_ryu.h`) | code source officiel | https://raw.githubusercontent.com/microsoft/STL/vs-2022-17.14/stl/inc/charconv |
| S13 | pandas 3.0.5, aide intégrée de `read_csv` | documentation officielle | `python -c "help(pandas.read_csv)"` |

**Non lus** : la page de R sur `read.table`, une source sur la ligne `sep=`, IEEE 754, le texte publié de C++20.

## 1. RFC 4180
- **Lignes** terminées par CRLF, sauf éventuellement la dernière. **En-tête** : une ligne facultative, de même forme ; rien dans le fichier ne dit si elle est présente.
- **Champs** séparés par des virgules, en même nombre partout ; les espaces comptent. **Champ vide** permis par la grammaire, sans signification donnée.
- **Guillemets** nécessaires si le champ contient une virgule, un guillemet ou une fin de ligne ; un guillemet intérieur se double.
- **Muette sur** les commentaires, les types, les unités, les valeurs manquantes et la marque d'ordre des octets (BOM). L'encodage n'est qu'un paramètre MIME, extérieur au fichier.

**LF seul ?** C'est un écart à la lettre de la RFC, qui reconnaît que d'autres fins de ligne existent. pandas et LibreOffice le lisent sans réglage (C3, C5). Avantage pour le projet : le dépôt impose déjà LF (`.gitattributes`), donc un fichier de référence se compare octet pour octet sur les deux systèmes. Excel : à confirmer (point 1).

**Lignes `#`**
- **pandas 3.0.5** (C3) : la première ligne `#` devient l'en-tête et toute la table est fausse, sauf avec `comment="#"`.
- **LibreOffice** (C5) : lignes de texte en plus dans la feuille. **Excel** : sans doute de même (déduction).
- **R** : `read.csv` ne les ignore pas sans `comment.char` (de mémoire, à vérifier).
- **CSV on the Web** (S7) : `commentPrefix` et `skipRows`, à déclarer dans la description.

Piège : avec `comment="#"`, pandas coupe aussi **au milieu d'une ligne** tout champ sans guillemets qui contient `#` (C3).

**Statut : vérifié** (RFC, pandas, LibreOffice) ; **à vérifier** pour R et Excel.

## 2. Excel en français
- **Séparateur** : c'est le « séparateur de liste » des paramètres régionaux de Windows, réglage commun à toutes les applications (S2). En français, c'est le point-virgule (de mémoire).
- **Double-clic sur un CSV à virgules et points décimaux** : S2 dit seulement qu'Excel applique ses réglages par défaut. Déduction, appuyée par LibreOffice réglé en français (C5) : avec le séparateur `;`, **toute la ligne reste dans la colonne A**. Même bien séparé, `1.5` reste du **texte** alors que `1e+05` devient un nombre, et `1.5.2026` devient une date.
- **Importer proprement** (S2, S5) :
  1. *Données* > *À partir d'un fichier texte/CSV*, choisir le fichier, délimiteur « Virgule » ;
  2. ouvrir l'éditeur Power Query ; à droite, *Étapes appliquées*, roue dentée de l'étape *Source* ;
  3. choisir des paramètres régionaux à point décimal, par exemple « Anglais (États-Unis) », puis *OK* et charger.

  Sans l'étape 3, Power Query prend les réglages de Windows (S5).
- **Ligne `sep=,`** : les deux pages de Microsoft sur les CSV (S2, S4) n'en parlent pas. pandas la prend pour l'en-tête et casse la table (C3) ; LibreOffice, appelé avec un séparateur explicite, l'affiche comme une donnée (C5). Elle ne règle rien pour les points décimaux. **À écarter.**
- **BOM UTF-8** : avec lui, Excel ouvre correctement les accents ; sans lui, il faut passer par l'importation (S4). pandas l'accepte (C3). Le module `csv` de Python, ouvert en `utf-8`, le colle au nom de la première colonne (C3). **Un fichier en ASCII pur n'en a pas besoin.**
- **Précision : 15 chiffres** (S3). Sans perte : un instant en µs jusqu'à 10¹⁵ (173 000 années simulées), un identifiant d'entité sous la borne 2⁴⁰ du générateur aléatoire (`Aleatoire::entite_max`, 13 chiffres). **Faux** : une graine ou un hash de 64 bits (jusqu'à 20 chiffres) ; 9007199254740993 devient 9,00719925474099 × 10¹⁵ (C5, LibreOffice). Un `double` à 16 ou 17 chiffres est arrondi.
- **Taille** : 1 048 576 lignes et 16 384 colonnes au plus (S3). Un journal d'événements peut dépasser.
- **Le même piège existe dans pandas** : une colonne d'entiers avec un seul champ vide passe en `double`, et 9007199254740993 devient …992 (C3).

**Statut : partiellement vérifié** : documentation lue, comportement d'Excel déduit.

## 3. Décrire un schéma

| | Table Schema (S6) | CSV on the Web (S7) |
|---|---|---|
| Où il vit | dans un `datapackage.json`, une entrée par fichier CSV | `<fichier>.csv-metadata.json`, ou `csv-metadata.json` dans le dossier |
| Colonne | `name` (seul obligatoire), `type`, `title`, `description`, `constraints` | `titles`, `datatype` |
| Unité | **aucun champ prévu** ; champs supplémentaires autorisés | **aucun champ prévu** ; description libre ou vocabulaire externe |
| Valeur manquante | `missingValues`, par défaut le champ vide | `null` |
| Nombres | point décimal par défaut ; `NaN`, `INF`, `-INF`, casse indifférente | `number` et variantes |

**Dans le fichier, ou à côté ?**
- *Lignes `#` en tête* : un seul fichier, qui ne se perd pas ; mais un réglage à donner à chaque lecteur, et des lignes parasites dans un tableur.
- *Fichier à côté* : le CSV reste ordinaire, un seul schéma pour tout le dossier ; mais il se perd si on déplace un CSV seul.
- *Unité dans le nom de colonne* (`energie_J`) : visible partout ; mais ni type, ni description.

**Le plus simple sans dépendance** : écrire le schéma lui-même **en CSV**, une ligne par colonne décrite. Le même lecteur sert alors au schéma et aux données ; relire du JSON en C++ demanderait une bibliothèque. Exemple, avec les noms de Table Schema :
```
fichier,name,type,unite,description
energie.csv,t_us,integer,us,debut de la fenetre
energie.csv,moyenne,number,J,moyenne sur la fenetre
```
Un `datapackage.json` pourra en être tiré plus tard, sans changer les données.

**Statut : vérifié** pour les deux formats ; l'exemple en CSV est une proposition, pas un standard.

## 4. `std::to_chars` et `std::from_chars`
**Garantie** (S8, paragraphe 2). Sans précision demandée, le texte a le moins de caractères possible, avec au moins un chiffre avant le point, et `from_chars` y retrouve exactement la valeur. À longueur égale, le texte le plus proche de la valeur est choisi. La garantie de relecture n'est donnée que si les deux fonctions viennent de la **même implémentation**.
- **Contrôle** (C2) : 50 millions de `double` tirés sur tous les motifs de bits, 0 écart avec `from_chars` ; 5 millions relus par `strtod`, 0 écart.
- **Relecture dans pandas** : par défaut, 30 % des valeurs **ne se relisent pas exactement** (1 million de valeurs) ; 0 avec `float_precision="round_trip"` (C3, S13).

**Versions.** Entiers et flottants sont présents dans nos deux compilateurs : essai pour libstdc++ 13, code lu pour MSVC 17.14 (S12). D'après S11 : libstdc++ 8 puis 11, MSVC 19.14 puis 19.24, libc++ 7, 14 puis 20 (premier numéro partiel ; détail des notes non lu). `to_chars` ignore la « locale » (S8, S9 ; C4).

**Formes** (C1, C6)

| Valeur | sans format | `general` | `fixed` |
|---|---|---|---|
| 0,0001 | `1e-04` | `0.0001` | `0.0001` |
| 100000 | `1e+05` | `100000` | `100000` |
| 1234567 | `1234567` | `1.234567e+06` | `1234567` |
| 240000000 | `2.4e+08` | `2.4e+08` | `240000000` |
| 10²³ | `1e+23` | `1e+23` | `99999999999999991611392` |
| −0 | `-0` | `-0` | `-0` |

- **Sans format** : la plus courte des deux écritures, fixe en cas d'égalité. **Cette règle change.** P3505R4 la remplace par une règle de plage : fixe de 10⁻⁴ à 10¹⁶ exclu. S8 et S9 (« C++29 ») l'ont déjà reprise. S10 recommande de l'appliquer aussi, à titre de correction, de C++17 à C++26 ; le vote n'est pas connu. **Une mise à jour de compilateur peut donc changer les octets produits.**
- **`general`** : la modification ne porte que sur la forme sans format (S10). Écriture fixe de 10⁻⁴ à 10⁶ exclu avec libstdc++ (C6).
- **Longueur maximale** : 24 caractères pour un `double`, 15 pour un `float` (sans format), 20 pour un entier de 64 bits (C2, C6). En `fixed` : 327 mesurés, donc à éviter.
- **Tampon trop court** : `value_too_large`, contenu du tampon indéterminé (S9). **`float`** : appeler la version `float` ; converti d'abord en `double`, 0,1f s'écrit `0.10000000149011612` (C1).

**NaN et infinis**
- **Infinis** : `inf` et `-inf` des deux côtés.
- **NaN, libstdc++** (C1, C6) : `nan` ou `-nan`. 0/0 calculé à l'exécution sur x86 donne `-nan`.
- **NaN, MSVC** (S12) : `nan`, `nan(snan)`, ou `nan(ind)` précédé du signe, sans doute pour ce même 0/0 (déduit du code).

Le signe d'un NaN peut aussi changer entre Debug et Release ([[SplitMix64 et hacheur 64 bits#5. Bits des flottants]]). pandas lit `nan`, `-nan`, `inf`, `INF` ; `nan(ind)` fait de la colonne une colonne de texte (C3).

**Même texte avec libstdc++ et MSVC ?** Pour une valeur finie, la règle « plus court, puis plus proche » ne laisse qu'une suite de chiffres (déduction). Le choix entre fixe et scientifique en `general` suit la même règle C, mais il n'a pas été lu dans le code de MSVC : un test commun aux deux CI le confirmera (point 2). NaN diffère à coup sûr.

**`from_chars`** (C1) : refuse `+1`, une espace en tête et `1e400` ; lit `1,5` comme 1 **sans erreur**, en s'arrêtant à la virgule. Il faut donc vérifier que tout le champ a été lu. À l'inverse, `flux >> x` échoue sur `nan` (C6).

**Les autres voies** (C4), avec une « locale » globale à virgule :

| Moyen | 1234567,5 devient | Risque |
|---|---|---|
| `flux << x` | `1,23457e+06` | 6 chiffres par défaut, et une virgule décimale |
| `flux << entier` | `1 234 567` | séparateur de milliers dans un entier |
| `std::format("{}", x)` | `1234567.5` | pas de « locale » sans `L`, relecture exacte ; mais règle modifiée par P3505 |
| `std::to_string(x)` | `1234567.500000` | 6 décimales : 10⁻⁷ devient 0 |

Rien dans le dépôt ne change la « locale » aujourd'hui ; une bibliothèque d'interface pourrait le faire.

**Statut : vérifié** pour libstdc++ 13.3 ; **partiellement vérifié** pour MSVC.

## Points incertains et essais pour trancher
1. **Excel français** : créer `essai.csv` (LF, virgules, points décimaux), double-cliquer, puis l'importer par *Données*. Regarder les colonnes, `1.5` et un entier de 19 chiffres. Deux minutes sur le PC d'Alexandre.
2. **Texte de MSVC** : test avec une table de valeurs et leurs textes attendus, le même sous Linux et sous Windows. *Levé le 2026-12-25 pour les valeurs de la table N de [[T0.10 - Séries, événements, export]] : le test C7 passe sous Windows (CI à `11197c2`).*
3. **P3505 appliqué rétroactivement**, et **ligne `sep=`** : sans objet si le format est explicite et si `sep=` est écarté. **R** : lire l'aide de `read.table` si quelqu'un s'en sert.

## Essais
Dossier `/home/claude/essais-chercheur/`, hors du dépôt, non versionné ; `clang++-18 -std=c++20 -O2`.
- **C1** `c1.cpp` : textes produits par `to_chars`, chaînes lues par `from_chars`. **C2** `c2.cpp` : 50 millions d'allers-retours, longueurs maximales.
- **C3** `p.py`, `p2.py` : pandas et module `csv` (`#`, BOM, `sep=`, grands entiers, NaN, précision sur 1 million de valeurs).
- **C4** `f1.cpp`, `v.cpp` : `<<`, `format`, `to_string`, `to_chars` sous une « locale » à virgule.
- **C5** `lo/*.csv` : LibreOffice 24.2.7, options d'import en anglais (1033) et en français (1036).
- **C6** `g.cpp`, `h.cpp` : forme `general`, 0/0, entiers extrêmes, `>> nan`.

## Conséquences pour T0.10
Sans modifier la fiche de tranche ; à reprendre par l'architecte.

**Format** (recommandation)
- Virgule, point décimal, LF, dernière ligne terminée, ASCII pur, sans BOM ni `sep=`. Première ligne : les noms de colonnes, rien avant.
- Noms de séries, de types d'événements et de champs limités à un petit alphabet (`a` à `z`, chiffres, `_`) : ni guillemets, ni accents, ni `#`. Un nom contraire est refusé à la déclaration. Un champ de texte libre exigerait les guillemets de la RFC.
- **Question à poser à Alexandre** : le palier demande « un en-tête décrivant le schéma ». Soit des lignes `#` dans chaque CSV, soit une ligne de noms et un fichier `schema.csv` dans le dossier. La seconde forme est recommandée.
- **Seconde question** : garder le format des outils d'analyse, avec importation dans Excel par le menu, ou écrire `;` et virgule décimale pour le double-clic (pandas demande alors `sep=";", decimal=","`). La première est recommandée.

**Nombres**
- Une seule fonction du projet écrit un nombre : `to_chars` avec `chars_format::general` pour les flottants, `to_chars` pour les entiers. Interdire `<<`, `to_string` et `format` pour les nombres.
- NaN et infinis : textes fixés par le projet, `nan` sans signe, `inf`, `-inf`, ou refus à l'enregistrement. Champ vide réservé à « pas de valeur ».
- Graine et hash : texte hexadécimal avec préfixe `0x`, pour qu'aucun tableur n'arrondisse.
- Temps : entier en microsecondes (`t_us`), sans perte dans Excel.

**Tests**
- Table commune « valeur → texte » sous Linux et Windows : 0, −0, 0,1, 0,0001, 100000, 10⁶, 10²³, plus grand `double`, plus petit sous-normal, NaN des deux signes.
- Relecture : `from_chars` sur **tout** le champ, puis comparaison des bits ; nombre de champs égal à celui de l'en-tête.
- Écrire dans le `README.md` de la brique la ligne pandas exacte : `pd.read_csv(f, float_precision="round_trip")`.
