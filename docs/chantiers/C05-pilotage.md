# C05 — Pilotage de l'avion

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 | C01, C03, C04 (livrés) |

## Objectif

Donner au jeu **la sensation de pilotage d'un runner** à la Subway Surfers : des
réactions vives et nettes, une caméra proche qui accompagne l'avion, une vitesse qui
monte. On s'inspire de la sensation du genre, sans rien copier de ce jeu.

Quand le chantier est fini, dans `just dev` et `just web` :
- un swipe ou une flèche gauche/droite fait **glisser l'avion d'un couloir à l'autre
  en une fraction de seconde**, en s'inclinant ; on peut enchaîner deux couloirs d'affilée
  ou changer d'avis en plein mouvement ; vers l'extérieur au bord de la grille,
  l'avion **heurte la paroi** (il sort de son couloir et revient) ;
- l'avion **roule sur un sol porteur** que le monde fournit (la rue, une rampe, un
  toit) : il monte une rampe, reste sur un toit, en tombe au bout ;
- haut : l'avion **saute** (départ brusque, arc en parabole, ~0,9 s) ; bas : il **se
  baisse** un instant ; bas pendant un saut le fait retomber aussitôt ;
- la **vitesse augmente** au fil de la partie, et on la sent : décor qui défile plus
  vite, champ de vision qui s'élargit un peu ;
- la **caméra**, basse et proche, suit l'avion avec un léger retard, centrée sur lui
  en portrait ;
- la **largeur des couloirs** (46 m) et les hauteurs de l'avion sont fixées dans la
  grille (`lanes.mjs`, `lanes.hpp`).

L'avion traverse toujours les obstacles : les collisions arrivent avec C06.

## Périmètre

**Dans le périmètre :**
- **simulation du vol** (`sim`, sans rendu, déterministe, testée) : position continue
  de l'avion sur la grille, changement de couloir, saut et baissé, sol porteur
  (rampes, toits) fourni par le monde, vitesse croissante, ordres reçus pendant un
  mouvement, choc contre la paroi au bord de la grille ;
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

Précisions prises pendant T2b (validées par l'utilisateur le 2026-12-07 ; 25, 26 et 27
ont ensuite été remplacées par 30/39, 31/37 et 38) :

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

