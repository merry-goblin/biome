---
tags: [modèle]
brique: "[[neuro]]"
statut: validé dans ses grandes lignes ; révisé le 2026-12-11 après l'audit
---
# Modèle - Neurophysiologie

> [!abstract] Principe : réalisme fonctionnel
> Chaque phénomène voulu correspond à une variable physiologique explicite. On n'écrit pas de règle d'apprentissage au niveau des poids synaptiques : la règle porte sur le **calcium**, et les effets de type STDP doivent en émerger. Voir [[ADR-0004 Réalisme neurophysiologique fonctionnel]].

## Déploiement : l'échelle de cerveaux
Ce modèle est la cible. Il est déployé par niveaux ([[ADR-0027 Échelle de cerveaux et amorçage]]) :
| Niveau | Composants de cette note | Palier |
|---|---|---|
| B0 | aucun (réflexes câblés, dans [[fauna]]) | 1 |
| B1 | neurone ponctuel simple, trace d'éligibilité, dopamine | 5 |
| B2 | AdEx, stock de vésicules, AMPA/NMDA/GABA, calcium et plasticité calcique | 5 |
| B3 | compartiments dendritiques, populations de canaux comptées | 9 |
| B4 | astrocytes, noradrénaline, acétylcholine, sérotonine | 9 |
Un niveau n'entre dans le biome que s'il fait mieux que le précédent sur la batterie comportementale.

## Morphologie : compartiments réduits (B3)
Voir [[ADR-0014 Neurone à compartiments réduits et canaux comptés]].
- **Soma** et **0 à 3 compartiments dendritiques**, reliés par une conductance axiale ; le nombre est génétique, borné par le profil.
- Chaque compartiment a son voltage `V`, son calcium `[Ca²⁺]` et ses **populations de canaux**.
- Les synapses se branchent sur un compartiment précis, selon des règles de [[neurodev]].
- Avec 0 dendrite, on retrouve le neurone ponctuel (B2).

```mermaid
flowchart LR
  D1[Dendrite distale<br/>AMPA, NMDA, Ca_v, HCN] --- D2[Dendrite proximale<br/>AMPA, NMDA, GABA_A, K_A]
  D2 --- S[Soma<br/>Na_v/K_v → seuil AdEx<br/>K_Ca, Ca_v, GABA_A]
  S --> AX((potentiel<br/>d'action))
```

## Canaux : des populations comptées (B3)
Pour chaque compartiment *c* et chaque type de canal *k* :
| Variable | Sens |
|---|---|
| `N[c][k]` | **effectif** : nombre de canaux de ce type dans le compartiment |
| `x[c][k]` | fraction ouverte, partagée par toute la population |
| `g = N × γ_k × x` | conductance, γ_k étant la conductance unitaire du type |
| `I = g × (E_k − V)` | courant, E_k étant le potentiel d'inversion |

**Bruit de canal (option, désactivé par défaut)** : appliqué sur la **conductance** de la population, comme le recommandent Goldwyn & Shea-Brown (2011), et non sur la fraction ouverte, qui donne des erreurs pour les canaux à activation et inactivation.

### Types de canaux envisagés
| Canal | Où | Rôle |
|---|---|---|
| Na_v, K_v (rapides) | soma | potentiel d'action, décrit par AdEx ; leurs effectifs fixent le **coût énergétique** par potentiel d'action (le Na⁺ à repomper) |
| K_Ca (type SK) | soma | hyperpolarisation après décharge, adaptation |
| Ca_v (haut et bas seuil) | soma, dendrites | entrée de calcium, pics calciques dendritiques |
| K_A | dendrites | atténuation, contrôle du potentiel d'action rétropropagé |
| HCN (courant I_h) | dendrites distales | intégration temporelle, résonance |
| Fuite | partout | potentiel de repos |

## Synapses (B2)
- **Stock de vésicules** (Tsodyks & Markram, 1997) : ressources disponibles, probabilité de libération, récupération. Un neurone trop actif **épuise son stock** : dépression à court terme et autorégulation.
- **Récepteurs postsynaptiques** : AMPA (rapide), NMDA (lent, bloqué par le Mg²⁺ selon le voltage : détecteur de coïncidence, principale entrée de Ca²⁺), GABA_A (inhibition).
- **La force d'une synapse est portée par son nombre de récepteurs AMPA**, que la plasticité augmente ou diminue.
- **Agrégation événementielle** des conductances par compartiment : le coût est proportionnel au nombre d'événements, pas au nombre de synapses × pas de temps.

