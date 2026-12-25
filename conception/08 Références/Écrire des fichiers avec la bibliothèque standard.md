---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-24
---
# Écrire des fichiers avec la bibliothèque standard (référence d'outil pour T0.10)

Fiche demandée pour [[T0.10 - Séries, événements, export]] (but : [[Palier 0 - Fondations#T0.10 metrics : séries, événements, export]] ; brique : [[metrics]]). Elle porte sur l'**écriture sur le disque** et, en bref, sur la mémoire d'une série. Le contenu des fichiers est traité dans [[CSV et nombres en texte]]. Sources consultées le **2026-12-24**.

**Versions.** Essais (F1 à F6, liste avant les conséquences) : Ubuntu 24.04, Clang 18.1.3, en-têtes libstdc++ 13.3.0, `libstdc++.so` 14.2.0. **Rien n'a été exécuté sous Windows.** Code de MSVC lu à l'étiquette `vs-2022-17.14`.

**Limite de lecture** : les pages web passent par un service qui les résume, parfois depuis une copie. « Déduction » et « de mémoire » signalent ce qu'aucune source lue n'énonce.

## L'essentiel
1. **Un disque plein passe inaperçu** si l'on se contente d'écrire et de laisser le destructeur fermer le fichier. Il faut appeler `close()`, puis tester l'état du flux.
2. **Toujours `std::ios::binary`.** Sinon Windows écrit CRLF à la place de LF, et les fichiers diffèrent d'un système à l'autre.
3. **Des noms de fichiers en ASCII minuscule** (`a` à `z`, chiffres, `_`, `-`) évitent tous les pièges de Windows à la fois : encodage, casse, caractères interdits. Restent les noms réservés, comme `con` ou `nul`, à refuser.
4. **Écrire dans un fichier temporaire du même dossier, fermer, contrôler, puis renommer** : aucun fichier à moitié écrit en 100 arrêts brutaux, contre 71 en écriture directe.
5. **Pour borner une série : fusionner les fenêtres deux à deux** quand le tampon est plein. Min, max et nombre restent exacts ; la somme en virgule flottante dépend de l'ordre des additions, mais reste reproductible.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | microsoft/STL, `vs-2022-17.14`, `stl/src/filesystem.cpp` | code source officiel | https://raw.githubusercontent.com/microsoft/STL/vs-2022-17.14/stl/src/filesystem.cpp |
| S2 | Microsoft Learn, « fopen, _wfopen » | documentation officielle | https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fopen-wfopen?view=msvc-170 |
| S3 | Microsoft Learn, « Text and binary mode file I/O » | documentation officielle | https://learn.microsoft.com/en-us/cpp/c-runtime-library/text-and-binary-mode-file-i-o?view=msvc-170 |
| S4 | Microsoft Learn, « Naming Files, Paths, and Namespaces » (2024-08-28) | documentation officielle | https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file |
| S5 | RRDtool, `rrdcreate` | documentation officielle | https://oss.oetiker.ch/rrdtool/doc/rrdcreate.en.html |
| S6 | En-têtes libstdc++ 13.3.0 installés : `fstream`, `bits/fs_path.h` | code source officiel | `/usr/include/c++/13/` |

**Non lus** : la norme C++ sur `basic_filebuf` et `rename` ; la page POSIX de `rename` ; la page de Microsoft sur `MoveFileExW` ; le code de `<fstream>` de MSVC ; toute source sur le verrouillage des fichiers par Excel.

## 1. `std::ofstream`
**Texte ou binaire.** En mode texte, la bibliothèque C de Windows écrit CRLF pour chaque LF, et fait l'inverse en lecture ; en mode binaire, rien n'est traduit (S2). Le mode texte est le réglage par défaut (S2, S3). `std::ofstream` sans `std::ios::binary` suit cette règle (de mémoire). Sous Linux, aucune différence.

**Erreur d'écriture** (F1, sur `/dev/full`, un disque toujours plein)

| Moment | État du flux |
|---|---|
| ouverture | bon |
| après `f << "petit"` | **bon** : le texte attend dans le tampon |
| après `f.flush()` | mauvais (`badbit`) |
| après `f.close()` | mauvais (`failbit`) |
| après l'écriture d'un gros bloc | mauvais tout de suite |
| destructeur seul | **rien, erreur perdue** |

- Le destructeur ferme le fichier et avale toute exception (S6). Même avec `exceptions()`, il ne signale rien (F1).
- `exceptions(failbit | badbit)` : `open` et `close` lèvent alors `std::ios_base::failure`, mais le message ne donne **pas la cause** (« iostream error », F1). Pour un message utile, tester l'état et lever sa propre exception avec le **chemin** du fichier.
- Dossier absent : le flux reste fermé, sans exception (F1). `ofstream` ne crée pas de dossier.
- `close()` rend les données au système, pas forcément au disque : la bibliothèque standard n'a pas d'équivalent de `fsync` (de mémoire).

**Coût** par ligne « entier, `double` » (F2, 5 millions de lignes) : **420 ns** avec `<<` et 17 chiffres ; 70 à 90 ns avec `to_chars` et un `f.write` par ligne ; **56 à 72 ns** avec `to_chars` dans une chaîne écrite tous les 60 Ko. Le tampon maison gagne peu : c'est la **mise en forme** par `<<` qui coûte. `std::endl` vide le tampon à chaque ligne et multiplie le coût par cinq : écrire `'\n'`.

**Statut : vérifié** sous Linux ; **partiellement vérifié** sous Windows (documentation du mode texte).

## 2. Chemins et dossiers
**Encodage sous Windows.** Un chemin construit depuis un `std::string` est converti depuis la page de codes ANSI, sauf si la « locale » C est en UTF-8 (S1) ; `fopen` part lui aussi de la page ANSI (S2).
- `/utf-8`, option du projet, ne règle que l'encodage du code source et des littéraux (de mémoire). Un « é » en UTF-8 y vaut deux octets, que Windows relit comme deux caractères : `forêt` deviendrait `forÃªt` (déduction). Un nom lu dans un TOML est aussi en UTF-8.
- Un texte invalide dans la page de codes fait échouer la conversion (S1).
- Forme correcte pour un nom accentué : construire le chemin depuis un `std::u8string`. `u8path` est **dépréciée en C++20** : avertissement avec Clang 18 (F3), donc erreur avec nos options.
- Avec des noms en ASCII, la question disparaît. Le dossier de base donné par l'utilisateur (`C:\Users\…`) doit rester un `path`, jamais repasser par un `std::string`.

**`create_directories(p, ec)`** (F3) rend vrai si un dossier a été créé, et **faux sans erreur s'il existait déjà**. Un fichier qui porte ce nom donne une erreur dans `ec`. Le contrôle porte donc sur `ec`, jamais sur la valeur rendue. 200 processus créant en même temps la même arborescence : aucune erreur (F4).

**Règles de Windows** (S4)
- **Longueur** : 260 caractères, sauf réglage du système à changer (Windows 10 version 1607 et suivantes).
- **Interdits** : `< > : " / \ | ? *` et les caractères de code 0 à 31.
- **Réservés** : `CON`, `PRN`, `AUX`, `NUL`, `COM1` à `COM9`, `LPT1` à `LPT9`, et leurs variantes en exposant (`COM¹`…). Une extension n'y change rien : `nul.csv` désigne toujours `NUL`.
- **Fin de nom** : ni point, ni espace.
- **Casse** : `Energie.csv` et `energie.csv` sont à considérer comme un seul fichier, alors que Linux en crée deux.

**Fichier ouvert dans Excel.** Excel garde en général un verrou sur le fichier ouvert (de mémoire, **à vérifier**). L'ouverture en écriture échouerait alors (flux fermé), et le renommage aussi (`error_code` non nul). Le programme doit dire quel fichier est bloqué et suggérer de le fermer. Sous Linux, rien n'est bloqué.

**Statut : vérifié** pour Linux et pour les règles de nommage ; **à vérifier** pour Excel.

## 3. Écriture atomique
**Principe** : écrire `x.csv.tmp` dans le même dossier, fermer, contrôler l'état, puis `std::filesystem::rename` vers `x.csv`.

| | Linux (F5) | Windows (S1) |
|---|---|---|
| Fichier cible existant | remplacé sans erreur | remplacé (`MOVEFILE_REPLACE_EXISTING`) |
| Autre volume | **erreur** (*Invalid cross-device link*) | copie puis suppression (`MOVEFILE_COPY_ALLOWED`)  : ce n'est alors pas atomique (déduction) |
| Cible ouverte par un autre programme | remplacée ; l'autre garde l'ancienne version | erreur probable (déduction) |
| Dossier sur un dossier non vide | erreur | non lu |

**Mesure** (F5, fichier de 3 Mo réécrit en boucle)

| Méthode | Lectures concurrentes incomplètes | Fichier incomplet après un arrêt brutal (`SIGKILL`) |
|---|---|---|
| Écriture directe | 265 603 sur 265 694 | **71 sur 100** |
| Temporaire puis `rename` | 0 sur 148 | **0 sur 100** |

- Après un arrêt, il peut rester un `.tmp` (20 fois sur 100). Un nom de temporaire **fixe** est écrasé au passage suivant : rien ne s'accumule.
- Limites : un arrêt du **programme** n'est pas une **coupure de courant**, non couverte sans `fsync`. Aucune source lue ne garantit l'atomicité sous Windows.
- Le renommage protège **chaque fichier**, pas l'**ensemble** du dossier. Pour cela : écrire en dernier un fichier témoin (le schéma ou le verdict), dont la présence signifie « exécution complète ».

**Statut : vérifié** sous Linux ; **partiellement vérifié** sous Windows (code lu).

## 4. Tests qui écrivent des fichiers
- **Pourquoi un dossier unique** : chaque cas Catch2 est un processus, et le preset en lance quatre à la fois ([[CTest - parallélisme, délais et filtres]]). Deux arbres de construction (`debug`, `asan`) peuvent aussi tourner ensemble.
- **Façon portable, sans numéro de processus ni `<random>`** : essayer `create_directory` sur `…/biome-metrics-0`, puis `-1`, `-2`, jusqu'à ce qu'elle rende vrai. Un seul processus obtient « vrai » pour un nom donné : 5 fois 200 processus simultanés, 1 000 dossiers distincts, aucun doublon (F4).
- **Une erreur de création se traite comme un nom pris** (précision du 2026-12-25) : employer la forme à `error_code`, passer au numéro suivant, avec une borne et un message clair. L'essai F4 n'effaçait aucun dossier. Quand un test efface le sien à l'instant où un autre essaie le même nom, `create_directory` peut **lever** une erreur (`cannot create directory: File exists`) au lieu de rendre faux. Constaté en T0.10 (R1, avec `ctest -j4` en `release`) : 16 échecs sur 1 678 par le relecteur, 3 sur 400 par l'orchestrateur ; aucun échec sur 4 900 suites après correction.
- **Où** : `std::filesystem::temp_directory_path()`. Sous Linux, `TMPDIR` ou `/tmp` (F3) ; sous Windows, `GetTempPath2W`, ou `GetTempPathW` sur les versions anciennes (S1).
- **Nettoyage** : objet dont le destructeur appelle `remove_all` avec un `error_code`, pour ne jamais lever pendant un échec de test.
- **Windows** : **fermer tous les flux avant** de supprimer ou de renommer. La STL demande une suppression immédiate du nom (S1), mais un fichier encore ouvert sans partage la bloquerait (déduction). Un antivirus peut aussi tenir un fichier un instant (de mémoire).
- **Provoquer une erreur** : `/dev/full` n'existe que sous Linux. Cas portables : un fichier là où un dossier est attendu, ou un dossier portant le nom du fichier à écrire (`is_open()` faux, F3).

**Statut : vérifié** sous Linux ; **à vérifier** sous Windows (la CI le dira).

## 5. Borner la mémoire d'une série
**RRDtool** (S5) : des archives de taille fixe, réservées dès la création. Chacune garde `rows` valeurs, chacune résumant `steps` mesures par une fonction : `AVERAGE`, `MIN`, `MAX` ou `LAST`. L'archive tourne : les plus anciennes valeurs sont remplacées (déduction de S5). Le passé lointain ne survit que dans les archives à gros pas.

**Fusion deux à deux** (raisonnement et essai, pas une source) : un tampon de C fenêtres (C pair), chacune couvrant w mesures. Quand il est plein, on fusionne les voisines : il reste C/2 fenêtres de 2w mesures, et l'on continue avec cette largeur.
- Mémoire : jamais plus de C fenêtres. Toute la durée reste couverte ; après la première fusion, il y a toujours plus de C/2 fenêtres (contrôlé pour C = 2, 8 et 64 sur 100 000 mesures, F6).
- Le découpage ne dépend que du **nombre** de mesures : même résultat à chaque exécution.
- Seule la dernière fenêtre peut être incomplète.
- Par rapport à RRDtool : le début de l'exécution garde la même finesse que la fin, et il n'y a qu'un réglage, C ; en revanche la finesse finale dépend de la durée.

**Exact ou non après fusion**

| Grandeur | Exacte ? |
|---|---|
| nombre, min, max | **oui** (sans NaN) |
| somme d'entiers | oui, sans débordement |
| somme de `double` | **non** : autre ordre d'addition. 713 cas sur 1 000 diffèrent en regroupant 64 valeurs par 8 ; écart relatif de 9 × 10⁻¹⁵ sur 65 536 valeurs (F6) |
| moyenne = somme / nombre | aussi bonne que la somme |
| moyenne de moyennes | **fausse** si les fenêtres n'ont pas le même nombre : {0, 0, 0} et {3} donnent 1,5 au lieu de 0,75 |

- **Garder la somme et le nombre**, et ne diviser qu'à l'export : la fusion est une simple addition, et la fenêtre incomplète n'est pas un cas à part.
- **NaN** : `std::min(1, NaN)` rend 1, `std::min(NaN, 1)` rend NaN (F6). Le résultat dépend de l'ordre : règle explicite à écrire.

**Statut : vérifié** pour RRDtool et les essais ; le reste est démontré ici.

## Points incertains et essais pour trancher
1. **Fichier ouvert dans Excel** : ouvrir un CSV, puis relancer l'export ; noter l'erreur à l'ouverture et au renommage. À faire avec l'essai Excel de l'autre fiche.
2. **Renommage, nettoyage, noms sous Windows** : les tests de la tranche, dans la CI Windows. *Au 2026-12-25, les tests de `metrics` y passent (CI à `11197c2`).*
3. **Chemin de base accentué ou long** sous Windows : un essai sur le PC d'Alexandre suffit.

## Essais
Dossier `/home/claude/essais-chercheur/`, hors du dépôt, non versionné ; `clang++-18 -std=c++20 -O2`.
- **F1, F2** `f1.cpp` : erreurs d'écriture sur `/dev/full`, coût des façons d'écrire.
- **F3** `f1.cpp`, `dep.cpp`, `dr.cpp` : `create_directories`, dossier temporaire, `u8path`, ouverture d'un dossier.
- **F4** `td.cpp` : 5 séries de 200 processus simultanés.
- **F5** `at.cpp`, `at.py`, `f1.cpp`, `dr.cpp`, `w.cpp` : lectures pendant l'écriture, 100 arrêts brutaux par méthode, renommages.
- **F6** `g.cpp`, `h.cpp`, `w.cpp` : sommes regroupées, `min` avec NaN, fusion deux à deux.

## Conséquences pour T0.10
Sans modifier la fiche de tranche ; à reprendre par l'architecte.

**Écriture**
- Une seule fonction écrit un fichier : ouverture en `binary`, `write` par blocs, `close()`, contrôle, `rename`. En cas d'échec, une exception qui cite le chemin. Le destructeur n'est jamais le chemin normal.
- L'export se fait à la demande, hors de la boucle de simulation : une erreur de disque ne doit pas changer l'état simulé.
- **Exécution déjà présente dans `runs/<scénario>/<graine>/`** : à décider. Remplacer les fichiers laisse ceux d'une ancienne série disparue. Le plus sûr est de refuser un dossier non vide, sauf demande explicite ; T0.12 prévoit déjà une option `--sortie`.

**Noms**
- Règle unique pour scénario, série et type d'événement : `[a-z][a-z0-9_]*` (le tiret peut s'ajouter pour les scénarios), longueur bornée (64 par exemple), liste des noms réservés refusée. Vérifiée **à la déclaration**, sur les deux systèmes, pour qu'un nom accepté sous Linux le soit aussi sous Windows. Le nom de scénario arrive en T0.12 : prévoir une fonction réutilisable.
- Graine en décimal comme nom de dossier : 20 chiffres au plus, sans danger.

**Mémoire**
- Une fenêtre garde : début, nombre, somme, min, max. La moyenne se calcule à l'export.
- Fixer la règle pour NaN et −0 (`min` de 0 et −0 dépend aussi de l'ordre), et dire que la somme suit l'ordre des mesures.
- Choix à présenter à Alexandre : fusion deux à deux (toute la durée, finesse variable) ou fenêtre fixe choisie au départ (finesse connue, mémoire qui croît avec la durée). La première est recommandée.

**Tests**
- « Séries exactes » : prendre des mesures entières, ou des multiples de puissances de 2, pour que les sommes soient exactes quel que soit le regroupement ; sinon comparer avec une tolérance.
- Mesures en nombre C − 1, C, C + 1, 2C, et nombre impair ; fenêtre finale incomplète ; fusion comparée à un calcul direct sur toutes les mesures.
- Deux exports identiques octet pour octet ; absence de `\r` dans les fichiers, y compris sous Windows ; aucun `.tmp` restant.
- Erreurs portables : fichier à la place du dossier, dossier à la place du fichier.