Choix faits en T2c (validés par l'utilisateur le 2026-12-07 ; 36 revue par 39) :

32. **Changer de couloir vers un toit ou en descendre** : l'avion suit le sol du
    couloir le plus proche de son centre. Vers un toit plus haut, il est **soulevé en
    douceur** (`step_up_time` 0,5 s pour 36 m, `SineInOut`) ; vers un sol plus bas, il
    **tombe par gravité**. Pas de choc contre le flanc d'un toit (ce sera C06).
33. **Saut sur une rampe** : l'avion garde la montée de la rampe au décollage, donc
    l'arc fait les mêmes ~24 m **au-dessus de la pente** et retombe proprement dessus.
    Un atterrissage plus de 3 m sous la surface (un toit rencontré en descendant) est
    soulevé en douceur plutôt que de passer au travers.
34. **Touche F gardée** : l'étage haut de test devient une hauteur porteuse minimale
    (54 m) ; on y monte en douceur, on en redescend par gravité.
35. **Rampe de test** : tous les **1 600 m** (première à ~700 m), dans un couloir qui
    change d'une rampe à l'autre ; pente de 240 m jusqu'à un toit de 36 m (étage haut de
    test : 54 m au centre de l'avion), toit de 400 m puis chute. Bleu-gris, sans
    obstacle dessus. Provisoire jusqu'à C07/C08.
36. **Choc** : sortie vers la paroi d'un tiers de couloir (~15 m) en 0,1 s
    (`QuadOut`), retour en 0,7 s (`ElasticOut` : rebond amorti) ; la vue ajoute un
    à-coup de roulis (9 rad/s), de lacet (4 rad/s, nez écarté de la paroi), de cabrage
    (2,5 rad/s) et une secousse de caméra (40 m/s, ressort 7 Hz amorti 0,3). La caméra
    **ne suit pas** la sortie de couloir : on voit l'avion quitter son couloir.
37. **Élévation en portrait : 34°** (au lieu des 20–25° proposés) : à 20–25° l'horizon
    restait vers 40 % de l'écran en 390×844 ; à 34° il est à ~27 % du haut de la zone
    sûre (test sans GPU), soit un ciel d'environ un quart. Paysage inchangé (12°).

### Retours sur T2c (2026-12-07), première partie de T3

Rampes, portrait (34°) et décisions 32–35, 37 : acceptés sans remarque. Retours :
saut « trop lent », il faut monter plus vite, rester plus longtemps en l'air, avec un
départ plus brusque ; au choc, l'avion « tourne mais ne se déplace pas vraiment ».

38. **Saut en parabole asymétrique** (remplace la forme de la décision 28 ; révisée
    le même jour : le plateau « suspendu » de la première version donnait un avion qui
    s'immobilise en l'air) : départ brusque et **montée en 0,35 s** (~137 m/s au
    décollage), **descente en 0,55 s** : 0,9 s en tout, 24 m. Deux demi-paraboles,
    chacune avec sa gravité constante déduite des réglages, raccordées au sommet sans
    cassure (la vitesse verticale y passe par zéro sans s'y arrêter ; le pas qui
    franchit le sommet est coupé en deux). La bascule se fait sur la vitesse relative à
    la pente quittée : même forme sur une rampe (décision 33). Bas pendant un saut :
    retombée accélérée, comme avant. La vue lève le nez plus vite (ressort de tangage à
    6 Hz, 18° au plus).
39. **Choc plus lisible** (revoit la décision 36 ; révisée le même jour : plus de temps
    collé, retour plus rapide) : sortie de **0,45 couloir** (~21 m) en 0,12 s, puis
    **retour aussitôt en 0,32 s** avec un léger dépassement (`BackOut`, au lieu
    d'`ElasticOut`) ; à-coups de la vue réduits (roulis 3 rad/s,
    lacet 2,5 rad/s). Cause du choc peu visible en T2c : le décalage de 15 m ne durait
    que ~0,2 s (`ElasticOut` revient presque aussitôt) pendant que le roulis durait
    plus longtemps ; il arrivait bien à l'écran (la caméra ne l'annule pas), mais trop
    brièvement.

### Fin des réglages (2026-12-07, validée par l'utilisateur)

L'utilisateur garde les valeurs de `dd50d47` (décisions 38–39 révisées, validées).

40. **Durée du saut et vitesse du jeu, à juger ensemble avec les obstacles** :
    l'utilisateur trouve que le saut ne semble pas encore assez long, sans savoir si
    c'est le saut (0,9 s) ou la vitesse (130 → 240 m/s). On garde les valeurs et on les
    règle ensemble quand il y aura des obstacles à sauter (C06, C09 ; noté dans la
    roadmap).
41. **Grille écrite** (décision 22 réalisée) : `lanes.mjs` et `lanes.hpp` portent
    46 m entre couloirs et les hauteurs de l'avion (roulage 18 m au-dessus du sol
    porteur, étage haut 54 m, saut +24 m, baissé −6 m) au lieu des 3 altitudes ;
    `FlightSettings::lanes` en dérive (plus de copie des hauteurs). L'option d'essai
    des largeurs (`--lanes`, `?lanes`) est retirée. La touche F / tap de test d'étage
    et la rampe de démo restent (décisions 23, 34, 35) jusqu'à C07/C08.

## Interfaces

### Vol simulé — `g2t/sim/flight.hpp` (namespace `g2t::sim`, T1, révisé en T2b et T2c)

