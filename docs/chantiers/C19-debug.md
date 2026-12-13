# C19 — Outils de debug (base)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 (base) | C01 (rendu), C06 (règles), C07 (monde) |

## Objectif

Pouvoir **inspecter le jeu pendant qu'il tourne**, sur ordinateur **et sur téléphone**,
sans lire le journal, et donner aux agents un moyen de **voir le jeu** eux-mêmes. Quand
le chantier est fini :
- un **compteur de performance** s'affiche dans un coin de l'écran (images/s, pire
  image récente, appels de dessin), y compris sur iPhone, pour comprendre les
  saccades ;
- le **lag au swipe sur iPhone** est mesuré et expliqué (corrigé s'il vient de la
  page web) ;
- on peut **partir sur un tronçon précis** (`--segment=…`), en plus de la seed, du
  kilomètre de départ et de l'invincibilité qui existent déjà ;
- sur ordinateur, quelques **touches de debug** : pause, ralenti, image par image,
  afficher les boîtes de collision, les couloirs et les limites des tronçons ;
- un agent peut **faire une capture d'écran du jeu** (option de lancement) pour
  vérifier un rendu sans toi.

Pas de panneau à curseurs ni de réglages en direct (choix de l'utilisateur,
2026-12-08 : le pilotage se règle par réglages tout prêts comparés à l'essai, comme en
C06, et les valeurs finissent dans le code).

## Périmètre

**Dans le périmètre :**
- compteur de performance à l'écran, par `sokol_debugtext` (texte simple fourni avec
  sokol) ;
- option de lancement `--segment=` (et `?segment=` sur le web) ;
- touches de debug (ordinateur) ;
- **dessins de debug** dans la scène : boîtes de collision, couloirs, limites et noms
  des tronçons ;
- **capture d'écran** par option de lancement (pour les agents) ;
- **mesure du lag au swipe sur iPhone** avec le compteur (ROADMAP §7), et correction si
  la cause est la page (défilement, rebond) ; sinon, la cause est notée pour C20.

**Hors périmètre** (et chantier qui s'en charge) :
- Dear ImGui, panneau cliquable, réglages en direct : abandonnés (choix de
  l'utilisateur, 2026-12-08) ; à reconsidérer seulement si un vrai besoin apparaît ;
- éditeur de tronçons : idée de §7 ; la galerie (C07) reste l'outil pour regarder les
  tronçons ;
- courbe de difficulté : **C09** (réglée en données) ;
- profils de qualité, HTTPS pour WebGPU sur téléphone, optimisation : **C20** ;
- interface du joueur (HUD, menus) : **C12**.

## Décisions de conception

Validées par l'utilisateur le 2026-12-08 (touches de debug comprises).

1. **Pas d'ImGui.** Le texte à l'écran passe par `sokol_debugtext` (déjà dans sokol,
   minuscule, marche sur Metal, WebGPU et WebGL2) ; le reste passe par des options de
   lancement et des touches. Évite une intégration sur trois backends, un build web
   séparé et un panneau mal adapté au tactile.
2. **Tout est éteint par défaut, et s'allume par option** : `--perf` (`?perf=1`) pour
   le compteur, `--debug` (`?debug=1`) pour les touches et les dessins de debug. Le
   code est présent dans tous les builds, comme `--seed` ou `--invincible` aujourd'hui :
   on peut ainsi mesurer l'iPhone sur la **vraie** version web, sans build spécial. Un
   joueur qui n'ajoute rien à l'adresse ne voit rien.
3. **Sur téléphone, un tap à trois doigts** affiche ou cache le compteur (pratique pour
   mesurer « sans toucher » puis « en swipant » sans recharger la page).
4. **Le compteur réutilise `RenderStatsLog` (C01)** : mêmes mesures qu'au journal,
   affichées à l'écran (images/s, pire image des 5 dernières secondes, appels de
   dessin, triangles).
5. **Touches de debug** (avec `--debug`, ordinateur seulement) : `P` pause, `[`/`]`
   ralenti (×1, ×0,5, ×0,25), `N` image suivante en pause, `C` boîtes de collision,
   `L` couloirs, `T` limites et noms des tronçons. Une ligne d'aide s'affiche à côté du
   compteur. Choix des touches ajustable.
6. **Ralenti et image par image dans la boucle de `app`**, pas dans la simulation :
   le pas fixe et le déterminisme restent intacts (même seed, même partie).
7. **Forcer un tronçon** : `--segment=gate-carrier` enchaîne ce tronçon en boucle par
   `World::reset_script` (C07), pour tester un passage sans chercher une seed.
8. **Dessins de debug par un petit rendu de lignes** dans `gfx` (primitive « lignes »
   de sokol) : plus simple et plus lisible que des boîtes pleines.
9. **Capture d'écran** : `--screenshot=chemin.png --after=3` en natif (lecture de
   l'image rendue, écriture PNG, puis le jeu se ferme). La capture montre ce que les
   options demandent (`--seed`, `--segment`, `--start-km`, dessins par
   `--draw=collision,lanes`) : l'agent ne peut pas appuyer sur des touches. Sur le
   web, pas pour l'instant.

Choix faits pendant le chantier :

10. **Le tap à trois doigts n'existe qu'avec `--perf` / `?perf=1`** (T1) : il cache
    puis réaffiche le compteur. Sans l'option, aucun geste n'est intercepté (le jeu
    reste strictement le même). Pendant un appui à plusieurs doigts, aucun doigt
    n'arrive aux contrôles du jeu : le premier est annulé dès que le deuxième se
    pose. *Validé par l'utilisateur le 2026-12-08.*
11. **Temps des images mesuré sans lissage** (T1) : `sapp_frame_duration()` est lissé
    par sokol et efface justement les saccades ; l'app mesure l'écart entre les débuts
    de deux images (`FrameContext::frame_time`). Seules les statistiques s'en servent
    (journal et compteur) ; la simulation garde le temps lissé. Le « max » du journal
    montre donc désormais les vraies saccades. *Validé par l'utilisateur le
    2026-12-08.*
12. **Pause de debug sur `F`, pas `P`** (T2) : `P` (comme Échap) est déjà la pause du
    jeu dans `sim::kKeyBindings`. `F` (« freeze ») fige le temps donné à la
    simulation, `N` avance d'une image, `[` / `]` (touches physiques : `^` / `$` sur
    AZERTY, gardées telles quelles) ralentissent et accélèrent (×1, ×0,5, ×0,25).
    *Validé par l'utilisateur le 2026-12-08.*
