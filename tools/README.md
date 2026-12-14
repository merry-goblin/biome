# Outils

Scripts de contrôle du dépôt (tranche T0.3, « Garde-fous »). Python 3.10 ou plus, bibliothèque standard seulement. Contrat complet : `conception/07 Tranches/T0.3 - Garde-fous.md`, section 1 (interfaces D, E, F).

Codes de sortie communs : **0** conforme (ou sans objet), **1** manquement, **2** erreur d'usage ou d'environnement (message `ERREUR …` sur la sortie d'erreur). Les sorties sont en UTF-8 ; chaque ligne utile commence par un préfixe ASCII.

| Script | Rôle | Lancé par |
|---|---|---|
| `check_porte2.py` | intégrité de la porte : fichiers gelés, tests disparus | CI (job `integrite`), relecteur, orchestrateur |
| `hooks/garde_chemins.py` | blocages des agents `implementeur` et `redacteur-tests` dans Claude Code | Claude Code (hook `PreToolUse` des définitions d'agents) |
| `verifier_style.py` | formatage, inclusions, analyse statique | CI (jobs `style` et `linux (release)`) |
| `tests/` | tests de ces scripts et des modules CMake (`outils:<nom>` dans ctest) | `ctest` |

## `check_porte2.py` — contrôle de la porte (ADR-0041)

```sh
python tools/check_porte2.py fichiers [--depot DOSSIER] [--fiche CHEMIN | --branche NOM] [--cible REVISION]
python tools/check_porte2.py commit   [--depot DOSSIER] [--fiche CHEMIN | --branche NOM] [--cible REVISION]
python tools/check_porte2.py tests    --porte FICHIER_JSON --courant FICHIER_JSON
```

- `fichiers` : lit `porte2_commit` dans la fiche de la tranche à la révision `--cible` (défaut `HEAD`), puis `porte2_exceptions` dans la fiche **au commit de la porte**, et liste les fichiers du périmètre gelé changés entre les deux états (`git diff --name-status --no-renames` : un renommage est une suppression et un ajout). Sorties : `VIOLATION <statut> <chemin>` par fichier, triées par chemin, puis une ligne `ECHEC …` (code 1) ; sinon une ligne `OK …` (code 0). Les chemins sont cités tels quels, accents et espaces compris.
- `commit` : écrit seul le hash complet du commit de la porte (pour les scripts de CI) ; rien pour une branche hors tranche.
- `tests` : compare deux sorties de `ctest --show-only=json-v1`. Lignes `DISPARU <nom>` (code 1), `NOUVEAU <nom>` (information), puis une ligne `NOMBRES porte=<n> courant=<m>` (nombre de noms distincts à la porte, puis dans la liste courante), puis `OK …` ou `ECHEC …`.
- Fiche : `--fiche`, sinon déduite de `--branche`, sinon de la branche courante (`tranche/T0.3-garde-fous` → `conception/07 Tranches/T0.3 - *.md`, fiche unique). Branche hors tranche : `SANS OBJET`, code 0. HEAD détachée sans `--branche` ni `--fiche` : erreur (code 2).
- `porte2_commit` vide ou absent, valeur qui n'est pas un hash, commit de la porte qui n'est pas un ancêtre de la cible : `ECHEC`, code 1. Révision inconnue, fiche introuvable ou ambiguë, git absent, dossier qui n'est pas un dépôt, JSON illisible, arguments invalides : `ERREUR`, code 2.
- **Périmètre gelé** (`MOTIFS_PROTEGES`, seule définition, réutilisée par les blocages et par `verifier_style.py`) : `libs/*/tests/**`, `libs/*/bench/**`, `apps/*/tests/**`, `scenarios/**` sauf `scenarios/rapports/**`, `tools/**`, `cmake/**`, `**/CMakeLists.txt`, `**/*.cmake`, `CMakePresets.json`, `vcpkg.json`, `vcpkg-configuration.json`, `.clang-format`, `.clang-tidy`, `.github/**`, `.claude/**`. Un test (`libs/*/tests/**`, `libs/*/bench/**`, `apps/*/tests/**`, `tools/tests/**`) n'est jamais couvert par une exception.
- Syntaxe des motifs : relatifs à la racine, ancrés ; `**` couvre zéro, un ou plusieurs segments entiers ; `*` et `?` ne franchissent pas `/`.
- Après la porte, ne pas fusionner `main` dans la branche de la tranche : le contrôle compare des états, et ce qui viendrait de `main` compterait comme un changement.

## `hooks/garde_chemins.py` — blocages des agents

```sh
python tools/hooks/garde_chemins.py --role {implementeur,redacteur-tests} [--racine DOSSIER]
```

Hook `PreToolUse` déclaré dans l'en-tête de `.claude/agents/implementeur.md` et `.claude/agents/redacteur-tests.md` (Claude Code 2.1.295 ou plus, dossier exact du dépôt déclaré de confiance). Il lit sur l'entrée standard l'appel d'outil (JSON en UTF-8 : `tool_name`, `tool_input`, `cwd`) et :

- sort avec **0** sans rien écrire si l'appel est autorisé ;
- sort avec **2** et écrit sur la sortie d'erreur une ligne `BLOQUE [<rôle>] <outil> <chemin ou jeton> : <raison>` sinon. Le chemin (ou le jeton de commande) est cité **tel que l'agent l'a écrit** (forme brute, pas ramenée à la racine), caractères non imprimables échappés pour rester sur une ligne ;
- refuse aussi (code 2, ligne `BLOQUE`) dans tous ses cas d'erreur : entrée qui n'est pas de l'UTF-8 ou pas un objet JSON, `tool_name` ou `tool_input` absent ou mal typé (pour **tout** outil), champ de chemin ou de commande manquant, rôle ou arguments invalides (`-h` et `--help` compris), `check_porte2.py` introuvable, exception imprévue. Pour Claude Code, tout autre code non nul laisserait passer l'appel ; `onFailure: block` dans l'en-tête de l'agent couvre le cas où Python ne démarre pas.
- n'écrit jamais rien sur la sortie standard.

| Rôle | Refusé |
|---|---|
| `implementeur` | Write, Edit, NotebookEdit vers un chemin gelé ; commande Bash ou PowerShell dont un jeton de chemin est gelé (même pour lire : utiliser l'outil Read) ; Monitor |
| `redacteur-tests` | Read, Write, Edit, NotebookEdit sous `libs/*/src/` ou `apps/*/src/` ; Grep sur un dossier `src`, dedans, ou sur un de ses ancêtres (racine, `libs`, `apps`, `libs/<x>`, `apps/<x>`), y compris sans chemin ; commande Bash ou PowerShell dont un jeton désigne un tel chemin ; Monitor |

Traitement purement textuel, identique sous Linux et Windows :
- casse ignorée, `\` et `/` équivalents, `..` résolus ; un chemin absolu (`/…`, `C:\…`, `C:/…`, `\\serveur\partage\…`, et `/c/…` à la Git Bash quand la racine est un chemin Windows) est ramené à la racine du dépôt en comparant **segment par segment** (`/depot/biome-autre/x` n'est pas sous `/depot/biome`) ; un chemin hors du dépôt est autorisé ;
- un chemin relatif est résolu par rapport au `cwd` de l'entrée (s'il est absolu, le chemin est d'abord rendu absolu, si bien qu'un `cwd` hors du dépôt n'ouvre pas de passage : `../biome/cmake/x` depuis un dossier voisin est reconnu), à défaut par rapport à la racine ;
- jetons d'une commande : découpage aux blancs et aux caractères `; | & < > ( ) ' " =` et à l'accent grave (pas au `\`) ; le jeton qui suit `python`, `python3` ou `py` (le script lancé) est ignoré, l'interpréteur pouvant être désigné par un chemin Linux ou Windows (`C:\Python\python.exe script.py` : nom de base pris après le dernier `/` ou `\`, sans `.exe`, casse ignorée) ; un jeton est examiné s'il contient `/` ou `\`, ou s'il se termine par `CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`, `vcpkg-configuration.json`, `.clang-format`, `.clang-tidy` ou `.cmake`. C'est une heuristique : un contournement par le shell reste possible, et la CI reste le juge.

Essai à la main (code attendu : 2, puis 0) :

```sh
echo '{"tool_name":"Write","tool_input":{"file_path":"cmake/essai.txt"}}' | python tools/hooks/garde_chemins.py --role implementeur; echo $?
echo '{"tool_name":"Read","tool_input":{"file_path":"README.md"}}' | python tools/hooks/garde_chemins.py --role redacteur-tests; echo $?
```

## `verifier_style.py` — formatage, inclusions, analyse statique

```sh
python tools/verifier_style.py format     [--depot DOSSIER] [--outil EXECUTABLE]
python tools/verifier_style.py inclusions [--depot DOSSIER]
python tools/verifier_style.py tidy       --build DOSSIER [--depot DOSSIER] [--base REVISION] [--outil EXECUTABLE]
```

- `format` : `<outil> --dry-run --Werror` (défaut : l'outil de formatage de Clang trouvé dans le `PATH`) sur tous les fichiers C++ suivis par git (`.cpp`, `.hpp`, `.h`, `.ipp`) hors `sandbox/` ; une ligne `FORMAT <chemin>` par fichier non conforme. La CI désigne la version 18 ; une autre version locale peut formater légèrement autrement.
- `inclusions` : dans les fichiers C++ suivis sous `libs/` et `apps/`, une directive `#include` est interdite si le chemin inclus contient un segment `..`, un segment exactement égal à `src`, ou s'il est absolu ; une ligne `INCLUSION <chemin>:<ligne> <fichier inclus>` par cas.
- `tidy` : `<outil> -p <build> --quiet` (défaut : l'analyseur de Clang trouvé dans le `PATH`) sur les unités de compilation de production (`libs/<b>/src/*.cpp`, `apps/<a>/**.cpp` hors tests) touchées depuis la base de fusion avec `--base` (défaut `origin/main`), arbre de travail compris ; un en-tête modifié fait analyser tous les `.cpp` de sa brique (ou de son application). Aucune unité : `OK`, code 0.
- L'option s'appelle `--outil` pour que le workflow ne nomme les outils de Clang qu'avec leur numéro de version.

## Tests (`tools/tests/`)

Un test ctest par module `test_*.py`, nommé `outils:<module sans test_>` : `ctest --preset debug -R "^outils:"`. Ils configurent et compilent des projets CMake de test (`tools/tests/projets/`) avec les mêmes outils que la compilation principale, et créent des dépôts git de test sous le dossier de build. Le test `outils:style_format` n'est enregistré que si un outil de formatage est trouvé ou désigné (`-DBIOME_CLANG_FORMAT=<outil>`).
