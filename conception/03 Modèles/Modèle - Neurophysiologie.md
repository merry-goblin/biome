---
tags: [modèle]
brique: "[[neuro]]"
statut: proposé
---
# Modèle - Neurophysiologie

> [!abstract] Principe : réalisme fonctionnel
> Chaque phénomène voulu correspond à une variable physiologique explicite. **Aucune règle d'apprentissage n'est écrite directement** : elle doit émerger des mécanismes. Voir [[ADR-0004 Réalisme neurophysiologique fonctionnel]].

## Morphologie : compartiments réduits
Voir [[ADR-0014 Neurone à compartiments réduits et canaux comptés]].
- **Soma** et **0 à 3 compartiments dendritiques** (nombre fixé par le génome, par type de neurone), reliés par une conductance axiale.
- Chaque compartiment a son voltage `V`, son calcium `[Ca²⁺]` et ses **populations de canaux**.
- Les synapses se branchent sur un compartiment précis, selon des règles de [[neurodev]] (par exemple : inhibition sur le soma, excitation sur les dendrites distales).
- Avec 0 dendrite, on retrouve le neurone ponctuel (profil `mini`).

```mermaid
flowchart LR
  D1[Dendrite distale<br/>AMPA, NMDA, Ca_v, HCN] --- D2[Dendrite proximale<br/>AMPA, NMDA, GABA_A, K_A]
  D2 --- S[Soma<br/>Na_v/K_v → seuil AdEx<br/>K_Ca, Ca_v, GABA_A]
  S --> AX((potentiel<br/>d'action))
```

## Canaux : des populations comptées
Pour chaque compartiment *c* et chaque type de canal *k* :
| Variable | Sens |
|---|---|
| `N[c][k]` | **effectif** : nombre de canaux de ce type dans le compartiment |
| `x[c][k]` | fraction ouverte, partagée par toute la population (une ou deux variables selon la cinétique) |
| `g = N × γ_k × x` | conductance, γ_k étant la conductance unitaire du type |
| `I = g × (E_k − V)` | courant, E_k étant le potentiel d'inversion |

Le changement de polarisation d'un compartiment est la somme de ses courants (canaux, récepteurs synaptiques, fuite, couplage axial) divisée par sa capacité membranaire.

**Bruit de canal (option).** Approximation de Langevin : bruit sur `x` d'amplitude ∝ √(x(1−x)/N). Peu de canaux → membrane bruyante.

### Types de canaux envisagés
| Canal | Où | Rôle |
|---|---|---|
| Na_v, K_v (rapides) | soma | potentiel d'action. **Effectifs comptés** mais dynamique phénoménologique (AdEx) : ils fixent le seuil, la raideur et le coût énergétique |
| K_Ca (type SK) | soma | hyperpolarisation après décharge, adaptation |
| Ca_v (haut et bas seuil) | soma, dendrites | entrée de calcium, pics calciques dendritiques |
| K_A | dendrites | atténuation, contrôle du potentiel d'action rétropropagé |
| HCN (courant I_h) | dendrites distales | intégration temporelle, résonance |
| Fuite | partout | potentiel de repos |

## Synapses
- **Stock de vésicules** (Tsodyks-Markram) : ressources disponibles, probabilité de libération, récupération. Un neurone trop actif **épuise son stock** : dépression à court terme et autorégulation.
- **Récepteurs postsynaptiques comptés par synapse** :
  - **AMPA** : excitation rapide ;
  - **NMDA** : lent, bloqué par le Mg²⁺ selon le voltage du compartiment : **détecteur de coïncidence**, principale entrée de Ca²⁺ ;
  - **GABA_A** : inhibition.
- **Les effectifs de récepteurs sont les variables plastiques.** La potentialisation insère des AMPA, la dépression en retire.
- **Agrégation événementielle** : une libération ajoute sa contribution à la conductance du compartiment, qui décroît exponentiellement. Le coût est proportionnel au nombre d'événements, pas au nombre de synapses × pas de temps.

