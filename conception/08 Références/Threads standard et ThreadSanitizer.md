---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-24
---
# Threads standard de C++20 et ThreadSanitizer (référence d'outil pour T0.9)

Fiche demandée pour [[T0.9 - Horloges, phases, parallélisme]] (but : [[Palier 0 - Fondations#T0.9 sched : horloges, phases, parallélisme déterministe]] ; brique : [[sched]]). Elle porte sur les outils. Le découpage en lots, l'ordre de fusion et Jolt sont traités dans [[Lots déterministes et tâches de Jolt]]. Sources consultées le **2026-12-24**.

**Versions**
- **Essais** (E1 à E15, liste en fin de fiche) : Clang 18.1.3, en-têtes libstdc++ 13.3.0, `libstdc++.so` 14.2.0, glibc 2.39, CMake 3.28.3, machine virtuelle x86-64 à **2 processeurs**. **Rien n'a été essayé sous Windows.**
- **CI Linux** : l'image contient GCC 12.4, 13.3 et 14.2 (S8). Clang prend l'installation la plus récente : la CI compile donc sans doute avec les en-têtes de **libstdc++ 14.2**, pas ceux du clone local (13.3). À confirmer (point 1).
- **CI Windows** : Visual Studio 17.14, code de la bibliothèque lu à l'étiquette `vs-2022-17.14`.

**Limite de lecture** : les pages web passent par un service qui les résume, parfois depuis une copie. Le Bugzilla de GCC et `inbox.sourceware.org` ont refusé l'accès (contrôle anti-robot) ; ils ne sont cités qu'à travers des listes de diffusion.

## L'essentiel
1. **`std::counting_semaphore` et `std::binary_semaphore` sont à proscrire.** Un programme correct se bloque pour toujours avec libstdc++ 13.3 (reproduit ici en quelques secondes) ; le code de la 14.2 est le même.
2. **Le couple `std::mutex` et `std::condition_variable` est le choix sûr** : aucun signalement de TSan, 22 à 66 µs par aller-retour. **Une réserve** : avec plusieurs dormeurs sur la même condition, un `notify_one` peut se perdre (défaut de la glibc, rapport 25847, section 1). `atomic::wait` est une optimisation possible, avec une réserve.
3. **Jamais d'attente active pure** : avec 16 threads sur 2 processeurs, un aller-retour passe de 50 µs à **32 ms**.
4. **TSan ne comprend ni `atomic_thread_fence`, ni la synchronisation faite dans du code non instrumenté.** Une exception transportée ne passe sans faux signalement que si l'ouvrier quitte son `catch` **avant** de signaler sa fin.
5. **TSan ne prouve pas le déterminisme** : une somme faite sous verrou dans l'ordre d'arrivée donne 7 résultats différents en 10 passages, sans un seul signalement.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | Liste gcc-patches, T. Kamiński, relecture de « Fix missed atomic notifying operations [PR127757] », 2026-10-09 | liste officielle de GCC | https://gcc.gnu.org/pipermail/gcc-patches/2026-October/734005.html |
| S2 | GCC, rapport 104928, « std::counting_semaphore on Linux can sleep forever », 2022-03-15 (copie du courriel d'ouverture) | **non officiel** (rapport d'utilisateur) | https://mid.mail-archive.com/gcc-bugs@gcc.gnu.org/msg730053.html |
| S3 | GCC 14.2.0, `bits/semaphore_base.h` | code source officiel (miroir) | https://raw.githubusercontent.com/gcc-mirror/gcc/releases/gcc-14.2.0/libstdc++-v3/include/bits/semaphore_base.h |
| S4 | Liste libstdc++, J. Wakely, « Optimize std::counting_semaphore for futex path », 2025-06-04 | liste officielle de GCC | https://gcc.gnu.org/pipermail/libstdc++/2025-June/061911.html |
| S5 | En-têtes libstdc++ 13.3.0 installés : `atomic_wait.h`, `barrier`, `latch`, `semaphore_base.h`, `condition_variable`, `std_thread.h`, `new` | code source officiel | `/usr/include/c++/13/` |
| S6 | microsoft/STL, *Changelog* (copie du 2026-10-16) ; ne décrit que les jeux d'outils 14.50 et suivants | journal officiel | https://github.com/microsoft/STL/wiki/Changelog |
| S7 | microsoft/STL, `vs-2022-17.14`, `yvals_core.h` et `new` | code source officiel | https://raw.githubusercontent.com/microsoft/STL/vs-2022-17.14/stl/inc/yvals_core.h ; même dossier, `new` |
| S8 | `actions/runner-images`, Ubuntu 24.04 (image 20261122.23.1) | documentation officielle | https://github.com/actions/runner-images/blob/main/images/ubuntu/Ubuntu2404-Readme.md |
| S9 | Clang 18.1.0, *ThreadSanitizer* | documentation officielle | https://releases.llvm.org/18.1.0/tools/clang/docs/ThreadSanitizer.html |
| S10 | CMake 3.28.3, module `FindThreads` | documentation officielle | `cmake --help-module FindThreads` |
| S11 | Microsoft Learn, *Transporting exceptions between threads* | documentation officielle | https://learn.microsoft.com/en-us/cpp/cpp/transporting-exceptions-between-threads |
| S12 | cppreference, `std::rethrow_exception` | **non officiel** | https://en.cppreference.com/w/cpp/error/rethrow_exception |
| S13 | Microsoft Learn, avertissement C4324 | documentation officielle | https://learn.microsoft.com/en-us/cpp/error-messages/compiler-warnings/compiler-warning-level-4-c4324 |
| S14 | Microsoft Learn, `ExitProcess` | documentation officielle | https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-exitprocess |
| S15 | Microsoft Learn, *Thread Stack Size* | documentation officielle | https://learn.microsoft.com/en-us/windows/win32/procthread/thread-stack-size |
| S16 | Catch, *Known limitations* (copie livrée avec RapidCheck, version ancienne) | documentation officielle, datée | `ext/catch/docs/limitations.md` de RapidCheck |
| S17 | Bugzilla de Red Hat, rapport 1889892, suivi du défaut 25847 de la glibc (lu à la revue de T0.9) | suivi d'une distribution | https://bugzilla.redhat.com/show_bug.cgi?id=1889892 |
| S18 | Yocto, report du correctif du défaut 25847 (lu à la revue de T0.9) | liste de correctifs d'un projet | https://patchwork.yoctoproject.org/comment/28362 |

**Non lus** : la norme C++ ; les pages Bugzilla 97936, 106183, 110016, 115955 et 127757 (titres vus seulement) ; les journaux de microsoft/STL antérieurs à 14.50 ; la documentation de glibc.

## 1. Disponibilité et défauts connus

| Primitive | Clang 18 + libstdc++ 13.3 (E1) | MSVC 17.14 (S7) | Avis |
|---|---|---|---|
| `jthread`, `stop_token`, attente avec jeton | oui (201911) | oui (201911) | utilisable |
| `barrier` | oui (201907) | oui (202302) | utilisable |
| `latch` | oui | oui | utilisable |
| `atomic::wait` et `notify` | oui | oui | utilisable, avec réserve |
| `counting_semaphore`, `binary_semaphore` | présent, **défectueux** | oui | **à proscrire** |

**Sémaphore de libstdc++ : blocage définitif.** S2 (GCC 11.2, 2022) en donne le mécanisme. Un thread lit le compteur à 1, un autre prend le jeton puis le rend, et le premier s'endort alors sur la valeur 1, que plus personne ne changera.
- **Reproduit** (E2) : 3 threads, 1 jeton, une prise et une remise par manche. Blocage après 2 864 à 153 329 prises, 6 passages sur 6 avec Clang 18, et au seul passage fait avec GCC 13. À la fin, le jeton est libre et un thread dort dans `acquire`. D'autres durées de travail ne bloquent pas : le défaut peut rester caché longtemps.
- **GCC 14.2** : même algorithme (S3). Le code a été refait en juin 2025 (S4), dans un courriel qui ne cite pas ce rapport : la première version corrigée n'est **pas établie**.
- `_GLIBCXX_USE_POSIX_SEMAPHORE` évite le blocage dans l'essai, mais change l'interface binaire (commentaire de S5) : ne pas s'en servir.

**`atomic::wait` : notification perdue.** Correctif proposé le 2026-10-09 (S1) : le notifiant peut lire « aucun dormeur » avant que sa propre écriture soit visible, et ne réveiller personne. S1 vise GCC 16 et suivants, dont le code d'attente est dans la bibliothèque compilée, et ne dit rien de GCC 13 et 14.
- **Analyse du code de S5** (pas une source) : même forme en 13.3, sans barrière mémoire. Sur x86-64, une écriture `seq_cst` (l'ordre par défaut) devient une instruction `xchg`, qui sert de barrière ; une écriture `release` devient un simple `mov`, qui n'en est pas une (E3, code machine lu).
- Non reproduit en 12 millions d'allers-retours. **Précaution gratuite : garder l'ordre par défaut pour toute écriture suivie de `notify`.**

**Endurance** (E4 ; 2, 3 et 16 threads, 8 s chacun) : `barrier`, `atomic::wait`, `latch` et `condition_variable_any` avec jeton, aucun blocage, de 86 000 à 2,1 millions de tours par cas.

**`condition_variable` : réveil perdu (glibc, rapport 25847).** Ajouté à la clôture de T0.9, d'après sa revue ([[T0.9 - Horloges, phases, parallélisme#4. Revue (relecteur)]], « Vérifications »). **Le rapport lui-même n'a pas été lu.**
- Le mécanisme (S18) : un dormeur lent croit avoir pris un signal destiné à d'autres, le « rend », et fausse les comptes ; un `notify_one` peut alors rester sans effet.
- La date d'origine, 2.27, est celle qu'affirme le rapport telle que la donne S17 ; elle n'est pas établie autrement.
- Correctif : S17 confirme les branches 2.39 et 2.40 corrigées en 2025 ; S18 le date de la 2.41. **Absent d'Ubuntu 24.04** (2.39-0ubuntu8.14) : constaté dans le code machine de `pthread_cond_signal`.
- **Un seul dormeur par condition** écarterait le cas : c'est une **déduction** du mécanisme, qu'aucune source lue n'énonce. `sched` s'y tient (`libs/sched/CLAUDE.md`).

**Statut : partiellement vérifié.**

**`barrier`** : la fonction de fin est appelée par un des threads arrivants, on ne choisit pas lequel (S5). Le nombre de participants est fixé : tout ouvrier doit arriver, même après une exception.

**MSVC 14.44** : S6 date de 14.50 (Visual Studio 2026) trois changements, donc absents de 14.4x. `try_acquire_for` y emploie enfin toujours l'horloge monotone ; `atomic::wait` appelle directement les fonctions de Windows 8 (vitesse) ; `hardware_concurrency` voit plus de 64 processeurs. Aucun blocage de `barrier`, `jthread` ou `condition_variable` n'a été trouvé, mais la recherche est restée courte.

**Statut : vérifié** sous Linux avec libstdc++ 13.3 ; **partiellement vérifié** pour libstdc++ 14.2 (code du seul sémaphore) et pour MSVC (présence vérifiée, absence de défaut non établie).

## 2. ThreadSanitizer avec Clang 18
Options du preset `tsan` (`-O2 -g -fsanitize=thread`), 10 passages par essai, 8 threads sauf indication (E5).

| Motif (tous corrects sauf les deux dernières lignes) | Passages signalés |
|---|---|
| Pool `mutex` + `condition_variable` | 0 |
| Pool `atomic::wait` et `notify` | 0 |
| `barrier` avec fonction de fin qui lit et écrit | 0 |
| `latch`, `binary_semaphore` | 0 |
| `condition_variable_any` avec jeton d'arrêt, `jthread` | 0 |
| `exception_ptr` rangée, `catch` **quitté**, puis signal de fin sous verrou | 0 |
| `exception_ptr` rangée, signal de fin **dans** le `catch` | **10** (faux positif) |
| Quatre threads relancent la **même** `exception_ptr` | **10** (faux positif) |
| Publication par `atomic_thread_fence` et accès `relaxed`, 200 manches | **10** (faux positif) ; 2 sur 10 avec une seule manche |
| Synchronisation atomique dans un fichier compilé **sans** TSan | **10** (faux positif) |
| Course réelle dans le code compilé de `libstdc++.so` (`ostream::put`) | **0** (faux négatif) |
| Course réelle ordinaire (`++x` dans deux threads) | 10 |

- **Barrières mémoire** : GCC avertit que `atomic_thread_fence` n'est pas pris en charge avec TSan (`-Wtsan`) ; **Clang 18 n'avertit pas** (essai) et sa documentation n'en parle pas (S9).
- **Pourquoi `exception_ptr`** : le compteur de références est manipulé dans `libstdc++.so`, que TSan ne voit pas. Si l'ouvrier rend sa référence après avoir signalé sa fin, la destruction de l'exception paraît concurrente de sa lecture.
- **Pourquoi `barrier`, `latch` et `atomic::wait` passent** : leur code est dans les en-têtes de libstdc++ 13, donc instrumenté avec le nôtre. Verrous et conditions sont interceptés, y compris `pthread_cond_clockwait`, qui sert aux attentes à délai (symboles de la bibliothèque TSan).
- **Bibliothèques de vcpkg** (Catch2, plus tard Jolt) : non instrumentées par le projet. Une synchronisation faite chez elles est invisible.
- **Verdict** : au premier signalement le programme continue, puis se termine avec le **code 66**, même si `main` rend 0. Le test ctest échoue donc.
- **Limite de couverture** : TSan ne voit que ce qui s'exécute. Dans un essai mal écrit (E6 : deux lots éloignés visant les mêmes cases), le résultat est juste et TSan muet à 1 et 2 threads ; à 8 et 16 threads le résultat change et la course est signalée. **Garder 8 et 16 threads dans le preset `tsan`.**
- **Coût** : annoncé 5 à 15 fois plus lent (S9) ; mesuré **16 à 19 fois** sur un calcul simple par lots (E6), 1,1 à 6 fois sur l'aller-retour de synchronisation (E7).

**Jeu de primitives sûr sans fichier de suppression** : `mutex`, `condition_variable`, `condition_variable_any` avec jeton, `jthread`, `atomic` avec les ordres `acquire`, `release` ou `seq_cst`, `barrier`, `latch`. **À éviter** : `atomic_thread_fence`, sémaphores (section 1), `exception_ptr` partagée entre threads.

**Statut : vérifié** pour Clang 18.1.3 avec libstdc++ 13.3. Avec les en-têtes 14.2 de la CI : non essayé.

## 3. Édition de liens
- **glibc 2.39** : les fonctions `pthread_*` sont dans `libc.so.6` ; `libpthread.a` est une archive vide (E8). Avec ou sans `-pthread`, un programme à `jthread` se lie, s'exécute et dépend des mêmes bibliothèques. Seule différence vue : la macro `_REENTRANT`.
- **`Threads::Threads`** : trouvée, avec `CMAKE_THREAD_LIBS_INIT` **vide** ; elle n'ajoute alors rien, même avec `THREADS_PREFER_PTHREAD_FLAG` (S10, E8).
- **Bibliothèque statique** : une bibliothèque statique ne se lie pas elle-même ; l'oubli n'apparaîtrait que dans l'exécutable final. Risque nul avec la CI actuelle. Avec une glibc antérieure à la fusion (2.34, d'après la version des symboles), l'édition de liens ou le démarrage du thread pourrait échouer (non essayé).
- **Essai CMake** (E8) : bibliothèque statique liée à `Threads::Threads` en `PUBLIC` ou `PRIVATE`, `find_package(Threads)` à la racine ou dans le seul dossier de la bibliothèque, exécutable dans un autre dossier : les quatre cas fonctionnent.
- **`alife_add_brick`** n'accepte que des briques dans `DEPENDS`. Le lien s'écrit donc après l'appel, dans `libs/sched/CMakeLists.txt`.
- **MSVC** : `FindThreads` y désigne les threads Win32 (S10). Le projet impose déjà la bibliothèque C multithread (`AlifeOptions.cmake`). Aucune option à ajouter, d'après ces deux faits ; non essayé.

**Statut : vérifié** sous Linux ; **à vérifier** sous Windows.

## 4. Exceptions
- **Sortie d'un `jthread`** : `std::terminate`. Le programme s'arrête avec le code 134, et le `catch` du thread principal ne voit rien (E9). Toute fonction d'ouvrier doit donc tout attraper. Même effet pour une assertion de RapidCheck lancée dans un ouvrier (déduction).
- **Transport** : `std::current_exception` dans l'ouvrier, `std::rethrow_exception` dans l'appelant après la fin de tous les lots. Motif sans signalement de TSan : **ranger, quitter le `catch`, signaler sous verrou**.
- **Copies** : avec libstdc++, l'objet relancé est l'objet d'origine (E9). Avec MSVC, `current_exception` pointe vers une **copie**, différente à chaque appel (S11). La norme laisse libre de copier aussi à la relance, parce que certaines plateformes gardent l'objet sur la pile (S12). S11 ne dit pas si MSVC le fait.
- **Échecs de copie sous MSVC** (S11) : mémoire insuffisante, `std::bad_alloc` remplace l'exception ; autre échec, le programme s'arrête. Relancer un pointeur vide lève `std::bad_exception`.
- **À en tirer** : type d'exception à copie sans échec (ceux de `<stdexcept>`) ; ne jamais comparer deux `exception_ptr` ni l'adresse de l'objet ; attraper des exceptions C++ avec `/EHsc`, option recommandée par S11.

**Même exception quel que soit le nombre de threads.** Essai (E10) : lots 10 et 11 fautifs sur 64, 500 passages. « Première arrivée » avec 2 threads : lot 10 94 fois, lot 11 406 fois. « Plus petit numéro de lot » : lot 10 toujours, avec 1, 2, 8 et 16 threads. Règles :
1. une case par lot (ou un minimum sous verrou), et relance de l'exception du **plus petit numéro de lot** ;
2. ne jamais annuler un lot de numéro inférieur à celui d'un lot fautif. Le plus simple est d'exécuter **tous** les lots malgré l'erreur : l'état écrit est alors lui aussi le même ;
3. avec un seul thread, passer par le même chemin : une boucle simple s'arrêterait à la première erreur et laisserait un autre état.

**Statut : vérifié** sous Linux ; **partiellement vérifié** pour MSVC (documentation lue, copie à la relance non établie).

## 5. Coût d'un aller-retour et attente active
Mesure (E7) : réveiller n ouvriers au travail vide, attendre le dernier. `-O2`, 2 processeurs ; médianes de deux passages, en microsecondes.

| Ouvriers | `condition_variable` | `atomic::wait` | boucle + `yield` | boucle active pure |
|---|---|---|---|---|
| 1 | 22 à 24 | 0,1 à 0,5 | 0,2 à 0,3 | 0,3 |
| 2 | 25 | 1 | 1 | **4 000** |
| 4 | 27 à 31 | 2 | 2 | **12 000** |
| 8 | 33 | 4 | 3 | **20 000** |
| 16 | 50 à 66 | 6 à 7 | 5 à 10 | **32 000** |

- **L'avantage d'`atomic::wait` est trompeur** : avant de dormir, libstdc++ fait 16 essais courts, dont 4 avec `yield` (S5) ; à la cadence de cet essai, les ouvriers ne dorment presque jamais. Avec **200 µs de travail séquentiel** entre deux tours, cas plus réaliste, il passe à **25 à 32 µs**, contre 30 à 64 µs pour la condition (E7).
- **Boucle avec `yield`** : 0,3 à 10 µs, mais elle occupe les deux processeurs en permanence, même quand il n'y a rien à faire.
- **Attente active pure** : dès qu'il y a plus de threads que de processeurs, un thread qui tourne à vide garde le processeur pendant que celui qu'il attend ne peut pas s'exécuter. Le coût devient celui de l'ordonnanceur du système (multiples de 4 ms). À 32 ms l'aller-retour, 1 000 pas de 3 phases durent 96 s : le test dépasse le délai de 60 s ([[ADR-0045 Sobriété et durée des tests]]).
- **En CI** : `jobs: 4` peut lancer quatre tests à 16 threads en même temps, soit 64 threads sur 4 processeurs.
- **Ordre de grandeur** : 100 phases parallèles par pas à 50 µs coûtent 5 ms. Une phase d'un seul lot gagne à être exécutée sans réveiller personne (déduction).

**Statut : vérifié** (mesures sur une machine virtuelle à 2 processeurs ; dispersion de 10 à 30 % entre passages, maximums de 1 à 2 ms). Rien pour Windows.

## 6. `std::thread::hardware_concurrency()`
- **0 est possible** : la fonction de libstdc++ rend 0 si le système ne répond pas (S5, code machine lu).
- **Linux, affinité ignorée** (E11) : lancé par `taskset -c 0`, le programme obtient **2**, alors que `nproc` tient compte de l'affinité. L'appel lit `/sys/devices/system/cpu/online` (trace `strace`), donc les processeurs de la machine.
- **Limite de conteneur** : par le même mécanisme, un quota de processeur n'est pas vu. Déduit, non essayé.
- **Windows** : avant 14.50, la valeur est limitée à 64 processeurs logiques sur les grosses machines (S6). Sans effet sur un PC ordinaire ni sur la CI.
- **Implication** : c'est une indication, souvent trop haute dans un conteneur. Un défaut raisonnable est `max(1, hardware_concurrency())`, choisi par l'**application**. Le résultat de la simulation n'en dépend pas, seule la vitesse change.

**Statut : vérifié** sous Linux (affinité), **partiellement vérifié** pour les conteneurs et Windows.

## 7. Séparation par lignes de cache
- **Clang 18 + libstdc++ : `std::hardware_destructive_interference_size` n'existe pas**, erreur de compilation (E12). L'en-tête ne la déclare que si le compilateur définit `__GCC_DESTRUCTIVE_SIZE` (S5), ce que Clang 18 ne fait pas. GCC 13 donne 64.
- **MSVC 17.14** : disponible en C++17 et plus, vaut 64, sans avertissement associé (S7).
- **Alternative simple** : une constante du projet, `64`, et `alignas(64)` sur la case de chaque ouvrier. Un `std::vector` de tels éléments est correct en C++20 (E12, y compris sous ASan).
- **MSVC avertit** : C4324, niveau 4, dès qu'un `alignas` ajoute du remplissage en fin de type (S13). Avec `/W4 /WX`, **la compilation échoue** pour un en-tête du projet. Parades : compléter la structure à 64 octets à la main, ou désactiver C4324 localement.
- **Gain mesuré** (E13) : deux threads épinglés, un compteur atomique chacun. Compteurs voisins, 1 225 à 2 385 ms ; écartés de 64 octets, 240 à 656 ms. 128 octets n'apportent rien de plus ici. À réserver aux données écrites **à chaque élément** : une écriture par lot ne le justifie pas.

**Statut : vérifié** (essais Linux ; code et documentation pour MSVC).

## 8. Pièges de Windows et piles
- **Pool dans une variable statique d'une DLL** : à la sortie du processus, Windows termine d'abord tous les autres threads, puis prévient les DLL. Un destructeur qui prend un verrou tenu par un thread ainsi tué se bloque (S14). Un `return` de `main` suit ce chemin.
- **Pool dans une variable statique d'un exécutable** : S14 ne le traite pas. L'ordre de destruction entre fichiers resterait de toute façon incertain. La règle 5 de `CLAUDE.md` (pas d'état global) écarte les deux cas : le pool est un membre de l'ordonnanceur, détruit avant la fin de `main`.
- **Destruction d'un pool en `jthread`** : le destructeur demande l'arrêt puis attend le thread. Cette demande **ne réveille pas** une `condition_variable` ordinaire ; elle réveille `condition_variable_any` attendue avec le jeton, par un rappel qui appelle `notify_all` (S5). Conséquences (déductions) :
  - avec `condition_variable`, le destructeur du pool lève un drapeau d'arrêt et notifie avant l'attente ;
  - si la création du k-ième thread échoue dans le constructeur, les précédents doivent aussi pouvoir s'arrêter : c'est automatique avec le jeton, à écrire à la main sinon ;
  - les threads se déclarent **après** les verrous et les données qu'ils utilisent.
- **Avertissements** : les en-têtes standard sont externes et muets (`/external:anglebrackets`, `/external:W0`). Restent ceux de notre code, d'abord C4324. Aucune autre liste n'a été vérifiée.
- **Piles**

| Système | Pile d'un nouveau thread |
|---|---|
| Linux, glibc 2.39 | limite `ulimit -s`, ici 8 Mio ; 2 Mio si elle est illimitée (E14) |
| Windows | 1 Mo réservé par défaut, valeur inscrite dans l'exécutable (S15) |

  `std::jthread` ne permet pas de choisir la taille. Un ouvrier ne doit donc pas dépendre d'une pile de plus de quelques centaines de Kio : une récursion profonde peut passer sous Linux et échouer sous Windows.

**Statut : partiellement vérifié** (documentation de Microsoft, aucun essai).

## Points incertains et essais pour trancher
1. **En-têtes employés par la CI Linux** : ajouter `clang++-18 -v` à un passage et lire la ligne « Selected GCC installation ». Si c'est 14, refaire E4 et E5 dans la CI (les tests de T0.9 en feront une partie).
2. **Version de GCC où le sémaphore est corrigé** : inconnue. Sans objet tant qu'il est proscrit.
3. **Notification perdue d'`atomic::wait` en GCC 13 et 14** : analyse de code, non reproduite. Lire le rapport 127757 à la main dans un navigateur.
4. **Copie à la relance sous MSVC** : exception qui compte ses copies, dans un test Windows.
5. **Coûts et blocages sous Windows** : lancer E4 et E7 sur le PC d'Alexandre.
6. **Quota de conteneur** : `docker run --cpus=1` avec le programme E11.

## Conséquences pour la fiche T0.9
Sans modifier la fiche de tranche ; à reprendre par l'architecte.

**Primitives**
- `jthread`, `mutex` et `condition_variable` ou `condition_variable_any` avec jeton. **Interdire dans la spécification** les sémaphores, `atomic_thread_fence` et l'attente active. L'attente reste un détail interne : passer plus tard à `atomic::wait` ne doit pas toucher l'interface.
- Distribuer les lots par un compteur atomique est sans danger pour le déterminisme **si** chaque résultat est rangé au numéro du lot.
- Si `atomic::wait` est retenu : ordre `seq_cst` par défaut pour les écritures suivies de `notify`.

**Contrat**
- Exceptions : celle du plus petit numéro de lot, tous les lots exécutés, même chemin avec 1 thread. Testable avec 1, 2, 8 et 16 threads (type, message et état écrit).
- `nb_threads` explicite ; 0 à refuser ou à définir. `sched` n'appelle pas `hardware_concurrency()`, l'application le fait.
- Pool membre de l'ordonnanceur, jamais statique ; destruction possible à tout moment entre deux pas, y compris sans avoir servi.
- Pile : ne rien promettre au-delà de 1 Mo, le minimum des deux systèmes.

**Tests**
- 8 et 16 threads restent dans le preset `tsan`, avec des tests courts : calcul 16 à 19 fois plus lent, 60 s par test, quatre tests à la fois.
- Le déterminisme se prouve par le **hash**, pas par TSan ; les deux sont nécessaires.
- `REQUIRE`, `CHECK` et `RC_ASSERT` seulement dans le thread du test : les assertions de Catch2 n'étaient pas prévues pour plusieurs threads (S16, version ancienne) et une exception qui sort d'un ouvrier arrête tout le programme. L'ouvrier range un résultat, le test vérifie après.
- Un test de blocage se manifeste par le délai de ctest (`***Timeout`).

**Construction**
- `libs/sched/CMakeLists.txt`, fichier gelé, à écrire **avant la porte** : `find_package(Threads REQUIRED)` et `target_link_libraries(alife_sched PUBLIC Threads::Threads)` après `alife_add_brick` (`INTERFACE` si la brique n'a que des en-têtes). Sans effet aujourd'hui, mais correct sur une autre plateforme.
- Constante de 64 octets propre au projet ; prévoir C4324 sous MSVC dès le premier `alignas`.

## Essais
Dossier `/home/claude/essais-chercheur-threads/`, hors du dépôt, non versionné. Sauf mention : `clang++ -std=c++20 -O2`, sans `-pthread`.

| Id | Fichier | Objet |
|---|---|---|
| E1 | `q1_macros.cpp` | macros de fonctionnalités |
| E2 | `q1_sem2.cpp` (`3 400000 8000`) | blocage du sémaphore ; aussi avec `g++` 13.3 et avec la macro POSIX |
| E3 | `q1_perte.cpp`, `asm.cpp` | notification perdue : 3 variantes, 4 réglages, 1 million de tours chacun ; code machine |
| E4 | `q1_stress.cpp` | endurance de quatre primitives |
| E5 | `tsan/*.cpp` | motifs vus par TSan |
| E6 | `lots.cpp` | calcul par lots, avec et sans TSan ; contient une course involontaire à 8 et 16 threads |
| E7 | `q5.cpp`, `q5b.cpp` | aller-retour, sans puis avec 200 µs entre deux tours |
| E8 | `lien/` | édition de liens, `FindThreads`, bibliothèque statique |
| E9 | `q4.cpp`, `q4b.cpp` | exception hors d'un `jthread` ; identité de l'objet relancé |
| E10 | `pool_exc.cpp` | choix de l'exception relancée |
| E11 | `q6.cpp` | `hardware_concurrency` sous `taskset`, trace `strace` |
| E12 | `q7.cpp`, `opt.cpp` | taille d'interférence ; `alignas(64)` avec les avertissements du projet, `-Werror`, puis ASan et UBSan |
| E13 | `q7h.cpp` | partage de ligne de cache, 4 passages |
| E14 | `q6.cpp` sous `ulimit -s` | taille de pile |
| E15 | `tsan/ordre.cpp` | somme sous verrou dans l'ordre d'arrivée |
