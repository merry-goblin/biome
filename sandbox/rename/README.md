# Renommage du C++ en anglais (T0.18)

Deux scripts et une table ont fait passer les noms du C++ du français à l'anglais. Ils restent ici pour qu'un relecteur puisse rejouer la preuve ; **ils sont supprimés à la clôture de T0.19**. La table, elle, reste : `conception/08 Références/Noms français-anglais.md`.

Ce ne sont pas des outils du projet : ni testés par la CI, ni soumis au formatage. Bibliothèque standard de Python seulement, 3.10 ou plus. Aucun inventaire à préparer : `rename.py` lit le code jeton par jeton, et refuse tout identifiant qui n'est ni dans la table, ni dans sa liste de noms de bibliothèques.

## Rejouer la preuve
Depuis la racine du dépôt. `c7e4ef7` est le dernier commit d'avant T0.18. Code de sortie 0 : aucun écart.

| Question | Commande |
|---|---|
| Reste-t-il un ancien nom, ou un nom inconnu de la table ? | `python sandbox/rename/rename.py verify` |
| Le code n'a-t-il changé que par la table, tests compris ? À demander au commit des commentaires, avant celui des formats | `python sandbox/rename/prove.py code --before c7e4ef7 --formatted` |
| Et dans `src/`, chaînes comprises ? | `… code --before c7e4ef7 --formatted --only /src/` |
| De même, si les chaînes ont le droit de changer (après la porte) | `… code --before c7e4ef7 --formatted --only /src/ --ignore-strings` |
| Les commentaires n'ont-ils changé que par des noms ? | `… comments --before c7e4ef7 --translated` : ce qui reste est à relire |
| Le programme compilé est-il le même ? | `… machine --before <build d'avant> --after <build d'après>` |

Pour la dernière, sous Linux, deux constructions en Release par le même compilateur : `git worktree add ../avant c7e4ef7`, puis `cmake --preset release` et `cmake --build --preset release` dans chacun des deux dossiers ; comparer leurs `build/release`.

## Ce que chaque preuve voit
- **`code`** rejoue la table à l'endroit sur le code d'avant, et compare. Elle voit tout ce qui n'est pas dans la table, tests et code propre à Windows compris. `--formatted` tolère ce que fait `clang-format` : blancs, ordre des `#include` et des `using`, chaînes coupées autrement. Elle ne voit pas qu'un nom de la table est mal choisi, ni qu'il en masque un autre.
- **`comments`** compare les mots des commentaires, sans leur découpage en lignes. `--translated` admet les noms de la table ; le reste s'affiche, à lire : une trentaine d'exemples et de tournures repris à la main (« l'`Ordonnanceur` », « le `Scheduler` »).
- **`machine`** compare octet par octet le code et les données des fichiers de `src/`. Chaque symbole n'a qu'un seul vis-à-vis, que la table doit expliquer. Elle voit donc un masquage, ou un appel qui changerait de cible. Seuls les noms de types gardés pour l'exécution (`_ZTS…`) ont le droit de différer. Objets ELF seulement : pas Windows.
- **Aucune ne dit si un nom est bon** : cela se lit dans la table. `rename.py report`, lancé sur le code d'avant, liste les rencontres à relire : deux anciens noms devenus un seul dans un même fichier, ou un nouveau nom qui y était déjà.

## Refaire le renommage
Sur une copie de `c7e4ef7` où l'on a mis la table et `sandbox/rename/` : `rename.py check`, puis `files`, `names`, `comments`, dans cet ordre. Rien n'est écrit si la table a un défaut : nom absent, fusion non marquée, mot interdit, nom de bibliothèque.
