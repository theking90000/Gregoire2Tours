# C05 — Pilotage de l'avion

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J1 | C01, C03, C04 (livrés) |

## Objectif

Donner au jeu **la sensation de pilotage d'un runner** à la Subway Surfers : des
réactions vives et nettes, une caméra proche qui accompagne l'avion, une vitesse qui
monte. On s'inspire de la sensation du genre, sans rien copier de ce jeu.

Quand le chantier est fini, dans `just dev` et `just web` :
- un swipe ou une flèche gauche/droite fait **glisser l'avion d'un couloir à l'autre
  en une fraction de seconde**, en s'inclinant ; on peut enchaîner deux couloirs d'affilée
  ou changer d'avis en plein mouvement ;
- haut : l'avion **se cabre** et monte d'un étage ; bas : il **pique** et descend d'un
  étage. Après un court moment, il **revient de lui-même à l'altitude de croisière**
  (règle validée, roadmap §3) ;
- la **vitesse augmente** au fil de la partie, et on la sent : décor qui défile plus
  vite, champ de vision qui s'élargit un peu ;
- la **caméra**, plus basse et plus proche qu'aujourd'hui, suit l'avion avec un léger
  retard ;
- la **largeur des couloirs** a été rejugée en jeu par l'utilisateur et fixée.

L'avion traverse toujours les obstacles : les collisions arrivent avec C06.

## Périmètre

**Dans le périmètre :**
- **simulation du vol** (`sim`, sans rendu, déterministe, testée) : position continue
  de l'avion sur la grille, changement de couloir, cabré et piqué, retour automatique
  à la croisière, vitesse croissante, ordres reçus pendant un mouvement, bord de la
  grille ;
- **attitude de l'avion à l'écran** (`view`) : roulis, tangage, léger lacet, avec les
  outils d'`anim` (ressorts, lissage) ;
- **caméra qui suit** : remplace la caméra provisoire de C01 (`view::chase_camera`) ;
- **impression de vitesse** : champ de vision qui s'élargit avec la vitesse ;
- **largeur des couloirs** (remarque de l'utilisateur à la pause de C01) : la
  rejuger en jeu, puis l'écrire dans `tools/assets/lanes.mjs` et `sim/lanes.hpp` ;
- tous les réglages (durées, vitesses, caméra) **regroupés en données** pour être
  réglés en direct plus tard (C19).

**Hors périmètre** (et chantier qui s'en charge) :
- collisions, crash, ralentissement après un choc, machine à états de la partie (C06) ;
- **tolérance d'entrée tardive** (pardonner un ordre arrivé un peu trop tard pour
  éviter un obstacle) : sans obstacles qui comptent, rien à tolérer ; à placer en C06
  (décision 8) ;
- génération du monde : le décor de démonstration de C01 reste en place (C07) ;
- la courbe de vitesse définitive, réglée avec les obstacles (C09) ; C05 livre le
  mécanisme et une courbe provisoire ;
- les effets : traînées, secousses, lignes de vitesse, flou (C18) ;
- le « look » Subway Surfers : couleurs, décor dense, habillage (C16) ;
- l'affichage de la vitesse ou de la distance (C12) ; le réglage en direct (C19).

## Décisions de conception

Validées par l'utilisateur le 2026-12-07 (toutes, recommandations retenues) ; les
valeurs chiffrées sont des points de départ, affinés à la pause selon ses retours.

1. **La simulation possède la position réelle de l'avion, y compris en plein
   mouvement.** C06 testera les collisions sur cette position ; si elle n'existait que
   dans la vue, l'image et les règles ne seraient pas d'accord.
2. **Changement de couloir court et net** : environ 0,2 s, courbe rapide au départ et
   douce à l'arrivée. C'est ce qui donne la vivacité du genre ; la valeur exacte se
   règle à la pause.
3. **Ordres pendant un mouvement : l'avion change de cible tout de suite.** Gauche
   pendant un glissement vers la droite le fait repartir aussitôt ; deux fois gauche
   enchaîne deux couloirs. Pas d'attente : le joueur garde l'impression de tout
   contrôler. Au plus un ordre en attente par axe si besoin (par exemple « bas » reçu
   pendant la montée).
4. **Haut et bas sont temporaires** : cabré vers l'étage du dessus (ou piqué vers
   celui du dessous), tenue environ 0,8 s, puis retour en douceur à la croisière. Bas
   pendant une montée annule la montée et pique ; haut pendant un piqué fait l'inverse.
   C'est l'équivalent du saut et de la roulade du genre, et la règle « retour à la
   croisière » déjà validée.
