# C18 — Effets et sensations (« juice »)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J3 | C01, C04 (et C06, C10, C11 pour ce qu'ils montrent) |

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
  `SceneView` en a un (`particles_`) ; les étincelles des pièces y passent.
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
  le reste de l'interface) ; `SceneView::particle_stats()`. `CrashSettings` (plongée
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
- [ ] T5 — **Retours d'action** : traînées aux bouts d'ailes (décision 9), bouffée au
  saut et à la retombée, effet du baissé, étincelles et secousse aux heurts (bord et
  côté d'obstacle). *(critère : captures de chaque action)*
- **⏸ Pause : validation par l'utilisateur** (il joue)
- [ ] T6 — **Réglages et finitions** demandés par l'utilisateur ; budget mesuré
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
