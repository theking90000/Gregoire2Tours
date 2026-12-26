# C53 — Skins 3D « Brainrot italien »

| Statut | Jalon | Dépend de |
|---|---|---|
| Brouillon | À placer | C15, C22, C33 |

## Objectif

Dans **Skins**, choisir un personnage et le piloter tel quel. Bombardino
Crocodilo est déjà un avion. Pour les quatre autres, le gag tient justement
au fait de voir voler un requin en baskets ou un éléphant-cactus en sandales.

## Périmètre

Cinq modèles 3D distincts, chacun avec son apparence de référence au Hangar
et en vol. Garder la conduite, les collisions et les bonus communs à tous
les appareils. La refonte de la flotte [C48](C48-flotte.md) et les boîtes
de livrées [C49](C49-boites.md) gardent leur périmètre actuel.

## Références et direction artistique

Les cinq PNG fournis par Martin sont conservés à l'identique. Cliquer sur
une image pour consulter l'original. Reprendre les proportions, les couleurs
et l'expression du personnage. Ne lui ajouter ni ailes ni cockpit pour
justifier son vol.

| Original | Repères pour la modélisation 3D |
|---|---|
| [<img src="C53-brainrot-italien/tung-tung-tung-sahur.png" width="160" alt="Tung Tung Tung Sahur">](C53-brainrot-italien/tung-tung-tung-sahur.png) | **Tung Tung Tung Sahur** — Long cylindre de bois blond, sommet arrondi, grands yeux en relief et sourire en coin. Garder les membres fins, les grands pieds nus et la batte en bois dans la main droite. De dos, détacher la batte du corps. |
| [<img src="C53-brainrot-italien/tralalero-tralala.png" width="160" alt="Tralalero Tralala">](C53-brainrot-italien/tralalero-tralala.png) | **Tralalero Tralala** — Requin gris bleuté à ventre blanc, grande dorsale et queue relevée. Les trois nageoires chaussées de baskets bleu vif à semelle blanche font la silhouette. Décaler la basket arrière pour qu'elle reste visible en vol. |
| [<img src="C53-brainrot-italien/chimpanzini-bananini.png" width="160" alt="Chimpanzini Bananini">](C53-brainrot-italien/chimpanzini-bananini.png) | **Chimpanzini Bananini** — Tête de singe au pelage vert, visage rose et air sévère. La tête émerge d'une banane jaune recourbée. Modeler séparément les pans de peau qui retombent autour du cou et laisser dépasser la pointe sur le côté. |
| [<img src="C53-brainrot-italien/bombardino-crocodilo.png" width="160" alt="Bombardino Crocodilo">](C53-brainrot-italien/bombardino-crocodilo.png) | **Bombardino Crocodilo** — Le long museau du crocodile forme le nez du bombardier argenté. Gueule ouverte, dents irrégulières, écailles jusqu'au fuselage, cockpit derrière les yeux et deux hélices. Conserver la petite bombe suspendue comme détail visuel. |
| [<img src="C53-brainrot-italien/lirili-larila.png" width="160" alt="Lirili Larila">](C53-brainrot-italien/lirili-larila.png) | **Lirili Larila** — Tête d'éléphant, larges oreilles, défenses et trompe pendante recourbée au bout. Les côtes verticales du cactus descendent jusqu'aux deux énormes sandales brunes à boucles. Garder les talons bien distincts de dos. |

## Décisions de conception proposées

- Commencer par Bombardino pour juger le raccord entre peau et métal et
  par Tung pour éprouver la silhouette la plus éloignée d'un avion.
- Pour chaque personnage, comparer le modèle à la photo sous le même angle,
  puis le regarder à taille de jeu depuis la caméra de poursuite. Si le
  visage disparaît, essayer une pose de trois quarts ou un regard par-dessus
  l'épaule. Montrer le visage de près au Hangar.
- Les PNG restent dans la documentation. Construire les volumes en 3D,
  y compris les accessoires visibles quand on fait tourner le modèle.

## Interfaces

Reprendre la [planche Appareils de C33](C33-appareils.md) et le
[catalogue des appareils](../../tools/assets/crafts.mjs). Prévoir une
apparence de base par personnage, chargée à la demande. Placer les points
de départ des traînées et de la postcombustion sur chaque modèle.
Contrôler l'encombrement et la silhouette avec les
[tests des appareils](../../tools/assets/tests/crafts.test.mjs).

## Tâches

**⏸ Pause — Valider les cinq références et le premier duo avant modélisation.**

- [ ] T1 — Présenter Bombardino et Tung dans la galerie. Pour chacun,
  juxtaposer l'original, le rendu 3D sous le même angle et la vue en vol
  avec la boîte de collision affichable.

**⏸ Pause — Comparer les deux rendus et choisir la pose de Tung en vol.**

- [ ] T2 — Modéliser Tralalero. Vérifier que les trois baskets se distinguent
  pendant un changement de couloir.
- [ ] T3 — Modéliser Chimpanzini. Vérifier que la tête verte, les pans de
  peau et la courbe de la banane restent lisibles sur téléphone.
- [ ] T4 — Modéliser Lirili. Vérifier la silhouette du cactus et des sandales
  de dos, puis le passage de la trompe et des pieds au ras du sol.

**⏸ Pause — Examiner les cinq modèles en mouvement et choisir leur mode d'obtention.**

- [ ] T5 — Ajouter les cinq choix au Hangar. Équiper chacun, relancer le
  jeu et vérifier la sélection sur une sauvegarde existante.
- [ ] T6 — Rejouer le même parcours avec l'avion de ligne et les cinq skins.
  Comparer les contacts, la visibilité des obstacles et la fluidité sur
  téléphone. Contrôler les effets des bonus et le tapis de C46 s'il est intégré.

## Critères de fin

- Je reconnais les cinq personnages sans lire leur nom, au Hangar et en vol.
- Je peux les faire tourner au Hangar et retrouver les détails des photos.
- Je garde mes anciens skins et je passe les mêmes obstacles avec chacun.

## Risques et questions ouvertes

Tung et Lirili sont très hauts pour la boîte de collision commune. Essayer
d'abord de les incliner en vol. Si les contacts paraissent injustes,
comparer plusieurs poses avant de modifier leurs proportions.

Le mode de déblocage reste à choisir. Pour les baskets de Tralalero,
proposition à valider au regard de la règle du jeu sur les marques réelles
— garder le bleu et le blanc avec un motif latéral inventé.

## Journal

- 2026-12-26 — Martin fournit les cinq images et donne priorité à la
  ressemblance avec les personnages. Références archivées, fiche en
  brouillon. Modélisation à venir.
- 2026-12-26 — À la demande de Martin, les [cinq modèles 3D autonomes](../../assets-src/models/brainrot-italien/)
  sont préparés sur `brainrot-3d`. Les rendus proviennent des GLB rouverts
  dans Blender. Leur échelle et leur niveau de détail sont prévus pour la
  présentation. L'intégration et les essais en vol restent à faire.
