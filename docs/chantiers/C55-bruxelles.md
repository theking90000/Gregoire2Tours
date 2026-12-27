# C55 — Bruxelles, de Flagey au Solbosch

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | Hors jalon | C24, C22, C08 |

## Objectif

Suivre les rails à Ixelles, se décaler entre les kiosques et retrouver
de l’espace devant les étangs. Les allées du Solbosch et les façades de
la Grand-Place donnent deux rythmes au même biome.

![Maquette du décalage vers la gauche, avec le tram et Flagey à droite et l’Atomium à l’horizon](C55-bruxelles/flagey.jpg)

*Maquette 3D du départ. Les pièces invitent à se décaler vers les étangs.
Le tram reste le long du trottoir.*

## Direction artistique

- **Flagey et les étangs.** Garder les bandeaux de brique jaune, l’angle
  arrondi et la tour de l’horloge. Les rails dessinent les voies.
  Les étangs restent latéraux, sans sillage sous l’avion.
- **Solbosch.** Ouvrir le square Groupe G vers la piste. Montrer les deux
  ailes du **bâtiment U** et les travées du fond de cour. Présenter
  l’**auditoire Janson** côté campus pour lire la courbe blanche du toit
  au-dessus de la façade verte. Garder la tour du A en second plan.
- **Grand-Place.** Resserrer les façades à pignons sur les côtés, puis
  dégager la vue sur la flèche de l’hôtel de ville. La Maison du Roi reste dans la galerie.
  Poser le tapis de fleurs en retrait des files de pièces. Réserver
  l’Atomium à l’horizon, à distance des autres grands repères.
- **Lumière.** Essayer un ciel perle et une éclaircie bleue après la pluie.
  Surveiller le contraste des pièces avec les dorures et les rails.

![Maquette du square du bâtiment U à gauche, du Janson à droite et de la tour du bâtiment A](C55-bruxelles/solbosch.jpg)

*Vue haute du campus. La composition rapproche le U, le Janson et le A
pour juger leurs silhouettes depuis l’avion.*

## Deux des dix familles locales

Lire les [grilles](../GUIDE-TRONCONS.md) de bas en haut. Les écarts sont
en secondes et `o` indique les pièces.

**`brussels-flagey` · départ · difficulté 2 · `calm` · `wide`**

Passer à gauche des kiosques, rester dans l’ouverture puis revenir au
centre. Les deux changements de voie suffisent pour franchir la séquence.

```text
+1.8  ..  ..o .A
+1.9  ##  ..o ##
+1.8  ..o ##  ##
+1.9  ..o .A  .A
```

**`brussels-solbosch` · à partir du palier des toits · difficulté 2 · `steady` · `wide`**

Choisir la terrasse centrale ou suivre les pièces à droite et se baisser
sous le bras de caténaire. Donner au bras l’épaisseur visible du rôle `G`.

```text
+1.8  .A  ==o ..
+1.8  ..  ==o .Go
+1.9  ##  ==o ..o
+1.6  .A  //o ..o
```

## Intégration

- [Configuration de Bruxelles](../../assets/world/biomes/bruxelles.json),
  ambiances `bruxelles-clear` et `bruxelles-pearl`. Le départ ordinaire
  utilise `brussels-flagey`.
- [Huit ensembles de décor](../../tools/assets/families/brussels-landmark.mjs).
  Le U et le Janson sont à 1 560 m de l’origine du vol. Le A se trouve
  une dalle plus loin.
- [Lot 13](../../tools/world/segments/lot-13.mjs). Les deux premiers kiosques
  sont franchissables par un saut. La voie de gauche reste la voie libre
  pour passer la rangée qui suit.
- [Commandes d’essai](../MONS-BRUXELLES.md#essayer-les-biomes). La graine
  12 permet de vérifier le passage de Bruxelles à Mons.

## Critères de fin et risques

- Lire les trois voies sans confondre les rails et les files de pièces.
  Reconnaître les kiosques franchissables même pendant le chargement.
- Distinguer le U du Janson sans lire les plaques. Reconnaître aussi
  Bruxelles dans une rue du centre, quand l’Atomium est hors champ.
- Garder la première esquive visible depuis les deux voies extérieures,
  à la sortie du jetpack et en arrivant de [Mons](C54-mons.md).

## Journal

- 2026-12-26 — Maquettes réalisées avec les GLB détaillés de la galerie.
  Essai des grilles dans une copie temporaire des données avec les pièces du port.
- 2026-12-26 — Intégration dans le tirage ordinaire et le défi du jour.
  Les versions allégées et les collisions des villes sont actives.
  Les vues de cette fiche restent les maquettes de conception.
  La fluidité sur téléphone physique reste à mesurer.
- 2026-12-26 — L’utilisateur valide la clôture de C55 en **0.40.0**. Intégration
  sur `main` avec `dcba0b2`. Départ à Bruxelles avec le Hoverboard et passage
  de Bruxelles à Mons (graine 12) vérifiés en WebGL2 dans Chromium.
  Les captures locales sont dans `build/revue-mons/`.
