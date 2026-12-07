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

## Interfaces

### Vol simulé — `g2t/sim/flight.hpp` (namespace `g2t::sim`, T1)

`DemoFlight` (C01) a disparu (décision 11) ; le décor de démonstration est désormais
dans `g2t/sim/demo_scenery.hpp` (`for_each_demo_object(from, to, visit, lanes)`,
`demo_block(index, out, lanes)`), placé selon la grille passée.

- `FlightSettings` : **tous les réglages du vol** en données (décision 10, à brancher
  sur C19) : `lanes` (la grille, `kLanes` par défaut), `lane_change_time` (0,2 s par
  couloir) + `lane_change_ease` (`QuadOut`), `climb_time` (0,25 s) + `climb_ease`,
  `hold_time` (0,8 s), `return_time` (0,45 s) + `return_ease` (`SineInOut`),
  `start_speed` (70 m/s), `top_speed` (140 m/s), `speed_ramp_time` (180 s de jeu),
  `speed_ease` (`SineOut`).
- `Flight` : l'état du vol, dans `sim::State::flight`, copiable trivialement (la vue
  interpole deux états) :
  - `x`, `y` : **position réelle** en travers de la grille, même en plein mouvement
    (décision 1, c'est elle que C06 testera) ; `distance` (f64, le long de +z) ;
    `position()` → `Vec3d` ; `velocity` (m/s de x et y au dernier pas, pour
    l'attitude) ;
  - `speed` (m/s), `flying_time`, `speed_factor(settings)` (0 au départ, 1 à la
    vitesse maximale) ;
  - `lane` (0 gauche, 1 milieu, 2 droite) et `altitude` (0 bas, 1 croisière, 2 haut) :
    **la cible**, pas la case occupée ; `hold` (temps restant en haut ou en bas) ;
  - `edge_bumps` / `last_bump` : nombre d'ordres refusés au bord et direction du
    dernier (la vue y répond par un à-coup de roulis) ;
  - `Flight::start(settings, distance)`, `apply(command, settings)` (faux si refusé :
    bord ou Pause), `advance(dt, settings)`.
- Règles : un ordre change la cible **tout de suite** (décision 3) ; chaque mouvement
  est un `anim::Tween` repartant de la position actuelle, sa durée proportionnelle à la
  distance (au moins la moitié de la durée d'un couloir). Haut vise toujours l'étage
  au-dessus de la croisière, bas celui du dessous, même en plein mouvement ; une fois
  arrivé, l'avion tient `hold_time` puis revient seul (décision 4). Haut redemandé une
  fois en haut relance la tenue (idem pour bas).
- `Simulation(seed, settings = {}, start_distance = 0)` ; `settings()`.

```cpp
sim::FlightSettings settings;
settings.lanes.lane_spacing = 46.0f; // option --lanes=46
sim::Simulation simulation(seed, settings, start_km * 1000.0);
const sim::Flight& flight = simulation.current().flight;
const Vec3d plane{blend(previous.flight.x, flight.x), blend(previous.flight.y, flight.y),
                  blend(previous.flight.distance, flight.distance)};
```

## Tâches

- [x] T1 — **Vol simulé** (`sim`) : position continue sur la grille, changement de
  couloir interruptible, cabré/piqué avec retour à la croisière, bord de la grille,
  vitesse croissante, pause ; réglages regroupés ; remplace `DemoFlight`.
  *(critère : tests sans rendu des durées, des enchaînements, des changements d'avis,
  du bord, de la pause et du déterminisme ; la démo tourne comme avant avec le
  nouveau vol)*
- [ ] T2 — **Avion et caméra à l'écran** (`view`) : roulis, tangage et lacet lissés,
  à-coup au bord, nouvelle caméra qui suit, champ de vision selon la vitesse ;
  option de lancement pour essayer 2–3 largeurs de couloirs. *(critère : `just dev`
  et `just web` (WebGPU et WebGL2) ; trois couloirs visibles en portrait ; tests sans
  GPU de la caméra)*
- [ ] ⏸ **Pause : validation par l'utilisateur** de la sensation : vivacité des
  changements de couloir, cabré/piqué et retour, caméra, impression de vitesse,
  largeur des couloirs (sur ordinateur et téléphone).
- [ ] T3 — **Réglages** suivant les retours ; largeur choisie écrite dans `lanes.mjs`
  et `lanes.hpp`, galerie vérifiée ; l'option d'essai des largeurs est retirée.
  *(critère : `just test` passe ; l'utilisateur valide le réglage final)*
- [ ] T4 — **Documentation** : « Interfaces », `AGENT.md` (§1, §5), roadmap.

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
