# C10 — Le jet de chasse

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J3 | C04 (animation), C05 (pilotage, caméra), C06 (heurts, règles), C22 (atelier des modèles) |

## Objectif

Donner un **visage** à la règle des deux heurts. Aujourd'hui, un heurt de côté
ralentit l'avion, et un deuxième heurt dans les 8 s met fin à la partie, mais rien ne
le montre à l'écran. Quand le chantier est fini :

- au premier heurt, **deux jets de chasse** surgissent de derrière et se calent de
  part et d'autre de l'avion, un peu en retrait : le joueur **voit** qu'il est en
  sursis ;
- tant qu'ils sont là, ils suivent l'avion avec un peu de retard et font quelques
  manœuvres (ils penchent, ils se décalent), sans jamais gêner la lecture du parcours ;
- après un **vol propre** (pas de nouveau heurt pendant la fenêtre), ils décrochent,
  reculent et disparaissent ;
- au **deuxième heurt** pendant qu'ils sont là, ils rattrapent l'avion et l'encadrent :
  courte animation de capture, puis fin de partie ;
- au décollage, ils ne sont pas là (décidé pendant C22 : le départ reste un décollage
  seul).

## Périmètre

**Dans le périmètre :**
- le **modèle 3D** du jet de chasse, inventé, dans l'atelier des modèles (C22) ;
- l'**état de la poursuite** dans les règles de partie (`game/rules`) : absent,
  arrivée, présent, recul, capture ; calculé à partir des heurts, déterministe et
  testé ;
- son **affichage** : placement par rapport à l'avion et à la caméra, arrivée,
  suivi avec retard, manœuvres scénarisées (module `anim` de C04), recul ;
- l'**animation de capture** au deuxième heurt (remplace le crash actuel pour la fin
  « deux heurts ») ;
- de quoi l'essayer sans attendre un heurt : une touche ou une option de lancement
  de debug (C19) qui provoque un heurt ;
- le réglage des durées par l'utilisateur (temps visible, vitesse d'arrivée et de
  recul).

**Hors périmètre** (et chantier qui s'en charge) :
- le son du réacteur, l'alarme (C17) ;
- traînées, secousses de caméra, éclats à la capture (C18) ;
- un indicateur dans l'interface (« un heurt de plus et c'est perdu ») (C12) ;
- d'autres poursuivants, des livrées du jet (C15) ;
- toute IA physique : le jet ne pilote pas, il est mis en scène (décision de la
  roadmap).

## Décisions de conception

Validées par l'utilisateur le 2026-12-11.

1. **Le jet est visible exactement pendant la fenêtre des deux heurts** (8 s
   aujourd'hui, `bump_window`). Une seule règle pour le joueur : *tant que le jet est
   là, un heurt de plus et c'est perdu*. Quand la fenêtre se ferme, il recule (≈ 1,5 s)
   et disparaît.
2. **Deux jets, même modèle, un à gauche et un à droite, un peu en retrait** de
   l'avion *(proposé par l'utilisateur, 2026-12-11)*. Ils encadrent l'avion comme une
   escorte : la menace se lit tout de suite et ils ne cachent ni l'avion ni le couloir
   devant lui. Ils volent un peu plus haut que l'avion pour ne pas masquer les
   obstacles des couloirs voisins, et suivent ses changements de couloir (au bord de
   la grille, celui du côté extérieur survole le vide : pas de collisions,
   décision 5). Ils arrivent de derrière la caméra, par les bords de l'image.
3. **Capture : les deux jets remontent à hauteur de l'avion et le serrent de chaque
   côté, et l'avion « se rend »** : il ralentit et descend doucement, escorté, puis la
   partie se termine. Plus lisible qu'un second crash : le joueur comprend que ce sont
   les jets qui l'ont eu. Durée proche du crash actuel (≈ 1,5 s).
4. **Modèle : un jet de chasse inventé, low-poly à faces plates, sombre (gris acier)
   avec une touche de couleur vive**, silhouette très différente de l'avion du joueur
   (ailes en flèche, deux dérives) pour qu'on le reconnaisse d'un coup d'œil. Aucune
   vraie armée, aucun vrai modèle d'avion.
