---
tags: [adr]
statut: acceptée
date: 2026-12-12
---
# ADR-0038 Fruits et dispersion par les animaux

Principe retenu par Alexandre le 2026-12-12, sur proposition de Claude. Les détails seront précisés à la spécification du palier 7.

## Contexte
Jusqu'ici, les animaux ne font que nuire aux plantes. Beaucoup de plantes « paient » pourtant des animaux pour transporter leurs graines : elles les entourent d'une pulpe nourrissante, et les graines germent là où l'animal les rejette. Les animaux voient trois couleurs et la couleur des plantes est génétique : ils peuvent apprendre quelles couleurs signalent un fruit mûr, et les fruits peuvent évoluer pour être repérés. Plantes et animaux évoluent alors aussi dans un rapport d'entraide, pas seulement d'attaque et de défense.

## Décision
- **Fruit** : une part de l'allocation à la reproduction peut aller à une **pulpe** autour des graines (gène). Le fruit mûrit en un temps génétique et change de couleur en mûrissant (couleur du fruit mûr génétique, distincte de celle des feuilles). Un fruit vert nourrit peu, et peut être toxique (gène).
- **Consommation** : une morsure sur une plante qui porte des fruits mûrs prend d'abord les fruits ([[interactions]]).
- **Transit** : les graines avalées traversent le tube digestif en un temps propre à l'animal ; une part survit (gène de dureté de l'enveloppe, avec un coût) ; elles sont déposées avec les excréments là où se trouve l'animal, avec un apport de nutriment.
- Fruits tombés au sol : option. Pollinisation par les animaux : plus tard, si un palier le justifie.

## Phénomènes attendus (palier 7)
- Un animal apprend la couleur des fruits mûrs et revient vers les plantes qui en portent.
- Les plantes dispersées par les animaux colonisent des zones éloignées, le long des trajets des animaux et près des mares.
- Avec l'évolution, la couleur des fruits mûrs contraste davantage avec le feuillage.

## Conséquences
- (+) Une coévolution d'entraide, au cœur de l'objectif d'apprentissage ; la dispersion des plantes dépend des animaux.
- (−) Quelques gènes végétaux de plus ; un nouveau cas dans la résolution des morsures ; le transit digestif à suivre.

## Références (à vérifier par l'agent chercheur)
- Howe et Smallwood (1982) : écologie de la dispersion des graines.

## Liens
[[Modèle - Flore]], [[Modèle - Faune]], [[ADR-0018 Sens et actions initiaux]], [[Feuille de route]].
