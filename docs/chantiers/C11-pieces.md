# C11 — Les pièces

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J3 | C07 (monde, tronçons), C08 (obstacles), C06 (règles), C22 (atelier des modèles), C01 (rendu, instancing) |

## Objectif

Mettre des **pièces** sur le parcours. Quand le chantier est fini :

- des pièces dorées tournent sur elles-mêmes, toutes en même temps, en **lignes** dans
  les couloirs et en **arcs** au-dessus des sauts et sous les passerelles : elles
  montrent un chemin praticable et récompensent les routes difficiles (toits) ;
- quand l'avion passe dessus, la pièce file vers lui et disparaît ;
- le jeu **compte** les pièces de la partie. L'**affichage** du compteur pour le joueur
  attend le HUD (C12, décision de l'utilisateur du 2026-12-12) ; d'ici là, il n'est
  visible que dans la ligne de debug, pour tester.

Exigence de l'utilisateur (2026-12-12) : une intégration **propre et solide**, d'une
qualité digne d'un jeu vidéo, qui servira de base aux power-ups (C25) et à la
boutique (C14, C15). D'où les décisions 1 à 4 et la relecture de T6.

## Périmètre

**Dans le périmètre :**
- le **modèle 3D** de la pièce, inventé, dans l'atelier (C22), vu dans la vue couloirs
  autour de l'avion ;
- la **place des pièces dans le monde** : lignes et arcs, écrits dans les tronçons
  (le troisième caractère `o`, réservé par C07), vérifiés par `world-check` ; pièces
  ajoutées aux tronçons existants (respirations, routes bonus) ;
- le **ramassage** dans les règles : déterministe, testé, compteur de la partie ;
- l'**affichage** : rotation en phase, léger flottement, animation de ramassage,
  dessin groupé (instancing) ;
- le compteur dans la ligne de debug (`--debug`) et dans le journal de fin de partie ;
- le réglage avec l'utilisateur (taille, écart entre pièces, arcs).

**Hors périmètre** (et chantier qui s'en charge) :
- le compteur à l'écran pour le joueur, l'écran de fin (C12, C13) ;
- les pièces gardées d'une partie à l'autre, la monnaie, la boutique (C14, C15) ;
- l'aimant, le score ×2, la postcombustion et ses pièces en altitude, tous les bonus
  (C25) ;
- étincelles, son de ramassage (C18, C17).

## Décisions de conception

Validées par l'utilisateur le 2026-12-12.

1. **Le monde dit où sont les pièces, les règles disent lesquelles sont prises, la vue
   les dessine.** Même découpage que le reste du jeu (C06, C10) : ce qui compte
   (le ramassage) se teste sans rendu et donne le même résultat à chaque partie
   rejouée ; la vue ne décide rien.
2. **Les pièces s'écrivent dans les tronçons** (`o` sur une case, déjà lu par le jeu
   depuis C07), et leur forme se déduit du contenu de la case : une **ligne** au
   centre de la case sur un sol libre, un **arc** qui suit la vraie trajectoire de
   saut de l'avion sur un obstacle à sauter, une ligne basse sous un obstacle à passer
   dessous. Ainsi un arc est toujours attrapable, et l'auteur d'un tronçon n'écrit
   qu'un caractère. `world-check` vérifie que chaque pièce est sur un chemin
   franchissable (jamais de pièce qui mène dans un mur).
3. **Mémoire fixe, aucune allocation en vol** (AGENT.md §6) : les pièces vivent avec
   les blocs du monde et sont recyclées avec eux ; « prise ou non » est un petit
   champ de bits par bloc dans l'état de partie.
4. **Ramassage par un volume de capture réglable** autour de l'avion (plus généreux
   que la collision, comme dans Subway Surfers). C'est le point d'extension de C25 :
   l'aimant ne fera qu'agrandir ce volume, le ×2 que multiplier le gain.
5. **Les pièces ne font pas partie du score** : le score reste la distance ×
   multiplicateur (C06) ; les pièces sont un compteur à part, la future monnaie (C14).
   Comme dans Subway Surfers.
6. **Modèle : disque doré low-poly à faces plates**, tranche crantée, petite silhouette
   d'avion en relief sur chaque face, ≈ **6 m** de diamètre (lisible à 200-275 m/s ;
   l'avion fait 46 m d'envergure). Nouvelle catégorie `pickup` dans l'atelier (avec ses
   garde-fous), rôles de palette dédiés.
7. **Animation** : toutes les pièces tournent **en phase** (≈ 1 tour/s, une ligne se
   lit comme un chemin) et flottent un peu ; au ramassage, la pièce rétrécit et file
   vers l'avion (≈ 0,25 s). Tout est calculé à partir du temps et de l'instant du
   ramassage (pas d'état d'animation par pièce), en un seul dessin groupé.
8. **Pas de ramassage pendant un crash ni pendant la capture** par les jets ; le mode
   `--invincible` ramasse normalement.
