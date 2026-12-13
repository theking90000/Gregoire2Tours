# C18 — Effets et sensations (« juice »)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J3 | C01, C04 (et C06, C10, C11 pour ce qu'ils montrent) |

## Objectif

Donner de la vie et de l'impact au vol. Quand le chantier est fini :

- un crash de face **fait une vraie explosion** : éclair, boule de feu, fumée et
  débris, l'avion disparaît, la caméra secoue, un court ralenti marque le coup. On ne
  voit plus l'avion piquer du nez (jugé « vraiment nul » par l'utilisateur en C06,
  rappelé en C10) ;
- l'avion **gigote en vol** comme un coureur qui court : petits roulis, tangage, houle
  et vibrations, sans jamais changer où il est vraiment ;
- on **sent la vitesse** : lignes de vent qui filent autour de l'écran, plus
  nombreuses quand on va vite, en plus de l'élargissement de la vue qui existe déjà ;
- **chaque action a un retour visuel** : traînées aux bouts d'ailes en changeant de
  couloir, bouffée d'air au saut et à la retombée, étincelles et secousse quand on
  frotte un obstacle ou le bord.

## Périmètre

**Dans le périmètre :**
- un outil générique de particules (mémoire fixe, sans allocation, un lot de rendu
  par maillage), réutilisable par C25 ;
- l'explosion du crash de face, la caméra du crash (secousse, recul), le ralenti ;
- l'avion vivant ;
- les lignes de vent et les traînées ;
- les retours visuels des actions (couloir, saut, retombée, baissé, heurts) ;
- une option de lancement pour provoquer un crash à un instant donné (captures des
  agents, comme `--bump-at=` en C10).