13. **`--segment=` par un réglage du monde, pas par `reset_script`** (T2) :
    `rules::Game` remet le monde à zéro avec `World::reset(seed)` à chaque partie, ce
    qui effacerait un script ; et un script se termine (64 tronçons au plus, puis du
    vide). `WorldSettings::forced_segment` fait jouer ce tronçon en boucle à tout
    monde seedé, après le départ calme, avec ses raccords, partie après partie ; les
    scripts ne sont pas touchés. *Validé par l'utilisateur le 2026-12-08.*

14. **Dessins de debug** (T4) : couleurs en sRGB écrites telles quelles, comme le texte
    de debug (seule exception à la conversion sRGB du §7 d'`AGENT.md`) ; chaque ligne
    dessinée pâle à travers la scène puis vive là où elle est visible (deux appels de
    dessin), pour voir les boîtes cachées dans les tours. Traits d'un pixel (sokol ne
    fait pas plus épais). Pas de `?draw=` sur le web pour l'instant : `main.ts` ne
    transmet que les paramètres qu'il connaît et la coque n'était pas à toucher ; les
    touches `C`, `L`, `T` marchent avec `?debug=1`. *Validé par l'utilisateur le
    2026-12-09 (pas de `?draw=` sur le web).*
15. **Capture d'écran par une image hors écran relue avec Metal** (T5) : l'image de la
    capture est dessinée dans un `gfx::RenderTarget` identique à la fenêtre (même
    format, MSAA, profondeur : tous les pipelines s'en servent tels quels), puis copiée
    par Metal (sous sokol : `sg_mtl_command_queue`, `sg_mtl_query_image_info`, une
    copie vers un tampon partagé) et écrite en PNG par `stb_image_write` (ajouté par CPM
    à un commit figé). Choisi plutôt que lire l'image de la fenêtre (sokol la crée en
    `framebufferOnly`, illisible) : ne dépend ni de la fenêtre ni de l'autorisation
    d'enregistrement de l'écran. Sur le web (et les autres backends natifs) : option
    ignorée avec un avertissement. *Validé par l'utilisateur le 2026-12-09.*