`DemoFlight` (C01) a disparu (décision 11) ; le décor de démonstration est désormais
dans `g2t/sim/demo_scenery.hpp` (`for_each_demo_object(from, to, visit, lanes)`,
`demo_block(index, out, lanes)`), placé selon la grille passée.

- `FlightSettings` : **tous les réglages du vol** en données (décision 10, à brancher
  sur C19) :
  - `lanes` : la grille, `sim::kLanes` par défaut (`lanes.hpp`, copie de `lanes.mjs`,
    décision 41) : **46 m entre couloirs** et les **hauteurs** de l'avion (décision 22,
    centre de l'avion) : `ground_height`
    **18 m** (étage sol, roues à ~10 m), `upper_height` **54 m** (étage haut, deux pas
    plus haut, étage de test), `jump_height` **+24 m** (T2c : sommet d'un saut au-dessus
    de la surface quittée), `duck_depth` **−6 m** (baissé : roues à ~4 m au-dessus de
    la surface) ; `ground_height` est compté **au-dessus du sol porteur** ;
  - couloir : `lane_change_time` (0,2 s) + `lane_change_ease` (`QuadOut`) ;
  - saut (décision 38) : `jump_rise_time` **0,35 s**, `jump_fall_time` **0,55 s** ; en
    découlent `jump_speed()` (~137 m/s), `rise_gravity()` (~392 m/s²),
    `fall_gravity()` (~159 m/s², aussi pour tomber d'un toit) et `jump_time()` ;
    `Flight::air_phase` (`AirPhase::Rise`, `Fall`) ;
    `slam_speed` (150 m/s : bas pendant un saut lance l'avion vers le bas, puis il se
    baisse à l'atterrissage) ;
  - baissé : `duck_down_time` 0,12 s, `duck_hold_time` 0,36 s, `duck_up_time` 0,14 s :
    0,62 s ;
  - marche montante (toit rejoint de côté, étage de test) : `step_up_time` 0,5 s pour
    36 m (`SineInOut`) ; un sol qui s'abaisse de plus de 2 m d'un pas fait tomber ;
  - choc contre la paroi (décisions 30, 39) : `impact_depth` (0,45 couloir),
    `impact_out_time` 0,12 s (`QuadOut`), `impact_back_time` 0,32 s (`BackOut`) ;
  - vitesse : `start_speed` **130 m/s**, `top_speed` **240 m/s**, `speed_ramp_time`
    **120 s**, `speed_ease` (`SineOut`).
- `Flight` : l'état du vol, dans `sim::State::flight`, copiable trivialement (la vue
  interpole deux états) :
  - `x`, `y` : **position réelle** (décision 1, c'est elle que C06 testera), choc
    compris ; `floor_y` : hauteur de roulage sur le sol porteur (y sans saut ni
    baissé) ; `surface_speed` (montée de la rampe, m/s) ; `impact` (tween : x hors du
    couloir pendant un choc) ; `lane_under(settings)` (couloir sous le centre) ;
    `distance` (f64) ; `position()` → `Vec3d` ; `velocity` (m/s de x et y) ;
  - `speed`, `flying_time`, `speed_factor(settings)` (0 au départ, 1 au maximum) ;
  - `lane` (0 gauche, 1 milieu, 2 droite) et `floor` (`kGroundFloor`, `kUpperFloor`) :
    les cibles ; `hop` (`Hop::None`, `Air` — saut ou chute, sous gravité —, `Duck`,
    `DuckHold`, `DuckUp`) ;
  - `edge_bumps` / `last_bump` : chocs contre la paroi et direction du dernier (C06 les
    comptera) ;
  - `Flight::start(settings, distance, ground)`, `apply(command, settings)` (faux si
    refusé : paroi, saut en l'air, Pause), `set_floor(floor)` (étage de test),
    `advance(dt, settings, ground)`.
- **Sol porteur** — `g2t/sim/ground.hpp` (T2c, décision 29) : `class Ground` avec
  `virtual f32 surface(i32 lane, f64 z) const noexcept` = hauteur au-dessus de la rue
  du sol sous un couloir à la distance z, **déterministe** ; c'est ce que C07/C08
  fourniront (rampes et toits). `FlatGround` / `kFlatGround` : la rue partout (défaut).
  La simulation garde une **référence** (non possédée) : `Simulation(seed, settings,
  start_distance, ground)`, `ground()`. Une rampe continue est suivie exactement, un
  sol qui monte d'un coup soulève l'avion en douceur, un sol qui s'abaisse d'un coup le
  fait tomber.
- Rampe de test — `demo_scenery.hpp` (provisoire, décision 35) : `DemoRamp {lane,
  start, roof_start, end, height; surface(z)}`, `demo_ramp(index)`,
  `for_each_demo_ramp(from, to, visit)`, `DemoGround` (le `Ground` de la démo, utilisé
  par `app/main.cpp`) ; constantes `kDemoRampPeriod` (1 600 m), `kDemoRampOffset`
  (700 m), `kDemoRampLength` (240 m), `kDemoRoofLength` (400 m), `kDemoRoofHeight`
  (36 m). Les obstacles de démo évitent la rampe.
- Règles : un ordre de couloir change la cible tout de suite (décision 3), durée
  proportionnelle à la distance (décision 12). Haut saute (refusé en l'air), bas se
  baisse ; bas pendant un saut = retombée accélérée puis baissé ; haut pendant un
  baissé = saut aussitôt ; bas redemandé baissé relance la tenue. L'avion reste sur son
  étage ; saut et baissé s'ajoutent à un changement d'étage en cours.
- `Command::SwitchFloor` — **commande de test provisoire** (décision 17) : bascule
  d'étage. Touche **F** (physique : F aussi en AZERTY), et **tap** à l'écran (ou clic
  souris) pour l'essayer sur téléphone. À retirer quand le monde change d'étage.
- `Simulation(seed, settings = {}, start_distance = 0, ground = kFlatGround)` ;
  `settings()`, `ground()`.

```cpp
sim::FlightSettings settings;
sim::DemoGround ground; // must outlive the simulation
sim::Simulation simulation(seed, settings, start_km * 1000.0, ground);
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
    (3 rad/s donnés au roulis par un choc contre la paroi, en plus du déplacement de la
    simulation), `edge_yaw_kick` (2,5 rad/s, nez écarté de la paroi), `edge_pitch_kick`
    (2,5 rad/s, nez haut) ; `pitch_frequency` (6 Hz : le nez se lève vite au saut) ;
    `max_pitch` 18°, `pitch_speed` 120 m/s.
  - `PlaneAttitude::update(velocity, edge_bumps, last_bump, dt)` ; `bank()`, `pitch()`,
    `yaw()` (angles « avion » : roulis > 0 = aile gauche basse, il glisse vers sa
    gauche +x ; tangage > 0 = nez haut ; lacet > 0 = nez à gauche) ; `rotation()`.
  - `flight_rotation(bank, pitch, yaw)` : la rotation d'un modèle tourné vers +z
    (`Quat::from_euler` suppose un nez vers −z).
- `runner_camera.hpp` (remplace `chase_camera` de C01 ; révisé en T2b, décision 21) :
  - `RunnerCameraSettings` : `back` (75 m au moins), `landscape_elevation` (12°) /
    `portrait_elevation` (**34°**, T2c : ciel ~¼ de l'écran debout), `plane_screen_y` (0,7), `landscape_follow_x`
    (0,75) / `portrait_follow_x` (**1** : centrée sur l'avion), `follow_y` (0,6 d'un
    saut ou d'un baissé ; un changement d'étage est suivi entièrement), ressort
    `frequency` (2,2 Hz) / `damping_ratio` (0,9), `landscape_fov_y` / `portrait_fov_y`
    (50° / 72°), `speed_fov` (+8° à la vitesse maximale), secousse `shake_speed`
    (40 m/s) / `shake_frequency` (7 Hz) / `shake_damping` (0,3), `plane_half_width`
    (28 m), `z_near`.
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
    La vue lui passe la position **sans** le choc (`flight.impact`). `shake(side)` :
    secousse courte (la vue l'appelle à chaque nouveau choc).
- `SceneView(device, lanes)` : le sol et la rampe de test sont dessinés pour la
  grille donnée (rampe : maillage à faces plates, couloir moins 8 m de large).
```cpp
attitude_.update(velocity, flight.edge_bumps, flight.last_bump, dt);
const CameraRig rig =
    camera_.update(plane_without_impact, floor_y, speed_factor, dt, aspect, safe, fog_end, lanes);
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
- [x] T2c — **Parabole, rampes, choc, portrait** (décisions 28–31) : saut en
  parabole, sol porteur continu et rampe de test, vrai choc contre la paroi, caméra
  plus haute en portrait. *(critère : tests sans rendu de la parabole, de la rampe
  (suivre, sauter, se baisser, tomber d'un toit), du choc et du déterminisme ; test
  sans GPU de la part de ciel en portrait ; `just dev`, `just web`)*
- [ ] ⏸ **Pause : validation par l'utilisateur** de la parabole, de la rampe, du
  choc et du portrait.
- [x] T3 — **Réglages** suivant les retours (saut en parabole asymétrique et choc
  lisible, décisions 38–39 ; saut et vitesse à juger avec les obstacles, décision 40) ; largeur (46 m) et hauteurs écrites dans
  `lanes.mjs` et `lanes.hpp`, galerie vérifiée ; l'option d'essai des largeurs est
  retirée. *(critère : `just test` passe ; l'utilisateur valide le réglage final)*
- [x] T4 — **Documentation** : « Interfaces », `AGENT.md` (§1, §5), roadmap (§2, §3).

## Critères de fin

- L'avion change de couloir vivement, enchaîne et change d'avis sans attendre, aux
  flèches comme aux swipes ; au bord, il heurte la paroi et revient.
- Haut fait sauter l'avion en arc, bas le fait se baisser ; il suit une rampe, reste
  sur un toit et en tombe au bout (rampe de démonstration).
- La vitesse monte au fil de la partie et ça se sent.
- La caméra suit l'avion de façon agréable, en paysage comme en portrait.
- La largeur des couloirs et les hauteurs sont fixées et te conviennent, en jeu et dans
  la galerie.
- `just test` passe.

## Risques et questions ouvertes

- **Durée du saut et vitesse** (décision 40) : le saut paraît peut-être court, ou le
  jeu pas assez rapide ; à régler ensemble avec des obstacles à sauter (C06, C09).
- **Couloirs de 46 m** : les ailes (46,4 m) frôlent les couloirs voisins ; à revoir
  avec les boîtes de collision (C06).
- **Sol porteur** : changer de couloir vers un toit soulève l'avion en douceur, au lieu
  d'un choc contre son flanc ; C06 décidera si heurter le flanc d'un toit est un heurt.
  Les vraies rampes et toits (modèles, placement) arrivent avec C07/C08.
- **Commandes de test** : la touche F / tap (étage haut de test) et la rampe de
  démonstration sont provisoires ; à retirer quand le monde fournira ses rampes et
  toits (C07/C08).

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
- 2026-12-07 — **T2c faite** (décisions 28–31 ; choix 32–37 à confirmer) : saut en
  parabole (0,9 s, +24 m, gravité constante) ; sol porteur `sim::Ground` fourni par le
  monde, suivi sur les rampes, chute par gravité au bout d'un toit, marche montante en
  douceur ; rampe de test dans le décor de démo (`DemoGround`, tous les 1 600 m) ;
  choc : sortie d'un tiers de couloir et retour élastique, à-coups roulis/lacet/cabrage
  et secousse de caméra ; caméra portrait à 34° d'élévation.
  - Tests : parabole (durée, sommet, gravité constante), rampe (suivre, sauter,
    se baisser, tomber du toit, changer de couloir vers et depuis un toit), choc,
    déterminisme, rampe de démo ; sans GPU, horizon à 20–30 % de l'écran debout.
  - Captures (Chrome sans écran, WebGL2, 1280×720 et 390×844) : montée de la rampe,
    toit, chute, choc à droite, saut ; ciel ~¼ en portrait.
  - Piège : Vite refuse un second serveur pour le même projet (verrou) ; les captures
    ont été faites sur le serveur de l'utilisateur (5173), en lecture seule, sans
    l'arrêter.
- 2026-12-07 — **T3, première partie** (retours sur T2c) : saut en trois phases
  (montée 0,2 s, suspendu 0,4 s, retombée 0,3 s, décision 38) et tangage plus vif ;
  choc plus lisible (0,45 couloir, temps collé, retour `BackOut` 0,55 s, à-coups
  réduits, décision 39). Tests : forme du saut (temps au sommet, temps suspendu,
  durée), amplitude et durées du choc.
  - Vérifié que `impact` arrive à l'écran : la simulation donne bien −20,7 m puis le
    retour ; captures paysage et portrait juste après le choc : l'avion est nettement
    déporté (en portrait, une aile sort un instant de l'écran).
  - Piège : une capture d'écran prend ~0,4 s en Chrome sans écran (swiftshader) ; les
    captures « successives » de T2c tombaient après le choc, d'où un choc qui
    paraissait absent : capturer aussitôt après la touche.
- 2026-12-07 — **T3, retours sur 8aa6160** : l'avion ne doit pas s'immobiliser en
  l'air, et le choc n'a pas besoin de marquer l'arrêt. Saut en parabole asymétrique
  (montée 0,35 s, descente 0,55 s, raccord sans cassure au sommet) ; choc sans temps
  collé, retour en 0,32 s. Tests : sommet, durée, montée plus courte que la descente,
  pas de plateau (au moins 3 m de variation sur toute fenêtre de 0,15 s hors du
  sommet) ; choc : amplitude, retour en moins de 0,5 s, léger dépassement.
- 2026-12-07 — **T3 faite** : l'utilisateur garde les valeurs de `dd50d47` ; saut et
  vitesse à juger ensemble avec les obstacles (décision 40, roadmap C06 et C09).
  Grille écrite dans `lanes.mjs` / `lanes.hpp` (46 m, hauteurs de l'avion au lieu des
  3 altitudes ; `FlightSettings` en dérive ; décision 41) ; galerie (vue couloirs)
  adaptée : curseurs des hauteurs, lignes et cases par hauteur de l'avion (baissé,
  roulage, sommet du saut, étage haut), vérifiée par capture (vue de jeu et de côté)
  sur un serveur à part (port 5192, arrêté ensuite). Option `--lanes` / `?lanes`
  retirée (main, web, justfile, AGENT.md). Décisions 23–27 et 32–39 validées.
- 2026-12-07 — **T4 faite** : « Objectif », « Périmètre », « Critères de fin » et
  « Risques » réécrits pour le pilotage actuel (couloirs, saut, baissé, sol porteur,
  rampes, choc ; plus de retour à la croisière) ; « Interfaces » à jour (grille dans
  `lanes.hpp`, plus d'option `--lanes`) ; `AGENT.md` (§1, §5) et roadmap (§2, §3, §4,
  §5, §7) mis en cohérence. En attente de la validation de fin par l'utilisateur
  (statut inchangé).
- 2026-12-07 — **Chantier terminé, validé par l'utilisateur.** Saut et vitesse à
  régler ensemble avec les obstacles (C06, C09), voir décision 40.
