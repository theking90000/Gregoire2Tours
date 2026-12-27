# C54 — Mons, des quais aux toits

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | Hors jalon | C24, C22, C08 |

## Objectif

Décoller le long des quais, voir le beffroi dépasser les pignons, puis
choisir entre la rue et les toits. En montant, on découvre la cour de
la Polytech et la silhouette à deux ailes de la cité Houzeau.

![Maquette de la gare à gauche, du portique et du beffroi à droite](C54-mons/gare.jpg)

*Maquette 3D du premier passage. La gare reste à gauche des voies. Les
trois flèches indiquent où passer sous le portique ferroviaire.*

## Direction artistique

- **Gare.** Conserver les extrémités en éventail, les nervures blanches et
  les marquises. Poser les trains à nez jaune sur des voies latérales.
  La traverse jouable a sa propre géométrie et ses propres collisions.
- **Centre.** Alterner des rues de brique et des ouvertures sur la Grand-Place.
  Donner la priorité au beffroi, au campanile de l’hôtel de ville et aux
  toitures d’ardoise. Le carrousel et le dragon restent dans la galerie.
- **Quartier universitaire.** Orienter la cour du 9, rue de Houdain vers
  l’avion. Garder les arcades et le clocheton de la Polytech, les balcons
  décalés et le réfectoire de la cité Houzeau, boulevard Dolez à Mons.
- **Lumière.** Essayer un matin de brume légère et un soir doré. Au couchant,
  vérifier que le blanc de la gare laisse ressortir les flèches cyan.

![Maquette du passage haut entre la cour de la Polytech et la cité Houzeau](C54-mons/houdain.jpg)

*Depuis les toits, la cour s’ouvre à gauche et Houzeau se détache à droite.
Les lieux sont rapprochés pour la composition.*

## Deux des dix familles locales

Lire les [grilles](../GUIDE-TRONCONS.md) de bas en haut. Les écarts sont
en secondes et `o` indique les pièces.

**`mons-station` · départ · difficulté 1 · `calm` · `normal`**

Se baisser sous le portique qui couvre les trois voies. Les pièces
guident ensuite l’avion au centre entre les deux halles.

```text
+1.8  ..  ..o .A
+2.1  ##  ..o ##
+2.0  .A  ..o ..
+1.8  .P  .Po .P
```

**`mons-houdain` · à partir du palier des toits · difficulté 2 · `steady` · `normal`**

Prendre la rampe centrale pour suivre le toit à 44 m, ou rester à gauche
et sauter l’abri bas. Chaque route propose une file de pièces.

```text
+1.7  ..  ==o .A
+1.7  .Ao ==o ##
+1.9  ..o ==o ..
+1.5  ..o //o .A
```

## Intégration

- [Configuration de Mons](../../assets/world/biomes/mons.json), ambiances
  `mons-golden` et `mons-morning`. Le départ ordinaire utilise `mons-station`.
- [Six ensembles de décor](../../tools/assets/families/mons-landmark.mjs).
  La gare et le beffroi sont à 600 m de l’origine du vol. Les déplacer dans
  la même rangée de dalles conserve leur face-à-face.
- [Lot 12](../../tools/world/segments/lot-12.mjs). Les rampes ouvrent une
  route haute une fois le palier des toits atteint. Les obstacles et les
  rangées latérales suivent des placements indépendants.
- [Commandes d’essai](../MONS-BRUXELLES.md#essayer-les-biomes). La graine
  28 permet de vérifier le passage de Mons à Bruxelles.

## Critères de fin et risques

- Reconnaître la gare et le beffroi dès le départ, y compris en portrait.
  Distinguer une marquise latérale d’un portique à franchir à pleine vitesse.
- Pouvoir rester dans la rue quand une rampe se présente. Rejouer les
  retours au sol en surveillant les [contacts latéraux](C52-collisions-toits.md).
- Retrouver la ville en cours de partie même sans le tronçon de départ.
  Espacer les monuments pour éviter de voir deux beffrois à la fois.

## Journal

- 2026-12-26 — Maquettes réalisées avec les GLB détaillés de la galerie.
  Essai des grilles dans une copie temporaire des données avec les pièces du port.
- 2026-12-26 — Intégration dans le tirage ordinaire et le défi du jour.
  Les versions allégées et les collisions des villes sont actives.
  Les vues de cette fiche restent les maquettes de conception.
  La fluidité sur téléphone physique reste à mesurer.
- 2026-12-26 — L’utilisateur valide la clôture de C54 en **0.40.0**. Intégration
  sur `main` avec `dcba0b2`. Départ à Mons avec le Hoverboard et passage
  de Mons à Bruxelles (graine 28) vérifiés en WebGL2 dans Chromium.
  Les captures locales sont dans `build/revue-mons/`.