5. **Bord de la grille** : l'ordre est refusé (pas de tour du monde) et l'avion fait
   un petit **à-coup de roulis** vers le bord, pour que le joueur comprenne que son
   ordre a été reçu. Pas de pénalité avant C06.
6. **Vitesse croissante** : départ vers 70 m/s (vitesse actuelle de la démo), montée
   progressive vers environ 2× en quelques minutes, puis plafond. Courbe provisoire,
   réglée avec les obstacles en C09. Les durées de mouvement **ne raccourcissent pas**
   avec la vitesse au départ ; à rejuger à la pause.
7. **Caméra « runner »** : plus basse et plus proche que celle de C01, centrée
   derrière l'avion, suit ses déplacements latéraux et verticaux avec un léger retard
   (ressort), regarde un peu devant. Le champ de vision s'élargit de quelques degrés
   avec la vitesse. Les trois couloirs restent visibles en portrait (règle de C01
   conservée).
8. **Tolérance d'entrée tardive déplacée en C06** (prévue en C05 par la roadmap) : les
   ordres sont déjà datés à l'instant précis du toucher (C03), donc rien n'est perdu ;
   pardonner un ordre un peu tardif n'a de sens qu'avec des collisions.
9. **Largeur des couloirs essayée en jeu sans recompiler** : deux ou trois largeurs
   proposées (par exemple 56 m actuelle, 46 m, 40 m), choisies par une option de
   lancement comme `--start-km` (`?lanes=…` dans le navigateur). Le choix final est
   écrit dans `lanes.mjs` et `lanes.hpp` (le test de cohérence reste), puis vérifié
   dans la galerie. Plus étroit, l'avion se déplace moins loin, le jeu paraît plus vif,
   mais les ailes (≈ 46 m d'envergure) frôlent les couloirs voisins.
10. **Réglages regroupés en données** (`FlightSettings`, réglages de caméra) : une
    seule structure à brancher sur les réglages en direct de C19.
11. **`DemoFlight` disparaît**, remplacé par le vrai vol ; le décor de démonstration
    et l'option `--start-km` restent jusqu'à C07.

Précisions prises pendant T1–T2 (**à confirmer par l'utilisateur** à la pause) :

12. **Durée d'un mouvement proportionnelle à la distance** à parcourir (au moins la
    moitié de la durée d'un couloir) : enchaîner deux couloirs prend ~0,3 s au lieu de
    0,4 s, un demi-tour juste après le départ ~0,1 s.
13. **Haut redemandé une fois en haut relance la tenue** (idem bas en bas) au lieu
    d'être refusé avec un à-coup : le joueur qui insiste reste en haut. Pas d'à-coup
    au bord vertical.
14. **Caméra : l'avion placé à une hauteur fixe de l'écran** (70 % de la zone sûre en
    partant du haut) plutôt qu'un point visé devant l'avion : la caméra s'incline
    d'elle-même ; elle est **plus haute en portrait** (24° → 32° au-dessus de l'avion)
    pour montrer plus de sol et moins de ciel. Les trois couloirs restent visibles
    plus loin devant (vérifié à 500 m, règle de C01).
15. **Animations de la vue figées pendant la pause** (elles suivent le temps de jeu,
    pas l'horloge) : l'avion et la caméra s'arrêtent net avec le jeu.

### Révision à la première pause (2026-12-07, validée par l'utilisateur)

Retours de l'utilisateur sur T1–T2 : vivacité des couloirs **bonne** ; largeur
**46 m** retenue ; caméra **bonne sur ordinateur**, mais **trop éloignée et mal
centrée en portrait** (angle et hauteur différents de l'ordinateur) ; vitesse **bien
trop lente** comparée à Subway Surfers ; altitude de croisière au milieu pas
convaincante, et le retour à la croisière **trop lent**. L'utilisateur demande de
traiter l'avion **comme le coureur de Subway Surfers**. Les décisions 12 et 15 sont
gardées ; 4, 6, 7, 13 et 14 sont remplacées par :

16. **Deux étages, comme le sol et le toit des trains** : l'avion « roule » sur un
    sol invisible, l'**étage sol** (par défaut) ou l'**étage haut**. Il y reste tant
    qu'il n'en change pas : plus de retour automatique vers une altitude du milieu.
    Remplace la décision 4 et la règle « 3 altitudes, retour à la croisière » de la
    roadmap §3.
17. **On change d'étage par le monde**, pas par un geste : monter par une rampe (par
    exemple un courant ascendant) ou en sautant sur le toit d'un obstacle, rester en
    haut tant qu'il y a un toit, retomber au sol sinon. Ces éléments arrivent avec
    C07/C08 ; **C05 livre le mécanisme** (un étage porteur que le monde pourra fixer)
    et une **touche de test provisoire** pour passer d'un étage à l'autre.
18. **Haut = saut** sur l'étage courant : montée vive, puis retombée façon gravité,
    **rapide**, sur l'étage (de l'ordre de 0,6–0,7 s en tout, à régler). Le saut doit
    pouvoir franchir un obstacle bas. **Bas = se baisser** (la « roulade ») : l'avion
    descend moins bas pendant un court instant (~0,6 s) pour passer sous un obstacle,
    puis remonte à son étage. Bas pendant un saut = **retombée accélérée** puis
    baissé ; haut pendant un baissé = saut aussitôt.
19. **Choc contre la paroi** : un ordre vers l'extérieur au bord de la grille fait un
    choc visible (rebond, secousse) et le signale (`edge_bumps`). La règle « deux chocs
    rapprochés = fin de partie » est en C06, le gardien (jet de chasse) qui se
    rapproche en C10.
20. **Vitesse bien plus élevée dès le départ** : point de départ ~130 m/s, montant
    vers ~240 m/s en ~2 min (à régler à la prochaine pause). Remplace les valeurs de
    la décision 6.
21. **Caméra : même angle et même hauteur qu'en paysage**, plus proche en portrait et
    **centrée sur l'avion** (elle suit tout son déplacement latéral). On voit toujours
    le couloir de l'avion et ses voisins ; le couloir opposé peut être un peu coupé
    quand l'avion est sur un bord. Remplace la règle de C01 « trois couloirs
    entièrement visibles en portrait » et la décision 14.
22. **Hauteurs** (étage sol, étage haut, sommet des sauts, baissé) : proposées par
    l'agent à partir de la grille actuelle (pas de 18 m), vérifiées dans la galerie
    en T3 ; `lanes.mjs` et `lanes.hpp` passent de « 3 altitudes » à ces niveaux.

Précisions prises pendant T2b (**à confirmer par l'utilisateur** à la pause) :

23. **Touche de test d'étage : F, et tap à l'écran** (un clic souris est aussi un tap)
    pour pouvoir l'essayer sur téléphone ; provisoire, retirée quand le monde
    changera d'étage.
24. **Pas de saut en l'air** (haut pendant un saut est ignoré) ; **bas redemandé
    pendant un baissé relance la tenue**.
25. **Le choc contre la paroi est un rebond dans la simulation** (ressort sur x, ~3 m
    vers la paroi) en plus de l'à-coup de roulis de la vue : la position réelle (C06)
    inclut le rebond.
26. **Même angle de caméra en portrait** (12°) : en portrait 390×844, environ la
    moitié haute de l'écran est du ciel ; c'est le prix de « même angle et même
    hauteur ». Une caméra plus haute en portrait reste possible (réglage
    `elevation`).
27. **Tangage maximal réduit à 14°** (18° en T2) : en baissé à l'étage sol, le nez de
    l'avion piqué reste au-dessus du sol.

### Révision à la deuxième pause (2026-12-07)

Retours de l'utilisateur sur T2b : saut **trop court**, il veut une belle parabole
comme dans Subway Surfers ; il veut des **rampes** où le sol monte en continu (et où
l'on peut sauter et se baisser) ; le **choc contre la paroi** est bien trop faible ;
encore **trop de ciel** en portrait. Décisions proposées :

28. **Saut en vraie parabole, plus long** : gravité constante (montée qui ralentit,
    retombée qui accélère), durée ~0,9 s, sommet un peu plus haut (~24 m au-dessus de
    l'étage, à régler) ; remplace les durées du saut de T2b. La retombée accélérée
    (bas pendant un saut) reste.
29. **Sol porteur continu** : l'étage n'est plus seulement « sol » ou « haut » mais
    une **hauteur de sol sous l'avion** que le monde fournit et qui peut varier en
    continu (rampe). L'avion la suit sur une rampe ; sauter et se baisser restent
    possibles dessus ; en quittant un toit, il tombe par gravité. C05 livre ce
    mécanisme et **une rampe de test** dans le décor de démonstration (forme simple,
    menant à l'étage haut) ; les vraies rampes et toits, avec leur modèle, sont en
    C07/C08. La touche de test d'étage (décision 23) peut rester pour l'instant.
30. **Vrai choc contre la paroi** : l'avion **sort franchement de son couloir** vers
    la paroi (~un tiers de couloir), s'y cogne, puis revient avec une animation
    complète : secousse en roulis **et** lacet, léger cabrage, rebond amorti ; une
    courte secousse de la caméra est permise (les effets complets restent en C18).
    Remplace l'amplitude de la décision 25 (le rebond reste dans la simulation).
31. **Caméra plus haute en portrait** : on garde le centrage et la taille de l'avion,
    mais la caméra regarde plus vers le bas (élévation plus grande en portrait,
    environ 20–25°, à régler) pour réduire le ciel à environ un quart de l'écran.
    Remplace la décision 26.

## Interfaces

### Vol simulé — `g2t/sim/flight.hpp` (namespace `g2t::sim`, T1, révisé en T2b)

`DemoFlight` (C01) a disparu (décision 11) ; le décor de démonstration est désormais
dans `g2t/sim/demo_scenery.hpp` (`for_each_demo_object(from, to, visit, lanes)`,
`demo_block(index, out, lanes)`), placé selon la grille passée.

- `FlightSettings` : **tous les réglages du vol** en données (décision 10, à brancher
  sur C19) :
  - `lanes` : la grille, **46 m entre couloirs** par défaut (choisi à la première
    pause ; `lanes.hpp` garde 56 m jusqu'à T3) ;
  - **hauteurs proposées** (décision 22, centre de l'avion au-dessus du sol, à partir
    du pas de 18 m ; à écrire dans `lanes.mjs`/`lanes.hpp` en T3) : `ground_height`
    **18 m** (étage sol, roues à ~10 m), `upper_height` **54 m** (étage haut, deux pas
    plus haut), `jump_height` **+18 m** (sommet d'un saut : 36 m au sol, au-dessus des
    immeubles bas de 17–22 m), `duck_depth` **−6 m** (baissé : 12 m au sol, roues à
    ~4 m, jamais sous le sol) ; `floor_height(floor)` ;
  - couloir : `lane_change_time` (0,2 s) + `lane_change_ease` (`QuadOut`) ;
  - saut : `jump_rise_time` 0,28 s (`QuadOut`) puis `jump_fall_time` 0,32 s (`QuadIn`,
    façon gravité) : 0,6 s ;
  - baissé : `duck_down_time` 0,12 s, `duck_hold_time` 0,36 s, `duck_up_time` 0,14 s :
    0,62 s ; `slam_time` (0,12 s de plus depuis le sommet d'un saut) ;
  - changement d'étage : `floor_rise_time` 0,5 s (`SineInOut`), `floor_fall_time`
    0,45 s (`QuadIn`) ;
  - choc contre la paroi : `bump_speed` (100 m/s vers la paroi), ressort
    `bump_frequency` (2,5 Hz) / `bump_damping` (0,35) : l'avion part ~3 m vers la paroi
    et revient en rebondissant ;
  - vitesse : `start_speed` **130 m/s**, `top_speed` **240 m/s**, `speed_ramp_time`
    **120 s**, `speed_ease` (`SineOut`).
- `Flight` : l'état du vol, dans `sim::State::flight`, copiable trivialement (la vue
  interpole deux états) :
  - `x`, `y` : **position réelle** (décision 1, c'est elle que C06 testera), choc
    compris ; `floor_y` : hauteur de l'étage sous l'avion (y sans saut ni baissé) ;
    `distance` (f64) ; `position()` → `Vec3d` ; `velocity` (m/s de x et y) ;
  - `speed`, `flying_time`, `speed_factor(settings)` (0 au départ, 1 au maximum) ;
  - `lane` (0 gauche, 1 milieu, 2 droite) et `floor` (`kGroundFloor`, `kUpperFloor`) :
    les cibles ; `hop` (`Hop::None`, `Rise`, `Fall`, `Duck`, `DuckHold`, `DuckUp`) ;
  - `edge_bumps` / `last_bump` : chocs contre la paroi et direction du dernier (C06 les
    comptera) ;
  - `Flight::start(settings, distance)`, `apply(command, settings)` (faux si refusé :
    paroi, saut en l'air, Pause), **`set_floor(floor, settings)`** (ce que le monde
    appellera pour les rampes et les toits, C07/C08), `advance(dt, settings)`.
- Règles : un ordre de couloir change la cible tout de suite (décision 3), durée
  proportionnelle à la distance (décision 12). Haut saute (refusé en l'air), bas se
  baisse ; bas pendant un saut = retombée accélérée puis baissé ; haut pendant un
  baissé = saut aussitôt ; bas redemandé baissé relance la tenue. L'avion reste sur son
  étage ; saut et baissé s'ajoutent à un changement d'étage en cours.
- `Command::SwitchFloor` — **commande de test provisoire** (décision 17) : bascule
  d'étage. Touche **F** (physique : F aussi en AZERTY), et **tap** à l'écran (ou clic
  souris) pour l'essayer sur téléphone. À retirer quand le monde change d'étage.
- `Simulation(seed, settings = {}, start_distance = 0)` ; `settings()`.

```cpp
sim::FlightSettings settings;
settings.lanes.lane_spacing = 40.0f; // option --lanes=40
sim::Simulation simulation(seed, settings, start_km * 1000.0);
const sim::Flight& flight = simulation.current().flight;
const Vec3d plane{blend(previous.flight.x, flight.x), blend(previous.flight.y, flight.y),
                  blend(previous.flight.distance, flight.distance)};
```

### Avion et caméra à l'écran — `g2t/view/*.hpp` (namespace `g2t::view`, T2)

La vue dessine l'avion **à la position de la simulation** (interpolée entre deux
pas) ; elle n'ajoute que l'attitude et la caméra. Les animations de la vue avancent
avec le temps de jeu (`State::play_time` interpolé) : elles se figent pendant la pause.

- `plane_attitude.hpp` :
  - `PlaneAttitudeSettings` : `max_bank` (35°), `max_yaw` (6°), `max_pitch` (14°),
    atteints à `bank_speed` (250 m/s de côté) et `pitch_speed` (80 m/s vertical) ;
    ressorts `frequency` (3 Hz) et `damping_ratio` (0,55 : léger rebond) ; `edge_kick`
    (9 rad/s donnés au roulis par un choc contre la paroi, en plus du rebond de la
    simulation).
  - `PlaneAttitude::update(velocity, edge_bumps, last_bump, dt)` ; `bank()`, `pitch()`,
    `yaw()` (angles « avion » : roulis > 0 = aile gauche basse, il glisse vers sa
    gauche +x ; tangage > 0 = nez haut ; lacet > 0 = nez à gauche) ; `rotation()`.
  - `flight_rotation(bank, pitch, yaw)` : la rotation d'un modèle tourné vers +z
    (`Quat::from_euler` suppose un nez vers −z).
- `runner_camera.hpp` (remplace `chase_camera` de C01 ; révisé en T2b, décision 21) :
  - `RunnerCameraSettings` : `back` (75 m au moins), `elevation` (**12° partout** :
    même angle en portrait qu'en paysage), `plane_screen_y` (0,7), `landscape_follow_x`
    (0,75) / `portrait_follow_x` (**1** : centrée sur l'avion), `follow_y` (0,6 d'un
    saut ou d'un baissé ; un changement d'étage est suivi entièrement), ressort
    `frequency` (2,2 Hz) / `damping_ratio` (0,9), `landscape_fov_y` / `portrait_fov_y`
    (50° / 72°), `speed_fov` (+8° à la vitesse maximale), `plane_half_width` (28 m),
    `z_near`.
  - `portrait_amount(aspect)` (0 large, 1 debout) ;
    `runner_anchor(plane_xy, floor_y, aspect, settings)` : où la caméra se centre.
  - `runner_camera(distance, anchor, speed_factor, aspect, safe, z_far, lanes,
    settings)` → `CameraRig { Vec3d eye; gfx::Camera camera; }` : cadrage pur, testé
    sans GPU. Recule juste assez pour que l'avion (ailes comprises) tienne dans la
    zone sûre : en portrait 390×844, ~84 m derrière (126 m en T2), les ailes couvrent
    ~85 % de la largeur. Devant, on voit les couloirs voisins de l'avion (le couloir
    opposé peut être coupé quand il est sur un bord). Le champ de vision dû à la
    vitesse ne déplace pas la caméra.
  - `RunnerCamera::update(plane, floor_y, speed_factor, dt, aspect, safe, z_far,
    lanes)` : le même avec le retard ; pas d'arrivée en glissé à la première image.
- `SceneView(device, lanes)` : le sol est dessiné pour la grille donnée.
- Option de lancement **provisoire** (décision 9, retirée en T3 ; défaut 46 m) : `--lanes=<mètres>`
  (30 à 80) en natif, `?lanes=<mètres>` dans le navigateur (`web/src/main.ts`) ; elle
  règle `FlightSettings::lanes.lane_spacing`, donc le vol, la caméra, le sol et le
  décor de démonstration.

```cpp
attitude_.update(velocity, flight.edge_bumps, flight.last_bump, dt);
const CameraRig rig = camera_.update(plane, speed_factor, dt, aspect, safe, fog_end, lanes);
add(plane_model, plane, attitude_.rotation(), rig.eye);
```

## Tâches

- [x] T1 — **Vol simulé** (`sim`) : position continue sur la grille, changement de
  couloir interruptible, cabré/piqué avec retour à la croisière, bord de la grille,
  vitesse croissante, pause ; réglages regroupés ; remplace `DemoFlight`.
  *(critère : tests sans rendu des durées, des enchaînements, des changements d'avis,
  du bord, de la pause et du déterminisme ; la démo tourne comme avant avec le
  nouveau vol)*
- [x] T2 — **Avion et caméra à l'écran** (`view`) : roulis, tangage et lacet lissés,
  à-coup au bord, nouvelle caméra qui suit, champ de vision selon la vitesse ;
  option de lancement pour essayer 2–3 largeurs de couloirs. *(critère : `just dev`
  et `just web` (WebGPU et WebGL2) ; trois couloirs visibles en portrait ; tests sans
  GPU de la caméra)*
- [x] ⏸ **Pause : validation par l'utilisateur** de la sensation (2026-12-07) :
  retours et révision dans « Décisions » 16–22.
- [x] T2b — **Vol « coureur »** : étages sol et haut (touche de test), saut et
  baissé, choc contre la paroi, nouvelle vitesse, caméra portrait (décisions 16–22) ;
  largeur 46 m par défaut. *(critère : tests sans rendu du saut, du baissé, des
  enchaînements, du changement d'étage et du déterminisme ; tests sans GPU de la
  caméra en portrait ; `just dev`, `just web`)*
- [x] ⏸ **Pause : validation par l'utilisateur** du saut, du baissé, des étages, de
  la vitesse et de la caméra en portrait (2026-12-07) : révision 28–31.
- [ ] T2c — **Parabole, rampes, choc, portrait** (décisions 28–31) : saut en
  parabole, sol porteur continu et rampe de test, vrai choc contre la paroi, caméra
  plus haute en portrait. *(critère : tests sans rendu de la parabole, de la rampe
  (suivre, sauter, se baisser, tomber d'un toit), du choc et du déterminisme ; test
  sans GPU de la part de ciel en portrait ; `just dev`, `just web`)*
- [ ] ⏸ **Pause : validation par l'utilisateur** de la parabole, de la rampe, du
  choc et du portrait.
- [ ] T3 — **Réglages** suivant les retours ; largeur (46 m) et hauteurs écrites dans
  `lanes.mjs` et `lanes.hpp`, galerie vérifiée ; l'option d'essai des largeurs est
  retirée. *(critère : `just test` passe ; l'utilisateur valide le réglage final)*
- [ ] T4 — **Documentation** : « Interfaces », `AGENT.md` (§1, §5), roadmap (§2, §3).

## Critères de fin

- L'avion change de couloir vivement, enchaîne et change d'avis sans attendre, aux
  flèches comme aux swipes.
- Haut et bas font monter et descendre l'avion, qui revient seul à la croisière.
- La vitesse monte au fil de la partie et ça se sent.
- La caméra suit l'avion de façon agréable, en paysage comme en portrait.
- La largeur des couloirs est fixée et te convient, en jeu et dans la galerie.
- `just test` passe.

## Risques et questions ouvertes

- **La sensation se règle à l'œil** : les valeurs de départ seront fausses, c'est
  normal ; la pause sert à ça, et T3 peut demander plusieurs allers-retours.
- **Couloirs plus étroits** : les ailes peuvent sembler toucher les obstacles des
  couloirs voisins ; à juger à la pause, et à revoir avec les boîtes de collision
  (C06).
- **Retour automatique à la croisière** : trop rapide, on n'a pas le temps de passer
  un obstacle ; trop lent, ça paraît mou. La durée devra être revue avec les obstacles
  (C06, C08).

## Journal

- 2026-12-07 — Fiche rédigée (Brouillon), en attente de validation par
  l'utilisateur. Ajouts demandés : largeur des couloirs et sensation « runner » (à la
  Subway Surfers) dans ce chantier ; le « look » reste en C16.
- 2026-12-07 — Fiche validée par l'utilisateur (Planifié) : les 7 choix proposés sont
  retenus, valeurs à affiner à la pause. Tolérance d'entrée tardive déplacée en C06.
- 2026-12-07 — Statut « En cours ». **T1 et T2 faites** :
  - T1 : `sim::Flight` + `FlightSettings` (position réelle dans la simulation,
    changements de couloir interruptibles par `anim::Tween`, cabré/piqué avec tenue et
    retour, bord refusé avec compteur d'à-coups, vitesse 70 → 140 m/s en 180 s) ;
    `DemoFlight` supprimé, décor de démonstration déplacé dans `demo_scenery.hpp` et
    paramétré par la grille. Tests : durées, enchaînements, changements d'avis, bord,
    pause, vitesse, déterminisme.
  - T2 : `view::PlaneAttitude` (ressorts sur roulis/tangage/lacet, à-coup au bord),
    `view::RunnerCamera` (remplace `chase_camera`), champ de vision selon la vitesse,
    option `--lanes` / `?lanes=` ; tests sans GPU de la caméra (avion et trois
    couloirs dans la zone sûre pour 56/46/40 m, paysage/portrait/très large) et de
    l'attitude.
  - Réglages de départ vérifiés par captures (Chrome sans écran, WebGL2, paysage
    1280×720 et portrait 390×844) : la première caméra (55 m derrière, ressort à
    1,6 Hz) laissait sortir l'avion de l'écran pendant un changement de couloir, et
    en portrait la moitié de l'écran était du ciel ; corrigé par les décisions 14 et
    les valeurs ci-dessus.
  - Reste : ⏸ pause (sensation, caméra, vitesse, largeur 56/46/40 sur ordinateur et
    téléphone), puis T3 (réglages, largeur écrite dans `lanes.mjs`/`lanes.hpp`,
    option retirée) et T4 (documentation).
  - Pièges : sous Chrome sans écran (SwiftShader), les images sont lentes et le temps
    simulé est plafonné : les captures ne montrent pas les durées réelles. Un
    `just web` lancé en parallèle relance la compilation `web-webgpu` (message
    « ninja: premature end of file », sans conséquence).
- 2026-12-07 — **Pause : retours de l'utilisateur** : couloirs vifs, largeur 46 m,
  caméra bonne en paysage mais pas en portrait, vitesse trop lente, retour à la
  croisière trop lent. Révision validée : l'avion se pilote comme un coureur (deux
  étages, saut, baissé, choc contre la paroi), décisions 16–22, tâche T2b ajoutée.
- 2026-12-07 — **T2b faite** (vol « coureur », décisions 16–22) :
  - Fiche réparée d'abord : la révision avait inséré la liste des tâches au milieu
    de la section « Interfaces » (texte de T2 perdu, restauré).
  - `sim` : deux étages (`floor`, `floor_y`, `set_floor` pour le monde, commande de
    test `SwitchFloor` sur F et tap), saut (`Hop::Rise`/`Fall`, 0,6 s), baissé
    (`Hop::Duck`/`DuckHold`/`DuckUp`, 0,62 s), retombée accélérée, choc contre la paroi
    (ressort sur x), vitesse 130 → 240 m/s en 120 s, largeur 46 m par défaut ; plus
    d'altitudes ni de retour à la croisière. Tests : saut, pas de saut en l'air,
    baissé, retombée accélérée, saut depuis le baissé, étages (montée, tenue, saut à
    l'étage haut, chute), choc, vitesse, déterminisme (avec `SwitchFloor`).
  - `view` : caméra au même angle partout, centrée sur l'avion en portrait (suit tout
    le déplacement latéral) et plus proche ; suit l'étage entièrement et 0,6 d'un saut ;
    tangage max 14°, à-coup de roulis 9 rad/s. Tests sans GPU du portrait (avion
    centré, ailes > 70 % de la largeur, couloirs voisins visibles devant).
  - Captures (Chrome sans écran, WebGL2, 1280×720 et 390×844) : avion centré et gros
    en portrait, étage haut, baissé, choc vus ; le paysage est inchangé.
  - Reste : ⏸ pause (saut, baissé, étages, vitesse, caméra portrait, ordinateur et
    téléphone), puis T3 (46 m et hauteurs dans `lanes.mjs`/`lanes.hpp`, galerie,
    option retirée) et T4. Les « Critères de fin » et « Risques » parlent encore de
    retour à la croisière : à revoir en T4.
  - Pièges : le serveur Vite de l'utilisateur s'est arrêté en cours de route (un
    second sur un autre port a servi aux captures, puis a été arrêté). Une phase du
    saut ou du baissé commence au pas qui suit la fin de la précédente : compter un
    pas de plus dans les tests.
- 2026-12-07 — **Deuxième pause, retours de l'utilisateur** : saut trop court (veut
  une parabole), rampes où le sol monte en continu, choc contre la paroi trop faible,
  trop de ciel en portrait. Révision proposée (décisions 28–31), tâche T2c ajoutée.
