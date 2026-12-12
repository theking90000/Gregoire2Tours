# C11 — Les pièces

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J3 | C07 (monde, tronçons), C08 (obstacles), C06 (règles), C22 (atelier des modèles), C01 (rendu, instancing) |

## Objectif

Mettre des **pièces** sur le parcours. Quand le chantier est fini :

- des pièces dorées tournent sur elles-mêmes, toutes en même temps, en **lignes** dans
  les couloirs et en **arcs** au-dessus des sauts et sous les passerelles : elles
  montrent un chemin praticable et récompensent les routes difficiles (toits) ;
- quand l'avion passe dessus, la pièce fait un pop avec des étincelles et disparaît
  (d'abord : elle filait vers lui ; décision 7, ajustée par l'utilisateur) ;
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
- les autres effets et le son de ramassage (C18, C17) ; les étincelles du pop sont
  dans C11 (décision 7).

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
   **Ajusté par l'utilisateur le 2026-12-12 en T5** : une file **par route**, au plus
   2 ou 3 par tronçon : là où le tronçon offre deux routes (le sol et le toit, un
   passage bas et un saut, deux couloirs), une file sur chacune, pour un vrai choix
   récompensé comme dans les runners mobiles.
3. **Mémoire fixe, aucune allocation en vol** (AGENT.md §6) : les pièces vivent avec
   les blocs du monde et sont recyclées avec eux ; « prise ou non » est un petit
   champ de bits par bloc dans l'état de partie.
4. **Ramassage par un volume de capture réglable** autour de l'avion (plus généreux
   que la collision, comme dans Subway Surfers). C'est le point d'extension de C25 :
   l'aimant ne fera qu'agrandir ce volume, le ×2 que multiplier le gain. **Ajusté par
  l'utilisateur le 2026-12-12 en T5** : le volume n'a **plus de limite vers le haut**
  (une pièce passée sous l'avion est prise quelle que soit la hauteur : une ligne
  survolée en sautant aussi, comme dans les runners mobiles) ; seuls comptent le
  couloir (x) et le passage (z). Vers le bas, la limite reste (12 m) : un arc passé
  dessous reste manqué.
5. **Les pièces ne font pas partie du score** : le score reste la distance ×
   multiplicateur (C06) ; les pièces sont un compteur à part, la future monnaie (C14).
   Comme dans Subway Surfers.
6. **Modèle : pièce dorée cartoon low-poly à faces plates** (rebord épais jaune
   biseauté, cuvette orange en pente, disque central, **étoile** facettée bombée en
   relief, tranche aux crans peints), **8 m** de diamètre, **plate : environ 1,1 m
   d'épaisseur**, l'étoile sous le rebord (forme « A », validée le 2026-12-12 après
   essai dans le jeu), une pièce **tous les 40 m** dans les lignes (d'abord 20 m ;
   **ajusté par l'utilisateur à 40 m le 2026-12-12 en T5** : trop de pièces, trop
   rapprochées), et **au moins 3 pièces par arc et par ligne basse**, plus
   rapprochées sur cette forme seulement s'il le faut (règle acceptée par
   l'utilisateur le 2026-12-12 en T5). **Validé par l'utilisateur le 2026-12-12** (première version : disque
   à avion en relief de 6 m, revue en T1). Nouvelle catégorie `pickup` dans l'atelier
   (avec ses garde-fous, décision 9), rôles de palette dédiés.
7. **Animation** : toutes les pièces tournent à ≈ 1 tour/s, **chacune décalée de
   1/8 de tour sur la précédente** le long de la file (une vague dorée, jamais toute
   la ligne vue par la tranche ; d'abord en phase, **ajusté par l'utilisateur le
   2026-12-12 en T5**), et flottent un peu ensemble. Au ramassage, un **pop avec étincelles**
   (choisi par l'utilisateur le 2026-12-12, après avoir joué : l'envol vers l'avion
   ne le convainquait pas) : la pièce grossit d'un coup (×1,4 en 0,1 s) puis se
   réduit à rien (0,12 s), et 8 étincelles dorées partent en étoile autour d'elle,
   ralentissent et s'éteignent en 0,35 s ; le pop suit l'avion. Tout est calculé à
   partir du temps et de l'instant du ramassage (pas d'état d'animation par pièce),
   en un seul dessin groupé pour les pièces et un pour les étincelles.
   **Validé par l'utilisateur le 2026-12-12** (rotation et flottement essayés dans la
   vue couloirs).
8. **Pas de ramassage pendant un crash ni pendant la capture** par les jets ; le mode
   `--invincible` ramasse normalement.
9. **Catégorie `pickup` reportée à T2** (T1, 2026-12-12) : le lecteur du catalogue du
   jeu (`engine/assets`, `catalog.cpp`) refusait une catégorie inconnue, et T1 ne devait
   pas toucher au code du jeu. **Appliquée au début de T2** (2026-12-12) :
   `assets::Category::Pickup` (nom `pickup`, message d'erreur, test « every category is
   read by its name »), `LIMITS.pickup` dans `tools/assets/model-list.mjs` (500 triangles
   conseillés, de 0,5 × 0,5 × 0,1 m à 15 × 15 × 15 m : la pièce fait 8 × 8 × 1,07 m pour
   416 triangles, un power-up de C25 environ 10 m), `pickup.coin` en
   `category: "pickup"`.

## Interfaces