9. **Catégorie `pickup` reportée à T2** (T1, 2026-12-12, *à confirmer par
   l'utilisateur*) : le lecteur du catalogue du jeu (`engine/assets`, `catalog.cpp`)
   refuse une catégorie inconnue, et T1 ne devait pas toucher au code du jeu. La pièce
   est donc rangée en `scenery` (ce que le jeu en fait : ni collision ni contour, comme
   il faut) ; T2 ajoute `Category::Pickup` au jeu (énumération, nom, message d'erreur
   et son test dans `tests/assets/catalog_tests.cpp`), la catégorie `pickup` à
   `LIMITS` (proposé : 300 triangles conseillés, 0,5 × 0,5 × 0,1 m à 15 × 15 × 15 m)
   et passe l'entrée en `category: "pickup"` dans le même commit.

## Interfaces

- **Modèle** (T1) : `pickup.coin` dans `tools/assets/models.mjs`, rangé après
  `plane.chaser` (`tests/assets/library_tests.cpp` attend `scenery.sign` en premier des
  modèles téléchargés en arrière-plan ; la pièce est indispensable, l'ordre n'y change
  rien), catégorie `scenery` pour l'instant (décision 9), `essential: true` (les
  pièces sont là dès les premiers tronçons : une boîte de silhouette à leur place se
  lirait comme un bug ; le fichier fait 5,3 Ko), `biomes: ["*"]`, pas de `collision`
  (décision 4 : le ramassage a son propre volume). Fichier
  `assets/models/pickup-coin.glb`, silhouette `pickup.coin` ; **228 triangles**,
  6,0 × 6,0 × 1,2 m (largeur × hauteur × épaisseur, emblèmes compris). Debout, faces
  vers ±z, posé sur y = 0 comme tout modèle : **son centre est à y = 3 m** (la moitié
  du diamètre) ; il tourne autour de y (son axe passe par le centre).
- **Famille** `coin` (`tools/assets/families/coin.mjs`) : corps en `loft` (quatre
  sections : biseau arrière, tranche, biseau avant ; faces pleines), 16 facettes, une
  facette de tranche sur deux plus sombre (crans **peints**, pas creusés : creusés,
  ils doubleraient les triangles du corps pour un détail vu de profil un instant) ;
  sur chaque face, un avion de ligne inventé vu de dessus, nez en haut, en relief
  (`loft` à deux sections, base enfoncée de 1 cm), celui du dos tourné d'un demi-tour
  autour de y (nez en haut aussi, vu de derrière). Triangles : corps 124, chaque
  emblème 52. Réglages (`DEFAULTS`) : `diameter` (6 m, d'une facette à l'opposée),
  `thickness` (1 m, sans les emblèmes), `bevel` (0,3 m), `sides` (16, pair, au moins
  6), `relief` (0,12 m), `emblem` (0,62 : envergure de l'avion en part du diamètre),
  et les rôles `face`, `edge`, `mark`. Refus lisibles : `sides` impair ou < 6, biseau
  trop grand.
- **Palette** (nouveau groupe `pickups`, « À ramasser » dans le nuancier) : `coin`
  #FFC830 (faces et biseaux, or chaud et clair), `coin.edge` #D29A2E (crans de la
  tranche, or profond), `coin.emblem` #FFF3C4 (l'avion en relief, or très pâle).
  Plus jaune et plus clair que l'ambre des grues (`obstacle.amber` #F5B21E) et des
  bouts d'ailes des jets (`chaser.amber` #E8B54D).
- **Garde-fous** : catégorie `pickup` reportée (décision 9) ; d'ici là, plafond de
  `scenery` (1000) et test `tools/assets/tests/model-list.test.mjs` (« holds the coin ») :
  indispensable, sans collision, 6 m de diamètre, posée sur y = 0, mince en z,
  300 triangles au plus, `sides` impair refusé.
- **Vue couloirs** (`tools/gallery/lanes.js`) : case « Pièces (ligne, puis arc
  au-dessus du pylône) », cochée par défaut, gardée au rechargement ; dans le couloir
  du milieu, à la hauteur de roulage (centre de la pièce au centre de l'avion), une
  pièce tous les `coinSpacing` mètres depuis 40 m devant l'avion, un **arc** au-dessus
  du pylône télécom (sommet au-dessus du pylône) qui suit le saut de l'avion à
  `coinSpeed` (montée en 0,34 s, descente en 0,50 s, deux demi-paraboles, hauteur
  `jumpHeight` ; constantes `JUMP_RISE`, `JUMP_FALL` recopiées de `FlightSettings`),
  puis la ligne jusqu'à 1,5 obstacle après. Curseurs « Pièces : écart » (15 m, 5 à
  40) et « Pièces : vitesse de l'avion » (200 m/s, 150 à 275 : longueur de l'arc,
  décollage 68 m avant le pylône et atterrissage 100 m après à 200 m/s), gardés et
  remis par « Valeurs proposées ». Animation (vue seulement) : un tour par seconde,
  toutes en phase, flottement de 0,6 m sur 1,6 s ; `?still` dans l'adresse les arrête,
  face à l'avion (captures). Bouton « Vue des pièces » (de près, à droite, la ligne et
  l'arc au loin), aussi par `#coins` dans l'adresse. Le panneau compte les pièces de
  la ligne et de l'arc.

