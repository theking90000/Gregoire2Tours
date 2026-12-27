# C53 — Skins 3D « Brainrot italien »

| Statut | Jalon | Dépend de |
|---|---|---|
| Terminé | Hors jalon | C15, C22, C33, C46 |

## Objectif

Dans **Skins → Appareils**, acheter un personnage et le piloter tel quel. Bombardino
Crocodilo est déjà un avion. Pour les quatre autres, le gag tient justement
au fait de voir voler un requin en baskets ou un éléphant-cactus en sandales.

## Périmètre

Cinq modèles 3D distincts, chacun avec son apparence de référence au Hangar
et en vol. Garder la conduite, les collisions et les bonus communs à tous
les appareils. La refonte de la flotte [C48](C48-flotte.md) et les boîtes
de livrées [C49](C49-boites.md) gardent leur périmètre actuel.

## Références et direction artistique

Les cinq PNG fournis par l’utilisateur sont conservés à l'identique. Cliquer sur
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

## Comportement en 0.41.0

Les cinq personnages suivent les quatre appareils existants au prix de
**5 000 pièces par personnage**, avec sa seule apparence incluse. Le Hangar
affiche le personnage de trois quarts et demande confirmation avant le débit.
L'achat équipe le skin. Changer d'appareil conserve les livrées acquises.

En course, les personnages regardent droit devant eux (+Z). La caméra les
suit de dos. Les jambes de Tung et les deux baskets avant de Tralalero
alternent. La troisième basket suit chaque pas. Les sandales de Lirili
basculent et deux pans de la banane de Chimpanzini se balancent. Le corps
accompagne la foulée. Bombardino fait tourner ses hélices. La pause fige ces
mouvements en partie.

Les [modèles détaillés](../../assets-src/models/brainrot-italien/) restent
les sources. `just assets` génère les corps et les pièces mobiles chargés
à la demande, dans la limite de 8 000 triangles par personnage assemblé.
Le [catalogue](../../tools/assets/crafts.mjs) définit les achats, les poses
du Hangar, les articulations et les effets. Le [générateur](../../tools/assets/character.mjs)
préserve les couleurs et les normales. Chaque fichier GLB est centré sur sa
base. Les champs `body_at`, `at` et `pivot` de `assets/crafts.json` replacent
les pièces. Une amplitude `swing` signée règle le sens de la foulée.

### Esquive, saut et réception

La pose suit la descente et la hauteur du saut dans la simulation. Sous
un obstacle, le personnage garde la pose basse jusqu'au dégagement. La
réception amortit le saut pendant 0,2 s avant le retour à la foulée.

| Personnage | Esquive | Saut |
|---|---|---|
| Tung | Fléchit les genoux et couche le buste | Lève un genou, l'autre pied repart vers l'arrière |
| Tralalero | Écarte ses baskets et rabat la dorsale | Pivote en lançant une basket vers l'avant |
| Chimpanzini | Rentre la tête entre les peaux | Redresse la tête et relève les peaux |
| Bombardino | Baisse le museau et remonte sa charge | Cabre le museau et incline les ailes |
| Lirili | Replie les jambes sous le cactus | Écarte les sandales en levant les pieds |

Le [test de dégagement](../../tests/view/craft_look_tests.cpp) mesure les
sommets des GLB en pose basse, y compris le cercle balayé par les hélices.
Les cinq silhouettes restent entre le sol et le seuil de 14,5 m. Le point
le plus haut mesuré est à 13,03 m pour Lirili. La boîte de collision, les
durées de manœuvre et la trajectoire de jeu restent communes aux appareils.

## Intégration de la 0.40.0

La branche `brainrot-3d` et `main` avaient pour base commune `7503c97`.
La branche a intégré `main` à `abd6277`, avec le Hoverboard, le correctif
de C52 et les deux nouveaux décors de C54 et C55. Les prix existants et
le format du profil restent inchangés. Les cinq modèles restent indépendants de C48.