## Calcium et plasticité (B2)
> [!warning] Point à trancher avant B2 (exploration E3)
> Un calcium NMDA **par synapse** n'est pas compatible avec une mise à jour purement événementielle : l'entrée de calcium dépend en continu du voltage du compartiment pendant toute la durée de l'ouverture NMDA (de l'ordre de 100 ms). Options : calcium par compartiment et **étiquette d'éligibilité par synapse** (la spécificité vient alors de l'étiquette) ; échantillonnage du voltage aux événements, avec erreur mesurée ; intégration des seules synapses actives, avec coût mesuré. Une ADR tranchera ([[Audit 2026-12-10]], A5).

- Concentration de Ca²⁺ alimentée par les NMDA et les canaux calciques.
- **Plasticité calcique** : calcium élevé → potentialisation ; intermédiaire → dépression ; bas → rien. Attention : le modèle de Graupner & Brunel (2012) est **phénoménologique** (le calcium y est une somme de sauts dont les paramètres sont ajustés aux données) ; un calcium biophysique d'origine NMDA demandera de **réajuster** les seuils. Les modèles à calcium NMDA (Shouval, Bear & Cooper, 2002) reproduisent la STDP mais prédisent aussi une seconde fenêtre de dépression ; le test de fidélité doit préciser sa cible.
- **Trace d'éligibilité** : la modification n'est consolidée que si un neuromodulateur arrive dans une fenêtre de temps (règles à trois facteurs).

## Neuromodulateurs
Voir [[ADR-0016 Neuromodulateurs génériques et progressifs]].
- Mécanisme générique : sources, zone de diffusion, recapture, récepteurs, effets (gain de conductances, excitabilité, consolidation des traces).
- **Dopamine dès B1-B2** (palier 5), câblée en dur depuis l'intéroception et le goût tant que l'apprentissage n'est pas démontré ; **noradrénaline, acétylcholine, sérotonine avec B4** (palier 9).

## Astrocytes (B4)
- Un astrocyte couvre un **domaine** de compartiments dendritiques (synapse tripartite) ; dynamique calcique lente.
- Recapture du glutamate (limite la suractivité) : suppose d'ajouter une **variable de glutamate par domaine**, car le stock de vésicules ne représente pas le glutamate libre.
- Libération de gliotransmetteurs (D-sérine → co-activation des NMDA).
- **Hypothèse scientifique débattue** : le rôle de la gliotransmission dans l'activité normale du cerveau est contesté (par exemple Fiacco & McCarthy, 2018), et l'origine de la D-sérine aussi. Les astrocytes n'entrent dans le biome que s'ils apportent un effet mesurable.

## Homéostasie
- Plasticité intrinsèque (B3) : les **effectifs de canaux** s'ajustent lentement selon le calcium moyen.
- Mise à l'échelle synaptique : ajustement lent et proportionnel des effectifs de récepteurs.
- Ces processus durent des heures à des jours dans la réalité, plus que la vie simulée d'un animal : ils sont **accélérés** par un facteur déclaré ([[ADR-0029 Échelle du temps et des processus]]) et mis à jour sur une horloge lente ([[ADR-0015 Précision numérique mixte]]).

## Énergie
- Le Na⁺ entré à chaque potentiel d'action, le recyclage des vésicules et le calcium à repomper consomment de l'énergie, convertie en temps écologique par le facteur K et exportée vers [[metabolism]] via [[fauna]].
- Conséquence : l'évolution arbitre entre taille du cerveau, activité et coût, à l'intérieur des plafonds du profil.

## Intégration numérique
- Pas neuronal : 1 ms pour B1, **0,25 à 0,5 ms** pour B2 et au-delà, à valider par l'exploration E1 et au palier 5.
- Variables d'ouverture : méthode exponentielle (Rush-Larsen) ; couplage entre compartiments : résolution implicite.
- Précision : `float` pour l'état rapide, horloge lente pour les processus lents, `double` pour les bilans.
- **Sous-cyclage** : le cerveau avance en interne de N pas neuronaux par pas du corps, sans synchronisation ([[Horloges et ordonnancement]]). Le cerveau passe en dernier, après les systèmes qui écrivent ses entrées ou lisent ses sorties ([[ADR-0048 Ordre des systèmes et lots de taille fixe]]).

