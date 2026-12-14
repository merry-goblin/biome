---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-13
---
# Hooks de Claude Code (référence d'outil pour T0.3)

Fiche demandée par le point ouvert QO1 de [[T0.3 - Garde-fous]] (interface E, section J). Elle porte sur un outil, pas sur un modèle scientifique : les « valeurs » sont des noms de champs, des codes de sortie et des comportements documentés. Toutes les pages ont été consultées le **2026-12-13**. La documentation évolue vite (versions 2.1.x publiées presque chaque jour) : ce qui suit vaut pour la documentation à cette date.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | « Create custom subagents », sections *Define hooks for subagents* › *Hooks in subagent frontmatter*, *Supported frontmatter fields*, *Let subagents spawn their own subagents* | documentation officielle | https://code.claude.com/docs/en/sub-agents |
| S2 | « Hooks reference », sections *Configuration* (*Hook locations*, *Matcher patterns*), *Hook handler fields* (*Command hook fields*, exec form / shell form, path placeholders), *Common input fields*, *Exit codes*, *PreToolUse* (*PreToolUse input*, *PreToolUse decision control*), *Hooks in skills and agents* | documentation officielle | https://code.claude.com/docs/en/hooks |
| S3 | « Tools reference », tableau des outils intégrés, *PowerShell tool* | documentation officielle | https://code.claude.com/docs/en/tools-reference |
| S4 | « Agent SDK reference – TypeScript », section *Tool Input Types* (NotebookEdit, Read, Write, Edit, Glob, Grep) | documentation officielle | https://code.claude.com/docs/en/agent-sdk/typescript.md |
| S5 | CHANGELOG de Claude Code (versions 2.0.10 à 2.1.346) | journal officiel | https://raw.githubusercontent.com/anthropics/claude-code/main/CHANGELOG.md |
| S6 | Issue GitHub #83877, « Docs: hooks reference doesn't document the format of tool_input.file_path… » (observé en 2.1.221) | **non officiel** (rapport d'utilisateur) | https://github.com/anthropics/claude-code/issues/83877 |
| S7 | Issue GitHub #54640, « Hook command on Windows: backslashes in absolute paths are shell-mangled » (2.1.123, ouverte) | **non officiel** (rapport d'utilisateur) | https://github.com/anthropics/claude-code/issues/54640 |

Citations brèves : une par source au plus, le reste est reformulé.

## 1. Hooks dans l'en-tête d'un sous-agent