16. **Une partie de capture joue seule** (T5) : avec `--screenshot=`, la partie démarre
    d'elle-même et **ignore toutes les entrées**, perte de focus comprise (une fenêtre
    ouverte en arrière-plan mettait le jeu en pause et la capture n'arrivait jamais) ;
    `--after=` compte les secondes **de vol** (temps de jeu de la simulation, pas
    l'horloge ; 3 par défaut). Sans pilote, l'avion reste dans le couloir du milieu :
    au-delà de quelques secondes, ajouter `--invincible` pour ne pas capturer un crash.
    *Validé par l'utilisateur le 2026-12-09.*

## Interfaces

### En bref : options et touches

| Natif | Web | Effet |
|---|---|---|
| `--perf` | `?perf=1` | compteur de performance (et mesures des touchers) ; tap à trois doigts : le cacher / le montrer |
| `--debug` | `?debug=1` | touches de debug et leur ligne d'aide |
| `--segment=gate-carrier` | `?segment=gate-carrier` | ce tronçon en boucle |
| `--draw=collision,lanes,segments` | — | dessins de debug allumés dès le départ |
| `--screenshot=build/shot.png --after=3` | — (ignorée) | capture PNG après 3 s de partie, puis le jeu se ferme (Metal) |
| `--bump-at=3,6` | `?bump_at=3,6` | un heurt à 3 et 6 s de vol de chaque partie, sans rien toucher (C10 : les jets de chasse) |
| `--window=390x844` | — | taille de la fenêtre en points (C18 : captures en portrait, avec `G2T_SAFE_AREA=iphone`) |
| `--crash-at=3` | `?crash_at=3` | un crash à 3 s de vol de chaque partie, sans rien toucher, même avec `--invincible` (C18 : l'explosion) |
| `--moves=left@2,up@3.5` | — | gestes `left`, `right`, `up`, `down` aux secondes de vol données (depuis le décollage, même avec `--start-time=`), dans l'ordre, 16 au plus (C18 : captures et mesures des effets d'action) |

Touches (avec `--debug`, ordinateur) : `F` pause / reprise, `N` image suivante en pause,
`[` / `]` plus lent / plus rapide (`^` / `$` sur AZERTY), `C` boîtes de collision, `L`
couloirs, `T` tronçons, `B` un heurt sans rien toucher (C10 : les jets de chasse ; mêmes
touches en AZERTY).

Réutilise : `view::RenderStatsLog` (C01),
`world::World` (`reset`, `reset_script`, `piece_of`, `for_each_piece`),
`rules::Game`, `view::collision_shapes`, les options de `app/main.cpp` (`--seed`,
`--start-km`, `--invincible`).

### Compteur de performance (T1)

- **Option** : `--perf` (natif, `just dev --perf`) ou `?perf=1` (web ; `?perf` seul
  marche aussi, `?perf=0` l'éteint). Le compteur s'affiche en haut à gauche de la
  zone sûre ; un tap à trois doigts le cache ou le réaffiche (seulement avec
  l'option).
- **Contenu** : `60 fps  worst 18.3 ms` (images de la dernière seconde entière, pire
  image des 5 dernières secondes ; en jaune au-delà de 34 ms, deux rafraîchissements
  à 60 Hz) puis `12 draws  45.2k tris` (appels de dessin et triangles de la dernière
  image).
- `gfx::DebugText` (`g2t/gfx/debug_text.hpp`) : texte en police pixel par
  `sokol_debugtext`, sur les trois backends, avec une ombre sombre pour rester lisible
  sur le ciel. Créé seulement si un outil de debug le demande (il réserve ses tampons
  et son pipeline), après le `gfx::Device`. Par image : `begin(framebuffer, scale)`,
  `text(position_px, ligne, 0xRRGGBB)`, puis `draw()` dans la passe, après la scène.
  Couleurs en sRGB (le texte n'est pas éclairé).
- `view::RenderStatsLog::live()` → `RenderLive` (`fps`, `worst_ms`, `draw_calls`,
  `objects`, `triangles`) : relevés tenus à jour à chaque `record()`, sans
  allocation ; `SceneView::stats()` donne le `RenderStatsLog` de la scène.
- `view::DebugOverlay` (`g2t/view/debug_overlay.hpp`) : dessine le compteur puis des
  lignes libres (aide des touches, T2) dans la zone sûre :
  `overlay.draw(&scene.stats().live(), lignes, platform::safe_rect(),
  platform::framebuffer_size(), platform::pixel_scale())` (`nullptr` cache le
  compteur ; dernier argument facultatif : les étiquettes `ScreenText` des dessins de
  debug, T4). `format_perf(RenderLive)` → `PerfText` (deux lignes, sans allocation) ;
  `debug_text_scale(pixel_scale)` : environ 12 points par caractère, en pixels
  entiers.
- `input::MultiTap` (`g2t/input/multi_tap.hpp`) : reconnaît un tap à N doigts
  (3 par défaut, 0,5 s au plus) et réclame tout appui à plusieurs doigts
  (`MultiTapResult` : `tap`, `claimed` = à garder loin des contrôles, `cancel` = le
  premier doigt, à annuler dans `sim::Controls`).
- `platform::framebuffer_size()`, `platform::pixel_scale()` (`g2t/platform/display.hpp`).

### Options et touches (T2)

- **Options** : `--debug` (`?debug=1`) allume les touches de debug et leur ligne
  d'aide sous le compteur ; `--segment=gate-carrier` (`?segment=gate-carrier`) fait
  jouer ce tronçon en boucle (nom inconnu : avertissement au journal avec la liste
  des noms, et monde normal). Exemple : `just dev --perf --debug --segment=gate-carrier`.
- **Touches** (avec `--debug`) : `F` pause / reprise, `N` image suivante en pause
  (maintenue : avance image par image), `[` plus lent, `]` plus rapide (×1, ×0,5,
  ×0,25 ; `^` et `$` sur AZERTY). Ces touches n'arrivent jamais aux contrôles du jeu.
  La ligne d'aide est suivie de `PAUSED` ou `SLOW x0.5` quand le temps n'est pas
  normal. `C`, `L`, `T` : les dessins de debug (T4).
- `TimeControl` (`g2t/core/time_control.hpp`) : pause, ralenti, pas à pas sur le
  temps donné à un `FixedStepClock` (`clock.advance(time.frame(frame_time))`) ; le
  pas fixe ne change pas, donc la partie reste la même à toute vitesse (test
  `tests/rules/time_control_tests.cpp`).
- `world::WorldSettings::forced_segment` (`std::optional<SegmentIndex>`) : tout monde
  seedé ne joue que ce tronçon, après le départ calme ; la seed choisit toujours les
  variantes des modèles.
- `input::Key::LeftBracket`, `RightBracket` (touches physiques `[` et `]`).

### Dessins de debug (T4)

- **Option** : `--draw=collision,lanes,segments` (un ou plusieurs, séparés par des
  virgules ; nom inconnu : avertissement au journal, option ignorée) les allume dès le
  départ, pour les captures. Avec `--debug`, les touches `C` (boîtes de collision),
  `L` (couloirs) et `T` (tronçons) les allument ou les éteignent ; la ligne d'aide
  devient `F pause  [ ] speed  N next  C boxes  L lanes  T segments`. Sur le web,
  pas de `?draw=` (décision 14) ; les touches marchent avec `?debug=1`.
- **Ce qu'on voit** :
  - `C` : la boîte de l'avion (cyan) et les boîtes de chaque obstacle (rouge), de
    60 m derrière l'avion à 900 m devant ; ce sont les boîtes de la simulation
    (`Environment` : `gather` du monde et `ShapeTable`), placées à la même position
    interpolée que la scène ;
  - `L` : les bords des trois couloirs au niveau du sol de vol (bleu), un trait en
    travers tous les 100 m (fixe dans le monde : on voit défiler), et la hauteur de
    vol au-dessus du sol de chaque couloir (vert : rues, rampes, toits, marches), de
    60 m derrière à 600 m devant ;
  - `T` : un trait gris au sol au début de chaque bloc (son raccord), un portique
    jaune au-dessus de la grille à la première rangée de son tronçon, et en haut à
    gauche du portique `famille variante dN` (difficulté), ou `lead-in` / `rest` ;
    jusqu'à 1 400 m devant.
  - Chaque ligne est dessinée deux fois : pâle à travers tout (on voit ce qui est
    caché), puis vive là où rien n'est devant.
- Rien n'est créé sans `--debug` ni `--draw=` (ni tampon, ni pipeline), et rien n'est
  construit ni dessiné quand les trois couches sont éteintes.
- `gfx::LineList` (`g2t/gfx/line_list.hpp`) : lignes de la frame, sans allocation
  (capacité fixe, dépassement compté puis écrit au journal) ; `line(a, b, 0xRRGGBB)`,
  `box(Box, 0xRRGGBB)`, positions relatives à la caméra, couleurs en sRGB.
- `gfx::LineRenderer` (`g2t/gfx/line_renderer.hpp`, shader `shaders/lines.glsl`) :
  `draw(camera, lines)` dans la passe, après la scène (il lit sa profondeur) ; deux
  appels de dessin, un tampon de sommets écrit une fois par frame.
- `gfx::project(view_projection, point)` (`g2t/gfx/camera.hpp`) : où un point relatif
  à la caméra apparaît à l'écran, normalisé (0 à 1 depuis le haut à gauche), ou rien
  s'il est derrière.
- `view::DebugScene` (`g2t/view/debug_scene.hpp`) : construit les lignes et les
  étiquettes sur le CPU (testé sans GPU) :
  `debug.build(layers, game.simulation(), blend, world, scene.camera_rig(), device.clip_depth())`,
  puis `line_renderer.draw(rig.camera, debug.lines())` et `debug.labels()` →
  `DebugOverlay::draw(..., labels)`. `DebugLayers` (`collision`, `lanes`,
  `segments`), `parse_debug_layers("collision,lanes")`, couleurs dans
  `view::debug_colors`.
- `view::ScreenText` : texte posé n'importe où à l'écran (position normalisée), dernier
  argument de `DebugOverlay::draw`. `SceneView::camera_rig()` : la caméra de la
  dernière image.

### Capture d'écran (T5)

- **Options** (natif, Metal) : `--screenshot=build/shot.png --after=3` : après 3 s de
  partie (de vol tant que l'avion vole ; C10 : le temps continue après la fin de
  partie, pour capturer un crash ou la capture par les jets), l'image rendue est écrite en PNG (taille du framebuffer : 2560×1440 sur un
  écran Retina en 1280×720 points) et le jeu se ferme ; le chemin est relatif au
  dossier courant (la racine du dépôt avec `just dev`). La partie démarre seule et
  ignore les entrées (décision 16). L'image montre ce que demandent les autres
  options : `--seed`, `--segment`, `--start-km`, `--invincible`, `--draw=`,
  `--perf`… Journal : `debug: screenshot build/shot.png (2560x1440, after 3.02 s of
  game)`, ou `debug: no screenshot: …` en cas d'échec. Sur le web : ignorée, avec
  un avertissement.
- Exemples (pour un agent, qui regarde ensuite l'image) :
  `just dev --seed=1 --screenshot=build/shot.png --after=3` ;
  `just dev --seed=1 --screenshot=build/shot-draw.png --after=3 --draw=collision,lanes,segments` ;
  `just dev --seed=1 --invincible --segment=gate-carrier --screenshot=build/shot-gate.png --after=8 --draw=collision,segments`.
- `gfx::RenderTarget` (`g2t/gfx/render_target.hpp`) : image hors écran identique à
  celle de la fenêtre ; `device.begin_frame(clear, &target)` dessine dedans, puis,
  après `device.end_frame()`, `target.read()` → `std::expected<Screenshot, std::string>`
  (attend le GPU). `RenderTarget::can_read()` : vrai avec Metal seulement. Alloue ses
  images : à créer pour une capture, pas à chaque image.
- `gfx::Screenshot` (largeur, hauteur, RGB 8 bits, ligne du haut d'abord) et
  `gfx::write_png(chemin, image)` → `std::expected<void, std::string>`.
- `platform::quit()` (`g2t/platform/app.hpp`) : ferme la fenêtre (`run()` revient après
  `shutdown()`).

### Mesures du lag au swipe (T3)

Avec `--perf` / `?perf=1`, trois lignes de plus sous le compteur (« dernier / pire » ;
le pire couvre les 5 à 10 dernières secondes) :

```
touch 4/12 wait 9/16 ms b3/6
swipe 80/140 ms 5mv y82%
scr0 vv0 y0 foc0 PWA #12345
```

- `touch A/B` : retard de livraison des événements tactiles à la page, de
  `Event.timeStamp` au moment où la page les traite (écouteurs passifs posés par
  `bridge.cpp`). Gros : iOS a retenu le toucher avant de le donner à la page.
- `wait C/D ms` : attente des événements tactiles dans le jeu jusqu'à l'image qui les
  traite (de l'heure de réception à l'image ; la commande s'applique dans cette image
  ou la suivante).
- `bE/F` : événements tactiles reçus dans une seule image. Beaucoup d'un coup
  (> 3–4) : ils sont arrivés en paquet, donc en retard.
- `swipe G/H ms` : du doigt posé à l'événement qui déclenche le swipe (sur les heures
  de réception). `Nmv` : mouvements reçus entre les deux ; `y%` : hauteur où le doigt
  s'est posé (0 % en haut). Un temps très court avec beaucoup de mouvements = paquet
  retardé ; un retard seulement quand `y` est près du bas = zone des gestes système
  (indicateur d'accueil).
- `scrN` : défilements de la page ou d'un élément ; `vvN` : changements du visual
  viewport ; `yN` : position de défilement de la page (doit rester 0) ; `focN` : pertes
  de focus (une perte de focus met le jeu en pause) ; `PWA` : version installée
  (display-mode standalone) ; `#N` : numéro d'image dessinée.
- **Gel de la composition (hypothèse b)** : invisible pour le jeu (`requestAnimationFrame`
  continue, rien ne dit que l'image n'est pas montrée). Le numéro `#N` sert à le voir :
  filmer l'écran de l'iPhone (enregistrement d'écran) et regarder image par image.
  Pendant un gel, si `#N` saute ensuite de plusieurs dizaines, le jeu dessinait mais iOS
  ne montrait pas (composition figée) ; si `#N` repart sans saut alors que la scène
  était figée, c'est le jeu qui a calé.
- API : `platform::watch_page()`, `read_page()` → `PageReadings`
  (`g2t/platform/page.hpp`, zéro en natif) ; `input::TouchTiming` → `TouchReading`
  (`g2t/input/touch_timing.hpp`) ; `view::TextLine`, `text_line(format, …)` : une ligne
  de texte formatée sans allocation (`g2t/view/debug_overlay.hpp`).

### Résultat de la mesure et correction (T3)

Mesuré par l'utilisateur le 2026-12-08 dans l'app installée (`?perf=1`, swipes), avec
chaque piste essayée par un paramètre `?touchfix=` temporaire (retiré depuis) :

| Piste | `touch` (ms) | `swipe` (ms) |
|---|---|---|
| aucune | 17/27 (`wait` 1/14, 2 mv) | 17/99 |
| `noextra` (canvas à la hauteur de l'écran) | 7/28 | 15/81 |
| `prevent` (`preventDefault` sur toute la page) | 15/24 | 15/46 |
| `fixed` (page en `position: fixed`) | 18/28 | 14/63 |
| toutes | 10/25 | 17/65 |

Partout : `scr0 vv0 y0 foc0 PWA`, 60 images/s, pire image ≈ 33 ms. Impression :
« peut-être moins de lag », sans certitude.

**Conclusion (validée par l'utilisateur)** : le jeu reçoit les touchers en moins de
deux images, la page ne bouge pas, il n'y a ni perte de focus ni image perdue. Le gel
ressenti dans l'app installée n'est donc pas expliqué par le jeu ; cause probable :
la composition d'iOS (non vérifié, pas d'enregistrement d'écran) → noté pour C20.

**Gardé** : seulement `noextra`, et seulement dans l'app installée. `main.ts` met la
classe `standalone` sur `<html>` (`navigator.standalone` ou
`matchMedia('(display-mode: standalone)')`), et `style.css` y donne au canvas la
hauteur de l'écran (`100lvh`) au lieu de `100lvh + 4rem` : sans barre Safari, ces
4 rem dépassaient de l'écran. Safari normal est inchangé (C21). `prevent` et `fixed`
sont retirés. Les mesures du compteur restent (elles resserviront).

Relevé de la coque (ce qui diffère dans l'app installée) : pas de `start_url` dans le
manifeste (iOS ouvre l'adresse utilisée à l'installation, paramètres compris) ; pas de
meta `apple-mobile-web-app-capable` ni `apple-mobile-web-app-status-bar-style` (le
manifeste `display: standalone` suffit) ; `touch-action: none`,
`overscroll-behavior: none`, `user-select: none`, `-webkit-touch-callout: none` déjà en
place ; aucun élément `position: fixed` sur iOS ; le canvas plus haut que l'écran en
portrait (piste `noextra`). La zone des gestes système (bas de l'écran, indicateur
d'accueil) ne se désactive pas depuis une page web.

## Tâches

- [x] T1 — **Compteur de performance** : `sokol_debugtext` branché, compteur dans un
  coin, `--perf` / `?perf=1`, tap à trois doigts sur téléphone. *(critère : visible et
  lisible sur ordinateur et téléphone, rien sans l'option ; tests, fmt, lint)*
- [x] T2 — **Options et touches** : `--segment=`, `--debug`, pause, ralenti, image par
  image, ligne d'aide. *(critère : chaque commande marche en jeu ; même seed = même
  partie, ralenti ou pas ; tests de ce qui touche `world`)*
- [x] ⏸ **Pause : l'utilisateur essaie le compteur (ordinateur et iPhone) et les
  touches.**
- [x] T3 — **Lag au swipe sur iPhone** : mesurer avec toi (sans toucher, puis en
  swipant) ; si la page bouge, corriger la coque web (`touch-action`,
  `overscroll-behavior`…) ; sinon, noter la cause pour C20. *(critère : mesure faite et
  expliquée)*
- [x] T4 — **Dessins de debug** : boîtes de collision, couloirs, limites et noms des
  tronçons, chacun activable (`C`, `L`, `T`, ou `--draw=`). *(critère : visible en jeu,
  rien quand c'est éteint)*
- [x] T5 — **Capture d'écran** pour les agents (`--screenshot`, `--after`).
  *(critère : `just dev --seed=1 --screenshot=build/shot.png --after=3` écrit une image
  correcte)*
- [x] ⏸ **Pause : validation par l'utilisateur.**
- [x] T6 — **Documentation** : « Interfaces », `AGENT.md` (§1, §2 sans ImGui, §9
  options et touches, « Réutiliser avant d'écrire »), roadmap.

## Critères de fin

- Avec `?perf=1` (ou trois doigts), tu vois les images/s et les saccades, sur
  ordinateur et iPhone ; le lag au swipe est expliqué (et corrigé s'il vient de la
  page).
- Tu peux partir sur un tronçon précis, mettre en pause, ralentir, avancer image par
  image.
- Tu vois, si tu veux, les boîtes de collision, les couloirs et les tronçons.
- Un agent peut faire une capture d'écran du jeu.
- Sans option, le jeu est exactement le même qu'avant.

## Risques et questions ouvertes

- **Lisibilité du texte sur téléphone** : `sokol_debugtext` est une police pixel ; il
  faudra l'agrandir selon l'écran. À juger à la pause.
- **Capture d'écran** : lire l'image rendue diffère selon le backend (Metal en
  natif) ; si c'est trop coûteux, repli sur une capture de la fenêtre par l'app.
- **Lag iPhone** : la cause peut être Safari lui-même ; on n'en promet pas la
  correction, seulement l'explication.

## Journal

- 2026-12-08 — Fiche rédigée (Brouillon), en attente de validation.
- 2026-12-08 — Réécrite à la demande de l'utilisateur : pas d'ImGui ni de réglages en
  direct ; compteur par `sokol_debugtext`, options de lancement et touches de debug.
- 2026-12-08 — Fiche validée par l'utilisateur (Planifié), touches de debug comprises.
- 2026-12-08 — Chantier commencé (En cours) : T1 (compteur) puis T2 (options et
  touches), jusqu'à la pause.
- 2026-12-08 — T1 et T2 faits. Compteur `--perf` / `?perf=1` (`sokol_debugtext`, trois
  backends, zone sûre, tap à trois doigts), touches `--debug` (`F`, `N`, `[`, `]`),
  `--segment=`. Reste : la pause ⏸ (l'utilisateur essaie le compteur sur ordinateur et
  iPhone, et les touches), puis T3 à T6. Pièges : `sokol_debugtext.h` doit être inclus
  après `sokol_gfx.h` (clang-format les réordonne : bloc `clang-format off`) ; le temps
  de frame de sokol est lissé et masque les saccades (décision 11) ; `P` était déjà la
  pause du jeu (décision 12) ; `Game` refait `World::reset` à chaque partie, d'où
  `forced_segment` plutôt que `reset_script` (décision 13). Décisions 10, 12 et 13 à
  confirmer par l'utilisateur. Le rendu du compteur n'a pas pu être vu par l'agent
  (capture d'écran refusée par macOS ; ce sera T5) : à juger à la pause.
- 2026-12-08 — Pause après T2 : l'utilisateur valide l'affichage du compteur sur iPhone (60 images/s sans toucher l'écran). Le lag au swipe ne semble exister que dans la version **installée** sur l'écran d'accueil (mode « standalone »), pas dans Safari. Décisions 10 à 13 et touches du ralenti (AZERTY) encore à confirmer.
- 2026-12-08 — Décisions 10 à 13 validées (`^` / `$` gardées en AZERTY). Mesure dans la
  version installée : toujours 60 images/s, mais un **gel à chaque swipe**. Le message
  « bump, the same as the last one » du journal reste tel quel pour l'instant
  (choix de l'utilisateur). Pause levée : suite avec T3.
- 2026-12-08 — T3, première partie : le compteur (`?perf=1`) montre de quoi départager
  « toucher livré en retard » et « composition figée » (voir « Mesures du lag au
  swipe ») ; trois pistes de correction essayables par `?touchfix=` dans l'app
  installée (voir « Pistes de correction »). Reste : l'utilisateur mesure dans l'app
  installée (sans toucher, en swipant, avec chaque piste ; si possible un
  enregistrement d'écran), puis on garde la bonne correction (ou on note la cause
  pour C20) et on retire `?touchfix`. Pièges : `sapp` ne donne pas `Event.timeStamp`,
  d'où les écouteurs passifs de `bridge.cpp` ; une app installée sans `start_url`
  garde l'adresse d'installation : il faut réinstaller l'icône pour changer ses
  paramètres (le menu `touchfix` évite de le faire pour chaque piste).
- 2026-12-09 — T3 terminé. Mesures de l'utilisateur dans l'app installée (voir
  « Résultat de la mesure ») : touchers reçus en moins de deux images, page immobile,
  ni perte de focus ni image perdue ; le gel ressenti n'est pas expliqué par le jeu
  (composition iOS probable, à vérifier en C20 par un enregistrement d'écran et le
  saut de `#N`). Gardé : canvas à la hauteur de l'écran dans l'app installée
  (classe `standalone`) ; `?touchfix=`, son menu et les pistes `prevent` / `fixed`
  retirés. Reste : T4 (dessins de debug), T5, pause, T6.
- 2026-12-09 — T4 et T5 faits. Dessins de debug (`--draw=collision,lanes,segments`,
  touches `C`, `L`, `T` avec `--debug`) : boîtes de collision de la simulation, couloirs
  et hauteur de vol, portiques et noms des tronçons ; petit rendu de lignes dans `gfx`.
  Capture d'écran (`--screenshot=… --after=…`) par une image hors écran relue avec
  Metal, PNG par `stb_image_write` ; vérifiée par l'agent sur trois captures (scène
  seule, trois couches, `gate-carrier` avec collisions et tronçons). Reste : la pause ⏸
  (l'utilisateur regarde les captures et essaie les touches), puis T6 (documentation :
  `AGENT.md` §1, §9 avec `--draw`, `--screenshot`, `--after` et `C`/`L`/`T`, roadmap ;
  `?draw=` sur le web si voulu). Décisions 14 à 16 à confirmer. Pièges : une partie
  sans entrée ne démarre pas (phase « prêt ») et une perte de focus la met en pause :
  la capture n'arrivait jamais quand la fenêtre s'ouvrait en arrière-plan (d'où la
  décision 16) ; sokol crée l'image de la fenêtre en `framebufferOnly` (illisible) ; la
  lecture Metal est dans un fichier Objective-C++ (`read_metal.mm`, compilé seulement
  avec Metal, hors `just fmt` / `just lint` qui ne voient que `*.cpp` / `*.hpp`) ; les
  traits de sokol font un pixel, fins sur Retina ; au loin, les noms des tronçons
  s'empilaient (une étiquette trop proche d'une plus proche est omise).
- 2026-12-09 — Décisions 14 à 16 validées par l'utilisateur (pas de `?draw=` sur le
  web) ; pause levée. T6 fait : « Interfaces » relue (tableau des options et touches
  en tête), `AGENT.md` (§1 état du dépôt et modules, §9 options et touches), roadmap.
  `just fmt`, `fmt-check` et `lint` couvrent désormais aussi les fichiers `*.mm`
  (`read_metal.mm`). Reste : la validation finale par l'utilisateur (statut
  « Terminé »).
- 2026-12-09 — Validé par l'utilisateur : chantier **Terminé**. Dernier chantier de J1.