## Ce que le modèle ne prétend pas
Pour ne pas créer d'attente déçue :
- La règle de plasticité calcique est une **règle écrite**, placée au niveau du calcium plutôt qu'à celui des poids.
- La correspondance entre les effectifs Na_v/K_v et les paramètres du seuil AdEx est une **convention du modèle**, sans référence directe ; seul le coût énergétique par potentiel d'action a une base physique (Attwell & Laughlin, 2001).
- Les paramètres qui dépendent de la compression du temps sont **calibrés**, pas seulement tirés de la littérature.
- Les astrocytes représentent une hypothèse débattue, pas un consensus.

## Interface de la brique
- **Entrée** : courants ou taux pour les neurones sensoriels, à chaque pas.
- **Sortie** : activité des neurones moteurs (taux lissés), énergie consommée, observables pour l'inspection.

## Paramètres génétiques (via [[neurodev]])
Nombre de compartiments par type de neurone ; densités de canaux ; effectifs initiaux de récepteurs ; seuils calciques et gains de plasticité ; récepteurs aux neuromodulateurs ; règles de connexion et de placement des synapses. Tous bornés par les plafonds du profil.

## Tests de fidélité envisagés
Les traces de référence sont générées avec un simulateur établi (Brian2 ou NEST) et versionnées ([[ADR-0027 Échelle de cerveaux et amorçage]]).
- **Neurone** : courbe fréquence-courant, adaptation, profils de décharge de référence.
- **Synapse** : dépression lors d'un train à haute fréquence conforme à Tsodyks-Markram, puis récupération.
- **NMDA** : dépendance au voltage conforme à la courbe de blocage par le Mg²⁺.
- **Plasticité** : protocoles d'appariement pré/post → fenêtre cible précisée (voir ci-dessus) ; dépendance à la fréquence.
- **Trois facteurs** : sans dopamine, pas de consolidation.
- **Dendrites (B3)** : atténuation conforme au calcul analytique ; plateau NMDA déclenché par des entrées groupées sur une branche, pas par les mêmes entrées dispersées.
- **Canaux (B3)** : la conductance d'une population suit `N × γ × x` ; le bruit sur la conductance décroît en 1/√N.
- **Homéostasie** : un réseau aléatoire converge vers une activité cible.
- **Énergie** : le coût croît avec l'activité.
- **Précision** : écart float/double sous tolérance sur un neurone isolé et une fenêtre courte ; sur un réseau, comparaison de statistiques (taux, variabilité, corrélations).

## Références
À vérifier ou compléter par l'agent chercheur (fiches dans `08 Références`).
- Brette & Gerstner (2005) : modèle AdEx.
- Izhikevich (2003, 2004) : modèle simple et comparaison des coûts de calcul ; Izhikevich (2007) : récompense différée et dopamine.
- Pinsky & Rinzel (1994) : neurone réduit à deux compartiments.
- Poirazi, Brannon & Mel (2003) : le neurone pyramidal comme réseau à deux couches.
- Tsodyks & Markram (1997) : dynamique synaptique à court terme.
- Jahr & Stevens (1990) : blocage des NMDA par le Mg²⁺.
- Graupner & Brunel (2012) : plasticité calcique phénoménologique.
- Shouval, Bear & Cooper (2002) : plasticité par calcium NMDA.
- Frémaux & Gerstner (2016) : règles d'apprentissage à trois facteurs.
- O'Leary, Marder et collègues : régulation homéostatique des conductances.
- Goldwyn & Shea-Brown (2011) : bruit de canal par approximation de Langevin.
- Attwell & Laughlin (2001) : budget énergétique de la signalisation neuronale.
- Fiacco & McCarthy (2018) : débat sur la gliotransmission.
- Turrigiano et collègues (1998) : mise à l'échelle synaptique.

## Points ouverts
- Calcium par synapse ou par compartiment (exploration E3, avant B2).
- Liste exacte des canaux par compartiment pour B3.
- Bruit de canal : désactivé par défaut ; à activer pour des expériences ciblées.