**Réponse.**
- Oui : une définition `.claude/agents/<nom>.md` accepte une clé `hooks` dans son en-tête YAML (champ facultatif du tableau des champs, décrit comme « hooks de cycle de vie propres à ce sous-agent »). S1 : hooks d'en-tête qui s'exécutent « only while that subagent is active ». S2 précise que Claude Code les installe au lancement du sous-agent et les retire quand il se termine.
- Portée : ils ne s'appliquent qu'aux appels d'outils de ce sous-agent. Ils se déclenchent quand l'agent est lancé comme sous-agent par l'outil `Agent` ou par une mention `@`, et aussi quand il sert d'agent principal (`--agent` ou réglage `agent`) ; dans ce dernier cas ils s'ajoutent à ceux de `settings.json` (S1).
- À l'inverse, les hooks de `settings.json` (projet, utilisateur, politique gérée, plugins) s'appliquent aussi dans les sous-agents, l'entrée portant alors `agent_id` et `agent_type` (S2, *Hook locations*).
- Événements cités comme les plus courants pour un sous-agent : `PreToolUse`, `PostToolUse` (filtre = nom de l'outil) et `Stop` (converti en `SubagentStop`) (S1).
- Exception : les sous-agents fournis par un **plugin** ignorent `hooks` (S1). Sans effet pour Biome (agents du projet).
- Syntaxe : trois niveaux, `hooks` › événement › liste de groupes `{matcher, hooks: [gestionnaires]}` ; gestionnaire `type: command` avec le champ **`command`** (S1, S2). Exemple de S2 (section *Hooks in skills and agents*), recopié :

```yaml
---
name: secure-operations
description: Perform operations with security checks
hooks:
  PreToolUse:
    - matcher: "Bash"
      hooks:
        - type: command
          command: '"${CLAUDE_PROJECT_DIR}"/scripts/security-check.sh'
---
```

- Filtre `matcher` (S2, *Matcher patterns*) : `"*"`, `""` ou **absent** = tous les appels ; lettres, chiffres, `_`, `-`, espaces, `,` et `|` seuls = liste de noms exacts (`Edit|Write`) ; tout autre caractère = expression régulière JavaScript **non ancrée** (`Edit.*` attrape aussi `NotebookEdit`).
- Autres champs utiles d'un gestionnaire `command` (S2) : `args` (forme « exec », sans shell), `shell` (`bash` ou `powershell`), `timeout` (secondes, 600 par défaut), `if` (règle de permission), `onFailure` (`continue` ou `block`, Claude Code ≥ 2.1.295).
- Version minimale : prise en charge des hooks dans l'en-tête des agents ajoutée en **2.1.0** (S5 : « Added hooks support to agent frontmatter »). La page S1 n'indique pas de version.

**Statut : vérifié** (S1, S2, S5).

## 2. Entrée standard d'un hook `PreToolUse`

**Réponse.** Un objet JSON. Champs communs (S2, *Common input fields*) : `session_id`, `prompt_id`, `transcript_path`, **`cwd`**, `scratchpad_dir`, `permission_mode`, `effort`, `hook_event_name` ; dans un sous-agent, en plus, `agent_id` et `agent_type` (ajoutés en 2.1.69, S5). Champs propres à `PreToolUse` : **`tool_name`**, **`tool_input`**, `tool_use_id` (S2, *PreToolUse input* ; `tool_use_id` ajouté en 2.0.43, S5). `cwd` figure dans les champs communs : il est présent, pas facultatif. Exemple de S2 (Bash) :

```json
{"session_id": "abc123", "transcript_path": "…", "cwd": "/home/user/my-project",
 "permission_mode": "default", "hook_event_name": "PreToolUse", "tool_name": "Bash",
 "tool_input": {"command": "npm test", "description": "Run test suite", "timeout": 120000, "run_in_background": false},
 "tool_use_id": "toolu_01ABC123..."}
```

Champs de `tool_input` par outil :

| Outil | Champ de chemin ou de commande | Autres champs | Source |
|---|---|---|---|
| Read | `file_path` (absolu) | `offset`, `limit` (+ `pages`, `allow_large` dans S4) | S2, S4 |
| Write | `file_path` (absolu) | `content` | S2, S4 |
| Edit | `file_path` (absolu) | `old_string`, `new_string`, `replace_all` | S2, S4 |
| NotebookEdit | `notebook_path` | `cell_id`, `new_source`, `cell_type`, `edit_mode` | S4 (champ `notebook_path: string`) ; absent de S2 |
| Grep | `path` (facultatif, fichier ou dossier) | `pattern`, `glob`, `type`, `output_mode`, `-i`, `-n`, `-A`/`-B`/`-C`, `multiline`, `head_limit`… | S2, S4 |
| Glob | `path` (facultatif, défaut : dossier courant) | `pattern` | S2, S4 |
| Bash | `command` | `description`, `timeout`, `run_in_background` | S2 |
| PowerShell | `command` | `description`, `timeout`, `run_in_background` | S2 |
| Monitor | entrée propre (nom du champ de commande non documenté) | — | S2, *Matcher patterns* |

- Chemins absolus : correction 2.1.89 (S5) — « hooks reçoivent `file_path` en chemin absolu pour Write/Edit/Read ». Le texte de S2 décrit `file_path` comme « Absolute path ».
- **MultiEdit** : n'apparaît ni dans la liste des outils (S3), ni dans les outils filtrables par `PreToolUse` (S2), ni dans les types d'entrée du SDK (S4). Aucune ligne du CHANGELOG consulté ne le mentionne (ni ajout ni retrait). Des rapports d'utilisateurs (non officiels, non consultés en entier) le disent absent depuis la 2.0.8. Conclusion : **l'outil n'existe plus** dans la version documentée ; la date exacte de retrait n'est pas sourcée officiellement.
- Nouveaux outils qui exécutent des commandes : **PowerShell** (S3 : « Executes PowerShell commands natively. ») — activé d'office sous Windows sans Git Bash, et par défaut aussi avec Git Bash pour les comptes claude.ai et Console ; **Monitor**, qui lance des commandes shell : un hook sans filtre reçoit son entrée propre (S2).

**Statut : vérifié** pour les champs communs, `tool_name`, `tool_input`, Read/Write/Edit/Grep/Glob/Bash/PowerShell, `notebook_path` (S4), l'absence de MultiEdit dans la documentation actuelle. **À vérifier** : nom du champ de commande de Monitor ; date de retrait de MultiEdit.

## 3. Codes de sortie et sortie JSON

**Réponse** (S2, *Exit codes*, *PreToolUse decision control*).
- **Code 0** : succès ; Claude Code applique la sortie JSON éventuelle (sur la sortie standard), l'action continue sauf refus dans ce JSON. La sortie d'erreur d'un hook qui sort avec 0 n'est jamais montrée au modèle (S2 : « Claude never sees stderr from a hook that exits 0. »).
- **Code 2** : erreur bloquante ; pour `PreToolUse`, l'appel d'outil est refusé et le message qui accompagne le refus est la **sortie d'erreur** du hook, transmise au modèle. Avec le code 2, la sortie JSON est sans effet (même un `allow` ne laisse pas passer) ; correction 2.1.90 (S5) sur ce point.
- **Autre code non nul** : erreur **non bloquante** ; l'action continue (sauf si le gestionnaire déclare `onFailure: "block"`, ≥ 2.1.295). Conséquence : une exception Python non rattrapée (code 1) ou un interpréteur introuvable (code 127) **laisse passer** l'appel.
- **Sortie JSON alternative** (code 0) :

```json
{"hookSpecificOutput": {"hookEventName": "PreToolUse",
  "permissionDecision": "deny", "permissionDecisionReason": "…"}}
```

  `permissionDecision` vaut `allow`, `deny`, `ask` ou `defer` (`defer` ajouté en 2.1.89, mode `-p` seulement) ; pour `deny`, la raison est montrée au modèle ; entre plusieurs hooks, `deny` l'emporte. Les anciens champs de premier niveau `decision`/`reason` (`approve`/`block`) sont **dépréciés** pour `PreToolUse`.
- Recommandation : la documentation présente les deux voies sans déclarer l'une préférable ; elle déprécie seulement `decision`/`reason`. Le JSON est plus riche (`ask`, `updatedInput`, `additionalContext`) ; le code 2 suffit pour un simple refus.

**Statut : vérifié** (S2, S5). Absence de recommandation explicite entre code 2 et JSON : constat de lecture.

## 4. `CLAUDE_PROJECT_DIR`, Windows, Python, chemins

**Réponse.**
- `CLAUDE_PROJECT_DIR` : disponible. `${CLAUDE_PROJECT_DIR}` est un emplacement substitué (dossier où la session a démarré, le worktree avec `--worktree`) **et** une variable d'environnement exportée au processus lancé, en forme shell comme en forme exec (S2). S2 demande, en forme shell, de mettre chaque emplacement **entre guillemets doubles**. Correction 2.1.345 (S5) : valeur erronée après `/cd` pour les hooks des réglages du projet.
- Shell sous Windows (S2, *Command hook fields*) : en forme shell (`command` sans `args`), la chaîne est passée à **Git Bash** sous Windows (`sh -c` sous Linux et macOS), ou à **PowerShell** si Git Bash n'est pas installé ; le champ `shell` force l'un ou l'autre ; `CLAUDE_CODE_GIT_BASH_PATH` indique un Git Bash non trouvé. En forme exec (`args` présent), pas de shell, et sous Windows `command` doit désigner un vrai exécutable (`.exe`), pas un `.cmd`/`.bat`. Avant 2.1.47, les hooks passaient par `cmd.exe` et échouaient en silence (S5).
- `python`, `python3` ou `py` : **la documentation ne le dit pas**. L'exemple Windows de S2 lance `powershell.exe` avec `-File`. Sous Git Bash, `python` n'existe que si l'installation l'a mis dans le `PATH` (installateur python.org avec l'option PATH, ou alias du Microsoft Store, qui peut n'être qu'un lanceur vers le Store) ; `py.exe` (lanceur Windows) est installé par défaut par l'installateur python.org ; `python3` n'existe en général pas sous Windows. Ce sont des connaissances générales, pas une source sur Claude Code.
- Chemins reçus sous Windows : **pas documentés par S2**. Rapport non officiel S6 (2.1.221, Windows 11, Git Bash) : `file_path` absolu avec lettre de lecteur et séparateurs `\` (« backslash-separated on Windows »), par ex. `C:\Users\me\project\src\index.ts`. CHANGELOG 2.1.341 (S5) : sous Windows, Bash refuse désormais la plupart des commandes dont un hook `PreToolUse` a doublé les `\` (indice que les commandes contiennent des `\`). Dans le JSON, les `\` sont échappés (`\\`) : un lecteur JSON standard les restitue.
- Piège connu (S7, non officiel, ouvert) : un chemin Windows **écrit en dur** avec des `\` dans `command` est mutilé par bash ; contournement : `/`. Une variable entre guillemets doubles (`"$CLAUDE_PROJECT_DIR"`) n'est pas concernée, bash n'interprétant pas les `\` d'une valeur développée (connaissance générale de bash).

**Statut : partiellement vérifié.** Vérifié : variable, shell utilisé, forme exec. **À vérifier** par essai sur le PC fixe : commande Python qui fonctionne sous Git Bash (`python` ou `py`) ; forme exacte de `file_path` et de `cwd` sous Windows (source non officielle seulement).

## 5. Sous-agents lancés par un agent, confiance du dossier, limites

**Réponse.**
- Lancement par l'outil `Agent` : les hooks de l'en-tête se déclenchent (S1). Un sous-agent peut à son tour en lancer d'autres jusqu'à trois niveaux sous la conversation principale (S1) ; la documentation ne dit **pas explicitement** que les hooks d'en-tête valent aussi pour un sous-agent imbriqué, mais la règle « lancé comme sous-agent par l'outil Agent » ne distingue pas le lanceur. Pour Biome, sans objet immédiat : l'implémenteur et le rédacteur ont `disallowedTools: Agent` et sont lancés par la session principale.
- **Confiance du dossier : obligatoire.** Pour un sous-agent **de projet** (`.claude/agents/`), ses hooks d'en-tête ne s'exécutent qu'après acceptation de la boîte de dialogue de confiance **pour le dossier qui contient le fichier d'agent** ; sinon le sous-agent s'exécute quand même, **sans ses hooks**, avec seulement une erreur dans le journal de débogage. Faire confiance à un dossier parent ne suffit pas ; une session `-p` ne compte pas comme de confiance (S1). Les agents de `~/.claude/agents/` et ceux passés par `--agents` n'ont pas besoin de cette étape.
- Limites connues :
  - plugins : `hooks` ignoré (S1) ;
  - `disableAllHooks: true` dans les réglages désactive tous les hooks (sauf hooks gérés) (S2) ;
  - mode auto : depuis 2.1.345, les **approbations** venant des hooks de skills, commandes et agents sont ignorées (S5) ; un refus n'est pas visé par cette ligne (lecture du texte, non confirmée) ;
  - S2 rappelle que le filtre `if` est « au mieux » et qu'il vaut mieux appliquer une interdiction par le système de permissions que par un hook ;
  - échec du script (code ≠ 0 et ≠ 2) : l'appel passe (question 3) ;
  - hors du mode sous-agent (conversation directe), les hooks d'en-tête ne jouent pas, ce qu'admet déjà T0.3.
- Aucune source consultée ne signale un hook d'en-tête de sous-agent de projet ignoré à tort dans les versions récentes. Correction 2.1.94 (S5) : hooks d'en-tête des **skills de plugin** ignorés en silence (autre cas).

**Statut : vérifié** pour la confiance, le lancement par `Agent`, les plugins ; **à vérifier** : sous-agent imbriqué ; effet exact du mode auto sur un refus ; comportement dans une session distante (cloud), non documenté ici.

## Points incertains (récapitulatif)
1. Commande Python à utiliser sous Windows (Git Bash) : `python` ou `py` — non documenté, essai nécessaire.
2. Format des chemins reçus sous Windows (`\`, lettre de lecteur) : source non officielle seulement.
3. Nom du champ de commande de l'outil Monitor.
4. Date de retrait de MultiEdit (absence actuelle vérifiée, date non sourcée officiellement).
5. Hooks d'en-tête dans un sous-agent imbriqué ; interaction avec le mode auto.

## Conséquences pour la fiche T0.3
Sans modifier la fiche ; à reprendre par l'architecte avant la porte.

**Interface E**
- Entrée `{"tool_name", "tool_input", "cwd"}` : **confirmée**. Champs supplémentaires présents (`session_id`, `hook_event_name`, `agent_type`…) : la règle « clés inconnues sans effet » est la bonne. `cwd` est en fait toujours fourni ; le garder facultatif est sans danger.
- `file_path` pour Read, Write, Edit : **confirmé**, et **toujours absolu** (2.1.89) ; les cas « chemin relatif » restent des tests défensifs.
- `notebook_path` pour NotebookEdit : **confirmé** (S4). L'outil n'est pas dans les `tools` des deux agents : sans effet pratique.
- `path` de Grep facultatif : **confirmé**. Glob a aussi un `path` facultatif ; la fiche le laisse toujours autorisé pour le rédacteur, ce qui reste un choix (Glob ne livre que des noms de fichiers).
- `command` pour Bash : **confirmé**.
- **MultiEdit : contredit**, l'outil n'existe plus. Le garder dans le script ne coûte rien ; les tests C15 et la table E qui le citent testent un outil fictif (à signaler ou retirer).
- **Écart non prévu** : l'outil **PowerShell** (champ `command`) existe et est actif par défaut sous Windows ; la table E le classe dans « tout autre outil : jamais ». Aujourd'hui sans effet, car `tools:` des deux agents ne l'inclut pas ; à ajouter au traitement de `command` (comme Bash) par prudence, ou à interdire explicitement. Même remarque pour **Monitor**.
- Code 2 avec une ligne sur la sortie d'erreur : **confirmé** ; le message est bien renvoyé au modèle.
- « Refus par défaut » : **à compléter**. Le script doit sortir avec **2** dans tous ses cas d'erreur, y compris toute exception imprévue (rattraper au niveau de `main`) : un code 1 laisse passer l'appel. Prévoir aussi `onFailure: "block"` dans l'en-tête (≥ 2.1.295) pour couvrir un Python introuvable.
- Chemins Windows avec `\` et lettre de lecteur : **cohérent** avec le traitement textuel prévu (`\` ≡ `/`, casse ignorée, chemin absolu ramené à la racine) ; source non officielle.
- Sortie d'erreur en UTF-8 : sous Windows, Python n'écrit pas forcément en UTF-8 sur un tube ; le script doit forcer l'encodage de l'entrée et des sorties (point d'implémentation, non sourcé).

**Section J (forme présumée du hook)**
- Clé `hooks` dans l'en-tête d'une définition d'agent : **confirmée** (≥ 2.1.0).
- Événement `PreToolUse` : **confirmé**.
- « Sans filtre d'outil » : **confirmé** ; `matcher` absent (ou `"*"`) = tous les appels. Structure exacte : `hooks: PreToolUse: - hooks: - type: command, command: …` (le niveau « groupe » reste obligatoire, avec ou sans `matcher`).
- Commande `python "$CLAUDE_PROJECT_DIR/tools/hooks/garde_chemins.py" --role <rôle>` : **variable confirmée** ; la documentation écrit `"${CLAUDE_PROJECT_DIR}"/chemin`, équivalent en shell. **`python` : à vérifier** sous Windows (Git Bash) ; `python3` à éviter sous Windows. Variante sans shell : `command: python` (ou `py`) avec `args: ["${CLAUDE_PROJECT_DIR}/tools/hooks/garde_chemins.py", "--role", "<rôle>"]`, l'exécutable devant être un vrai `.exe` dans le `PATH`.
- Dossier de confiance (synthèse, « Ce qu'Alexandre aura à faire ») : **confirmé et nécessaire** ; il faut faire confiance au dossier exact du dépôt (pas à un parent), sinon les blocages sont **ignorés sans message visible**. Le premier lancement à blanc devrait vérifier qu'un appel interdit est bien refusé.
- Les sessions `-p` (non interactives) ne sont pas de confiance : les blocages n'y jouent pas.
