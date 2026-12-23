---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-23
---
# Cachegrind : compter les instructions en CI (référence d'outil pour T0.8)

Fiche demandée pour [[T0.8 - Index spatial et topologie]] (but : [[Palier 0 - Fondations#T0.8 spatial : index horizontal et topologie]]). Elle porte sur des outils. Pages consultées le **2026-12-23** ; le service de lecture en a servi plusieurs depuis des copies de septembre à décembre 2026.

Déjà établi ailleurs, non repris ici : [[CTest - parallélisme, délais et filtres]] (machines de la CI : 4 processeurs, 16 Go).

**Versions et machine des essais.** Valgrind 3.22.0 (paquet `1:3.22.0-0ubuntu3`), Clang 18.1.3, en-têtes libstdc++ de GCC 13.3.0, glibc 2.39, Catch2 3.4.0, Ubuntu 24.04.5, Intel Xeon à 2,1 GHz (AVX-512), 2 processeurs. **Aucun essai sur une machine de GitHub, ni sur un processeur AMD.** Les essais sont notés A1 à A9. Programme d'essai : 50 000 points sur 250 × 250 m, cellules de 5 m, requête disque de 5 m avec tri (62,5 résultats en moyenne). C'est un brouillon : ses chiffres ne sont pas des budgets.

## L'essentiel
1. **Compter seulement la zone mesurée** (demandes client de Cachegrind, existantes depuis la 3.22, celle d'Ubuntu 24.04) donne un compte **identique à l'unité près** d'un passage à l'autre, quels que soient l'environnement, l'ASLR et le dossier.
2. **D'un processeur à l'autre, le compte peut changer**, et GitHub ne garantit pas le modèle : jusqu'à **7,4 %** en essai sur `normale`, à cause des variantes de la bibliothèque mathématique. C'est du même ordre que le seuil de 10 %.
3. **La macro `BENCHMARK` de Catch2 ne convient pas** : elle règle ses itérations sur l'horloge. Un `TEST_CASE` à nombre fixe d'itérations convient.
4. **Le commit de la porte ne peut pas servir de base pour `spatial`** : à la porte, le code n'existe pas encore. `main` non plus, tant que T0.8 n'est pas fusionnée.
5. **Un job sauté par `if:` compte comme réussi** pour un contrôle obligatoire.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | Manuel de Valgrind, chapitre *Cachegrind* (page en ligne : 3.28.1), complété par `valgrind --tool=cachegrind --help` 3.22.0 | documentation officielle | https://valgrind.org/docs/manual/cg-manual.html |
| S2 | Valgrind, *Release notes* (3.21.0 du 2023-04-28, 3.22.0 du 2023-10-31) | journal officiel des versions | https://valgrind.org/docs/manual/dist.news.html |
| S3 | `/usr/include/valgrind/cachegrind.h`, `callgrind.h` et `valgrind --tool=callgrind --help`, paquet 3.22.0 | code source officiel | fichiers installés |
| S4 | Archive d'Ubuntu, `noble/main`, lue par `apt-cache policy valgrind` | archive officielle | http://archive.ubuntu.com/ubuntu |
| S5 | `actions/runner-images`, Ubuntu 24.04, image 20261129.29.1 ; branche `main`, non figée | documentation officielle | https://raw.githubusercontent.com/actions/runner-images/main/images/ubuntu/Ubuntu2404-Readme.md |
| S6 | GitHub Docs, *Troubleshooting required status checks* | documentation officielle | https://docs.github.com/en/pull-requests/collaborating-with-pull-requests/collaborating-on-repositories-with-code-quality-features/troubleshooting-required-status-checks |
| S7 | SQLite, *Measuring and Reducing CPU Usage in SQLite* | documentation du projet | https://sqlite.org/cpu.html |
| S8 | `rust-lang/rustc-perf`, `docs/comparison-analysis.md`, et *rustc-dev-guide*, page *Performance testing* | documentation du projet | https://raw.githubusercontent.com/rust-lang/rustc-perf/master/docs/comparison-analysis.md ; https://rust.googlesource.com/rust-lang/rustc-dev-guide/+/refs/heads/gh-pages/tests/perf.html |
| S9 | Gungraun (même documentation qu'iai-callgrind), *Performance Regressions* | documentation du projet | https://gungraun.github.io/gungraun/latest/html/regressions.html |
| S10 | CodSpeed, article sur une régression sans rapport avec le code | **non officiel** (article d'éditeur) | https://codspeed.io/blog/unrelated-benchmark-regression |
| S11 | `actions/runner-images`, ticket 4974 sur `perf_event_open` (Ubuntu 20.04, début 2022, fermé) | **non officiel** (rapport d'utilisateur, réponses des mainteneurs) | https://github.com/actions/runner-images/issues/4974 |
| S12 | Catch2 3.4.0, `catch_benchmark.hpp` et `detail/catch_run_for_at_least.hpp` | code source officiel | fichiers installés |

**Non lus** : le chapitre *Callgrind* du manuel (aide en ligne de commande utilisée) ; le code de Valgrind qui fabrique le CPUID ; le code de Catch2 3.16.1 (version de vcpkg).

## 1. Outil et version
- **Version** : `valgrind` 3.22.0 dans l'archive d'Ubuntu 24.04 (S4). L'image de GitHub ne le liste pas (S5) : il faut l'installer par `apt-get`, avec `libc6-dbg` (environ 77 Mo une fois installé).
- **Simulation de cache** : **désactivée par défaut depuis la 3.21.0** ; seul l'événement `Ir` (instructions lues) est alors compté (S2 ; aide 3.22.0). Le manuel dit la simulation peu représentative d'une machine actuelle (S1).
- **Options utiles** : `--cachegrind-out-file=<fichier>` (sinon `cachegrind.out.<pid>`), `--instr-at-start=no`, `-q`. Écrire `--cache-sim=no` en toutes lettres protège d'un `.valgrindrc`.
- **Fichier de sortie** : texte. Lignes `desc:` (seulement avec la simulation de cache, essai), `cmd:`, `events:`, puis données, et **dernière ligne `summary:`** avec les totaux dans l'ordre de `events:` (S1, essai).

```text
events: Ir
summary: 14067903
```

- **Lecture par script** : associer les noms d'`events:` aux nombres de `summary:` et prendre `Ir`. Pas besoin de `cg_annotate`, dont la présentation change d'une version à l'autre (réécrit en 3.21, S2). `cg_diff` et `cg_merge` sont dépréciés (S1, S2).
- **Code de sortie** : Valgrind rend celui du programme. **Un programme qui plante écrit quand même un fichier**, avec un petit total (A1 : code 134 et ligne `summary:` présente). Sans contrôle du code de sortie, un plantage passerait pour une amélioration.

**Statut : vérifié.**

## 2. Isoler la zone mesurée

| Moyen | Depuis | En-tête | Résultat (A2, 1 000 requêtes) |
|---|---|---|---|
| Tout le programme | toujours | non | 20 936 182, dont un tiers de préparation |
| `CACHEGRIND_START_INSTRUMENTATION` et `CACHEGRIND_STOP_INSTRUMENTATION`, avec `--instr-at-start=no` | **3.22.0** (S2) | `<valgrind/cachegrind.h>` | 14 067 903 ; zone vide : 57 |
| Callgrind, `CALLGRIND_TOGGLE_COLLECT`, avec `--collect-atstart=no` | antérieur à 3.22 (date non cherchée) | `<valgrind/callgrind.h>` | 14 067 859 |
| Callgrind, `--toggle-collect=<fonction>` | idem | non | 14 055 839 ; **0 si la fonction est mise en ligne** |
| Différence entre N et 2N répétitions | toujours | non | 14 091 258 ; contient la préparation qui dépend de N |

- **Orthographe** : `--instr-at-start` pour Cachegrind, `--instr-atstart` pour Callgrind.
- **Pièges** :
  - `--toggle-collect` rend 0 **sans message d'erreur** quand le compilateur a mis la fonction en ligne (A2). Un compte nul, ou très petit, doit faire échouer le script.
  - Demandes client et `--toggle-collect` ensemble s'annulent : 12 020 au lieu de 14 millions (A2).
  - Oublier `--instr-at-start=no` compte tout, avec un simple avertissement.
- **Coût** : les demandes client coûtent 57 instructions par zone sous Valgrind, et quelques instructions sans effet hors de Valgrind.
- **En-tête** : fourni par le paquet `valgrind`, sous licence de type BSD (S3). Il est nécessaire à la compilation du benchmark, donc aussi sur le PC (`__has_include` permet de s'en passer).
- `--separate-threads` n'existe que dans Callgrind. Sans objet pour un benchmark à un seul thread ; le manuel prévient que Valgrind ordonne les threads autrement (S1).

**Statut : vérifié** (3.22.0).

## 3. Reproductibilité
**Même machine, même exécutable** (A3)

| Ce qui change | Tout le programme | Zone seule |
|---|---|---|
| 5 passages identiques | identique | identique |
| environnement plus long (1 à 4 000 octets) | + 515 à 548 sur 21 millions | identique |
| ASLR coupé, pile plus grande, dossier plus long | jusqu'à 28 d'écart | identique |
| fonctions AVX2 de la glibc interdites (`GLIBC_TUNABLES`) | − 0,9 % | − 0,01 % |

Cela rejoint S1, pour qui les comptes sont très reproductibles, mais sensibles à l'ASLR et à la taille des exécutables.

**D'un processeur à l'autre**
- La glibc choisit certaines fonctions selon le processeur (copie de mémoire, `log`, `cos`…). A4, coût d'un tirage de `core` :

| Tirage | Processeur présenté par défaut | Sans AVX2 ni FMA |
|---|---|---|
| `mot` | 66,5 | 66,5 |
| `uniforme` | 151 | 151 |
| `normale` | 486 | **523 (+ 7,4 %)** |
| ouverture d'un flux, puis `mot` | 221 | non mesuré |

- **CPUID présenté** (A5) : sur ce Xeon, Valgrind 3.22 présente un Core i7-4910MQ avec AVX2, **sans AVX-512**, avec des tailles de cache qui ne sont pas celles de la machine. Cela gomme une partie des différences.
- **Mais pas toutes** : CodSpeed (S10, non officiel, Callgrind modifié) a vu le même exécutable donner 20 577 ou 20 901 instructions (1,6 %) selon que GitHub fournissait un AMD EPYC 7763 ou un Xeon 8370C. Sur dix jobs, la dispersion atteignait environ 0,5 %.
- **GitHub change de modèle de processeur** d'un job à l'autre, sans contrôle possible sur les machines standard (S10, non officiel).
- **AVX-512** : Valgrind 3.22 ne sait pas l'exécuter ; le programme s'arrête par `SIGILL` (A6). Le projet ne passe pas `-march`, donc Clang n'en produit pas. **`-march=native` est à proscrire** pour un benchmark. `-march=x86-64-v3` fonctionne.

**D'une chaîne de compilation à l'autre** (A7, même source)

| Compilation | Instructions | Écart |
|---|---|---|
| Clang 18, `-O3` (preset `bench`) | 14 067 903 | référence |
| Clang 18, `-O2` | 14 302 508 | + 1,7 % |
| Clang 18, `-O3 -march=x86-64-v3` | 13 476 224 | − 4,2 % |
| GCC 13, `-O3` | 11 268 198 | − 20 % |

- Clang 18 utilise les en-têtes de la version de GCC qu'il trouve : 13 ici. L'image de GitHub contient GCC 12.4, 13.3 et 14.2 (S5). **La CI peut donc compiler `std::sort` et `std::vector` avec d'autres en-têtes qu'en local** ; `clang++ -v` donne la version choisie.
- **Les images évoluent** : numéro daté, liste publiée à chaque version (S5). Clang y est en 18.1.3, comme ici. La fréquence des changements de Clang 18 ou de libstdc++ n'a pas été mesurée.

**Statut : vérifié** sur une même machine. **Partiellement vérifié** entre processeurs (simulation par `GLIBC_TUNABLES` et source non officielle).

## 4. Comparer à quoi ?

| | (a) Fichier de référence versionné | (b) Base et tête reconstruites dans le même job |
|---|---|---|
| Processeur, image, compilateur | un changement d'image ou de modèle fait bouger le compte sans changement de code (section 3) | identiques des deux côtés : effet éliminé |
| Durée | une construction | deux constructions (le job `integrite` le fait déjà : arbres `porte/` et `tete/`) |
| Dérive lente | visible : la référence ne bouge que par décision | **invisible** : 9 % de plus à chaque PR passe toujours |
| Premier passage | la référence est écrite par la tranche | la base n'a pas le benchmark : rien à comparer |
| Benchmark modifié entre base et tête | la référence est à refaire | comparaison sans valeur |
| Règle du projet | fichier à classer : gelé ou non, qui le met à jour, à quel moment | aucun fichier de plus |

**Ce que font des projets connus**
- **SQLite** (S7) : Cachegrind sur un programme fixe d'environ 30 000 requêtes ; rapports avant et après conservés en texte et comparés côte à côte. Reproductible à 7 chiffres ou plus d'après la page. Comparaison par une personne, sans seuil automatique décrit.
- **rustc-perf** (S8) : compare deux compilateurs désignés par leur commit, le plus souvent avant et après une PR. Le seuil n'est pas fixe : il vient de la dispersion **historique** de chaque test. La page donne deux facteurs différents, 1,5 et 3 écarts interquartiles.
- **Gungraun et iai-callgrind** (S9) : comparaison au passage précédent ou à une base. Aucun contrôle par défaut ; limites en pourcentage ou en nombre absolu ; code de sortie 3 en cas de régression.
- **CodSpeed** (S10) : signale que l'environnement (processeur, compilateur, bibliothèques) doit être noté avec la mesure ; prévoit d'avertir quand il change.

**Statut : vérifié** pour ces pages. Que rustc-perf compte les instructions par défaut n'est appuyé que par le titre d'une discussion : **à vérifier**.

## 5. `perf stat` sur les machines de GitHub
- Un ticket de 2022 (S11, non officiel, Ubuntu 20.04) rapporte que `perf_event_open` est refusé, même en administrateur, et que des compteurs manquent. Les mainteneurs ont renvoyé vers Azure et fermé le ticket, sans promettre de changement.
- L'image actuelle ne liste pas `perf` (S5). Aucune source officielle n'annonce que les compteurs matériels sont exposés.

**Statut : à vérifier** pour `ubuntu-24.04`. À considérer comme indisponible.

## 6. Catch2 et Cachegrind
- **`BENCHMARK` règle ses itérations sur l'horloge** : il double le nombre d'appels jusqu'à atteindre une durée, puis en déduit les itérations par échantillon (S12).
  - Essai hors Valgrind : 20, 23 puis 17 itérations par échantillon.
  - Essai sous Cachegrind : 641, 644 puis 647 millions d'instructions, dont une grande part est l'analyse statistique de Catch2.
- **`TEST_CASE` à nombre fixe d'itérations, zone délimitée** : 14 029 385 instructions à chacun des 6 passages, avec ou sans graine, et depuis deux dossiers de construction (A8).
- **Coût de Catch2** : 4 258 101 instructions pour un cas vide, démarrage compris. Il disparaît si la zone est délimitée.
- **Tout le programme** : la graine tirée au hasard change le total de quelques instructions quand elle est affichée ; `--rng-seed=<n>` le stabilise (A8).
- Un `CHECK` sur le résultat, **après** la zone, empêche le compilateur de supprimer le calcul et vérifie que le benchmark mesure bien ce qu'il annonce.
- La cible actuelle (`alife_<nom>_bench`, liée à `Catch2::Catch2WithMain`) convient. Elle n'est pas enregistrée dans ctest.

**Statut : vérifié** (3.4.0). Le code de la 3.16.1 n'a pas été lu.

## 7. Durée
100 000 requêtes, machine d'essai (A9) :

| Exécution | Durée | Facteur |
|---|---|---|
| sans Valgrind | 0,4 à 0,5 s | 1 |
| Cachegrind, sans simulation de cache | 4,2 à 4,9 s | **environ 10** |
| Callgrind | 6,3 s | 14 |
| Cachegrind avec simulation de cache | 7,1 s | 16 |

- 1 000 requêtes, préparation du monde comprise : 0,7 s. 50 000 requêtes : 2,5 s. La mesure ne pèse rien devant l'installation des outils et la compilation.
- Le manuel ne donne pas de facteur (S1).

**Statut : vérifié** en local ; durée du job en CI inconnue.

## 8. Contrôle obligatoire sur GitHub
Le vault donne la liste des six contrôles obligatoires ([[Méthode de développement]]), réglés à la main par Alexandre. Il ne disait rien d'un contrôle sauté.
- **Ajouter un job ne le rend pas obligatoire** : il faut ajouter son nom aux contrôles exigés de `main`. Pour être proposé, il doit avoir **réussi dans le dépôt au cours des sept derniers jours** (S6).
- **Job sauté par `if:` : il compte comme réussi** et ne bloque pas la fusion (S6). C'est déjà le cas d'`integrite` sur un `push`.
- **Workflow entier sauté** (filtre de chemin ou de branche, message de commit) : le contrôle **reste en attente et bloque** (S6). Ne pas mettre de filtre `paths:` sur `ci.yml`.
- **Déduction, non vérifiée** : si le contrôle devient obligatoire avant la fusion de T0.8, une autre PR dont le workflow ne contient pas encore ce job restera bloquée. Le rendre obligatoire à la fusion, ou juste après.
- Une **étape** ajoutée à un job déjà obligatoire (`linux (release)`, par exemple) l'est d'emblée, sans réglage.

**Statut : vérifié**, sauf la déduction.

## Points incertains et essais pour trancher
1. **Écart entre processeurs de GitHub** : dans la PR, afficher `lscpu` et le compte ; relancer le job plusieurs fois et comparer.
2. **En-têtes libstdc++ de la CI** : ajouter `clang++-18 -v` au job.
3. **`perf stat`** : une étape `perf stat -e instructions:u true` dans une branche d'essai.
4. **Rythme des changements d'image** : comparer les versions publiées de `runner-images` sur trois mois.

## Conséquences pour la fiche T0.8
Sans modifier la fiche de tranche ; à reprendre par l'architecte.

**Mesure**
- Demandes client de Cachegrind, `--instr-at-start=no`, nombre fixe d'itérations dans un `TEST_CASE`, `CHECK` du résultat après la zone. Jamais `BENCHMARK` pour la CI.
- Le script échoue si : code de sortie non nul, ligne `summary:` absente, événement `Ir` absent, compte inférieur à un plancher. Ces quatre cas sont testables sans Valgrind, sur des fichiers fabriqués.
- Un compte par benchmark (un passage par `TEST_CASE`, choisi par son nom) : un total commun masquerait une régression.

**Comparaison**
- Le palier dit « une régression de plus de 10 % fait échouer le job » sans dire **par rapport à quoi**. À trancher, avec le cas « la base n'a pas ce benchmark » : **c'est le cas de T0.8 elle-même**.
- Si (b) : la base raisonnable est la base de fusion avec `main`, pas le commit de la porte. Noter la dérive lente comme limite.
- Si (a) : le seuil doit absorber le changement de processeur (jusqu'à 7,4 % sur `normale` en essai) ; noter avec la référence les versions de Clang, de libstdc++ et de Valgrind, et le modèle de processeur.
- `normale` est le plus sensible des tirages ; `mot`, `uniforme` et l'ouverture de flux ne dépendent pas du processeur dans l'essai.

**CI**
- `apt-get install valgrind`, dans un job qui compile le preset `bench` avec `clang++-18`. Ne pas passer `-march=native`.
- Nouveau job : réglage à faire par Alexandre. Étape dans un job existant : aucun réglage.