## Calcium et plasticité
- Calcium par synapse, alimenté par les NMDA de la synapse et par le calcium du compartiment (potentiel d'action rétropropagé, pics calciques).
- **Plasticité calcique** (type Graupner-Brunel) : calcium élevé → insertion de récepteurs ; intermédiaire → retrait ; bas → rien. Les fenêtres de type STDP **émergent**.
- **Trace d'éligibilité** : la modification n'est consolidée que si un neuromodulateur arrive dans une fenêtre de temps (règles à trois facteurs).
- L'état d'une synapse est mis à jour **seulement lors des événements** (potentiel d'action présynaptique ou postsynaptique), avec une solution analytique entre deux événements.

## Neuromodulateurs
Voir [[ADR-0016 Neuromodulateurs génériques et progressifs]].
- Mécanisme générique : sources, zone de diffusion, recapture, **récepteurs comptés par compartiment**, effets (gain de conductances, excitabilité, consolidation des traces).
- Ordre d'introduction : dopamine (P4) ; noradrénaline et acétylcholine (P6) ; sérotonine (P7).
- Ce qui déclenche la dopamine dépend de connexions **génétiques** depuis l'intéroception : l'évolution décide de ce qui est récompensant.

## Astrocytes
- Un astrocyte couvre un **domaine** de compartiments dendritiques (synapse tripartite).
- Dynamique calcique lente (secondes à minutes) ; recapture du glutamate (limite la suractivité) ; libération de D-sérine (co-activation des NMDA, donc modulation de la plasticité).
- Rôle : régulateur homéostatique lent.

## Homéostasie
- **Plasticité intrinsèque** : les **effectifs de canaux** s'ajustent lentement selon le calcium moyen (régulation de l'expression des canaux).
- **Mise à l'échelle synaptique** : ajustement lent et proportionnel des effectifs de récepteurs.
- Mises à jour sur une **horloge lente** (voir [[ADR-0015 Précision numérique mixte]]).
- Objectif : éviter le silence et l'épilepsie sans réglage manuel.

## Énergie
- Le Na⁺ entré à chaque potentiel d'action (proportionnel aux effectifs Na_v), le recyclage des vésicules et le calcium à repomper consomment de l'énergie, exportée vers [[metabolism]] via [[fauna]].
- Conséquence : l'évolution arbitre entre taille du cerveau, nombre de canaux, niveau d'activité et coût.

## Intégration numérique
- Pas neuronal : **0,25 à 0,5 ms** à valider au palier 4 (1 ms suffit pour le profil ponctuel).
- Variables d'ouverture : méthode exponentielle (Rush-Larsen), stable avec des pas plus grands que les constantes de temps rapides.
- Couplage entre compartiments : résolution implicite d'un petit système (quelques compartiments par neurone).
- Précision : `float` pour l'état rapide, horloge lente pour les processus lents, `double` pour les bilans. Voir [[ADR-0015 Précision numérique mixte]].

## Interface de la brique
- **Entrée** : courants ou taux pour les neurones sensoriels, à chaque pas.
- **Sortie** : activité des neurones moteurs (taux lissés), énergie consommée, observables pour l'inspection.

## Paramètres génétiques (via [[neurodev]])
Nombre de compartiments par type de neurone ; **densités de canaux par compartiment** (les effectifs individuels sont tirés autour) ; effectifs initiaux de récepteurs ; seuils calciques et gains de plasticité ; récepteurs aux neuromodulateurs ; règles de connexion et de placement des synapses.

## Tests de fidélité envisagés
- **Neurone** : courbe fréquence-courant, adaptation, profils de décharge de référence.
- **Canaux** : la conductance d'une population suit `N × γ × x` ; l'amplitude du bruit de Langevin décroît en 1/√N.
- **Dendrites** : atténuation d'un potentiel entre compartiments conforme au calcul analytique ; plateau NMDA déclenché par des entrées groupées sur une branche, pas par les mêmes entrées dispersées.
- **Synapse** : dépression lors d'un train à haute fréquence conforme à Tsodyks-Markram, puis récupération.
- **NMDA** : dépendance au voltage conforme à la courbe de blocage par le Mg²⁺.
- **Plasticité** : protocoles d'appariement pré/post → fenêtre de type STDP ; dépendance à la fréquence.
- **Trois facteurs** : sans dopamine, pas de consolidation.
- **Homéostasie** : un réseau aléatoire converge vers une activité cible en ajustant ses effectifs de canaux.
- **Énergie** : le coût croît avec l'activité et avec les effectifs Na_v.
- **Précision** : écart float/double sous tolérance sur tous les tests ci-dessus.

## Références (à vérifier par l'agent chercheur)
- Brette & Gerstner (2005) : modèle AdEx.
- Izhikevich (2003, 2004) : modèle simple et comparaison des coûts de calcul.
- Pinsky & Rinzel (1994) : neurone réduit à deux compartiments.
- Poirazi, Brannon & Mel (2003) : le neurone pyramidal comme réseau à deux couches.
- Tsodyks & Markram (1997) : dynamique synaptique à court terme.
- Jahr & Stevens (1990) : blocage des NMDA par le Mg²⁺.
- Graupner & Brunel (2012) : plasticité fondée sur le calcium.
- Frémaux & Gerstner (2016) : règles d'apprentissage à trois facteurs.
- O'Leary, Marder et collègues : régulation homéostatique des conductances.
- Fox & Lu (1994), Goldwyn & Shea-Brown (2011) : bruit de canal par approximation de Langevin.
- Modèles de synapse tripartite (par exemple De Pittà et collègues).

## Points ouverts
- Liste exacte des canaux par compartiment au palier 4 (commencer avec le minimum : fuite, K_Ca, Ca_v, AMPA, NMDA, GABA_A).
- Bruit de canal activé par défaut ou non (coût d'un tirage aléatoire par compartiment et par pas).