- **Modèle** (T1) : `pickup.coin` dans `tools/assets/models.mjs`, rangé après
  `plane.chaser` (`tests/assets/library_tests.cpp` attend `scenery.sign` en premier des
  modèles téléchargés en arrière-plan ; la pièce est indispensable, l'ordre n'y change
  rien), catégorie `pickup` (décision 9), `essential: true` (les
  pièces sont là dès les premiers tronçons : une boîte de silhouette à leur place se
  lirait comme un bug ; 9,2 Ko), `biomes: ["*"]`, pas de `collision` (décision 4 : le
  ramassage a son propre volume), sans variantes : fichier
  `assets/models/pickup-coin.glb`, silhouette `pickup.coin` ; **416 triangles**,
  8,0 × 8,0 × 1,07 m (largeur × hauteur × épaisseur, étoile comprise ; forme plate « A », 2026-12-12). Debout, faces
  vers ±z, posé sur y = 0 comme tout modèle : **son centre est à y = 4 m** (diamètre /
  2) ; il tourne autour de y.
- **Famille** `coin` (`tools/assets/families/coin.mjs`), style « pièce dorée
  cartoon » (validé le 2026-12-12), faces planes, construite facette par facette (aide
  locale `facet`), dessinée à 6 m puis mise à l'échelle de `diameter` (tous les
  autres réglages en mètres sont donnés à 6 m). De la tranche vers le centre, sur
  chaque face : biseau et **rebord épais** plat (`coin.rim`), **cuvette en pente**
  vers le centre (facettes du haut, sous le rebord, en `coin.bowlshade`, celles du bas
  en `coin.bowl` : l'ombre est peinte, elle tient sous toutes les lumières, et la
  pièce tourne autour de y donc son haut reste en haut), **mur et disque central**
  surélevé (`coin`), **étoile** à cinq branches bombée, à arêtes vives (apex 0,14 m
  au-dessus du disque à 6 m, sous le rebord ; chaque branche deux pans,
  `coin.emblem` presque blanc-jaune et `coin.emblemshade` doré), pointes à 90 % du
  rayon du disque. Tranche lisse aux crans **peints** (une facette sur deux en
  `coin.notch`) ; `notchDepth` > 0 les creuse (0,06 m : 496 triangles). Le dos est le
  miroir de la face avant.
  - Triangles : corps 396 (deux faces 356, tranche 40, à 20 facettes), étoiles 2 × 10.
    `sides: 16` : 336.
  - Réglages (`DEFAULTS`) : `diameter` (8 m), `sides` (20, multiple de 4 : facettes
    plates en haut, en bas, sur les côtés), et à 6 m : `thickness` (0,8), `bevel`
    (0,2), `rim` (0,7, biseau compris), `bowl` (0,25 de profondeur), `disc` (0,55 du
    rayon), `discHeight` (0,1), `relief` (0,14), `emblemSize` (0,9 du rayon du
    disque), `starWaist` (0,5 : creux de l'étoile en part du rayon de ses pointes),
    `notchDepth` (0) ; rôles `rimColor`, `bowlColor`, `bowlShade`, `discColor`,
    `mark`, `markShade`, `edge`, `notch`. Refus lisibles : `sides` pas multiple de 4,
    `starWaist` hors de 0,2 à 1, mesures qui ne tiennent pas ensemble.
  - La variante « avion » (essayée le 2026-12-12) est supprimée : l'utilisateur a
    choisi l'étoile.
- **Palette** (groupe `pickups`, « À ramasser » dans le nuancier) : `coin.rim`
  #FFDC2E (rebord, jaune vif), `coin` #F2A51C (disque, or profond, sous l'étoile),
  `coin.bowl` #E8801C et `coin.bowlshade` #C85A12 (cuvette, orange et orange profond),
  `coin.emblem` #FFF6A8 et `coin.emblemshade` #FFC62E (pans de l'étoile, presque
  blanc-jaune et doré), `coin.edge` #EE9A1E et `coin.notch` #CC7414 (tranche, orange
  doré). Un rôle n'a qu'un point (test de la palette) : d'où `bowlshade`,
  `emblemshade`.
- **Éclairage du jeu** (lu, non modifié : `shaders/lit.glsl`, ambiances
  `assets/world/ambiances/`) : Lambert, soleil + demi-sphère ciel/sol selon la normale
  (y), plus une lumière de contour sur les silhouettes. La face que voit la caméra
  (−z) est souvent dos au soleil (ambiance dorée : soleil vers +z) : elle n'a que la
  demi-sphère, qui distingue seulement les facettes tournées vers le haut ou le bas.
  D'où le contraste porté par les couleurs (rebord jaune, cuvette orange, haut de la
  cuvette plus sombre, pans de l'étoile clairs et foncés), que les facettes renforcent
  quand la pièce tourne. Rien à changer au moteur pour ce style.
- **Garde-fous** : catégorie `pickup` (décision 9 : 500 triangles conseillés, 0,5 ×
  0,5 × 0,1 m à 15 × 15 × 15 m) et test `tools/assets/tests/model-list.test.mjs` (« holds the
  coin ») : un seul modèle, indispensable, sans collision, 8 m de diamètre, posé sur
  y = 0, mince en z, 500 triangles au plus ; mise à l'échelle par `diameter` ;
  `sides` pas multiple de 4 et `starWaist` hors bornes refusés.