## Tâches

- [x] T1 — **Modèle de la pièce** : famille dans l'atelier, catégorie `pickup`,
  catalogue ; dans la vue couloirs, une ligne et un arc de pièces autour de l'avion,
  avec le décor. *(critère : visible dans la galerie ; captures)*
- ⏸ Pause : validation du modèle par l'utilisateur.
- [ ] T2 — **Pièces dans le monde** : lignes et arcs tirés des cases `o`
  (décision 2), recyclés avec les blocs ; `world-check` vérifie qu'elles sont
  attrapables et les montre dans son rapport ; pièces ajoutées aux tronçons existants
  (respirations, routes bonus) avec la règle d'écriture dans `GUIDE-TRONCONS.md`.
  *(critère : `just world-check` vert, mêmes pièces pour une même seed)*
- [ ] T3 — **Ramassage** dans les règles : volume de capture, compteur de la partie,
  remise à zéro à la relance, rien pendant un crash ou une capture. Tests : ligne
  ramassée en entier, pièce manquée, arc pendant un saut, partie rejouée = même
  compte. *(critère : tests verts)*
- [ ] T4 — **Affichage** : dessin groupé, rotation en phase, flottement, animation de
  ramassage ; compteur dans la ligne de debug et au journal de fin de partie.
  *(critère : visible dans `just dev` et `just web` ; captures)*
- ⏸ Pause : validation par l'utilisateur (il joue et ramasse des pièces).
- [ ] T5 — **Réglages et documentation** : taille, écart entre pièces, arcs, densité
  ajustés avec l'utilisateur ; Interfaces ; AGENT.md si un outil réutilisable est
  ajouté.
- [ ] T6 — **Relecture qualité** par un sous-agent neuf, qui n'a pas écrit le code :
  respect d'AGENT.md (lisibilité, nommage, pas de duplication, réutilisation des
  outils), zéro allocation par image, coût sur mobile (dessins, nombre de pièces),
  solidité des points d'extension pour C25 ; corrections, puis rapport.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Des pièces en lignes et en arcs apparaissent sur le parcours, toujours sur un chemin
  praticable.
- Elles tournent ensemble et filent vers l'avion quand on les prend.
- Le compte des pièces de la partie est juste (ligne de debug), remis à zéro à la
  relance.
- Le jeu reste fluide sur téléphone.

## Risques et questions ouvertes

- **Densité** : à 275 m/s, une pièce tous les 15 m fait ≈ 18 pièces par seconde ;
  l'écart doit peut-être grandir avec la vitesse (réglé en T5).
- **Lisibilité** : des pièces devant un obstacle peuvent le masquer ; à vérifier en T4
  (ne pas en mettre juste devant un obstacle à éviter).
- **Tronçons existants** : y ajouter des `o` peut changer leur lecture ; `world-check`
  et un coup d'œil dans la galerie des tronçons à chaque ajout.

## Journal

- 2026-12-12 — Fiche écrite par le chef de projet (statut `Brouillon`). Power-ups
  séparés en C25 (demande de l'utilisateur) ; compteur dans le code, affichage au HUD
  (C12).
- 2026-12-12 — Fiche et décisions 1 à 8 **validées par l'utilisateur** (statut
  `Planifié`). Faire de la relecture T6 une règle pour tous les chantiers : à décider
  par l'utilisateur à la fin de C11.
- 2026-12-12 — Chantier démarré (statut `En cours`) : T1, modèle de la pièce.
- 2026-12-12 — **T1 faite** (modèle de la pièce, vue couloirs). `pickup.coin` (famille
  `coin`) : disque doré à 16 facettes biseautées, crans peints sur la tranche, avion
  de ligne inventé en relief sur chaque face ; 6 m, 228 triangles, 5,3 Ko,
  indispensable ; rôles `coin`, `coin.edge`, `coin.emblem` (groupe `pickups`). Vue
  couloirs : case « Pièces », ligne et arc de saut au-dessus du pylône, animation,
  curseurs, bouton « Vue des pièces ». Captures (Chrome sans écran, protocole de
  débogage, `?still`) : carte de la galerie, vue de jeu en paysage et en portrait, vue
  des pièces, vue de côté (l'arc). **Pièges** : la catégorie `pickup` ferait refuser
  le catalogue par le jeu (`catalog.cpp` : « unknown category ») : reportée à T2
  (décision 9, à confirmer). Les faces tournées vers la caméra de jeu sont à l'ombre du
  soleil de la galerie (soleil vers +z) : l'or y paraît moutarde ; à revoir en jeu
  (T4) avec les ambiances. Vues de derrière, les pièces d'une ligne à 15 m se
  recouvrent en une colonne dorée (comme dans les runners du genre) ; la rotation en
  jeu les détachera. **Reste** : ⏸ validation du modèle par l'utilisateur (taille,
  couleurs, emblème, écart), puis T2.