5. **Le jet ne touche rien** : il n'a pas de collisions. Il vole au-dessus des toits,
   derrière l'avion, là où le parcours est déjà passé. Pas d'interaction physique
   (décision de la roadmap : pas d'IA physique).
6. **L'état de la poursuite vit dans les règles, l'animation dans la vue.** Les
   règles disent *où en est* la poursuite (phase, depuis quand), ce qui se teste sans
   rendu et reste identique d'une partie rejouée à l'autre ; la vue en tire la
   position et les manœuvres (ressorts, tweens, timeline de C04). Même découpage que
   l'avion (simulation / attitude).
7. **Les manœuvres sont scénarisées et discrètes** : petit balancement, inclinaison
   quand l'avion change de couloir, décalage d'un côté à l'autre de temps en temps.
   Elles servent à le rendre vivant, pas à distraire du parcours.
8. **Un modèle par rôle dans le catalogue** (`chaser`), comme l'avion : C15 pourra
   ajouter des variantes sans toucher au code.
9. **Taille du jet : 26 m de long, 16 m d'envergure** (T1, **validée par
   l'utilisateur le 2026-12-11**). Un vrai chasseur fait 15 à 19 m ; à côté de l'avion de 48 m
   (46 m d'envergure), vu de derrière et sur un téléphone, il paraîtrait petit. Agrandi
   d'environ 1,4 fois, il reste nettement plus petit que l'avion (un tiers de son
   envergure) mais se lit d'un coup d'œil. Réglage `length` de la famille.
10. **Id `plane.chaser`, catégorie `plane`, non indispensable** (T1, **validé par
    l'utilisateur le 2026-12-11**) : il n'apparaît qu'après un premier heurt, il se télécharge donc
    après le premier écran (8,5 Ko). Les garde-fous des avions s'appliquent.
11. **Livrée : gris acier, bouts des dérives et des ailes ambre doux** (**validée par
    l'utilisateur le 2026-12-11**, « parfaite »). Après une première version au rouge
    vif jugée « pas belle », trois livrées sobres ont été comparées (a acier et ambre,
    b gris-bleu bicolore, c mat sombre à verrière dorée) ; a retenue, b et c retirées.
    Lisible sur les tours grises, l'ambre rappelle celui des grues et passerelles.
12. **Jets rapprochés de l'avion** (**validé par l'utilisateur le 2026-12-11** comme
    point de départ de T3) : dans la vue
    couloirs, 24 m sur le côté, 15 m en retrait, 6 m au-dessus (d'un centre à
    l'autre). Aucun contact : le point le plus proche est à 5,1 m (bout de l'aile de
    l'avion de ligne sous l'aile du jet) ; vus de derrière, les jets passent devant
    les bouts d'ailes de l'avion. En portrait, les deux jets restent dans l'image.
    Position en jeu à régler en T3.
13. **En portrait, jets à 17 m sur le côté** au lieu de 24 m (`portrait_side`), sinon
    leurs bouts d'ailes sortent de l'image (T3, **validé par l'utilisateur le
    2026-12-12**).
14. **L'arrivée (1,2 s) est comprise dans la fenêtre de 8 s** : les jets sont là
    exactement pendant `bump_window`, comptée depuis le heurt (T3, **validé par
    l'utilisateur le 2026-12-12**).
15. **Avec `--invincible`, un second heurt rapproché relance la fenêtre** au lieu de
    finir la partie (heurts de debug ; T3, **validé par l'utilisateur le
    2026-12-12**).
16. **Les jets montent au-dessus des obstacles des couloirs voisins** quand un
    obstacle arrive, au lieu de les traverser (demandé par l'utilisateur le
    2026-12-12, fait en T5). Approche simple et déterministe : les boîtes de
    collision des obstacles connus du monde, sans IA. Ce qui ne dépasse pas trop
    (flèche de grue, toit, passerelle : sommet à moins de `climb_max` 30 m au-dessus
    du jet), il le survole, le ventre 6 m au-dessus. Ce qui est trop haut (une tour
    entière du couloir voisin, jusqu'à 200 m au-dessus, fréquente dans la ville), il
    ne peut pas le survoler sans quitter l'image : il se décale de côté juste ce qu'il
    faut, vers l'avion (jamais à moins de 14 m de son axe) si la tour est à
    l'extérieur, vers l'extérieur (10 m au plus) si elle est dans le couloir de
    l'avion (que l'avion va quitter). Puis retour à sa place, sur ressorts, capture
    comprise (T5, **validé par l'utilisateur le 2026-12-12** : le décalage de côté pour les
    tours hautes).
17. **Glissade de capture arrêtée avant l'obstacle** : pendant la capture, l'avion
    glisse au plus jusqu'à 10 m (`surrender_margin`) avant le premier obstacle devant
    lui (boîtes de collision sur sa trajectoire, descente comprise) ; il freine
    seulement plus fort (même durée). Rien devant : environ 100 m comme avant (T5,
    **validé par l'utilisateur le 2026-12-12**).
18. **Capture un peu plus large** : `capture_squeeze` 1,5 m (au lieu de 3) et
    `capture_above` 5 m (au lieu de 4) : à 22,5 m, l'aile du jet ne frôle plus le bout
    d'aile de l'avion (T5, **validé par l'utilisateur le 2026-12-12**).

## Interfaces

- **Modèle** (T1) : `plane.chaser` dans `tools/assets/models.mjs` (catégorie `plane`,
  `essential: false`, `biomes: ["*"]`, pas de `collision` : décision 5), sans
  variantes : fichier `assets/models/plane-chaser.glb`, silhouette `plane.chaser` ;
  334 triangles, 16,1 × 7,0 × 26,0 m (largeur × hauteur × longueur), nez vers +z, posé
  sur y = 0 comme tout modèle. Rangé après `scenery.sign` :
  `tests/assets/library_tests.cpp` suppose que le panneau est le premier modèle
  téléchargé en arrière-plan.
- **Famille** `fighter-jet` (`tools/assets/families/fighter-jet.mjs`) : fuselage à
  arêtes vives (`loft`), verrière, entrées d'air (conduits à bouche sombre), ailes en
  flèche et empennages horizontaux, deux dérives inclinées vers l'extérieur, deux
  tuyères. Dessiné à environ 21 m puis mis à l'échelle. Réglages (`DEFAULTS`) :
  `length` (26 m), `finCant` (22°), et les couleurs (rôles de la palette) `body`
  (peau), `dark` (bouches d'entrée d'air, tuyères), `accent` (haut des dérives, bouts
  d'ailes), `canopy`.
- **Palette** (groupe `planes`, « Avions » dans le nuancier) : `chaser` #5C6672 (gris
  acier), `chaser.dark` #2E343B (bouches, tuyères), `chaser.amber` #E8B54D (bouts des
  dérives et des ailes), `chaser.canopy` #9FC6E0 (verrière). Livrée inventée, sans
  cocarde ni marquage.
- **Bibliothèque** : nouvelle forme `loft(sections, { color, back, front })`
  (`modeling/shapes.mjs`) : sections `{ z, points: [[x, y], …] }` vues de face, de
  l'arrière vers l'avant, même nombre de points ; une section réduite à un point ferme
  en pointe ; `color` peut être une fonction (côté, tranche) → rôle, comme `lathe`.
- **Vue couloirs** (`tools/gallery/lanes.js`) : case « Jets de chasse (après un
  heurt) », cochée par défaut, gardée au rechargement ; curseurs « Jets : écart sur
  le côté » (24 m), « Jets : retrait » (15 m, du centre de l'avion au centre du jet),
  « Jets : au-dessus de l'avion » (6 m), gardés comme les autres et remis par
  « Valeurs proposées ». Vue seulement : la position en jeu se règle en T3.
- **Poursuite dans les règles** (T2, `g2t/rules/game.hpp`) : `rules::Chase`
  (`Absent`, `Arriving`, `Present`, `Leaving`, `Capture`) dans `GameState::chase`, et
  `GameState::chase_time` (temps passé dans la phase, hors pause). En vol, la phase est
  tirée du dernier heurt et du temps de vol de la simulation par la fonction pure
  `rules::chase_at(bumps, last_bump_time, now, settings)` → `ChaseAt { chase, time }` :
  `Arriving` pendant `RulesSettings::chase_arrival` (1,2 s) après le heurt, `Present`
  jusqu'à la fin de `bump_window` (8 s, comptées depuis le heurt, arrivée comprise :
  décision 1), `Leaving` pendant `chase_leave` (1,5 s), puis `Absent`. Le second heurt
  rapproché met la partie en `Crashing` (raison `Bumps`) **et** la poursuite en
  `Capture`, qui dure jusqu'à la partie suivante (`chase_time` avance avec
  `phase_time`, s'arrête en pause). Un heurt pendant `Leaving` est un premier heurt (la
  fenêtre est fermée) : retour en `Arriving`. Nouvelle partie : `Absent`. Au journal :
  `rules: chase arriving`… à chaque changement ; `name(Chase)`.
- **Heurt de debug** (T2) : `rules::Game::bump_now()` : un heurt comme si l'avion avait
  touché quelque chose, au prochain pas de vol (hors pause), compté comme les autres
  (ralentissement, poursuite) ; ignoré si la partie ne vole pas. Avec `--invincible`,
  il compte aussi, mais un second heurt rapproché relance seulement la fenêtre (pas de
  fin) ; les vrais contacts restent seulement notés au journal.
- **Affichage des jets** (T3, `g2t/view/jet_escort.hpp`) : `view::JetEscort`
  (`update(plane, eye_z, portrait, frame, dt)`, `visible()`, `jets()` → deux
  `JetPose { position, rotation }`, 0 à gauche de l'avion (+x), 1 à droite), réglages
  `view::JetEscortSettings` (une seule struct, valeurs de départ à régler en T5) :
  place `side` 24 m, `back` 15 m, `above` 6 m (décision 12), `portrait_side` 17 m
  (téléphone en portrait, mélangé par `portrait_amount`) ; arrivée depuis 40 m
  derrière la caméra, 70 m sur le côté, 16 m plus haut (`arrival_*`, courbe
  `CubicOut`) : ils entrent par les bords de l'image ; départ vers 240 m derrière,
  40 m plus loin sur le côté, 18 m plus haut (`leave_*`, `QuadIn`) ; suivi avec
  retard par un ressort (`follow_frequency` 1,6 Hz, amorti 0,85), retard borné à
  `max_lag` (7 m de côté, 2 m en hauteur : l'avion ne leur rentre jamais dedans) ;
  inclinaison, lacet et tangage sur ressorts selon leur propre vitesse (ils penchent
  quand l'avion change de couloir et en arrivant) ; manœuvres (décision 7) : balancement
  de 0,8 m et 4° de roulis sur 2,8 s, les deux jets décalés, et toutes les 2,5 s un jet
  à tour de rôle se décale un peu (table de six décalages, jamais plus bas, au plus 2 m
  vers l'intérieur, ressort doux). Pause : `dt` nul, tout se fige. Testé sans GPU
  (`tests/view/jet_escort_tests.cpp`, dont « les deux jets dans l'image en paysage et
  en portrait, dans chaque couloir »).
- **Dans la scène** : `view::FrameContext::escort` (`std::optional<EscortFrame>` :
  `EscortStage` `Arriving` / `Present` / `Leaving` / `Capture`, `progress` 0 à 1 de
  l'arrivée ou du départ ; vide = absents), rempli par l'app depuis `GameState::chase`
  et `chase_time` (mélangés comme le crash). `view::kChaserModel` (`plane.chaser`, à
  côté de `kPlaneModel`) : tant que le vrai modèle n'est pas arrivé (silhouette), les
  jets ne sont pas dessinés. Ils ont le contour vif de l'avion et des obstacles et
  portent une ombre.
- **Capture** (T4, décision 3) : au second heurt rapproché (`EscortStage::Capture`,
  `progress` = `chase_time / crash_time`), les jets quittent leur place et viennent à
  hauteur de l'avion, plus serrés : `capture_squeeze` 1,5 m plus près que leur place
  (22,5 m en paysage, 15,5 m en portrait ; 3 m en T4, élargi en T5, décision 18),
  `capture_above` 5 m au-dessus (4 m en T4),
  `capture_back` 4 m en retrait, atteint dans les premiers `capture_reach` (60 %) de
  la capture (courbe `SineInOut`), sans plus de décalages. L'avion « se rend » :
  `view::surrender(temps, vitesse, au-dessus du vol, place devant)` → `Surrender {
  forward, sink, pitch, level }` : il continue sur sa lancée en ralentissant jusqu'à
  l'arrêt en `surrender_glide` (0,8 s, d'abord à sa vitesse, `QuadOut` : environ
  100 m à 250 m/s, moins s'il y a un obstacle devant, décision 17), descend de `surrender_sink` (7 m) sous sa hauteur de vol en
  `surrender_time` (1,5 s, `SineInOut`), le nez un peu bas (`surrender_pitch` −6°),
  les ailes remises à plat ; caméra et jets le suivent. Réglages dans
  `JetEscortSettings`. Le crash de face garde sa plongée (`CrashSettings`). Si le
  modèle du jet n'est pas arrivé, l'avion se rend seul (même mouvement, lisible).
  Fin de partie et relance inchangées (`crash_time`, `restart_guard`).
- **Temps des animations après la fin** : `view::FrameContext::ended` (secondes
  depuis la fin de partie, `Crashing` puis `Over`, mélangées ; 0 en vol), rempli par
  l'app : la scène anime avec `temps de vol + ended`, donc ressorts (avion, caméra,
  jets) et mouvements continuent après l'arrêt de la simulation, et se figent en
  pause. Effet de bord sur le crash de face : ses ressorts (attitude, caméra)
  finissent de se poser au lieu de se figer net.
- **Provoquer un heurt** (T3, C19) : touche **`B`** avec `--debug` / `?debug=1`
  (aide : `… T segments  B bump`) ; option `--bump-at=3` ou `--bump-at=3,6` (secondes
  de vol de chaque partie, dans l'ordre, 8 au plus), `?bump_at=3,6` sur le web. Deux
  heurts à moins de 8 s : capture et fin de partie ; avec `--invincible`, le second
  relance seulement la fenêtre. Exemples : `just dev --debug` puis `B` ;
  `just dev --seed=1 --invincible --bump-at=3 --screenshot=build/jets.png --after=7`.
- **Capture d'écran** : `--after=` compte maintenant le temps de la partie (et non
  plus le vol) : une capture après la fin de partie (crash, capture par les jets)
  est possible ; identique tant que l'avion vole (la partie démarre seule).
- **Fin par un crash** (de face) pendant que les jets sont là (`Arriving` ou
  `Present`) : ils décrochent (`Leaving` depuis le crash, `chase_leave`, puis `Absent`,
  pendant `Crashing` et `Over`) ; s'ils partaient déjà, ils finissent de partir (T4,
  **validé par l'utilisateur le 2026-12-12**, ainsi que la capture et l'effet de bord
  des ressorts qui finissent de se poser). À terme, l'utilisateur veut remplacer la
  plongée du crash de face par une explosion à particules : noté pour C18 (pas ici).
- **Au-dessus des obstacles** (T5, décision 16, `g2t/view/jet_escort.hpp`) :
  `view::way_of(environnement, temps, jet, côté, vitesse)` → `JetWay { top, tuck }` :
  ce qui est sur le chemin d'un jet (boîtes de collision sous ses ailes, de sa queue
  jusqu'où il sera dans `climb_ahead` s) : `top` le plus haut sommet à survoler (monde,
  vide : rien), `tuck` les mètres de décalage vers l'avion (négatif : vers
  l'extérieur) pour les tours trop hautes. La scène le calcule à chaque image à la
  place de chaque jet avant montée et décalage (`JetEscort::bases()`), à vitesse
  nulle après la fin de partie, et le donne par `JetEscort::avoid(ways)` avant
  `update` ; deux ressorts par jet (`climb`, `tuck`, `climb_frequency`, sans
  rebond). `view::room_ahead(environnement, temps, avion, boîte de l'avion,
  descente, portée)` : la place libre devant le nez de l'avion jusqu'au premier
  obstacle sur sa trajectoire (portée si rien), pour la glissade de capture
  (décision 17).
- **Parcourir les boîtes des obstacles** (T5, `g2t/view/obstacle_boxes.hpp`) :
  `view::for_each_obstacle_box<kMax = 64>(environnement, temps, origine, de, à,
  visite)` : chaque boîte de collision (tournée, placée au temps donné, relative à
  `origine`) des obstacles entre `de` et `à` (z monde). Partagé par la vue de debug
  `--draw=collision` et les jets.
- **Réglages** (T5) : pas d'interface en jeu ; on change la valeur dans le code et on
  relance. Jets : struct `view::JetEscortSettings` dans
  `game/view/include/g2t/view/jet_escort.hpp` ; règles : `rules::RulesSettings` dans
  `game/rules/include/g2t/rules/game.hpp`.

  | Groupe | Réglage | Valeur | Où | Effet |
  |---|---|---|---|---|
  | Place | `side` / `back` / `above` | 24 / 15 / 6 m | `JetEscortSettings` | Écart sur le côté, retrait et hauteur de chaque jet par rapport au centre de l'avion. |
  | Portrait | `portrait_side` | 17 m | `JetEscortSettings` | Écart sur le côté sur un téléphone tenu droit (mélangé avec `side` selon l'orientation). |
  | Suivi | `follow_frequency` / `follow_damping` | 1,6 Hz / 0,85 | `JetEscortSettings` | Raideur du ressort qui tire les jets derrière l'avion : plus haut, ils suivent plus vite. |
  | Suivi | `max_lag` | 7 m côté, 2 m hauteur | `JetEscortSettings` | Retard maximal sur l'avion quand il change de couloir. |
  | Suivi | `max_bank` / `bank_speed` | 40° / 120 m/s | `JetEscortSettings` | Inclinaison maximale et vitesse de côté qui la donne. |
  | Arrivée | `chase_arrival` | 1,2 s | `RulesSettings` | Durée de l'arrivée après le premier heurt. |
  | Arrivée | `arrival_behind_eye` / `arrival_side` / `arrival_above` | 40 / 70 / 16 m | `JetEscortSettings` | D'où ils arrivent (derrière la caméra, sur le côté, plus haut) : ils entrent par les bords. |
  | Présence | `bump_window` | 8 s | `RulesSettings` | Durée de présence depuis le heurt, arrivée comprise ; c'est aussi la fenêtre des deux heurts (change la règle). |
  | Départ | `chase_leave` | 1,5 s | `RulesSettings` | Durée du départ après un vol propre (ou un crash de face). |
  | Départ | `leave_back` / `leave_side` / `leave_above` | 240 / 40 / 18 m | `JetEscortSettings` | Où ils repartent (loin derrière, un peu sur le côté et plus haut). |
  | Manœuvres | `sway_height` / `sway_roll` / `sway_period` | 0,8 m / 4° / 2,8 s | `JetEscortSettings` | Balancement lent de haut en bas avec un peu de roulis. |
  | Manœuvres | `shift_every` / `shift_frequency` | 2,5 s / 0,5 Hz | `JetEscortSettings` | Toutes les 2,5 s, un jet à tour de rôle se décale un peu, sur un ressort doux. |
  | Capture | `crash_time` | 1,5 s | `RulesSettings` | Durée de la capture avant l'écran de fin. |
  | Capture | `capture_squeeze` / `capture_above` / `capture_back` | 1,5 / 5 / 4 m | `JetEscortSettings` | Les jets se resserrent de tant, montent de tant et reculent de tant autour de l'avion. |
  | Capture | `capture_reach` | 0,6 | `JetEscortSettings` | Part de la capture pour atteindre leur place de capture. |
  | Capture | `surrender_glide` / `surrender_sink` / `surrender_pitch` | 0,8 s / 7 m / −6° | `JetEscortSettings` | L'avion glisse jusqu'à l'arrêt en 0,8 s, descend de 7 m, le nez un peu bas. |
  | Capture | `surrender_margin` | 10 m | `JetEscortSettings` | La glissade s'arrête au moins à cette distance du premier obstacle devant. |
  | Obstacles | `climb_ahead` | 0,8 s | `JetEscortSettings` | Jusqu'où devant un jet regarde (en temps de vol) : plus grand, il monte plus tôt. |
  | Obstacles | `climb_clearance` | 6 m | `JetEscortSettings` | Hauteur du ventre du jet au-dessus du sommet survolé. |
  | Obstacles | `climb_max` | 30 m | `JetEscortSettings` | Au-delà de cette hauteur au-dessus du jet, il ne survole plus : il se décale de côté. |
  | Obstacles | `tuck_side` / `spread_max` | 14 m / 10 m | `JetEscortSettings` | Au plus près de l'axe de l'avion en se décalant vers lui ; au plus loin vers l'extérieur. |
  | Obstacles | `climb_frequency` | 1,2 Hz | `JetEscortSettings` | Raideur des ressorts de montée et de décalage : plus haut, plus vif. |
  | Obstacles | `climb_margin` / `half_span` / `half_length` / `belly` | 2 / 8,1 / 13 / 3,5 m | `JetEscortSettings` | Taille du jet (avec une marge) pour savoir ce qui est sous lui. |

## Tâches

- [x] T1 — **Modèle du jet** : dans l'atelier (C22), ajouté au catalogue, vu dans la
  galerie **de part et d'autre de l'avion du joueur, sur la grille des couloirs et avec le décor**,
  à l'échelle. *(critère : le modèle est dans la galerie ; captures jointes)*
- ⏸ Pause : validation du modèle par l'utilisateur. *Passée le 2026-12-11.*
- [x] T2 — **Poursuite dans les règles** : phases (absent, arrivée, présent, recul,
  capture) et leurs instants dans `GameState`, tirées des heurts et de la fenêtre ;
  la fin « deux heurts » passe par la capture. Tests : premier heurt → arrivée,
  vol propre → recul puis absent, second heurt → capture puis fin, pause, relance.
  *(critère : tests verts, une partie rejouée donne les mêmes phases)*
- [x] T3 — **Affichage du jet** : placement des deux jets (décision 2), arrivée par les bords, suivi
  avec retard, manœuvres (décision 7), recul ; touche ou option de debug qui provoque
  un heurt. *(critère : visible dans `just dev` et `just web` ; captures)*
- ⏸ Pause : validation par l'utilisateur (il provoque des heurts et regarde les jets
  arriver, le suivre, puis décrocher).
- [x] T4 — **Capture** : animation du second heurt (décision 3), puis fin de partie
  et relance comme aujourd'hui. *(critère : visible, relance inchangée)*
- [x] T5 — **Réglages et documentation** : durées et placement ajustés avec
  l'utilisateur ; **les jets montent au-dessus des obstacles des couloirs voisins
  quand un obstacle arrive** (décision 16, demandé par l'utilisateur le 2026-12-12) ;
  Interfaces, AGENT.md si un outil réutilisable est ajouté.
- ⏸ Pause : validation finale par l'utilisateur.

## Critères de fin

- Au premier heurt, les deux jets apparaissent et restent visibles sans cacher le parcours.
- Après un vol propre, ils reculent et disparaissent.
- Un second heurt pendant qu'ils sont là : ils encadrent l'avion, la partie se termine.
- Au décollage, ils ne sont pas là.

## Risques et questions ouvertes

- **Lisibilité en portrait** : l'image est étroite ; les deux jets sur les côtés
  risquent d'en sortir en partie. Les rapprocher de l'avion en portrait si besoin. À
  vérifier dans les deux orientations (T3).
- **Les jets traversent les tours** : sans collisions, une tour haute du couloir
  voisin peut passer à travers un jet ; à voir en jeu (T3), sinon les faire monter
  au-dessus quand une tour arrive.
- **Constaté en T3** : les jets traversent ce qui dépasse dans les couloirs voisins
  (ex. la flèche d'une grue, seed 1 vers 7 s de vol : capture
  `landscape-7.png`), comme prévu sans collisions. Pas corrigé (à juger par
  l'utilisateur à la pause). Décision de l'utilisateur (2026-12-12) : les faire
  monter au-dessus quand un obstacle arrive, en T5 (décision 16). Possible aussi : un bout d'aile de l'avion très incliné
  (35°) qui frôle un jet pendant un changement de couloir (retard borné, non vu en
  capture).
- **Portrait** : à 24 m, les bouts d'ailes extérieurs sortent de l'image en portrait
  (calcul sur la vraie caméra, test) : rapprochés à 17 m en portrait
  (`portrait_side`, décision 13, validée le 2026-12-12). Pas de capture en portrait : aucune option de
  taille de fenêtre en natif.
- **Fenêtre de 8 s** : peut paraître longue avec un jet à l'écran ; réglable en T5
  (ça change aussi la règle des deux heurts, donc à décider avec l'utilisateur).

## Journal

- 2026-12-11 — Fiche écrite par le chef de projet (statut `Brouillon`).
- 2026-12-11 — Deux jets de part et d'autre de l'avion (idée de l'utilisateur) ;
  fiche **validée par l'utilisateur** (statut `Planifié`).
- 2026-12-11 — Chantier commencé (statut `En cours`) : T1, le modèle du jet.
- 2026-12-11 — **T1 faite** (en attente de la validation de l'utilisateur, ⏸) : jet
  inventé `plane.chaser` (famille `fighter-jet`, 342 triangles, 26 × 16,1 m, gris
  acier et rouge vif), forme `loft` ajoutée à la bibliothèque (avec ses tests), quatre
  rôles de palette `chaser*`, deux jets dans la vue couloirs (case et trois curseurs).
  `just assets` deux fois : mêmes octets ; `just check render web` passe. À confirmer
  par l'utilisateur : taille (décision 9), id et catégorie (décision 10), position des
  jets dans la vue. Reste : T2 à T5. Pièges : une famille doit poser son modèle sur
  y = 0 (test `model-list.test.mjs`) ; le test de streaming de `library_tests.cpp`
  suppose que `scenery.sign` est le premier modèle non indispensable de la liste
  (jet rangé après lui, aucun test C++ modifié) ; le test de la palette n'acceptait
  que trois groupes (`planes` ajouté) ; en portrait, aux valeurs par défaut (46 m sur
  le côté), les jets sortent presque de l'image de la vue couloirs (à 30 m, ils
  entrent) : à régler en T3 (risque déjà noté).
- 2026-12-11 — **T1 reprise** après les retours de l'utilisateur (rouge « pas beau »,
  jets trop loin) : trois livrées sobres en variantes (décision 11), réglages `belly`
  et `stripe` dans la famille, entrées d'air redessinées (conduit qui sort du flanc,
  bouche sombre, au lieu d'une boîte posée) ; jets rapprochés dans la vue couloirs,
  24 / 15 / 6 m (décision 12, aucun contact : 5,1 m au plus près) ; liste de livrée
  dans la vue. Ancien fichier `plane-chaser.glb` retiré (remplacé par les trois
  variantes ; `just assets` ne supprime pas un fichier devenu inutile). Reste : le
  choix de la livrée (puis retirer les deux autres et leurs rôles), la pause ⏸.
- 2026-12-11 — **T1 validée par l'utilisateur** (pause passée) : livrée a
  « parfaite », taille de 26 m, `plane.chaser` non indispensable et position 24 / 15 /
  6 m validés (décisions 9 à 12). Livrées b et c retirées : variantes, rôles de
  palette (`chaser.blue`, `.pale`, `.smoke`, `.matte`, `.gold`), fichiers et liste de
  la vue couloirs ; réglages `belly` et `stripe` retirés de la famille (inutiles pour
  la livrée retenue). Le jet redevient un modèle sans variantes
  (`plane-chaser.glb`) ; aucun fichier orphelin dans `assets/models`. Prochaine
  tâche : T2.
- 2026-12-11 — **T2 et T3 faites** (en attente de la validation de l'utilisateur, ⏸) :
  poursuite dans les règles (`rules::Chase`, `chase_at`, `Game::bump_now`, 8 tests),
  deux jets dans la scène (`view::JetEscort`, 7 tests), touche `B` et
  `--bump-at=` / `?bump_at=` pour provoquer un heurt. Captures en paysage (arrivée,
  présents, départ, capture). À confirmer par l'utilisateur : `portrait_side` 17 m
  (décision 12 en portrait), arrivée en 1,2 s (dans la fenêtre de 8 s), heurt de
  debug compté même avec `--invincible` (sans fin de partie). Reste : T4 (animation
  de capture), T5. Pièges : `--after=` comptait le temps de vol, figé à la fin de
  partie : une capture demandée après une fin ne venait jamais et le jeu restait
  ouvert (corrigé : temps de la partie) ; les jets traversent les obstacles des
  couloirs voisins (grue) ; pas de capture en portrait en natif.
- 2026-12-12 — Validé par l'utilisateur : T2 et T3 (rendu des jets en jeu), décisions
  13 à 15 ; jets au-dessus des obstacles voisins demandés pour T5 (décision 16).
- 2026-12-12 — **T4 faite** : capture au second heurt (jets serrés à hauteur de
  l'avion, l'avion ralentit et descend, escorté), `view::surrender`,
  `FrameContext::ended` (animations après la fin de partie) ; crash de face pendant
  que les jets sont là : ils décrochent (à confirmer). Tests : règles (crash avec les
  jets), vue (place de capture dans l'image en paysage et portrait, glissade et
  descente). Captures paysage à 5,0 / 5,3 / 5,6 / 6,0 / 6,6 s (`--bump-at=3,5`).
  Reste : T5 (réglages, jets au-dessus des obstacles voisins). Pièges : pendant la
  fin de partie la simulation ne tourne plus, et toutes les animations de la vue
  (réglées sur le temps de vol) se figeaient : d'où `ended`. En capture, un jet peut
  traverser une grue du couloir voisin (T5) ; à 21 m, l'aile d'un jet passe juste
  au-dessus du bout d'aile de l'avion (à juger, `capture_squeeze`).
- 2026-12-12 — Validé par l'utilisateur : T4 (la capture), décision « crash de face
  pendant que les jets sont là → ils décrochent », effet de bord des ressorts au
  crash de face (accepté pour l'instant ; explosion à particules notée pour C18).
- 2026-12-12 — **T5 faite** (en attente de la validation finale, ⏸) : jets
  au-dessus des obstacles (décision 16 : survol de ce qui dépasse peu, décalage de
  côté devant les tours hautes), glissade de capture arrêtée avant l'obstacle
  (décision 17), capture un peu plus large (décision 18), tableau des réglages dans
  Interfaces, `view::for_each_obstacle_box` partagé avec la vue de debug. Tests :
  `way_of` (rien, flèche de grue, tour voisine des deux côtés, tour du couloir de
  l'avion), montée et décalage puis retour, `room_ahead` et glissade raccourcie.
  Captures seed 1 avant / après (grue vers 7 s, capture 5,6 / 6,6 s, tours 10,2 et
  11,8 s). À confirmer par l'utilisateur : décisions 16 (décalage de côté pour les
  tours hautes), 17 et 18. Reste : la validation finale, puis le passage à
  « Terminé » et le CHANGELOG. Pièges : dans la ville, la plupart des boîtes
  rencontrées par un jet sont des tours entières (jusqu'à 200 m au-dessus de lui) :
  les survoler toutes le sortirait de l'image, d'où le décalage de côté ; chercher ce
  qui gêne à la place affichée (après montée) faisait osciller le jet (il montait,
  ne voyait plus l'obstacle, redescendait) : on cherche à sa place avant montée et
  décalage (`bases()`).
- 2026-12-12 — Décisions 16 à 18 validées par l'utilisateur. **Chantier terminé**,
  validé par l'utilisateur : version 0.14.0. Reste pour plus tard : explosion au crash
  de face (C18), son du réacteur et alarme (C17), indicateur « un heurt de plus » (C12).