Au déploiement du Hoverboard, la foulée ralentit jusqu’à ce que les pieds
se posent. Les personnages continuent de sauter et de se baisser. Le plateau
suit le virage sans reprendre la torsion du buste et se met à plat sous les
portiques. Les hélices de Bombardino continuent de tourner. Pendant le jetpack,
le Hoverboard et sa jauge disparaissent puis reviennent à la descente.

Le test de résidence du catalogue complet mesure 316 maillages sur 320 et
637 tampons sur 648. Les 24 nouvelles pièces se chargent à la demande.

## Livraison et suivi

Fusion validée sur `main` à `a27713e`. L’utilisateur demande de publier les cinq
personnages en l’état dans la 0.41.0. Les essais tactiles ont été émulés.
[C56](C56-finitions-brainrot.md) reprend les animations, la vérification
sur téléphone et la lisibilité des contacts. De dos, Tung couvre environ
9 % de la face de la boîte de collision, contre 46 % pour l’avion.
La [planche Appareils](../../tools/gallery/appareils.js) montre cette boîte
et les articulations. Les seuils de remplissage de C33 restent testés sur
les avions et ne sont pas atteints par ces personnages.

Le passage aux récompenses rares exclusives aux boîtes interviendra avec
[C49](C49-boites.md). Les joueurs conserveront leurs achats antérieurs.

## Journal

- 2026-12-26 — L’utilisateur fournit les cinq images et donne priorité à la
  ressemblance avec les personnages. Références archivées, fiche en
  brouillon. Modélisation à venir.
- 2026-12-26 — À la demande de l’utilisateur, les [cinq modèles 3D autonomes](../../assets-src/models/brainrot-italien/)
  sont préparés sur `brainrot-3d`. Les rendus proviennent des GLB rouverts
  dans Blender. Leur échelle et leur niveau de détail sont prévus pour la
  présentation. L'intégration et les essais en vol restent à faire.
- 2026-12-26 — À la demande de l’utilisateur, essai des cinq achats sur la branche
  dédiée, personnages tournés vers le parcours et animés. Aperçus WebGL2
  en paysage et portrait émulé. Fusion et essai sur téléphone à venir.
- 2026-12-26 — Ajout des cinq poses basses et des cinq sauts articulés.
  Contrôle des esquives en campagne et des sauts sur la côte dans WebGL2.
- 2026-12-26 — L’utilisateur autorise l’intégration sur `brainrot-3d`. Deux
  générations de `just assets` produisent les mêmes catalogues et modèles.
  Le catalogue commun contient neuf choix jouables et 294 variantes.
  `just test` passe, ainsi que le lint des onze fichiers C++ contrôlés
  et la compilation WebGL2 et WebGPU. Le rapport sur 213 tronçons et
  100 parcours reproduit celui de la 0.40.0 au temps de calcul près.
- 2026-12-26 — Essais WebGL2 dans les sept décors, au clavier et au
  toucher émulé. À Mons (graine 41), l’avion de ligne et les cinq personnages
  heurtent le portique à 800,6 m. Le Hoverboard absorbe le choc et se brise.
  Sans protection, les six parties s’arrêtent au même endroit. Dans les Cimes
  (graine 3), l’avion, Tung et Lirili subissent le même heurt latéral à
  678,8 m. À Bruxelles, le jetpack suspend le décompte du Hoverboard.
- 2026-12-26 — Pour chaque personnage, achat sur un profil de test, rechargement
  et retour à la livrée Pivoine. Le score, les améliorations et le stock de
  Hoverboards sont conservés. À 4 999 pièces, l’achat de Lirili reste grisé
  et le solde ne change pas.
- 2026-12-26 — Fusion et livraison de la 0.41.0 à la demande de l’utilisateur.
  Les finitions et Brr Brr Patapim sont confiés à C56. L’utilisateur signale
  aussi un scintillement de surfaces sur Bombardino Crocodilo.
