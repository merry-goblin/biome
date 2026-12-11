---
tags: [vision]
statut: validé
---
# Vision et objectifs

## Intention
Projet personnel qui vise un **niveau de réalisme élevé**. Les comportements observés doivent découler de mécanismes plausibles (métabolisme, compétition pour les ressources, neurophysiologie), pas de règles écrites à la main.

## Objectifs
1. **Un biome vivant.** Flore et faune ont un métabolisme et des besoins propres, et interagissent localement : ombre, consommation, prédation, décomposition.
2. **Un environnement pilotable.** Chaque paramètre (lumière, température, précipitations…) peut être constant, cyclique ou modifié par un scénario ou une intervention.
3. **Un temps accélérable.** La simulation tourne aussi vite que le matériel le permet, sans affichage si besoin. Voir [[Horloges et ordonnancement]].
4. **Une flore plastique.** Métabolisme et ressources locales, compétition et micro-environnement, plasticité phénotypique (normes de réaction héritables). Voir [[Modèle - Flore]].
5. **Une faune au comportement émergent**, à deux échelles :
   - entre les générations : reproduction, mutation, sélection naturelle, **sans fonction de fitness explicite dans le biome** (une sélection explicite n'est admise que pour amorcer les fondateurs, dans les labos) ;
   - au cours de la vie : apprentissage porté par une neurophysiologie fonctionnelle (vésicules, récepteurs, calcium, neuromodulateurs, astrocytes). Voir [[Modèle - Neurophysiologie]].
6. **Vers la 3D et des corps évolutifs.** Le monde passe en 3D en fin de projet ; la forme du corps est génétique et évolue, jusqu'à des corps articulés qui apprennent à marcher. Voir [[ADR-0021 Trajectoire vers la 3D]], [[ADR-0023 Morphologie génétique]] et [[ADR-0020 Corps articulés et muscles]].
7. **Observable et reproductible.** Tout est mesurable et toute simulation peut être rejouée à l'identique.

## Critère de réussite global
Le réalisme se juge sur des **phénomènes observables**, chacun expliqué par un mécanisme ([[ADR-0028 Réalisme jugé sur des phénomènes observables]]).

Dans un environnement variable, on doit observer :
- des animaux dont les performances (alimentation, survie, reproduction) **s'améliorent au cours de leur vie** grâce à la plasticité, démontré par comparaison avec des animaux sans plasticité ;
- des populations qui s'adaptent sur plusieurs générations ;
- un écosystème à trois niveaux trophiques qui reste stable dans la durée.