**Hors périmètre** (et chantier qui s'en charge) :
- les sons (C17) ;
- les effets propres aux power-ups (C25, qui réutilisera l'outil de particules) ;
- les effets d'image entière : flou de mouvement, halo lumineux (bloom). Ils
  demandent une image intermédiaire et coûtent cher sur téléphone (C20, si un jour) ;
- le fondu silhouette → vrai modèle (C01, décision 5) : reste un « pop » accepté ;
- un réglage « effets réduits » dans les menus (réglages, C14 ou C20) ;
- la capture par les jets (fin « deux heurts », C10) : inchangée.

## Décisions de conception

Validées par l'utilisateur le 2026-12-13 (7 et 9 à l'essai, voir ces décisions).

1. **Particules pleines, en low-poly**, dessinées par le pipeline éclairé existant
   (pas de transparence) : cohérent avec la direction artistique à faces plates, pas
   de nouveau pipeline, pas de tri, peu coûteux sur téléphone. Les flammes et
   l'éclair ressortent par la lueur déjà utilisée pour l'or des pièces
   (`emphasis.z`). Si la fumée paraît trop « solide », on ajoutera un pipeline
   transparent en T6, pas avant.
2. **Outil générique dans `anim`** (prolongement de `burst.hpp` de C11) : chaque
   particule est **calculée à partir du temps** écoulé depuis l'émission et d'une
   graine (position, taille, couleur), sans état par particule. Le rendu est
   déterministe, une partie rejouée avec la même graine donne le même résultat, et la
   pause comme le debug image par image marchent tout seuls.
3. **Tout est dans la vue** : la simulation et les règles ne changent pas (sauf
   l'option de lancement de crash). La position de l'avion pour la simulation ne
   bouge jamais.
4. **Explosion** : à l'instant du crash de face, l'avion **disparaît**, remplacé par
   un éclair (voile blanc de l'interface, ≈ 0,1 s), une boule de feu (sphères
   low-poly jaune → orange → rouge qui gonflent puis virent au gris fumée), des
   débris aux couleurs de l'avion projetés puis retombant, une colonne de fumée. La
   plongée et l'inclinaison actuelles du crash de face sont retirées.
5. **Ralenti au crash dans la vue seulement** : l'animation de l'explosion démarre à
   ≈ 30 % de vitesse puis revient à la normale en ≈ 0,5 s. La durée de la fin de
   partie (1,5 s, règles de C06) ne change pas.
6. **Caméra du crash** : forte secousse qui s'amortit, petit recul pour cadrer
   l'explosion ; elle n'est plus figée.
7. **Avion vivant** : somme de quelques ondulations lentes à fréquences non
   multiples (pas de répétition visible) sur le roulis (≈ ±2°), le tangage (≈ ±1,5°)
   et la hauteur (≈ ±0,6 m), plus une vibration fine qui grandit avec la vitesse.
   Atténué pendant un changement de couloir ou un saut, pour que ces mouvements
   restent lisibles. Valeurs de départ, réglées à l'œil.
   **À l'essai** (utilisateur, 2026-12-13 : pas sûr, ou alors très léger) : commencer
   **très discret** (moitié des valeurs ci-dessus environ), et pouvoir l'éteindre d'un
   seul réglage (amplitude à zéro) ; l'utilisateur décide à la pause s'il le garde.
8. **Lignes de vent** : traits fins et clairs, étirés dans le sens du vol, autour de
   la caméra (jamais devant l'avion ni au centre de l'écran) ; aucun en dessous d'une
   certaine vitesse, de plus en plus nombreux au-delà.
9. **Traînées aux bouts d'ailes pendant les manœuvres seulement** (changement de
   couloir, saut), pas en permanence : l'écran reste dégagé et la traînée devient un
   retour d'action. **À l'essai** (utilisateur, 2026-12-13 : pas encore
   convaincu) : séparables du reste, faciles à retirer s'il ne les garde pas.
10. **Budget** : au plus quelques centaines de particules à la fois, mémoire fixe ;
    les dépassements sont comptés (comme `DrawList`). Mesuré avec `--perf` sur
    téléphone avant la clôture.

## Interfaces

- **Particules, générique** (`engine/anim/include/g2t/anim/burst.hpp`, T1 ; prolonge
  C11) : `BurstSettings` garde ses champs de C11 et gagne `shape` (`BurstShape::Ring`,
  l'étoile plate de C11, ou `Cone` : toutes directions à moins de `spread` radians de
  `normal`, π = tout autour), `gravity` (m/s², freinée par `drag` comme la vitesse :
  vers le bas ça tombe, vers le haut ça monte comme une fumée), `emit` (naissances
  étalées sur ce temps), `life_jitter`, `start_out` (départ jusqu'à tant de mètres sur
  son chemin), taille au fil de la vie (`birth` → 1 sur la part `swell` de la vie →
  `death`), `spin` (tours/s au plus, axe propre), et le **choix du maillage** :
  `stages` (aspects successifs au fil de la vie, décalés par `stage_jitter`) ×
  `variants` (un aspect tiré par particule). `burst_spark(settings, seed, index,
  since)` → `Spark {offset, size, life, look, spin}` (`look = variante × stages +
  étape`), toujours sans état ; `burst_looks`, `burst_duration` (= `emit + lifetime`),
  `burst_fall` (chute freinée). Les valeurs par défaut redonnent exactement les
  étincelles de C11 (test « the coins' sparks are exactly C11's »).
- **Particules dans la vue** (`game/view/include/g2t/view/particles.hpp`, T1) :
  `ParticleMeshes` (un `ModelRef` et une lueur par aspect, 8 au plus : pas de couleur
  par copie, une couleur = un maillage), `ParticleEffect {burst, meshes}`,
  `view::Particles` : budget par image (`kBudget` = 384 ; le reste est compté dans
  `stats().dropped` et un nombre croissant est journalisé par `finish()`), `burst(effect,
  seed, since, draw(ModelRef, Spark))` pour une explosion qui a son instant (pièce
  prise, crash) ; `emit(Emission{effect, origin, normal}, start, seed)` dans un anneau
  en mémoire fixe (`kMaxEmitted` = 16, `anim::BurstRing`) puis `draw_emitted(now,
  effects, draw(ModelRef, origin, Spark))` pour les événements sans instant à relire
  (T5 : heurts, bouffées) ; `begin()` / `finish()` encadrent l'image. Les copies vont
  dans le `gfx::DrawList` de la scène : un lot (un appel) par aspect visible.
  `SceneView` en a un (`particles_`) ; les étincelles des pièces y passent. `stats()`
  n'est pas au journal ni au compteur (lu par une mesure ponctuelle, voir T6).
- **Crash de debug** (T1) : `rules::Game::crash_now()` (comme `bump_now`, C10 : au pas
  suivant s'il vole, même invincible ; `Ending::Crash`) ; option `--crash-at=<s>`
  (secondes de vol de chaque partie), `?crash_at=<s>` sur le web (soulignés, comme
  `?bump_at=`, et non `?crash-at=` comme l'écrivait la tâche). Capture : le décollage
  dure 1,2 s, donc `--crash-at=2 --after=3.25` montre le crash + 0,05 s.
- **Explosion** (`game/view/include/g2t/view/explosion.hpp`, T2) : `ExplosionLook` (tous
  les réglages, valeurs de départ réglées à l'œil) : `flash` 0,1 s / `flash_opacity`
  0,85 ; ralenti `slow_rate` 0,3 → 1 en `slow_ramp` 0,5 s ; caméra `shake` (× la
  secousse d'un heurt, 3) et `recoil` (30 m) ; couleurs sRGB `fire` (5 étapes, chaud →
  suie), `fire_glow`, `smoke` (2), `debris` (4 : couleurs de l'avion) ; cinq
  `BurstSettings` : `flare` (cœur blanc-jaune bref), `fireball` (34 boules, cône
  complet, montée), `smoke_column` (30 boules émises sur 1,6 s, cône étroit vers le
  haut, montée), `debris_burst` (40 éclats, vers le haut et vers la caméra, gravité,
  culbute), `sparks` (24 étincelles dorées). 134 particules en tout (budget 384).
  Fonctions pures testées : `slowed_time(since, rate, ramp)` (temps de l'explosion,
  continu, croissant ; la fin de partie de 1,5 s n'est pas ralentie),
  `flash_opacity(since, look)`.
- **Dans `SceneView`** : un crash qui n'est pas la capture par les jets
  (`FrameContext::crash` sans `EscortStage::Capture`) fait disparaître l'avion (et son
  ombre ronde), dessine l'explosion au centre de l'avion à partir de
  `FrameContext::ended` (pause et `TimeControl` respectés : ce temps est celui des
  règles), graine tirée de la distance du crash (même crash, même explosion) ;
  `SceneView::flash()` donne l'opacité de l'éclair, que l'app passe à
  `app::Interface::build(…, flash)` (voile blanc chaud `view::flash_veil` sous tout
  le reste de l'interface) ; `SceneView::particle_stats()` ; chaque particule passe par
  `SceneView::add_particle` (T6 : liseré complet, sans ombre). `CrashSettings` (plongée
  de C06) est retiré. Maillages faits dans la vue (`game/view/src/particle_meshes.hpp`,
  privé) : `upload_spark` (celle de C11, déplacée, mêmes octets), `upload_ball`
  (icosaèdre de 1 m), `upload_shard` (plaque pliée d'1 m) ; une couleur = un maillage :
  12 maillages de plus, un appel de dessin par aspect visible pendant l'explosion.
- **Caméra** : `RunnerCamera::crash(side, strength, recoil)` : secousse `strength` fois
  celle d'un heurt, recul de `recoil` m le long de la visée sur un ressort
  (`recoil_frequency` 1,4 Hz, `recoil_damping` 0,8, dans `RunnerCameraSettings`),
  jusqu'à la partie suivante.
- **Secousse de tout heurt compté** (retour de l'utilisateur) : `FrameContext::bumps` et
  `forgiven` (depuis `rules::GameState`) ; `view::BumpCounts` et
  `view::counted_only(before, now)` (`runner_camera.hpp`) ; un heurt compté par les
  règles ou un contact de face pardonné, qui n'a touché ni le bord ni un côté, secoue la
  caméra de `RunnerCameraSettings::bump_shake` (0,7 × la secousse du bord, contre 3 au
  crash) ; `RunnerCamera::shake(side, strength = 1)`. Une seule secousse par heurt.
- **Tremblement de la visée** (retour de l'utilisateur) : chaque secousse ajoute aussi
  un « trauma » (`trauma_per_shake` 0,8 × force, 1 au plus ; un crash le met à 1) qui
  décroît de `trauma_decay` 1,4 par seconde ; la visée tourne de `tremor_angle` 10°
  (lacet, tangage) et `tremor_roll` 6° × trauma², sur une ondulation déterministe
  d'environ `tremor_frequency` 8 Hz (`view::tremor_angles(trauma, time, settings)`,
  `RunnerCamera::trauma()`). Pics : heurt compté ≈ 3°, bord/côté ≈ 6°, crash 10° ;
  durée ≈ 0,4 / 0,6 / 0,7 s. La translation du rig (`shake_speed`) est gardée.
- **Avion vivant** (T3, décision 7, à l'essai ; `plane_attitude.hpp`) :
  `PlaneLifeSettings` (dans `PlaneAttitudeSettings::life`) : **`amount`** (1 ; **0
  l'éteint**), houles `bank` ±1°, `pitch` ±0,75°, `lift` ±0,3 m (moitié de la décision
  7), plus lente de `period` 3,1 s ; vibration à la vitesse maximale `shiver_bank`
  0,25°, `shiver_lift` 4 cm, `shiver_frequency` 9 Hz (rien à la vitesse de départ) ;
  `quiet_speed` 20 m/s (au-delà, en travers ou en hauteur, tout se calme d'un coup) et
  `settle` (demi-vie du retour, 0,25 s) ; `fade_in` 1 s après le décollage. Fonction
  pure `plane_life(time, speed_factor, calm, settings)` → `PlaneLife {bank, pitch,
  lift}` (deux sinus non multiples par mouvement, comme `tremor_angles`) ;
  `PlaneAttitude::live(time, speed_factor)` après `update` (le calme suit la vitesse en
  travers et verticale vue par `update`), `life()` ; `rotation()` l'inclut, la hauteur
  `life().lift` est ajoutée par `SceneView` au centre dessiné (vol seulement : ni
  décollage, ni capture, ni caméra, qui ne suit pas la houle). Temps : le temps joué
  (pause respectée). Test : un vol nourri à l'attitude vivante reste identique au bit
  près à un vol seul.
- **Lignes de vent** (T4, décision 8 ; `game/view/include/g2t/view/wind_lines.hpp`) :
  `WindLinesSettings` : `count` 28 traits au plus (un lot, mémoire fixe), aucun à
  `threshold` 0,15 de la rampe de vitesse (`speed_factor`) ou moins, tous à son sommet
  (`wind_density`) ; chaque trait naît entre `nearest` 60 et `furthest` 150 m devant,
  sur l'ellipse de l'écran entre `near_screen` 0,55 et `far_screen` 1 du centre au
  bord, à un angle de `lowest` −10° à 190° (jamais dans le secteur du bas, où sont
  l'avion et ses couloirs), puis file **le long de la visée** vers la caméra à `rush`
  1,3 × la vitesse de l'avion jusqu'à `behind` 10 m derrière elle : à l'écran il part
  du centre vers le bord, jamais vers le centre ni sur l'avion ; longueur = vitesse ×
  `trail` 0,07 s (≈ 10 à 19 m), qui grandit sur la première part `grow` 0,2 de son
  chemin, épaisseur `thickness` 0,2 m (losange d'étincelle étiré), couleur `color`
  `#EEF4FF`, lueur `glow` 0,7. Sans état : `wind_line(index, distance, speed, density,
  camera, settings)` → `WindLine {centre (relatif à l'œil), rotation, length,
  thickness}`, tiré de la distance volée (pause respectée) et d'une graine fixe (le
  même vent à chaque partie). Dans `SceneView::add_wind` : en vol seulement (ni
  décollage, ni titre, ni fin de partie), directement dans la liste de rendu, **jamais
  dans les ombres** ; un maillage (`"wind"`), donc un appel de dessin. `speed_fov`
  inchangé (8°) : les traits suffisent à l'œil.
  Outil ajouté : `rotation_between(from, to)` (`g2t/core/math/quat.hpp`), la plus
  courte rotation d'une direction vers une autre.
- **Traînées aux bouts d'ailes** (T5, décision 9, à l'essai ; code à part :
  `game/view/include/g2t/view/wing_trails.hpp`) : `WingTrailSettings` : **`on`** (true ;
  **false les retire**), `tip` (bout de l'aile gauche depuis le centre de l'avion, repère
  du modèle : 22,5 ; −1,6 ; −6 m, la droite en miroir), `quiet_speed` 25 et `full_speed`
  150 m/s (vitesse en travers, ou verticale en l'air seulement, pour aucune traînée et
  la plus épaisse : `trail_strength(velocity, in_air)`), `lifetime` 0,3 s, `thickness`
  0,45 m, `sample` 1/60 s. `WingTrails` garde au plus `kPoints` = 24 points en mémoire
  fixe (`update(time, left, right, strength)`, temps joué : pause respectée, un temps qui
  recule oublie tout ; `draw(time, left, right, draw(from, to, thickness))`, des
  segments plus fins avec l'âge, le dernier jusqu'au bout d'aile actuel). Dessinés avec
  le maillage des lignes de vent (même lot), sans ombre, en vol seulement (ni
  décollage, ni capture, ni explosion). `SceneView::add_trails`, `add_streak` (un trait
  d'un point à un autre).
- **Retours d'action** (T5 ; `game/view/include/g2t/view/action_effects.hpp`) :
  `ActionLook` : bouffées d'air `jump_puff` (cône vers le bas, `under` 5 m sous
  l'avion), `land_puff` (anneau horizontal qui s'écarte, sous l'avion), `duck_puff`
  (petit cône vers le haut, `over` 6 m au-dessus), un seul maillage blanc
  `puff_color` `#F4F6FA` (lueur `puff_glow` 0,35) ; `sparks` aux heurts du bord et du
  côté d'un obstacle, du bout de l'aile qui touche, vers l'extérieur, un peu vers le
  haut et l'arrière, retombant (maillage des étincelles des pièces) ; tous suivent
  l'avion à `ride` 0,85 de sa vitesse (`riding(origin, plane_z, ride)`) : laissés
  derrière lentement, jamais lancés vers la caméra ni sur le chemin. Durées ≤ 0,4 s,
  ≤ 14 particules chacun. `hop_burst(before, now, phase)` → `ActionBurst` (saut :
  entrée en l'air en montée ; retombée : sortie de l'air, y compris un baissé forcé ;
  baissé ; rien en tombant d'un toit ni en remontant). Dans `SceneView` :
  `follow_hops` (le `Hop` de la dernière image) et `follow_bumps` (étincelles en plus
  de la secousse, inchangée) émettent dans l'anneau de `Particles` (`emit`, temps
  joué), `draw_emitted` les dessine sans ombre (`add_unshadowed`). Une nouvelle partie
  vide l'anneau et les traînées.
- **Ombres** (T6, accord de l'utilisateur le 2026-12-13) : **aucun effet ne projette
  d'ombre**. `SceneView::add` met une copie dans la liste de rendu **et** dans
  `casters_` (la passe des ombres) : l'avion, les jets, le monde, les pièces
  elles-mêmes. Les effets passent par la liste seule : `add_particle` (étincelles des
  pièces, explosion : liseré complet comme avant), `add_unshadowed` (bouffées et
  étincelles des actions, lignes de vent), `add_streak` (traînées). Un nouvel effet
  (C25) fait de même.
- **Budget mesuré** (T6, natif, 2560 × 1440, ombres 2048, seed 1 ; relevé au pire sur
  des fenêtres de 5 s) : vol chargé (`--start-time=150 --invincible`, 16 gestes en
  11 s) 40 appels de dessin dont 18 d'ombres avant, 39 dont 18 après (les étincelles
  des pièces ne coûtaient qu'un appel) ; explosion (`--crash-at=6`) **50 → 41** appels
  (ombres 24 → 16 ; copies dans la passe des ombres ≈ 300 → ≈ 200) ; particules au
  pire 48 en vol (pièces et actions), 114 pendant l'explosion (budget 384, rien de
  refusé) ; 60 images/s, aucune alerte de budget (64 appels). Mesure sur téléphone :
  voir le journal (T6).
- **Option `--moves=<geste>@<s>,…`** (natif seulement, T5 : captures des actions) :
  `left`, `right`, `up`, `down` aux secondes de vol données, dans l'ordre, 16 au plus
  (`--moves=left@2,up@4,down@7` ; décollage 1,2 s : `--after=3.3` montre le changement
  de couloir à 0,1 s). Pas d'équivalent web (inutile pour l'instant).
- **Option `--window=<l>x<h>`** (natif, points) : captures en portrait
  (`G2T_SAFE_AREA=iphone --window=390x844`).

## Tâches

- [x] T1 — **Outil de particules et option de crash** : étendre `anim/burst`
  (gravité, couleur et taille au fil de la vie, choix du maillage), émetteurs en
  mémoire fixe dans la vue, un lot par maillage ; option `--crash-at=<s>` (et
  `?crash-at=` sur le web). *(critère : tests de l'outil verts ; les étincelles des
  pièces passent par lui sans changement visible ; un crash a lieu à l'instant
  demandé)*
- [x] T2 — **Explosion au crash de face** (décisions 4 à 6) : retrait de la plongée,
  éclair, boule de feu, fumée, débris, secousse et recul de la caméra, ralenti.
  *(critère : captures à 0,05 / 0,2 / 0,5 / 1,0 / 1,5 s après le crash en paysage et
  en portrait ; la capture par les jets est inchangée)*
- **⏸ Pause : validation par l'utilisateur** (il joue et crashe : `just dev`,
  `just web`)
- [x] T3 — **Avion vivant** (décision 7). *(critère : l'avion bouge en vol droit ;
  la position de simulation est identique, prouvée par un test ; mouvements atténués
  pendant les manœuvres)*
- [x] T4 — **Sensation de vitesse** : lignes de vent (décision 8), réglage de
  l'élargissement de la vue s'il le faut. *(critère : captures au départ et à haute
  vitesse, `--start-km=`)*
- [x] T5 — **Retours d'action** : traînées aux bouts d'ailes (décision 9), bouffée au
  saut et à la retombée, effet du baissé, étincelles et secousse aux heurts (bord et
  côté d'obstacle). *(critère : captures de chaque action)*
- **⏸ Pause : validation par l'utilisateur** (il joue)
- [x] T6 — **Réglages et finitions** demandés par l'utilisateur ; budget mesuré
  (`--perf`), `docs/` et tableau « Réutiliser avant d'écrire » de `AGENT.md` à jour.
  *(critère : `just check web` vert, aucune alerte de budget dans le journal)*

## Critères de fin

- Un crash de face donne une explosion qui « claque » ; l'avion ne pique plus du nez.
- L'avion paraît vivant en vol, sans gêner la lecture de ses mouvements.
- La vitesse se sent, surtout quand le jeu accélère.
- Chaque action (couloir, saut, baissé, heurt) a un retour visuel.
- Toujours fluide sur téléphone.

## Risques et questions ouvertes

- Fumée et feu sans transparence : rendu peut-être trop « solide » (décision 1 ;
  repli : pipeline transparent en T6).
- Trop d'effets peuvent nuire à la lisibilité des obstacles : chaque effet doit rester
  hors du chemin de l'avion et s'éteindre vite.
- Coût sur téléphone : budget et mesure (décision 10).

## Journal

- 2026-12-13 — Fiche écrite par le chef de projet (Brouillon). Ordre de J3 fixé par
  l'utilisateur : C18 → C25 → C17.
- 2026-12-13 — Fiche validée par l'utilisateur (Planifié). Avion vivant très léger et
  traînées : à l'essai, gardés ou non à la pause qui suit T5.
- 2026-12-13 — T1 et T2 faits (agent de chantier). **T1** : `anim/burst` étendu (cône,
  gravité freinée, naissances étalées, taille et aspect au fil de la vie, variantes,
  culbute) ; les étincelles des pièces en sortent à l'identique (test qui compare à
  l'ancienne formule ; la taille diffère au dernier bit près) ; `view::Particles`
  (budget, dépassement compté, anneau d'émissions pour T5) ; `Game::crash_now`,
  `--crash-at=` / `?crash_at=`. **T2** : explosion (éclair, cœur, boule de feu, fumée,
  débris, étincelles), avion retiré, plongée retirée, secousse et recul de la caméra,
  ralenti 0,3 → 1 en 0,5 s ; capture par les jets inchangée (vérifiée par une capture
  `--bump-at=2,4`). Captures à 0,05 / 0,2 / 0,5 / 1,0 / 1,5 s (seed 1, vrai crash
  contre une tour à 8,17 s de partie), paysage et portrait (`--window=390x844`,
  ajoutée pour ça). **Reste** : pause de validation, puis T3 à T6 ; budget à mesurer
  sur téléphone (`--perf`) en T6 ; smoke avant la clôture (rendu touché). **Pièges** :
  pas de couleur par copie dans le pipeline éclairé, d'où un maillage par couleur et
  des étapes de couleur décalées par particule (`stage_jitter`) pour éviter un
  changement d'un bloc ; une lueur trop forte (> 1) sature le blanc en un hexagone plat
  sans facettes (ramenée à 0,9) ; le recul se fait le long de la visée (augmenter
  `back` ne faisait rien en portrait, où le recul minimal l'emporte) ; `--after` compte
  le temps de partie, décollage (1,2 s) compris, `--crash-at` le temps de vol. **À
  regarder par l'utilisateur** : taille de l'explosion à l'écran, fumée encore
  sombre et assez basse (lumière de contre-jour ; repli prévu : pipeline transparent en
  T6), éclats peut-être trop petits.
- 2026-12-13 — Retour de l'utilisateur sur T2 : « au premier coup la caméra tremble un
  peu ». Avant, seuls les heurts du bord et de côté secouaient ; un heurt de debug
  (`--bump-at=`) et un contact de face pardonné par la grâce ne secouaient pas (les
  règles ne comptent pas ce dernier comme un heurt, mais dans `forgiven`). Désormais
  tout heurt compté et tout contact pardonné secoue : 0,7 × la secousse du bord s'il
  n'a touché ni le bord ni un côté (ceux-là gardent leur secousse, pas de double). À
  juger en jouant.
- 2026-12-13 — Retour de l'utilisateur : la secousse au heurt ne se voyait pas
  (« ça n'a rien changé ») : elle ne faisait que translater tout le rig (pic ≈ 0,6 m à
  75 m, l'avion bougeant avec). Ajout d'un tremblement de la visée en rotation
  (trauma au carré sur une ondulation déterministe). Décalage du décor mesuré par
  corrélation de phase entre captures avec et sans heurt (même seed, base 1280 px de
  large) : heurt `--bump-at=3` ≈ 33 px 0,05 s après, 24 px à 0,1 s, < 10 px à 0,2 s ;
  crash `--crash-at=3` ≈ 120 px à 0,05 s, 100 px à 0,1 s, encore ≈ 40 px à 0,35 s.
  Bord/côté non mesuré en capture (pas d'ordre de déplacement en capture) : ≈ 2 fois
  le heurt par le calcul (pic 6,4° contre 3,1°).
- 2026-12-13 — **Pause après T2 passée** : l'utilisateur valide l'explosion, les
  secousses (heurt, bord, crash) et les choix à confirmer de T1–T2 (une couleur = un
  maillage, `--window=`, `?crash_at=`). Idée notée pour plus tard (ROADMAP §7) : faire
  exploser aussi l'obstacle percuté. Suite : T3 à T5, jusqu'à la pause suivante.
- 2026-12-13 — T3, T4 et T5 faits (agent de chantier). **T3** : avion vivant très
  discret (±1° de roulis, ±0,75° de tangage, ±0,3 m, vibration de 0,25° et 4 cm à la
  vitesse maximale), calmé d'un coup en manœuvre, revenu en 0,25 s de demi-vie ;
  `PlaneLifeSettings::amount = 0` l'éteint ; test : le vol de la simulation identique
  au bit près. **T4** : lignes de vent (28 au plus, aucune sous 15 % de la rampe de
  vitesse), qui partent du centre vers les bords le long de la visée, jamais dans le
  secteur du bas ; `speed_fov` inchangé. **T5** : traînées aux bouts d'ailes
  (`WingTrailSettings::on = false` les retire), bouffées au saut, à la retombée et au
  baissé, étincelles aux heurts du bord et du côté. Option `--moves=` ajoutée pour
  capturer les actions. Mesures (`--start-time=150`, 12 gestes en 10 s, 2560 × 1440) :
  40 appels de dessin au pire (ombres comprises ; budget 64), aucune particule
  refusée (au pire ≈ 40 particules d'actions à la fois, plus les pièces ; budget 384) ;
  les lignes de vent (≤ 28) et les traînées (≤ 48 segments) ne passent pas par le budget
  de particules (copies dans la liste de rendu, deux maillages de plus en tout :
  `wind`, `puff`). **Reste** : pause de validation (l'utilisateur joue), puis T6 ; budget
  sur téléphone (`--perf`) ; smoke avant la clôture. **Pièges** : `--start-km=` ne change
  pas la vitesse (elle suit le temps de vol) : `--start-time=150` pour la vitesse
  maximale ; des traits qui filent le long du vol (z du monde) convergent vers le point
  de fuite, qui en portrait est en haut de l'écran : ils descendaient alors vers
  l'avion, d'où des traits qui filent le long de la **visée** (toujours vers
  l'extérieur à l'écran ; en portrait légèrement inclinés par rapport aux couloirs, à
  confirmer à l'œil) ; une bouffée laissée sur place passe devant la caméra en 0,3 s
  (elle suit donc l'avion à 85 %). **À regarder par l'utilisateur** : l'avion vivant
  (le garder ?), les traînées (les garder ?), l'aspect « boules » des bouffées (pas de
  transparence), la densité des lignes de vent.
- 2026-12-13 — **Pause après T5 passée** : l'utilisateur valide T3 à T5 tels quels :
  avion vivant et traînées gardés (fin de l'essai des décisions 7 et 9), bouffées
  gardées sans transparence, densité du vent, lignes de vent le long de la visée,
  option `--moves=`. Accord aussi pour retirer les particules de la passe des ombres
  (explosion, pièces, actions) : à faire en T6. Reste : T6.
- 2026-12-13 — T6 fait (agent de chantier). **Particules hors de la passe des ombres**
  (accord de l'utilisateur) : étincelles des pièces et explosion passent par
  `SceneView::add_particle` (liste de rendu seule, même liseré) ; bouffées, étincelles
  des actions, lignes de vent et traînées n'y étaient déjà pas (vérifié) ; avion, jets,
  monde et pièces gardent leurs ombres. Pas de test (la `SceneView` demande un GPU) :
  mesuré, avec un relevé provisoire non commité (appels principaux et d'ombres,
  copies dans la passe des ombres, particules, au pire sur 5 s). **Mesures natives**
  (2560 × 1440, ombres 2048, seed 1) : vol chargé à pleine vitesse 40 appels (18
  d'ombres) avant, 39 (18) après ; explosion 50 (24) avant, **41 (16) après** ;
  particules au pire 48 en vol, 114 à l'explosion (budget 384, aucune refusée) ;
  60 images/s, aucune alerte de budget. Interfaces, `AGENT.md`, C19 et
  `GUIDE-BIOMES.md` à jour. **Reste** : mesure sur téléphone par l'utilisateur
  (ci-dessous), smoke par le chef de projet (rendu touché), clôture. **Piège** :
  `--moves=` compte le temps de vol depuis le décollage, même avec `--start-time=`.

### Mesure sur téléphone (à faire par l'utilisateur)

1. Sur le Mac : `just web`, puis noter l'adresse « Network » que Vite affiche (par
   exemple `http://192.168.1.20:5173/greg/`). Téléphone sur le même Wi-Fi.
2. **Vol chargé** : ouvrir `<adresse>?perf=1&start_time=150&invincible`, jouer une
   bonne minute à pleine vitesse en enchaînant les gestes (couloirs, sauts, baissés,
   frotter les bords pour les étincelles, prendre des pièces).
3. **Explosion** : ouvrir `<adresse>?perf=1&crash_at=3` ; chaque partie explose 3 s
   après le décollage ; relancer trois ou quatre parties, lire juste après chaque
   explosion (la pire image couvre les 5 dernières secondes).
4. **Lire** le compteur en haut à gauche : `60 fps  worst 18.3 ms` puis
   `39 draws  …k tris`. Un tap à trois doigts le cache ou le réaffiche.
5. **Seuils acceptables** : `fps` à 60 (58 au moins, en continu) ; `worst` sous
   34 ms (il passe en jaune au-delà : une image sautée), idéalement sous 25 ms, sans
   jaune répété pendant l'explosion ; `draws` sous 64 (budget), attendu autour de 40
   au pire (moins si le téléphone a des ombres plus petites ou aucune).
6. **Rapporter** : modèle du téléphone et navigateur, puis pour chaque cas le plus
   bas `fps` vu, le plus haut `worst` et le plus haut `draws`.
- 2026-12-13 — **Terminé** (version 0.18.0), validé par l'utilisateur. Mesure sur
  téléphone faite par l'utilisateur (« tout a l'air ok », compteurs de page à zéro) ;
  smoke lancé par l'utilisateur. Petite baisse vers 54 images/s en enchaînant
  haut/bas : notée pour C20 (ROADMAP §7). Idée pour plus tard : faire exploser aussi
  l'obstacle percuté (ROADMAP §7).