- **Vue couloirs** (`tools/gallery/lanes.js`) : case « Pièces (ligne, puis arc
  au-dessus du pylône) », cochée par défaut, gardée au rechargement ; dans le couloir
  du milieu, à la hauteur de roulage (centre de la pièce au centre de l'avion), une
  pièce tous les `coinSpacing` mètres depuis 40 m devant l'avion, un **arc** au-dessus
  du pylône télécom (sommet au-dessus du pylône) qui suit le saut de l'avion à
  `coinSpeed` (montée en 0,34 s, descente en 0,50 s, deux demi-paraboles, hauteur
  `jumpHeight` ; constantes `JUMP_RISE`, `JUMP_FALL` recopiées de `FlightSettings`),
  puis la ligne jusqu'à 1,5 obstacle après. Curseurs « Pièces : écart » (**40 m** depuis T5, 5 à
  80) et « Pièces : vitesse de l'avion » (200 m/s, 150 à 275 : longueur de l'arc,
  décollage 68 m avant le pylône et atterrissage 100 m après à 200 m/s), gardés et
  remis par « Valeurs proposées ». Curseur « Pièces : diamètre » (8 m, 4 à 12 : le
  modèle agrandi ou réduit dans la vue seulement, par pas de 0,5 m). Animation (vue seulement) : un tour par seconde,
  chaque pièce 1/8 de tour plus loin par écart le long de z, comme dans le jeu
  (`COIN_WAVE`, T6), flottement de 0,6 m sur 1,6 s ; `?still` dans l'adresse les arrête,
  face à l'avion, `?still=-50` tournées de −50° (la tranche vue de la « Vue des
  pièces ») : pour les captures. Bouton « Vue des pièces » (tout près, à droite : les
  premières pièces en gros plan, l'arc au loin), aussi par `#coins` dans l'adresse. Le panneau compte les pièces de
  la ligne et de l'arc.
- **Pièces dans le monde** (T2, `game/world/include/g2t/world/coins.hpp`,
  `world.hpp`, `src/world.cpp`) :
  - `CoinPath` (`Line`, `Arc`, `Under`), `Coin` (`centre` : là où passe le centre de
    l'avion pour la prendre ; le modèle se dessine 4 m plus bas, `path`, `lane`),
    `CoinRoute` (une forme sur une case : `path`, `lane`, `row`, `from`, `to`, `time`
    prévu depuis le début du bloc), `CoinSettings` (`WorldSettings::coins` :
    `spacing` 40 m (20 m jusqu'à T5), `min_shape_coins` 3 (un arc ou une ligne basse
    qui aurait moins de pièces sur la grille en reçoit 3, réparties au milieu de
    parts égales de la forme ; l'arc reste sur `jump_lift`), `clearance` 0,7 s, `under_reach` 25 m), `CoinRef` (`block` = rang,
    `index` dans le bloc).
  - Placées avec leur bloc, en mémoire fixe : `kMaxBlockCoins` (192),
    `kMaxBlockCoinRoutes` ; `Block::placed_coins()`, `coin_routes()`, `dropped_coins`
    (pièces qui ne tiennent pas : un problème pour `world-check`). Les pièces de la
    **dernière rangée** d'un bloc sont placées quand le bloc suivant l'est (elles
    dépendent de ce qui vient après). Une grille fixe le long du bloc
    (`block.start + k × spacing`) : plusieurs cases qui se suivent font une seule
    file au même pas.
  - Formes (`World::lay_out_lane_coins`, aide `LaneMoves`) : ligne à hauteur de vol
    qui suit le sol ; arc = `y` du sol de départ + `FlightSettings::jump_lift(t)`
    (nouveau : la vraie courbe du saut), décollage tel que le **milieu** du saut soit
    au-dessus du milieu de l'obstacle ; ligne basse à `−duck_depth` de l'instant où
    l'avion est baissé jusqu'à ce qu'il soit remonté (`duck_up_time`) à
    `under_reach` derrière l'obstacle. Une ligne s'arrête `clearance` avant la
    manœuvre suivante du couloir (dans le bloc suivant aussi), ou rejoint son arc /
    sa ligne basse si cette case a aussi des pièces ; jamais vers une tour ni la face
    d'un toit ; pas d'arc ni de ligne basse si l'avion est encore en l'air (chute
    d'un toit, saut précédent) ou s'il le serait encore à la manœuvre suivante.
    `##o` refusé par le lecteur des tronçons.
  - `World::for_each_coin(from, to, visit)`, `World::coin(CoinRef)` (nul si le bloc
    est recyclé). Même seed, mêmes pièces (test).
  - `TakenCoins` (dans l'état de partie) : un bitset par bloc de l'anneau (rang
    noté : un bloc recyclé repart vide), et les 32 dernières prises avec leur
    instant (`for_each_recent`, pour l'animation de T4) ; `contains`, `take`,
    `clear`. Trivialement copiable.
  - `captures(capture, from, motion, coin)` (T6) : le volume de capture balayé sur
    un pas passe-t-il sur la pièce ? Le seul test, pour `Game::collect` et
    `check_coins`.
- **Validateur** (T2, `g2t/world/feasibility.hpp`) : `check_coins(world, until,
  capture, settings)` copie chaque file (les formes qui se suivent dans un couloir
  d'un bloc), puis la vole par le vrai vol seul dans son couloir (`Flight::start(…,
  lane)`, nouveau) : saut au pied d'un arc, baissé avant une ligne basse. Problème si
  l'avion touche quelque chose (mêmes règles et marge que la recherche, classe
  `Surroundings` partagée) jusqu'à `clearance` après une ligne (juste la dernière
  pièce après un arc ou une ligne basse : ce qui suit est au tronçon), ou s'il manque
  une pièce avec le volume de capture. `CheckSettings::coins` (le volume) fait
  vérifier les pièces par `check_segments`. `world-check` : chaque tronçon aux deux
  vitesses et chaque seed (problèmes = `BLOCKED`), nombres `coins` et `coinRuns` dans
  le rapport, position de chaque pièce dans `layout.coins` (`[x, y, z, forme]`).
- **Tronçons** (T2) : pièces dans `gate-carrier` (couloir du saut), `stairs-roofs`,
  `breather-ramp`, `high-step` et `foothold-roofs` (le toit bonus de l'appui),
  `skybridge-trial` et `scaffold-trial` (sous et au-dessus), `ramp-trial`,
  `twin-stairs`. **T5 : 22 tronçons de plus** (31 familles sur 53, 65 tronçons sur 104
  avec les variantes), d'abord une seule file par tronçon, sur la route intéressante :
  rampes et toits (`climb-roofs`, `fork`, `crane-over-roofs`, `roofs-slalom`,
  `skybridge-roofs`, `scaffold-roofs`, `skybridge-or-roofs`, `stairs-over-the-site`,
  `under-high-or-low`, `roofs-site-dive`, `roofs-or-carriers`, `twin-ramps-mast`,
  `water-tank-roofs`, `stairs-side`), lignes basses (`skybridge-gate`,
  `skybridge-load`, `bridges-zigzag`, `under-three-times`), arcs et enchaînements
  (`high-or-low`, `crane-and-mast`, `scaffold-sides`, `low-scaffold-pair`). Rien dans
  les tronçons `intense` de tours (lot 06). **Puis une file par route** (ajusté par
  l'utilisateur le 2026-12-12) : 39 familles, 80 tronçons sur 104 ; 28 familles à
  deux files, `twin-stairs` à trois (les deux escaliers et le centre), 10 à une.
  Sans pièces : `helicopters-slalom`, `zigzag-barrier`, `gate-wave`,
  `mast-corridor`, `double-wave`, `towers-under-bridges`, `site-wave` et tout le
  lot 06. Règle d'écriture :
  `docs/GUIDE-TRONCONS.md` §2 et §4 (règle 11).
- **Ramassage** (T3, `g2t/rules/game.hpp`) : `CoinRules` (`RulesSettings::coins` :
  `capture`, boîte autour du centre de l'avion, ±14 m en x, en y de −10 000 m
  (`kCoinsBelowAny` : sans limite sous l'avion, T5) à +12 m, −24 à +26 m
  en z ; `value` 1) ; `coin_pickup(state, settings)` → `CoinPickup` (volume et
  valeur du moment) : **le point d'extension de C25** (l'aimant agrandira le volume,
  le ×2 doublera la valeur). `Game::collect` (fin de `fly`, en vol seulement : rien
  pendant un crash ni la capture) balaie le volume du pas précédent au pas courant
  (`world::captures`, le test balayé partagé avec `check_coins`, T6) ;
  `GameState::coins` (compteur séparé du score), `GameState::taken` (`TakenCoins`) ; remis à zéro avec la partie. Le journal de fin de partie ajoute
  « N coins ». Tests (`tests/rules/coins_tests.cpp`, préfixe `pickup:`) : ligne
  prise en entier, pièces d'un autre couloir manquées puis prises depuis leur
  couloir, arc pris en sautant à son pied et manqué en passant dessous, invincible
  ramasse comme d'habitude, rien pendant le crash ou la capture puis tout à
  nouveau après la relance, même partie rejouée = mêmes pièces, sans allocation.
- **Affichage** (T4, `g2t/view/scene_view.hpp`) : `kCoinModel` (`pickup.coin`),
  `CoinLook` (`turns_per_second` 1, `wave_per_coin` 1/8 de tour par écart le long de
  z (phase = temps × vitesse + `wave_per_coin` × z / `spacing` : sans état), `bob` 0,6 m, `bob_period` 1,6 s ; pop :
  `pop_scale` 1,4, `pop_swell` 0,1 s, `pop_vanish` 0,12 s, `ride_along` 1 (part de la
  vitesse de l'avion que garde le pop), `sparks` : `anim::BurstSettings` 8 étincelles,
  60 m/s, freinage 8/s, 0,35 s, 2,2 m) ; `FrameContext::taken` (les `TakenCoins` de
  la partie, passés par l'app : la vue ne dépend pas des règles).
  `SceneView::add_coins` : les pièces non prises de `plane − 150 m` jusqu'au bout du
  brouillard, **même maillage donc un seul lot instancié**, même rotation et même
  flottement pour toutes (calculés du temps joué, figés par une pause). Les dernières
  prises (`TakenCoins::for_each_recent`) font leur pop là où elles étaient, avancées
  de `vitesse × temps depuis la prise` (sinon, à 275 m/s, le pop serait derrière la
  caméra en un dixième de seconde) ; les étincelles en étoile face à la caméra,
  graine = la pièce (rang du bloc, indice), toutes sur un même maillage : **un seul
  lot**. Aucun état par pièce. `SceneView::add` prend une échelle
  (`gfx::Transform::scale`). Ligne de debug (`--debug`, `?debug=1`) : « coins N »
  sous la ligne de l'ambiance ; journal de fin de partie : « …, N coins ».
- **Étincelles, générique** (`engine/anim/include/g2t/anim/burst.hpp`, pour C18 et
  C25) : `BurstSettings` (`count`, `speed`, `drag`, `lifetime`, `size`, `jitter`,
  `normal`), `burst_spark(settings, seed, index, since)` → `Spark {offset, size}` ou
  rien (avant, après la vie, au-delà du nombre) : position = direction en étoile dans
  le plan perpendiculaire à `normal` (angle régulier + bruit tiré de `mix64(seed,
  index)`) × `burst_distance` (vitesse freinée exponentiellement), taille qui décroît
  en `1 − (t/vie)²`. `BurstRing<Where, N>` : les dernières explosions en mémoire fixe
  (l'anneau plein oublie la plus ancienne), `for_each_alive(now, lifetime)` ; pour
  les effets qui n'ont pas d'instant à lire ailleurs (le crash) ; les pièces lisent
  les `TakenCoins` des règles. Tests `tests/anim/burst_tests.cpp`.
- **Maillage de l'étincelle** (`scene_view.cpp`, `upload_spark`) : un octaèdre d'1 m,
  8 triangles, or (#FFE16E), fait dans le code plutôt que dans l'atelier ; toutes ses
  faces ont la normale vers le haut (elle brille comme une facette au soleil, jamais
  à l'ombre). Lumière de contour pleine (`emphasized`). Pas de mélange additif (pas
  de pipeline dédié : à voir en C18).
- **Lueur de l'or** (T5) : `CoinLook::glow` (0,45) : pièces et étincelles rendent
  0,45 de leur couleur sans éclairage, en plus de la lumière de contour pleine
  (`emphasized`, comme les obstacles). Dans le shader éclairé existant, sans
  nouveau pipeline : `emphasis.z` du bloc `batch` (`color += albedo * emphasis.z`),
  rempli par `gfx::SceneRenderer::draw(…, glow)`, un tableau par maillage
  (`SceneView::glow_`). La palette du modèle n'a pas bougé.
- **Pièce plate** (046cd7e, autre sous-agent) : 8 × 8 × 1,07 m ; rien dans le code du
  monde, des règles ni de la vue ne dépendait de l'épaisseur (le centre reste à
  4 m, le dessin lit `bounds.center.y` du modèle).

## Tâches

- [x] T1 — **Modèle de la pièce** : famille dans l'atelier, catégorie `pickup`,
  catalogue ; dans la vue couloirs, une ligne et un arc de pièces autour de l'avion,
  avec le décor. *(critère : visible dans la galerie ; captures)*
- ⏸ Pause : validation du modèle par l'utilisateur. **Validé le 2026-12-12** (pièce
  dorée cartoon, étoile, 8 m, une tous les 20 m).
- [x] T2 — **Pièces dans le monde** : lignes et arcs tirés des cases `o`
  (décision 2), recyclés avec les blocs ; `world-check` vérifie qu'elles sont
  attrapables et les montre dans son rapport ; pièces ajoutées aux tronçons existants
  (respirations, routes bonus) avec la règle d'écriture dans `GUIDE-TRONCONS.md`.
  *(critère : `just world-check` vert, mêmes pièces pour une même seed)*
- [x] T3 — **Ramassage** dans les règles : volume de capture, compteur de la partie,
  remise à zéro à la relance, rien pendant un crash ou une capture. Tests : ligne
  ramassée en entier, pièce manquée, arc pendant un saut, partie rejouée = même
  compte. *(critère : tests verts)*
- [x] T4 — **Affichage** : dessin groupé, rotation en phase, flottement, animation de
  ramassage ; compteur dans la ligne de debug et au journal de fin de partie.
  *(critère : visible dans `just dev` et `just web` ; captures)*
- ⏸ Pause : validation par l'utilisateur (il joue et ramasse des pièces).
- [x] T5 — **Réglages et documentation** : taille, écart entre pièces, arcs, densité
  ajustés avec l'utilisateur ; Interfaces ; AGENT.md si un outil réutilisable est
  ajouté.
- [x] T6 — **Relecture qualité** par un sous-agent neuf, qui n'a pas écrit le code :
  respect d'AGENT.md (lisibilité, nommage, pas de duplication, réutilisation des
  outils), zéro allocation par image, coût sur mobile (dessins, nombre de pièces),
  solidité des points d'extension pour C25 ; corrections, puis rapport.
- ⏸ Pause : validation finale par l'utilisateur. **Validé le 2026-12-12.**

## Critères de fin

- Des pièces en lignes et en arcs apparaissent sur le parcours, toujours sur un chemin
  praticable.
- Elles tournent en vague et font un pop avec étincelles quand on les prend.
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
- 2026-12-12 — **T1, contour détaillé** (retour de l'utilisateur : plus de détail sur
  le contour). Crans réellement creusés (12 dents sur 24 facettes), rebord en relief
  sur chaque face (nouveau rôle `coin.rim`, plus clair, sinon le rebord ne se lisait
  pas de face), 24 facettes au lieu de 16. 228 → **484 triangles** (9,8 Ko). Réglages
  ajoutés : `notchDepth`, `rim`, `rimHeight`, `rimColor` (`sides` passe à 24). Captures
  avant/après (`rim-compare-*.png`). **À noter** : à la distance de la vue de jeu
  (≥ 40 m devant la caméra), les crans et le rebord ne se voient presque pas ; ils
  comptent de près (attraction vers l'avion en T4, boutique) et dans la silhouette
  quand la pièce tourne. Si le coût compte sur téléphone (T4/T6), `notchDepth: 0`
  ramène à 388 triangles, `sides: 16` à 356. Les dents, assez marquées, donnent un peu
  un air de roue dentée : `notchDepth` plus petit (0,08) si l'utilisateur le préfère.
  **Reste** : ⏸ validation du modèle par l'utilisateur, puis T2.
- 2026-12-12 — **T1, style « pièce dorée cartoon »** (retour de l'utilisateur : trop
  jaune, pas d'effet d'ombre, pièces plus grandes ; références de jeux mobiles, style
  générique, aucun jeu copié). Famille refaite : rebord épais biseauté, cuvette en
  pente à ombre peinte, disque central, emblème facetté ; deux variantes `star`
  (416 triangles) et `plane` (426) ; crans peints (les dents en roue dentée sont
  retirées, `notchDepth` les remet, adoucies). Palette `pickups` refaite (8 rôles,
  jaune / orange). Vue couloirs : curseur de diamètre, choix de l'emblème. Éclairage
  du jeu lu : la face vue est souvent dos au soleil, d'où l'ombre peinte (voir
  Interfaces). **Taille** comparée à 6, 8 et 10 m (vue de jeu, écart 2,5 × le
  diamètre) : **8 m, une tous les 20 m** proposé (à 6 m l'emblème ne se lit pas à
  distance, à 10 m une ligne vue de derrière devient un mur de pièces) ; `diameter`
  reste à 6 m tant que l'utilisateur n'a pas choisi. L'ancien fichier
  `assets/models/pickup-coin.glb` est retiré (remplacé par les deux variantes).
  **Reste** : ⏸ choix de l'emblème, de la taille et de l'écart par l'utilisateur,
  puis T2.
- 2026-12-12 — **T1 validée par l'utilisateur** (pause levée) : étoile, 8 m, une
  pièce tous les 20 m ; décisions 6 et 7 validées. Dernières retouches : étoile plus
  grande (pointes à 90 % du disque, branches plus larges, `starWaist` 0,5), plus
  bombée (apex 0,45 m au-dessus du disque à 6 m, au-dessus du rebord), pan clair
  presque blanc-jaune (#FFF6A8), pan foncé doré (#FFC62E), disque plus profond
  (#F2A51C) pour qu'elle en ressorte ; `diameter` 8 m par défaut, écart de la vue
  20 m ; variante avion supprimée (réglage `emblem`, géométrie, fichiers,
  choix de la vue). Un seul modèle, `pickup.coin` (`pickup-coin.glb`), 416 triangles.
  **Reste** : décision 9 (catégorie `pickup`) à confirmer, puis T2.
- 2026-12-12 — **T2 commencée** : décision 9 appliquée (catégorie `pickup` dans le jeu,
  `LIMITS.pickup`, `pickup.coin` en `pickup`).
- 2026-12-12 — **T2 faite** : pièces placées avec les blocs (lignes, arcs sur le vrai
  saut, lignes basses), recyclées avec eux, mêmes pièces pour une même seed ;
  validateur `check_coins` branché sur `world-check` (tronçons, seeds) ; pièces
  ajoutées à neuf tronçons (respirations, routes bonus) ; règle dans
  `GUIDE-TRONCONS.md`. `just world-check` : 0 bloqué, **489 459 pièces en 13 836
  files** sur 2 000 seeds, toutes attrapables. Le code du ramassage (T3) est déjà là,
  le validateur s'en sert pour son volume de capture. **Pièges rencontrés** : la
  dernière rangée d'un bloc ne peut placer ses pièces qu'une fois le bloc suivant
  connu (sinon la ligne se coupait au bout du bloc) ; un seul `World::advance` ne
  place pas plus de 12 blocs (taille de l'anneau) : le validateur avance par pas ;
  un arc dont le sommet est au-dessus de l'obstacle fait toucher sa queue (la descente
  est plus longue que la montée) : c'est le **milieu** du saut qui est au-dessus ;
  après un arc ou une ligne basse, ce qui suit appartient au tronçon (le validateur
  ne vole plus que jusqu'à la dernière pièce). **À noter** : les pièces des toits
  bonus de `high-step` et `foothold-roofs` sont vérifiées depuis le toit (l'appui
  lui-même reste trop précis pour le validateur, §10 du guide).
- 2026-12-12 — **T3 faite** : ramassage dans les règles (volume balayé, compteur à
  part, bits par bloc), six tests `pickup:`. **Point d'extension C25** :
  `coin_pickup(state, settings)` est le seul endroit qui dit le volume et la valeur
  d'une prise ; l'aimant et le ×2 y liront leur état dans `GameState`.
- 2026-12-12 — **T4 faite** : pièces dessinées en un lot instancié, rotation en
  phase (1 tour/s) et flottement (0,6 m sur 1,6 s), envol vers l'avion en 0,25 s en
  rétrécissant ; « coins N » dans la ligne de debug, « N coins » au journal de fin
  de partie. Vu en natif et sur le web (build de production, Chrome sans écran,
  WebGL2 : `breather-ramp`, 6 pièces prises sur la rampe). Captures (`--seed=0x29
  --invincible --debug`) : une ligne sur la rampe de `breather-ramp` (3,6 s), l'arc
  au-dessus de la charge de `gate-carrier` (4,8 s), des pièces qui filent vers
  l'avion (5,3 s). `just check world render web` : tout vert (2 000 seeds, 0
  bloqué, 489 459 pièces ; lint 0 ; smoke ; builds web). **À régler en T5** : vue de
  derrière, une ligne dans le couloir de l'avion se lit comme une colonne (comme dans
  le genre) ; l'or reste un peu terne face au soleil couchant (`cimes-golden`) ;
  pièces sans lumière de contour pleine (à essayer). **Reste** : ⏸ validation par
  l'utilisateur (il joue et ramasse des pièces).
- 2026-12-12 — **Formes à comparer** (l'utilisateur trouve les pièces du jeu « un peu
  bizarres », taille et forme) : trois versions dans la vue couloirs, liste « Pièces :
  forme », sans toucher au modèle exporté. Épaisseur totale (étoile comprise) et
  triangles : actuelle 2,27 m à 8 m (416) ; **A** plus plate, 8 m : 1,07 m, l'étoile
  sous le rebord (416) ; **B** 6,5 m : 1,84 m (416) ; **C** plate, 6,5 m : 0,87 m
  (416). Captures `shape-compare.png` (vue de jeu, de face et à mi-tour) et
  `shape-closeup.png`. Proposé : **A** (la forme plate corrige l'air « bizarre », le
  disque épais et l'étoile qui dépasse ; 8 m garde la lecture de l'étoile à
  distance), C si elles paraissent encore grandes. **Reste** : choix de
  l'utilisateur, puis reporter la forme choisie dans `DEFAULTS` (le modèle exporté).
- 2026-12-12 — **Forme A retenue par l'utilisateur** (plate, 8 m) : reportée dans les
  `DEFAULTS` de `coin` (`thickness` 0,8, `bevel` 0,2, `bowl` 0,25, `discHeight` 0,1,
  `relief` 0,14, à 6 m) ; `pickup.coin` fait 8,0 × 8,0 × 1,07 m, 416 triangles,
  l'étoile sous le rebord. Liste « Pièces : forme » retirée de la vue couloirs (le
  curseur de diamètre reste). Le volume de capture des règles ne dépend pas du modèle :
  `just test` (world-check compris) vert.
- 2026-12-12 — **Pause T4 : retour de l'utilisateur** (« c'est good ») et deux
  changements. Pièce plate (046cd7e, c6be3c1) : rien à adapter. Ramassage remplacé par
  un **pop avec étincelles** (décision 7) : brique générique `anim::burst_spark` /
  `BurstRing` (moteur, sans état, testée), maillage d'étincelle dans la vue, un lot
  pour les pièces et un pour les étincelles ; le pop suit l'avion. Captures
  `pop-1.png` (5,25 s, `gate-carrier`), `pop-2.png` (5,4 s : pièce gonflée et
  étincelles), `flat-coins.png`. **À noter pour T5** : au couchant, les étincelles
  restent mates (pas de lueur additive) ; la pièce plate vue de dos et de tranche (en
  phase, deux fois par tour) devient un trait fin.
- 2026-12-12 — **T5 commencée : écart de 20 à 40 m** (l'utilisateur : trop de
  pièces, trop rapprochées ; deux fois moins). Un seul réglage,
  `CoinSettings::spacing` ; vue couloirs à 40 m par défaut (curseur 5 à 80 m) ; guide
  et décision 6 à jour. Pièces par forme (40 seeds × 32 km de jeu, 150 à 275 m/s),
  avant → après : **arcs** 6 à 9+ → **3 à 6** (au moins 3 partout) ; **lignes
  basses** 4 à 5 → **2 à 3** (80 sur 107 n'en ont que 2) ; lignes 2 à 9+ → 1 à 9+,
  mais une ligne d'1 ou 2 pièces prolonge toujours un arc ou une ligne basse dans la
  même file : **aucune file isolée de moins de 8 pièces** (avant : toutes ≥ 12).
  `just world-check` : 0 bloqué, toutes attrapables. Capture `spacing-40.png`
  (`gate-carrier` : ligne par la porte, arc sur la charge) et `spacing-40-line.png`
  (rampe de `breather-ramp`). **À décider** : les lignes basses à 2 pièces (règle
  proposée : un minimum de 3 pièces par arc ou ligne basse, l'écart resserré sur
  cette forme seulement).
- 2026-12-12 — **T5 : au moins 3 pièces par arc et par ligne basse** (règle
  acceptée par l'utilisateur). `CoinSettings::min_shape_coins` (3) : une forme qui
  aurait moins de pièces sur la grille de 40 m en reçoit 3, réparties sur sa
  longueur ; les lignes gardent 40 m, l'arc suit toujours le vrai saut, et
  `check_coins` le valide. Test « an arc and a low line keep at least 3 coins »
  (à 40 m et à 120 m). Avant / après, en pièces par forme :

  | Forme | 20 m | 40 m | 40 m + minimum |
  |---|---|---|---|
  | Arc | 6 à 9+ | 3 à 6 | 3 à 6 (déjà ≥ 3) |
  | Ligne basse | 4 à 5 | 2 à 3 | **3** |
  | Ligne | 2 à 9+ | 1 à 9+ (jamais isolée) | inchangé |

  Capture `low-line-3.png` (`skybridge-trial`, vue de derrière : les pièces sous la
  passerelle s'alignent).
- 2026-12-12 — **T5, 1/4 : rotation décalée.** `CoinLook::wave_per_coin` (1/8 de tour
  par écart de 40 m) : la phase d'une pièce vient de sa position z, pas d'un état.
  Une ligne vue de derrière ondule et n'est plus jamais toute de tranche. Capture
  `wave.png` (ligne et arc de `gate-carrier`, ligne basse de `skybridge-trial`).
- 2026-12-12 — **T5, 2/4 : des pièces sur bien plus de tronçons.** Seuls des `o`
  ajoutés (aucun tronçon retouché, toujours 104 tronçons et les mêmes variantes) :

  | | familles avec pièces | tronçons (variantes comprises) | pièces / min | files / min |
  |---|---|---|---|---|
  | avant | 9 / 53 | 17 / 104 | 41,5 | 2,3 (une toutes les 26 s) |
  | après | 31 / 53 | 65 / 104 | 158,6 | 7,9 (une toutes les 7,6 s) |

  Mesure : `just world-check`, 2 000 seeds × 3 min depuis 0 s (951 518 pièces en
  47 606 files, contre 248 961 en 13 836). Un premier jet à 39 familles donnait une
  file toutes les 6 s sur 90 % des tronçons tirés : trop proche de « partout », huit
  familles retirées (`crane-alone`, `crane-past-tower`, `high-scaffold-pair`,
  `low-scaffold-masts`, `crossed-scaffolds`, `scaffold-high-low`, `scaffold-gate`,
  `climb-dive`). `world-check` complet vert : 0 alerte, 0 bloqué, toutes les pièces
  attrapées.
- 2026-12-12 — **T5, 3/4 : un or plus lumineux.** Au couchant (`cimes-golden`), pièces
  et étincelles étaient ternes, presque brunes. Essai 1 : lumière de contour pleine
  (`emphasized`, comme les obstacles) : les bords s'éclairent, les faces restent
  brunes. Essai 2, retenu : en plus, une **lueur** propre aux pièces (`CoinLook::glow`
  0,45 de leur couleur, sans éclairage) dans le shader existant (`emphasis.z`, aucun
  pipeline ajouté, même code GLSL en natif et WebGL2). Palette inchangée. Captures
  `gold-before.png` / `gold-after.png` (`gate-carrier`, couchant à 5,0 et 5,6 s, avec
  pop et étincelles, puis couvert à 5,0 s).
- 2026-12-12 — **T5, 4/4 : le smoke sur des pièces.** `just smoke` lance chaque
  capture sur `gate-carrier` en boucle (`--segment=gate-carrier`, même seed, même
  nombre de lancements : 4 ambiances × 6 ombres) : la ligne et l'arc de pièces sont en
  vue à 3 s, leur rendu est vérifié dans chaque ambiance et chaque réglage d'ombre.
  `AGENT.md` mis à jour.
- 2026-12-12 — **T5, point 5 : pièces prises en passant au-dessus.** Demande de
  l'utilisateur (décision 4 ajustée) : `CoinRules::capture` descend à −10 000 m sous
  le centre de l'avion (`kCoinsBelowAny`), garde +12 m au-dessus. `coin_pickup` reste
  le seul endroit qui décide ; `check_coins` lit le même volume (aucun code à
  changer : il ne peut que prendre plus de pièces). Test ajouté « ligne prise en
  passant au-dessus en sautant » (avec le volume d'avant, des pièces sont manquées) ;
  « arc manqué en passant dessous » inchangé et toujours vert. Sans capture ni
  lancement du jeu (consigne de l'utilisateur) : à juger en jouant.
- 2026-12-12 — **T5 : une file par route.** L'utilisateur a joué (« ça va ») et veut
  des pièces sur plus de chemins, surtout les chemins alternatifs. Seuls des `o`
  ajoutés ; toujours 104 tronçons, mêmes variantes (`stairs-roofs` et `twin-stairs`
  gardent des pièces symétriques : sinon leur miroir devenait un tronçon de plus).
  Les 8 familles retirées du premier jet reviennent.

  | | familles | tronçons (variantes comprises) | files par tronçon | pièces / min | files / min |
  |---|---|---|---|---|---|
  | début de T5 | 9 / 53 | 17 / 104 | 1 | 41,5 | 2,3 |
  | une file par tronçon | 31 / 53 | 65 / 104 | 1 | 158,6 | 7,9 |
  | une file par route | 39 / 53 | 80 / 104 | 1 à 3 (28 familles à 2, 1 à 3) | 324,8 | 17,3 |

  Pièces et files **posées** (2 000 seeds × 3 min, `just world-check` : 1 948 829
  pièces en 104 042 files) : un joueur n'en suit qu'une par endroit, environ la
  moitié. Essai écarté : les toits voisins de `stairs-roofs` ne donnaient qu'une
  pièce par file (retirés). `world-check` complet vert : 0 alerte, 0 bloqué, toutes
  attrapées.
- 2026-12-12 — **T6 faite** (relecture par un sous-agent neuf, sans lancer le jeu).
  Rien de grave : séparation monde / règles / vue respectée (la vue ne lit que
  `TakenCoins`, passé par l'app), aucune allocation en vol (blocs et `TakenCoins` en
  mémoire fixe, testé), même seed = mêmes pièces et même compte (testé), relance,
  crash, capture et invincible corrects, indices et bitsets bornés. Coût mesuré sur
  le papier : 2 lots de plus par image (pièces, étincelles), au pire ≈ 140 pièces
  vivantes jusqu'au bout du brouillard (≈ 40 en moyenne, 416 triangles chacune),
  au plus 256 étincelles ; la lueur est une multiplication-addition par fragment ;
  blocs +10,7 Ko chacun (128 Ko pour l'anneau), `TakenCoins` 1,2 Ko. **Corrigé** :
  une pièce prise disparaissait une image avant son pop (prise à la fin du pas, en
  avance sur le temps mélangé dessiné) et, à la fin d'une partie, les pops des
  dernières pièces revenaient d'un coup là où étaient les pièces (4781777) ; test
  de capture balayé partagé par les règles et le validateur, `world::captures`,
  testé seul (76c88a2) ; commentaires restés à « file vers l'avion » et à 20 m
  (5060ca9) ; vague de rotation dans la vue couloirs (9c45502) ; fiche et guide
  (objectif, critères, centre de la pièce). **Recommandé pour C25** : noter dans
  `TakenCoins::Taking` comment la pièce a été prise (aimant ou non) pour que la vue
  la fasse voler vers l'avion depuis son couloir ; le reste (volume, valeur) se
  branche sur `coin_pickup` sans rien refaire.
- 2026-12-12 — **Chantier terminé (version 0.15.0)** : validation finale par
  l'utilisateur après avoir joué. À sa demande, pas de smoke avant la clôture, et la
  relecture par un sous-agent neuf (T6) **ne devient pas** une étape obligatoire de
  tous les chantiers : le chef de projet la propose quand elle se justifie.
