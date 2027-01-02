# Outils

Scripts de contrôle du dépôt (tranche T0.3, « Garde-fous », ajustés par T0.14 et T0.15). Python 3.10 ou plus, bibliothèque standard seulement. Contrat complet : `conception/07 Tranches/T0.3 - Garde-fous.md`, section 1 (interfaces D, E, F), complété par `conception/07 Tranches/T0.14 - Ajustements des agents.md`, section 1 (interfaces E2, F2, A2), et par `conception/07 Tranches/T0.15 - Dette des garde-fous.md`, section 1 (règles A5, S10, S12, S13).

Codes de sortie communs : **0** conforme (ou sans objet), **1** manquement, **2** erreur d'usage ou d'environnement (message `ERREUR …` sur la sortie d'erreur). Les sorties sont en UTF-8 ; chaque ligne utile commence par un préfixe ASCII.

| Script | Rôle | Lancé par |
|---|---|---|
| `check_gate.py` | intégrité de la porte : fichiers gelés, tests disparus | CI (job `integrite`), relecteur, orchestrateur |
| `hooks/guard_paths.py` | blocages des agents `implementeur` et `redacteur-tests` dans Claude Code | Claude Code (hook `PreToolUse` des définitions d'agents) |
| `check_style.py` | formatage, inclusions, analyse statique | CI (jobs `style` et `linux (release)`) |
| `measure_instructions.py` | coût des benchmarks en nombre d'instructions, comparé au commit de la porte | CI (job `integrite`) ; à la main, sous Linux |
| `campaign.py` | campagne sur un ordinateur : compiler, lancer les scénarios de palier, mesurer la vitesse, tenir l'historique, écrire un rapport | à la main, sous Windows ou Linux |
| `tests/` | tests des garde-fous : ces scripts, les modules CMake, les presets et la CI (`outils:<nom>` dans ctest) | `ctest` ; CI (jobs `linux (release)` et `windows`, en Debug) |

## `check_gate.py` — contrôle de la porte (ADR-0041)

```sh
python tools/check_gate.py files    [--repository DOSSIER] [--note CHEMIN | --branch NOM] [--head REVISION]
python tools/check_gate.py commit   [--repository DOSSIER] [--note CHEMIN | --branch NOM] [--head REVISION]
python tools/check_gate.py tests    --gate FICHIER_JSON --head FICHIER_JSON
```

- `files` : lit `porte2_commit` dans la fiche de la tranche à la révision `--head` (défaut `HEAD`), puis `porte2_exceptions` dans la fiche **au commit de la porte**, et liste les fichiers du périmètre gelé changés entre les deux états (`git diff --name-status --no-renames` : un renommage est une suppression et un ajout). Sorties : `VIOLATION <statut> <chemin>` par fichier, triées par chemin, puis une ligne `ECHEC …` (code 1) ; sinon une ligne `OK …` (code 0). Les chemins sont cités tels quels, accents et espaces compris.
- `commit` : écrit seul le hash complet du commit de la porte (pour les scripts de CI) ; rien pour une branche hors tranche.
- `tests` : compare deux sorties de `ctest --show-only=json-v1`. Lignes `DISPARU <nom>` (code 1), `NOUVEAU <nom>` (information), puis une ligne `NOMBRES porte=<n> courant=<m>` (nombre de noms distincts à la porte, puis dans la liste courante), puis `OK …` ou `ECHEC …`.
- Fiche : `--note`, sinon déduite de `--branch`, sinon de la branche courante (`tranche/T0.3-garde-fous` → `conception/07 Tranches/T0.3 - *.md`, fiche unique). HEAD détachée sans `--branch` ni `--note` : erreur (code 2).
- **Branche de tranche** : `tranche/T<palier>.<n>-<nom>`, où `<palier>` et `<n>` sont des nombres et `<nom>` n'est pas vide ; `refs/heads/` est admis devant ; les majuscules comptent. Un nom qui commence par `tranche/`, en majuscules ou en minuscules, sans suivre ce motif (`tranche/T1.1`, `Tranche/T1.1-x`) est **mal formé** : erreur (code 2), pour `files` comme pour `commit`, et le job `integrite` échoue. Tout autre nom (`docs/…`, `exploration/…`, `main`) est une branche hors tranche : `SANS OBJET`, code 0, et le job ne contrôle rien. Un nom vide (`--branch ""`, ou des blancs) n'est pas une branche : erreur (code 2), et le job échoue.
- `--note` vide, fait de blancs, ou qui désigne la racine (`.`) : erreur (code 2) qui cite `--note`.
- `porte2_commit` vide ou absent, valeur qui n'est pas un hash, commit de la porte qui n'est pas un ancêtre de la cible : `ECHEC`, code 1. Révision inconnue, fiche introuvable ou ambiguë, git absent, dossier qui n'est pas un dépôt, JSON illisible, arguments invalides : `ERREUR`, code 2.
- **Périmètre gelé** (`FROZEN_PATTERNS`, seule définition, réutilisée par les blocages et par `check_style.py`) : `libs/*/tests/**`, `libs/*/bench/**`, `apps/*/tests/**`, `scenarios/**` sauf `scenarios/rapports/**`, `tools/**`, `cmake/**`, `**/CMakeLists.txt`, `**/*.cmake`, `CMakePresets.json`, `vcpkg.json`, `vcpkg-configuration.json`, `.clang-format`, `.clang-tidy`, `.github/**`, `.claude/**`. Un test (`libs/*/tests/**`, `libs/*/bench/**`, `apps/*/tests/**`, `tools/tests/**`) n'est jamais couvert par une exception.
- Syntaxe des motifs : relatifs à la racine, ancrés ; `**` couvre zéro, un ou plusieurs segments entiers ; `*` et `?` ne franchissent pas `/`.
- Après la porte, ne pas fusionner `main` dans la branche de la tranche : le contrôle compare des états, et ce qui viendrait de `main` compterait comme un changement.

## `hooks/guard_paths.py` — blocages des agents

```sh
python tools/hooks/guard_paths.py --role {implementeur,redacteur-tests} [--root DOSSIER]
```

Hook `PreToolUse` déclaré dans l'en-tête de `.claude/agents/implementeur.md` et `.claude/agents/redacteur-tests.md` (Claude Code 2.1.295 ou plus, dossier exact du dépôt déclaré de confiance). Il lit sur l'entrée standard l'appel d'outil (JSON en UTF-8 : `tool_name`, `tool_input`, `cwd`) et :

- sort avec **0** sans rien écrire si l'appel est autorisé ;
- sort avec **2** et écrit sur la sortie d'erreur une ligne `BLOQUE [<rôle>] <outil> <chemin ou jeton> : <raison>` sinon. Le chemin (ou le jeton de commande) est cité **tel que l'agent l'a écrit** (forme brute, pas ramenée à la racine), caractères non imprimables échappés pour rester sur une ligne ;
- refuse aussi (code 2, ligne `BLOQUE`) dans tous ses cas d'erreur : entrée qui n'est pas de l'UTF-8 ou pas un objet JSON, `tool_name` ou `tool_input` absent ou mal typé (pour **tout** outil), champ de chemin ou de commande manquant, rôle ou arguments invalides (`-h` et `--help` compris), `check_gate.py` introuvable, exception imprévue. Pour Claude Code, tout autre code non nul laisserait passer l'appel ; `onFailure: block` dans l'en-tête de l'agent couvre le cas où Python ne démarre pas.
- n'écrit jamais rien sur la sortie standard.

| Rôle | Refusé |
|---|---|
| `implementeur` | Write, Edit, NotebookEdit vers un chemin gelé ; commande Bash ou PowerShell dont un jeton de chemin est gelé (même pour lire : utiliser l'outil Read) ; Monitor |
| `redacteur-tests` | Read, Write, Edit, NotebookEdit sous `libs/*/src/` ou `apps/*/src/` ; Grep sur un dossier `src`, dedans, ou sur un de ses ancêtres (racine, `libs`, `apps`, `libs/<x>`, `apps/<x>`), y compris sans chemin ; commande Bash ou PowerShell selon les règles R1 à R3 ci-dessous ; Monitor |
| les deux | chemin du dépôt qui contient un nom court Windows (règle W3 b) |

Traitement purement textuel, identique sous Linux et Windows :
- casse ignorée, `\` et `/` équivalents, `..` résolus ; un chemin absolu (`/…`, `C:\…`, `C:/…`, `\\serveur\partage\…`, et `/c/…` à la Git Bash quand la racine est un chemin Windows) est ramené à la racine du dépôt en comparant **segment par segment** (`/depot/biome-autre/x` n'est pas sous `/depot/biome`) ; un chemin hors du dépôt est autorisé ;
- un chemin relatif est résolu par rapport au `cwd` de l'entrée (s'il est absolu, le chemin est d'abord rendu absolu, si bien qu'un `cwd` hors du dépôt n'ouvre pas de passage : `../biome/cmake/x` depuis un dossier voisin est reconnu), à défaut par rapport à la racine ;
- jetons d'une commande : découpage aux blancs et aux caractères `; | & < > ( ) ' " =` et à l'accent grave (pas au `\`). C'est une heuristique : un contournement par le shell reste possible ; la CI reste le juge pour l'implémenteur, la revue pour le rédacteur.

**Implémenteur, commandes.** Un jeton est examiné s'il contient `/` ou `\`, ou si lui-même ou sa forme sans fins se termine par `CMakeLists.txt`, `CMakePresets.json`, `vcpkg.json`, `vcpkg-configuration.json`, `.clang-format`, `.clang-tidy` ou `.cmake` (casse ignorée). Forme sans fins (règle **S10** de T0.15) : la règle des fins de segments (voir « Fins de segments » plus bas) appliquée au jeton comme à un seul segment, c'est-à-dire suffixe retiré à partir du premier `:` si ce qui le précède n'est pas vide, puis points et espaces finaux retirés : `Set-Content vcpkg.json. x`, `Set-Content CMakeLists.txt::$DATA x`, `type X.CMAKE:zone`, `cat CMakePresets.json.` sont refusés, et la ligne `BLOQUE` cite le mot tel qu'écrit ; `Set-Content notes.txt. x`, `ctest -R "^core:"`, `echo vcpkg.json.bak` ne sont pas examinés. Après `python`, `python3` ou `py`, ou un nom avec version (`python3.12`, `python3.12.exe`, `pythonw3.12` : forme `pythonw?<n>[.<n>]`), désigné aussi par un chemin Linux ou Windows (`C:\Python\python.exe script.py`, nom de base pris après le dernier `/` ou `\`, sans `.exe`, casse ignorée), règle **I1** :
- sont sautées les options simples (`-B`, `-u`, `-I`, `-E`, `-s`, `-OO`, `-Bu`… : forme `-[bBdEiIOPqRsSuv]+`), les options de version du lanceur `py` (`-3`, `-3.12`, `-3.12-64` ; pour `py` seulement), et `-W` et `-X` avec leur argument, séparé (`-W ignore`, `-X utf8`) ou collé (`-Wignore`, `-Xutf8`) ;
- le premier jeton qui suit est le script, ignoré ; toute autre option (`-c`, `-m`, `-Bc`, `--version`…) est elle-même le jeton ignoré, et les jetons suivants sont examinés (`python -B -c "open('vcpkg.json','w')"` reste refusé) ;
- refus par défaut : l'argument de `-W` ou `-X`, et ce qui lui est collé par `=` (`-X pycache_prefix=cmake/x`), n'est jamais pris pour le script ; il est examiné comme un jeton ordinaire.

**Rédacteur de tests, commandes** (refus si l'une des règles refuse ; ordre d'évaluation : les jetons dans l'ordre de la commande, chacun suivi de sa partie `<révision>:<chemin>`, puis R3 ; la ligne `BLOQUE` cite le premier jeton en cause, à défaut le nom de la recherche) :
- **R1 — tous les jetons** : chaque jeton (y compris le script qui suit un interpréteur) est ramené au dépôt par rapport au `cwd`, à défaut à la racine ; refus s'il désigne un dossier `src`, son contenu ou un ancêtre (racine, `libs`, `apps`, `libs/<x>`, `apps/<x>`). Exemples refusés : `ls libs`, `grep -rn version .`, `find . -name "*.hpp"`, `grep -rn version ..` depuis `libs/core/tests`, `grep -rn version core` depuis `libs` (tous les jetons y désignent `libs/<x>`).
- **R2 — forme `<révision>:<chemin>`** : pour un jeton qui contient `:`, la partie qui suit le premier `:` (si elle n'est pas vide) est ramenée **à la fois** depuis la racine et depuis le `cwd` ; refus si l'une désigne un tel chemin ; le jeton entier est cité. Refusés : `git show HEAD:libs/core/src/version.cpp`, `git cat-file -p main:libs/core/src/version.cpp`, `git show HEAD:libs`, `git show HEAD:./src/version.cpp` depuis `libs/core`. Une partie vide (`ctest -R "^core:"`) est ignorée.
- **R3 — recherche récursive implicite** : un segment de la commande (coupée à `; | & ( )`, à l'accent grave et aux fins de ligne) qui est une recherche récursive (`rg`, `ag`, `ack`, `ack-grep` ; `grep`, `egrep`, `fgrep` avec `-r`, `-R`, `--recursive`, `--dereference-recursive` ou `recurse` ; `git grep` ; `git show`, `git diff` sans option « noms seuls » `--stat`, `--shortstat`, `--numstat`, `--name-only`, `--name-status` ; `git log` avec `-p`, `--patch`, `-u` ou une variante `--patch-with-stat`, `-U<n>`, `--unified`, `--word-diff`, `--color-words`, `--cc` ; règle **A5** de T0.15 : une option « noms seuls » ne compte plus si une de ces options de contenu est aussi dans le segment, pour `show`, `diff` et `log` : `git log -p --stat`, `git log -p --shortstat`, `git show --stat -p HEAD`, `git diff --numstat -U5` sont des recherches, `git show --stat HEAD`, `git diff --stat`, `git log --stat -5` n'en sont pas) et dont aucun jeton ne contient `/` ni `\` (pour git, voir le point suivant) vise le dossier courant : refus si le `cwd` (à défaut la racine) est un dossier `src`, dedans ou un ancêtre. La sous-commande de git est le premier jeton qui suit `git` parmi `grep`, `show`, `diff`, `log`, même après des options (`git -c a=b grep x`, `git --no-pager diff`, `git stash show`) ; `git log -L …` compte aussi comme une lecture de contenu. Un programme désigné par un chemin (`/usr/bin/grep -r x`) est reconnu par son nom de base ; son propre chemin ne rend pas la recherche explicite.
- **R3, sous-commandes de git** (consigne R1 après la revue de T0.14) : un jeton qui contient `/` ne suffit pas, car une révision en contient souvent (`origin/main`, `tranche/T0.3-garde-fous`). Seul compte comme dossier précis :
  - un chemin écrit **après `--`** : il en faut au moins un, et chacun contient `/` ou `\`, sans motif (`*`, `?`, `[`) et sans « magie » de git (jeton qui commence par `:`, comme `:/` ou `:(top)`) ;
  - ou, sans `--`, la forme `<révision>:<chemin>` (chemin non vide) pour **chaque** argument de la sous-commande (options et valeurs collées par `=` mises à part ; pour `git grep`, le premier argument, le motif, aussi).

  Avec `--full-diff` (consigne R9 après la contre-revue), la recherche n'est jamais explicite : git affiche alors le diff entier des commits retenus, au-delà des chemins écrits après `--` (`git log -p --full-diff -- libs/core/tests/` est refusé, raison « retirer --full-diff »). Ce conseil n'est donné que si `--full-diff` suit la sous-commande en cause, dans son segment, et qu'elle serait explicite sans lui (règle **S13** de T0.15) ; sinon, la raison donne le conseil général (dossier précis après `--`, ou `<révision>:<chemin>`) : `git log -p --full-diff` (pas de dossier précis), `git log --full-diff --oneline -- tools/tests/; git show HEAD` (la sous-commande en cause est `git show`).

  `git show`, `git diff` et `git log` ne se limitent pas au dossier courant : sans dossier précis, ils sont jugés comme lancés depuis la racine, donc **toujours refusés**, quel que soit le `cwd` (même `libs/core/tests` ou un dossier hors du dépôt). `git grep` reste jugé depuis le dossier courant, sauf avec un jeton qui commence par `:` (`:/` vise la racine). Refusés depuis la racine comme depuis `libs/core/tests` : `git log -p origin/main`, `git diff origin/main`, `git show tranche/T0.3-garde-fous`, `git log -p -- ':/libs/core/src'`. Autorisés : `git diff origin/main -- libs/core/tests/`, `git show HEAD:libs/core/include/alife/core/version.hpp`, `git grep -n version HEAD:libs/core/include`.
- Façon de travailler : viser un dossier précis **écrit avec un `/`** (`grep -rn version libs/core/include`, `./tests` depuis `libs/core`) ; avec `git show`, `git diff`, `git log -p` et `git grep`, toujours `-- <dossier précis>` après la révision, même quand elle contient un `/` (`git diff origin/main -- libs/core/tests/`, `git grep version -- libs/core/include`), ou un fichier précis par `<révision>:<chemin>` ; préférer l'outil Grep sur un dossier précis. Ne jamais écrire la racine du dépôt en entier : `cd <racine> && …`, `git -C <racine> …`, `Set-Location <racine>; …` sont refusés (la racine est un ancêtre des sources), avec une raison propre à ce cas (consigne R11 après la contre-revue) : « la commande cite la racine du dépôt […] ; ne pas écrire la racine […] : utiliser des chemins relatifs au dossier courant » ; lancer les commandes depuis le dossier courant, avec des chemins relatifs vers un dossier précis.

**Formes de chemin Windows, deux rôles** (dans `path_in_repository`, pour le chemin, le `cwd` et chaque forme de la racine ; sans lecture du disque) :
- **W1 — préfixes** : `\\?\X:…` et `\\.\X:…` deviennent `X:…` ; `\\?\UNC\hôte\partage\…` (et, par prudence, `\\.\UNC\…`, `UNC` en toute casse) devient `\\hôte\partage\…` ; mêmes formes avec `/`.
- **W2 — partages administratifs** : `\\<hôte>\<lettre>$\reste` devient `<lettre>:\reste`, quel que soit l'hôte (`localhost`, `127.0.0.1`, un nom de machine) ; un autre partage reste hors du dépôt.
- **Fins de segments** (consigne R3 après la revue de T0.14), après W1 et avant W2 : dans chaque segment autre que `.` et `..` (lettre de lecteur `X:` mise à part), le suffixe de flux NTFS est retiré (`::$DATA`, `:$DATA`, `:<nom>:<type>`, `:<nom>` : tout ce qui suit le premier `:` quand ce qui le précède n'est pas vide), puis les points et espaces finaux ; un segment fait seulement de points et d'espaces (`...`) reste tel quel. Windows lit `C:\depot\biome\CMakeLists.txt.`, `vcpkg.json ` (espace final), `vcpkg.json::$DATA`, `.github.\workflows\ci.yml` ou `libs\core\src.\version.cpp` comme les fichiers sans ces fins : tous sont refusés. Le chemin est jugé sous les deux formes, avec et sans ce retrait (sous Linux, `x.` et `x` sont deux fichiers) : refus si l'une est interdite. La règle, plus large que celle de Windows (point final de chaque segment, points et espaces finaux du dernier), ne donne que des refus en trop.
- **W3 — noms courts** (forme `1 à 6 caractères~chiffres[.0 à 3 caractères]`, par exemple `BIOME~1`, `VERSIO~1.CPP` ; un espace avant `~` est admis, refus par défaut) : (a) un segment du chemin et le segment de la racine se correspondent s'ils sont égaux ou si l'un est un nom court qui abrège l'autre (début du nom long, mis en majuscules, sans espaces ni points), dans un sens ou dans l'autre, racine écrite en nom court comprise ; (b) un chemin ramené au dépôt qui contient un nom court est refusé, raison « nom court Windows dans le dépôt : écrire le chemin en entier », pour Write, Edit, NotebookEdit, pour le rédacteur aussi Read et le `path` de Grep, pour un jeton de commande qui contient `/` ou `\` et pour la partie `<révision>:<chemin>` d'un jeton du rédacteur ; jamais pour un jeton nu (`HEAD~1`). Pour un jeton de commande (consigne R8 après la contre-revue de T0.14, règle **S12** de T0.15), W3 (b) juge deux formes : la forme sans retrait des fins de segments, et la forme avec ce retrait dans laquelle chaque segment coupé par un `:` dont le suffixe ne contient pas de `$` est gardé tel qu'écrit. `git show HEAD~1:tools/tests/common.py` passe (le segment `HEAD~1:tools` est gardé ; sans cela, il deviendrait `HEAD~1`, pris pour un nom court), mais `echo x > C:\depot\biome\a:b\..\VCPKG~1.JSO.` est refusé (le faux segment `a:b` est gardé, le point final de `VCPKG~1.JSO.` est retiré, le nom court est reconnu) ; pour le rédacteur, la partie qui suit le `:` reste jugée à part (`git show HEAD:libs/X~1/a` reste refusé). Refus par défaut : si un suffixe coupé contient `$` (flux typé : `::$DATA`, `:$DATA`, `:$I30:$INDEX_ALLOCATION`), la forme avec retrait de toutes les fins est jugée en plus, comme en T0.14 (`echo x > C:\depot\biome\VCPKG~1.JSO::$DATA` reste refusé). Les champs de chemin des outils (Read, Write, Edit, NotebookEdit, `path` de Grep) ne sont pas concernés : les deux formes y restent jugées.

**Limites assumées** (aucun test ne les fige, sauf mention ; la CI reste le juge pour l'implémenteur, la revue pour le rédacteur) : motifs de fichiers non protégés (`grep -r x *`) ; lectures de tout le dépôt par des chemins détournés, non refusées : `git ls-files | xargs grep -n x` (y compris `git ls-files '*.hpp' | xargs grep …`, qui atteint les en-têtes privés de `src/`), `git ls-files -z | xargs -0 cat`, `git archive HEAD | tar -xOf -`, `git format-patch --stdout`, `git whatchanged -p`, `git reflog -p` ; options de contenu absentes de la liste de R3 et de A5 (reprise de T0.14), si bien que `git show`, `git diff` ou `git log` passent sans dossier précis alors que git affiche les patchs : `--binary` (qui implique `--patch`, même avec une option « noms seuls » : `git show --stat --binary HEAD`), les options courtes groupées (`-pW`, `-pu` : seul `-p` isolé est reconnu ; `git log -pW`, `git show --stat -pW HEAD`), et les options de patch des fusions `-c`, `--dd`, `--remerge-diff` (`git log -c`, `git log --dd`, `git log --remerge-diff` ; `--cc`, lui, est dans la liste) ; la règle ne change pas dans T0.15 (**dette**, revue de T0.15) ; variables, sous-shells et expansions du shell (`$HOME`, `$(…)`, accolades `libs/core/{src,tests}/`, échappement `sr\c`), que le blocage voit telles qu'écrites, avant le shell ; `cd` dans la commande ; motif de recherche qui contient `/` (pris pour un dossier explicite : `grep -r "a/b"` n'est pas jugé par R3) ; `git cat-file -p <hash d'objet>` ; chaînes PowerShell (`Get-ChildItem -Recurse | Select-String`) ; `find` sans dossier (non traité comme une recherche par R3 ; il ne lit pas les contenus sans `-exec`) ; chemins `\\?\Volume{…}` et `\\?\GLOBALROOT\…` ; partages réseau non administratifs vers la machine elle-même ; liens créés par l'agent ; dans une commande, un nom court dans un segment coupé par un flux nommé sans `$` (`C:\depot\biome\VCPKG~1.JSO:zone`), non jugé par W3 (b) (consigne R8 et règle S12 : un tel segment est gardé tel qu'écrit ; un tel flux ne change pas le fichier tel que git le voit) ; pour l'implémenteur, un mot nu en forme de nom court (`Set-Content VCPKG~1.JSO x`), non examiné, comme tout mot nu en forme de nom court (`HEAD~1` doit rester admis), et un mot nu relatif à un lecteur (`C:vcpkg.json.`), dont la forme sans fins (`C`) n'est pas un nom protégé. Refus en trop acceptés : la racine du dépôt écrite en entier par le rédacteur (`cd /depot/biome && ctest --preset debug`, `git -C <racine> status`, `Set-Location C:\depot\biome; ctest …`) : c'est un ancêtre des sources ; utiliser des chemins relatifs au dossier courant ; `git show`, `git diff`, `git log -p` sans `--` suivi d'un dossier précis, même depuis `libs/core/tests` ou hors du dépôt, et un chemin après `--` sans `/` (`git diff -- tests` : écrire `tests/` ou `./tests`), avec un motif (`'*.cpp'`) ou « magique » (`:/x`) ; la forme `:<chemin>` de l'index (`git show :libs/core/include/x.hpp`) ; un argument de `git show` qui n'est pas de la forme `<révision>:<chemin>` à côté d'un qui l'est ; une révision qui contient un `/` et un `~<n>`, lue comme un nom court (`git diff origin/main~1 -- libs/core/tests/`, pour les deux rôles) : écrire `main~1` ou `origin/main^` ; `--full-diff` avec une sous-commande de git, même avec `<révision>:<chemin>` (`git show --full-diff HEAD:libs/core/include/x.hpp`) : le retirer ; un mot de commande égal à `libs`, `apps` ou `.` ; un dossier écrit sans `/` ; tout mot depuis `libs` ou `apps` ; un argument de commande git égal à `grep`, `show`, `diff` ou `log` (`git commit -m diff`) ; une option de l'interpréteur non reconnue par I1 (`-V:3.12`, `--`), qui devient le jeton ignoré et fait examiner le script ; un chemin Linux dont un segment a la forme d'un nom court ; un chemin Linux dont un segment se termine par un point ou une espace, ou contient `:` (`src.`, `a:b`), jugé aussi sans ces fins ; `git show -s` ou `--no-patch` sans dossier précis (non reconnues comme « noms seuls »).

Essai à la main (codes attendus : 2, 0, puis 2 et 0 pour les deux commandes du rédacteur) :

```sh
echo '{"tool_name":"Write","tool_input":{"file_path":"cmake/essai.txt"}}' | python tools/hooks/guard_paths.py --role implementeur; echo $?
echo '{"tool_name":"Read","tool_input":{"file_path":"README.md"}}' | python tools/hooks/guard_paths.py --role redacteur-tests; echo $?
echo '{"tool_name":"Bash","tool_input":{"command":"grep -rn version libs"}}' | python tools/hooks/guard_paths.py --role redacteur-tests; echo $?
echo '{"tool_name":"Bash","tool_input":{"command":"grep -rn version libs/core/include"}}' | python tools/hooks/guard_paths.py --role redacteur-tests; echo $?
```

## `check_style.py` — formatage, inclusions, analyse statique

```sh
python tools/check_style.py format     [--repository DOSSIER] [--tool EXECUTABLE]
python tools/check_style.py includes   [--repository DOSSIER]
python tools/check_style.py tidy       --build DOSSIER [--repository DOSSIER] [--base REVISION] [--tool EXECUTABLE]
```

- `format` : contrôle d'abord les réglages (T0.14, interface F2) : un fichier suivi nommé `.clang-format`, `_clang-format`, `.clang-tidy` ou `_clang-tidy` (casse ignorée) hors de `sandbox/` (casse ignorée), autre que `.clang-format` et `.clang-tidy` à la racine (casse exacte), pourrait désactiver une vérification en silence : une ligne `REGLAGES <chemin>` par fichier (triées), puis une ligne `ECHEC …`, toutes sur la sortie standard, code 1, sans chercher ni lancer l'outil. Sinon, `<outil> --dry-run --Werror` (défaut : l'outil de formatage de Clang trouvé dans le `PATH`) sur tous les fichiers C++ suivis par git (`.cpp`, `.hpp`, `.h`, `.ipp`) hors `sandbox/` ; une ligne `FORMAT <chemin>` par fichier non conforme. La CI désigne la version 18 ; une autre version locale peut formater légèrement autrement.
- `includes` : dans les fichiers C++ suivis sous `libs/` et `apps/`, une directive `#include` est interdite si le chemin inclus contient un segment `..`, un segment exactement égal à `src`, ou s'il est absolu ; une ligne `INCLUSION <chemin>:<ligne> <fichier inclus>` par cas.
- `tidy` : `<outil> -p <build> --quiet` (défaut : l'analyseur de Clang trouvé dans le `PATH`) sur les unités de compilation de production (`libs/<b>/src/*.cpp`, `apps/<a>/**.cpp` hors tests) touchées depuis la base de fusion avec `--base` (défaut `origin/main`), arbre de travail compris ; un en-tête modifié fait analyser tous les `.cpp` de sa brique (ou de son application). Aucune unité : `OK`, code 0.
- L'option s'appelle `--tool` pour que le workflow ne nomme les outils de Clang qu'avec leur numéro de version.

## `measure_instructions.py` — coût des benchmarks (ADR-0047)

```sh
python tools/measure_instructions.py measure --build DOSSIER --output FICHIER_JSON [--valgrind EXECUTABLE]
python tools/measure_instructions.py compare --base FICHIER_JSON --head FICHIER_JSON [--threshold POURCENT]
```

Contrat complet : en-tête du script, et `conception/07 Tranches/T0.8 - Index spatial et topologie.md`, section 1 (interfaces B, M, G). `measure` demande Valgrind 3.22 ou plus, donc Linux ; `compare` marche partout.

- `measure` : lance un par un, sous Cachegrind, les cas de chaque benchmark construit (`libs/<brique>/alife_<brique>_bench`, option `-DBIOME_BUILD_BENCHMARKS=ON`) et compte les instructions de leur zone mesurée. Une ligne `COMPTE <brique>:<cas> : <instructions>` ou `NON MESURE <brique>:<cas> : <raison>` par cas (`<brique>:*` si la liste des cas ne s'obtient pas). Code 0 même si des cas n'ont pas été mesurés : c'est `compare` qui juge. Un cas est refusé si le programme échoue, dépasse 600 s ou compte moins d'un million d'instructions (zone vide, ou calcul supprimé par le compilateur). Si le programme a échoué, la raison donne son code de sortie et la dernière ligne qu'il a écrite, sans compter le bilan de Catch2 : le plus souvent, le message de l'exception ou les valeurs comparées.
- `compare` : une ligne par cas, dans l'ordre des noms, puis `OK …` (code 0) ou `ECHEC …` (code 1).

| Préfixe | Cas | Manquement |
|---|---|---|
| `MESURE` | mesuré des deux côtés, hausse d'au plus 10 % (`--threshold`), ou baisse | non |
| `HAUSSE` | hausse de plus de 10 % | oui |
| `SANS BASE` | mesuré à la tête seulement : benchmark nouveau, ou en échec à la porte (squelette, panne) ; dans ce second cas, la ligne se termine par `(base non mesurée : <raison>)`, à lire : le coût n'a pas été comparé | non |
| `NON MESURE` | la tête n'a pas pu être mesurée | oui |
| `DISPARU` | connu à la porte, mesuré ou non, et absent de la tête | oui |

Si aucun cas n'est mesuré des deux côtés, c'est aussi un manquement : rien n'a été comparé.

- **En CI**, le job `integrite` mesure le commit de la porte puis la tête, sur la même machine.
- **Hausse voulue** : elle s'annonce à la porte et demande deux changements.
  1. Avant la porte, le rédacteur de tests ajoute le `--threshold` relevé à la commande `compare`, dans `COMMANDS` de `tools/tests/test_mesure_instructions.py` et dans `INTEGRITY_STEPS` de `tools/tests/test_ci_conditions.py` (le workflow conforme) : C19 compare l'étape de CI mot à mot, et un test ne peut pas être une exception.
  2. Après la porte, `ci.yml`, déclaré dans `porte2_exceptions`, reçoit le même `--threshold`. D'ici là, `outils:mesure_instructions` échoue.

  La tranche suivante remet le seuil à 10 % de la même façon, dans les deux tests puis dans `ci.yml`.
- **Ne comparer que deux mesures de la même machine et du même compilateur** : d'un processeur à l'autre, le compte d'un même programme peut changer de plusieurs pour cent.
- Essai à la main : `cmake --preset bench && cmake --build --preset bench`, puis `measure --build build/bench --output mesures.json`.

## `campaign.py` — campagne sur un ordinateur (ADR-0052)

```sh
python tools/campaign.py [--output DOSSIER]
```

Contrat complet : en-tête du script. Avant la première : `README.md` à la racine, « Préparer un ordinateur Windows ».

1. **Lancer** depuis le dossier `biome`, dans un terminal (PowerShell ou Git Bash) qui reste ouvert. Sur un portable, brancher le secteur. Ne pas se servir de l'ordinateur pendant l'étape « vitesse » : les temps en dépendent. Une seule campagne à la fois : sinon, des temps peuvent manquer dans l'historique. **La première fois**, la compilation des dépendances est longue : régler avant la mise en veille de Windows sur « Jamais », laisser le capot ouvert, et rétablir le réglage après.
2. **Ne pas toucher au dépôt** de la ligne `ETAPE compilation` jusqu'à la fin, sinon la campagne finit « à regarder » et ses temps ne servent pas de référence. Modifier une note de `conception/` est permis. Sont vus comme un changement, même s'ils ne changent rien à ce qui est mesuré : tout nouveau commit, fût-il de notes seules, et un fichier que la commande crée dans le dépôt (`python tools/campaign.py > campagne.txt`).
3. **Attendre.** Une ligne `ETAPE …` dit où il en est. Ctrl-C arrête proprement : ce qui est fait est dans le rapport.
4. **Lire** le rapport, dont le chemin s'affiche à la fin : `runs/campaigns/<date>/report.md`. Sa première ligne dit « conforme » ou « à regarder » ; dans le second cas, la liste suit.

| Fichier, sous `runs/campaigns/` | Contenu |
|---|---|
| `<date>/report.md` | le rapport |
| `<date>/scenarios/` | les résultats complets de chaque scénario (`apps/headless/README.md`) |
| `<date>/log.txt` | tout ce que les programmes ont affiché, compilation comprise |
| `history.csv` | une ligne par campagne et par nombre de threads, temps en millisecondes entières |

- **Lire la vitesse.** Le meilleur temps de cinq lancements ; le temps médian, à côté, dit si l'ordinateur était tranquille. Le **gain** dit combien de fois on va plus vite avec plusieurs threads. Il reste loin du nombre de threads : une partie du calcul se fait dans un seul, et deux threads d'un même cœur se partagent ce cœur.
- **Ralentissement** : signalé au-delà de 10 % (10 % juste ne l'est pas), par rapport au meilleur temps des trois premières campagnes du même ordinateur et du même compilateur. C'est un signal, pas un échec : relancer une campagne avant de conclure. S'il se confirme, `measure_instructions.py` (sous Linux) dit quelle brique coûte plus cher.
- **Regarder `history.csv` dans un tableur** : l'importer dans Google Sheets (*Fichier* > *Importer*), qui travaille sur une copie. Excel en français, par un double-clic, met tout dans la première colonne (`libs/metrics/README.md`). **Ne jamais réenregistrer ce fichier** : l'ordre de ses lignes compte. Trié du plus récent au plus ancien, il se lit encore, mais les « trois premières campagnes » ne sont plus les mêmes, et un ralentissement peut disparaître sans un mot.
- **Repartir de zéro**, quand un ralentissement est accepté : renommer `history.csv`.
- **`--output` vers un dossier du dépôt** : le choisir parmi ceux que git ignore, comme `runs/`. Ailleurs, les résultats de la première campagne sont des fichiers nouveaux pour git : toutes les suivantes sont « modifiées », et ne servent jamais de référence.
- **`history.csv.<date>.tmp`** : reste d'une campagne arrêtée brutalement pendant qu'elle écrivait l'historique. Rien ne l'efface ; on peut le supprimer.
- **`runs/` n'est pas dans git** : l'historique ne vit que sur cet ordinateur. Le garder avant de supprimer ce dossier.
- **Un état final différent de la référence** : `scenarios/README.md`, « États de référence ».

## Tests (`tools/tests/`)

Un test ctest par module `test_*.py`, nommé `outils:<module sans test_>`, avec l'étiquette `tools`. Ils configurent et compilent des projets CMake de test (`tools/tests/projects/`) avec les mêmes outils que la compilation principale, et créent des dépôts git de test sous le dossier de build. Le test `outils:style_format` n'est enregistré que si un outil de formatage est trouvé ou désigné (`-DBIOME_CLANG_FORMAT=<outil>`).

Durée et délais : `conception/06 Décisions/ADR-0045 Sobriété et durée des tests.md` et `conception/07 Tranches/T0.17 - Durée des tests.md`, section 1.

| Besoin | Linux | Windows |
|---|---|---|
| Tous les jours : tout, sauf les garde-fous | `ctest --preset debug -LE tools` | `ctest --preset win-debug -LE tools` |
| Garde-fous seuls | `ctest --preset debug -R "^outils:"` | `ctest --preset win-debug -R "^outils:"` |
| Tous les tests | `ctest --preset debug` | `ctest --preset win-debug` |

- **Quand lancer les garde-fous en local** : une fois, dans une seule configuration, avant de rendre un travail qui touche `tools/`, `cmake/`, un `CMakeLists.txt`, `CMakePresets.json`, `.github/`, `.claude/` ou `conception/_gabarits/`, et avant chaque porte et chaque PR. Sinon, la commande de tous les jours suffit : la CI les relance. `cmake --workflow --preset debug` lance tous les tests.
- **En CI**, ils tournent une fois par plateforme : job `linux (release)`, et job `windows` en Debug. Ailleurs, `-LE '^tools$'` les écarte de l'exécution. Ils restent enregistrés dans chaque configuration, et aucun preset ne porte de filtre : le job `integrite` compare la liste complète du preset `release`.
- **Piège** : deux options `-LE` ne s'additionnent pas. Un test n'est retiré que s'il correspond à toutes : `-LE tools -LE non_compilation` ne retire plus rien. Écrire `-LE "tools|non_compilation"`.
- **Quatre tests à la fois** dans tous les presets (`test-base`, dans `CMakePresets.json`) ; `-j <n>` l'emporte sur la ligne de commande (`-j 1` : un par un).

Chaque test a une limite de temps (propriété `TIMEOUT` de ctest), qui arrête un test bloqué et le marque `***Timeout`. Le module `outils:durees` vérifie qu'aucun test n'en est dépourvu.

| Tests | Limite | Où elle est fixée |
|---|---|---|
| Cas d'une brique | 60 s, ou la valeur de `TEST_TIMEOUT` | `cmake/AlifeBrick.cmake` ; `libs/<brique>/CMakeLists.txt` |
| Essais de compilation de `core` | 300 s | `libs/core/CMakeLists.txt` |
| Garde-fous | 1200 s | `tools/tests/CMakeLists.txt` |

Une brique qui a un test long légitime demande plus dans sa déclaration, avant la porte de sa tranche : `alife_add_brick(<nom> LAYER <n> TEST_TIMEOUT <secondes> DEPENDS …)`, entier de 1 à 600 sans zéro de tête. Toute autre valeur arrête la configuration avec le code `[ALIFE-TEST-TIMEOUT]`. Au-delà de 600 s, le test relève de l'étage nocturne. Les limites des essais de compilation et des garde-fous restent au-dessus de leurs délais internes (240 s et 900 s), sinon le message clair du test serait perdu.
