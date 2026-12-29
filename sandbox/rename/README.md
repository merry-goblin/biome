# Renommages en anglais (T0.18, T0.19)

Deux tranches, deux tables, quatre scripts : le C++ de Biome (T0.18), ci-dessous ; les outils (T0.19), à la fin. Tout ce dossier est supprimé à la clôture de T0.19 ; les tables restent.

## Le C++ de Biome (T0.18)

Deux scripts et une table ont fait passer les noms du C++ du français à l'anglais. Ils restent ici pour qu'un relecteur puisse rejouer la preuve ; **ils sont supprimés à la clôture de T0.19**. La table, elle, reste : `conception/08 Références/Noms français-anglais.md`.

Ce ne sont pas des outils du projet : ni testés par la CI, ni soumis au formatage. Bibliothèque standard de Python seulement, 3.10 ou plus. Aucun inventaire à préparer : `rename.py` lit le code jeton par jeton, et refuse tout identifiant qui n'est ni dans la table, ni dans sa liste de noms de bibliothèques.

### Rejouer la preuve
Depuis la racine du dépôt. `c7e4ef7` est le dernier commit d'avant T0.18. Code de sortie 0 : aucun écart.

| Question | Commande |
|---|---|
| Reste-t-il un ancien nom, ou un nom inconnu de la table ? | `python sandbox/rename/rename.py verify` |
| Le code n'a-t-il changé que par la table, tests compris ? À demander au commit des commentaires, avant celui des formats | `python sandbox/rename/prove.py code --before c7e4ef7 --formatted` |
| Et dans `src/`, chaînes comprises ? | `… code --before c7e4ef7 --formatted --only /src/` |
| De même, si les chaînes ont le droit de changer (après la porte) | `… code --before c7e4ef7 --formatted --only /src/ --ignore-strings` |
| Les commentaires n'ont-ils changé que par des noms ? | `… comments --before c7e4ef7 --translated` : ce qui reste est à relire |
| Le programme compilé est-il le même ? | `… machine --before <build d'avant> --after <build d'après>` |

`prove.py code` donne trente écarts depuis que T0.19 a corrigé treize noms (R3 et R4 de la revue de T0.18) : des homonymes d'un même fichier, que la table ne sépare pas. Avant ce commit, il en donnait huit, déjà expliqués dans la fiche de T0.18.

Pour la dernière, sous Linux, deux constructions en Release par le même compilateur : `git worktree add ../avant c7e4ef7`, puis `cmake --preset release` et `cmake --build --preset release` dans chacun des deux dossiers ; comparer leurs `build/release`.

### Ce que chaque preuve voit
- **`code`** rejoue la table à l'endroit sur le code d'avant, et compare. Elle voit tout ce qui n'est pas dans la table, tests et code propre à Windows compris. `--formatted` tolère ce que fait `clang-format` : blancs, ordre des `#include` et des `using`, chaînes coupées autrement. Elle ne voit pas qu'un nom de la table est mal choisi, ni qu'il en masque un autre.
- **`comments`** compare les mots des commentaires, sans leur découpage en lignes. `--translated` admet les noms de la table ; le reste s'affiche, à lire : une trentaine d'exemples et de tournures repris à la main (« l'`Ordonnanceur` », « le `Scheduler` »).
- **`machine`** compare octet par octet le code et les données des fichiers de `src/`. Chaque symbole n'a qu'un seul vis-à-vis, que la table doit expliquer. Elle voit donc un masquage, ou un appel qui changerait de cible. Seuls les noms de types gardés pour l'exécution (`_ZTS…`) ont le droit de différer. Objets ELF seulement : pas Windows.
- **Aucune ne dit si un nom est bon** : cela se lit dans la table. `rename.py report`, lancé sur le code d'avant, liste les rencontres à relire : deux anciens noms devenus un seul dans un même fichier, ou un nouveau nom qui y était déjà.

### Refaire le renommage
Sur une copie de `c7e4ef7` où l'on a mis la table et `sandbox/rename/` : `rename.py check`, puis `files`, `names`, `comments`, dans cet ordre. Rien n'est écrit si la table a un défaut : nom absent, fusion non marquée, mot interdit, nom de bibliothèque.

## Les outils (T0.19)
`rename_tools.py` et `prove_tools.py`, avec la table `conception/08 Références/Noms français-anglais, outils.md`. Python 3.12 ou plus, bibliothèque standard seulement. `15f202b` est le dernier commit d'avant.

Le renommage se fait en deux étapes : `names --step internal`, les noms que rien ne voit du dehors ; puis `names --step visible` et `files`, ceux qui suivent une option, une colonne, un mot-clé de CMake ou un nom de fichier. **`internal` ne se rejoue pas sur du code déjà renommé** : quelques nouveaux noms sont aussi d'anciens noms.

### Rejouer la preuve
Au commit des noms internes, `STEP` vaut `internal` ; à la fin, `all`.

| Question | Commande |
|---|---|
| Reste-t-il un ancien nom, ou un nom inconnu de la table ? | `python sandbox/rename/rename_tools.py verify --step STEP` |
| Le Python n'a-t-il changé que de noms ? | `python sandbox/rename/prove_tools.py python --before 15f202b --step STEP` |
| Quelles chaînes ont changé ? | la même, avec `--strings` |
| Et le C++ des projets d'essai, et CMake ? | `… cpp …` et `… cmake …`, mêmes options |
| La compilation et la liste des tests sont-elles les mêmes ? | `… build --before <avant>/build/debug --after <après>/build/debug` |
| Le job `integrite` passe-t-il, sans rien sauter ? | `… integrity --branch <branche>` : rejoue ses étapes ici, sur `HEAD` |

### Ce que chaque preuve voit
- **`python`** compare les arbres des programmes, nœud à nœud. Elle calcule chaque nom attendu d'après l'arbre, quand `rename_tools.py` le calcule d'après les jetons : une faute de l'un se voit par l'autre. Elle compare ensuite les portées, ce qui montre deux noms fondus en un ; enfin, elle cherche les noms, les attributs et les arguments nommés que plus rien ne déclare, et les méthodes qui en cachent une d'`unittest`.
- **Ce que T0.19 a écrit elle-même**, la reprise de l'historique et ses tests, n'a pas d'avant : c'est dans la section « Noms nouveaux » de la table. `python` nomme ces définitions sans les comparer, avec la seule fonction de test dont le corps a changé ; `verify` refuse un nom nouveau qui n'y est pas. Un test ajouté à la reprise y ajoute ses noms.
- **`cpp`** et **`cmake`** rejouent la table sur le code d'avant ; elles ne voient pas les commentaires. Les chaînes de CMake, elles, se changent à la main avec les noms visibles : la preuve les compte, et `--strings` les affiche.
- **`build`** compare la liste JSON de ctest et `compile_commands.json`. Elle seule voit une variable `BIOME_TEST_…` mal écrite, que `commun.py` remplace sans rien dire par sa valeur de repli.
- **`integrity`** échoue si une étape est sautée : une faute dans un nom de `ci.yml` rend le job vert, tout étant sauté.
- **Aucune ne voit** un nom écrit dans une chaîne (option, clé JSON, programme écrit dans un texte), un attribut d'une bibliothèque renommé par erreur, ni un nom mal choisi. Les tests voient les deux premiers.
