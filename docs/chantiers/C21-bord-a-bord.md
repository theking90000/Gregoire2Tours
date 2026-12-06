# C21 — Affichage bord à bord et zones sûres

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 | C03 |

## Objectif

Sur téléphone, le jeu occupe **tout l'écran**, y compris sous la barre d'état (heure,
batterie, encoche) et sous la barre d'outils du navigateur. Aujourd'hui, Safari iOS
laisse deux bandes bleu clair en haut et en bas : c'est la couleur de fond de la page,
visible là où le canvas ne va pas.

Le jeu connaît aussi les **zones sûres** : les marges de l'écran cachées par l'encoche,
la barre d'état ou la barre d'outils. Le décor est dessiné partout ; ce qui doit rester
lisible ou touchable (score, boutons, et dès maintenant les panneaux du labo) reste
dans la zone sûre.

Quand le chantier est fini, le labo couvre tout l'écran du téléphone, sans bande, et
ses panneaux évitent l'encoche et les barres, en portrait comme en paysage.

## Périmètre

**Dans le périmètre :**
- la coque web : le canvas couvre tout l'écran sur Safari iOS et Chrome Android, sans
  bande ni défilement, et s'adapte à la rotation et à l'apparition ou la disparition
  des barres du navigateur ;
- la mesure des zones sûres dans le navigateur et leur transmission au jeu par le pont
  web ;
- une fonction de `platform` qui donne au jeu la zone sûre courante ;
- une zone sûre simulée en natif, pour régler une mise en page sans téléphone ;
- l'usage dans le labo : fond partout, panneaux dans la zone sûre ;
- les crédits CC-BY qui restent lisibles dans la zone sûre.

**Hors périmètre** (et chantier qui s'en charge) :
- le cadrage de la caméra 3D (C01, qui utilisera la zone sûre) ;
- la disposition du HUD et des menus (C12, C13, qui l'utiliseront aussi) ;
- l'installation sur l'écran d'accueil, le plein écran et le verrouillage de
  l'orientation (C20) ;
- les performances, la résolution de rendu et la densité de pixels (C20).

## Décisions de conception

- **Le jeu dessine sur tout l'écran ; la zone sûre n'est qu'une information.** Le jeu
  ne rétrécit pas le rendu : il décide lui-même quoi garder dans la zone sûre. C'est
  ce qui permet d'avoir un ciel jusqu'en haut tout en gardant le score lisible.
- **Zone sûre = quatre marges (haut, bas, gauche, droite) en pixels du framebuffer**,
  avec une aide pour obtenir le rectangle sûr normalisé (0 à 1). Même unité que les
  dimensions de rendu, et même repère normalisé que les positions de `input`.
- **Mesure côté navigateur par CSS** (`env(safe-area-inset-*)`), relue seulement au
  redimensionnement et à la rotation, puis mise en cache : le jeu la lit chaque frame
  sans coût. Tout passe par `engine/platform/src/web/bridge.cpp`, comme le veut
  `AGENT.md` §8.
- **En natif, la zone sûre est vide par défaut** (une fenêtre de bureau n'a pas
  d'encoche), mais on peut en **simuler une** (par exemple celle d'un iPhone en
  portrait) pour vérifier une mise en page sur ordinateur. Le moyen exact (constante,
  variable d'environnement ou touche de debug) est choisi par l'agent et noté ici.
- **La couleur de fond de la page et `theme-color` restent la couleur du ciel**, comme
  aujourd'hui : si un navigateur ne laisse pas le canvas couvrir une zone, la bande qui
  reste se confond avec le décor plutôt que de trancher.
- **Simulation en natif : variable d'environnement `G2T_SAFE_AREA`** (choix de l'agent,
  T2). `G2T_SAFE_AREA=iphone just dev` simule un iPhone récent en portrait (59 pt en
  haut, 34 pt en bas), `iphone-landscape` en paysage (59 pt à gauche et à droite,
  21 pt en bas) ; les points sont multipliés par l'échelle de l'écran comme sur le web.
  Le plus simple : ni recompilation, ni touche à réserver. *Validé par l'utilisateur.* La taille de la fenêtre ne
  change pas (1280×720) : c'est la mise en page dans les marges qu'on vérifie.
- **Coque iOS à part** (T1) : la règle CSS propre à Safari iOS passe par
  `@supports (-webkit-touch-callout: none)`, pour ne pas changer Chrome Android ni
  l'ordinateur. *Validé par l'utilisateur.*
- **Rien de `position: fixed` sur iOS** (T1, 2ᵉ essai) : Safari 26 recouvre une barre
  d'une couleur unie dès qu'un élément fixe touche le bord voisin (bug WebKit 301756).
  Sur iOS, le canvas, l'écran de chargement, les crédits et la sonde de zone sûre sont
  donc en `position: absolute`, la page fait `100lvh` de haut, et l'écran de
  chargement est retiré du DOM après son fondu. *Validé par l'utilisateur.*
- **Essais comparés par l'URL** : `?edge=b` posait `data-edge="b"` sur `<html>`
  (`main.ts`) et choisissait une variante de `style.css`, sans recompiler. Les deux
  variantes marchent : **retiré en T3** (`main.ts`, `style.css`, ligne `viewport:`).
  *Validé par l'utilisateur.*
- **La zone sûre compte aussi le canvas caché** : si le canvas dépasse la zone visible
  (`visualViewport`), ce qui dépasse s'ajoute à la marge `env()` du même côté. Sur
  iPhone en portrait, la partie du canvas derrière la barre d'outils flottante est
  ainsi dans la marge du bas. *Validé par l'utilisateur* (`bottom 282 px` mesuré).
- **Contour de la zone sûre : constante `kShowSafeArea`** (choix de l'agent, T3), en
  tête de `game/view/src/animation_lab_view.cpp`, `true` par défaut. Un cadre fin
  (couleur des rails du labo) juste à l'intérieur de la zone sûre ; rien n'est dessiné
  quand la zone sûre est l'écran entier (ordinateur sans `G2T_SAFE_AREA`). Le plus
  simple, comme `kLogInput` : on recompile pour le changer.
- **Diagnostic de la coque : constante `kLogViewport`** (choix de l'agent, T3), dans
  `engine/platform/src/display.cpp`, `false` par défaut. Les lignes `viewport:` et
  `viewport css:` ne s'affichent plus ; la passer à `true` et recompiler pour les
  retrouver dans la console. La ligne `safe area:` reste toujours.
- **Panneaux du labo : `view::lab_layout(safe, aspect)`** (T3), fonction pure et
  testée : les trois panneaux carrés se rangent dans la zone sûre, côte à côte si
  elle est plus large que haute, empilés sinon (c'est donc la forme de la zone sûre,
  pas celle de l'écran, qui décide), avec 3 % de marge, centrés dans la zone sûre.
  Relue à chaque frame (`platform::safe_rect()`, sans allocation).
- **Canvas plus haut en portrait sur iOS** (T3, essai) : `100lvh + 4rem` au lieu de
  `100lvh`, pour atteindre le bas de l'écran sous les coins arrondis de la barre
  d'outils (page à environ 47 pt du haut, `100lvh` = 739 pt, écran 844 pt : il
  manquait environ 58 pt). Ce qui dépasse est compté dans la marge du bas (canvas
  hors de `visualViewport`), la zone sûre reste cohérente. *Validé par l'utilisateur* : la fine bande a disparu sur
  l'iPhone.
- **Bande du haut en portrait acceptée** en mode onglet : Safari ne donne pas la zone
  de la barre d'état à la page (`env(safe-area-inset-top)` vaut 0, le canvas commence
  sous la barre) et la peint de la couleur de la page, le ciel. Le mode installé (C20)
  s'en chargera.

## Interfaces

- `g2t/core/math/rect.hpp` (aussi dans `g2t/core/math.hpp`) : `Rect { Vec2 min, max }`,
  rectangle aligné sur les axes, `size()`, `center()`, `contains(p)` (bords compris) ;
  `kUnitRect` = tout l'écran en coordonnées normalisées.
- `g2t/platform/display.hpp` :
  - `SafeArea { f32 top, right, bottom, left }` : marges en **pixels du framebuffer**
    (même unité que `sapp_width()` et que `input::Event::screen`) ;
  - `platform::safe_area()` : la zone sûre courante, en cache (lecture gratuite à
    chaque frame), remesurée à la création de la fenêtre et à chaque
    redimensionnement ou rotation (`SAPP_EVENTTYPE_RESIZED`). Sur le web, elle
    compte `env(safe-area-inset-*)` **plus** la partie du canvas qui dépasse la zone
    visible (barre d'outils flottante de Safari iOS) ;
  - `platform::safe_rect()` : la même chose en rectangle normalisé [0, 1], origine en
    haut à gauche, y vers le bas, comme `input::Event::position` ;
  - `normalized_safe_rect(margins, framebuffer)` (`constexpr`, testée) : la conversion.
    Des marges qui se chevauchent donnent un rectangle vide au milieu, jamais inversé.

```cpp
const Rect safe = platform::safe_rect();          // e.g. (0, 0.07)-(1, 0.96) on an iPhone
const Vec2 score_at{safe.center().x, safe.min.y}; // top centre, below the notch
if (safe.contains(event.position)) { /* a tap where a button can be */ }
```

- `g2t/view/lab_layout.hpp` (labo, provisoire comme lui) : `LabLayout { Rect grid,
  easing, demos; bool landscape }` et `view::lab_layout(safe, aspect_ratio)`, pure et
  testée : les trois panneaux carrés, en coordonnées normalisées, rangés dans `safe`.
  `AnimationLabView::render(simulation, alpha, aspect_ratio, safe, last_gesture, now)`
  reçoit la zone sûre de `app/main.cpp` (`platform::safe_rect()`, chaque frame).
  Le même schéma servira au HUD (C12, C13) : la vue reçoit le rectangle sûr, une
  fonction pure place les éléments dedans.
- Journal : à chaque changement, `[info] safe area: top … right … bottom … left … px on
  WxH (scale s), rect (x0, y0)-(x1, y1)` (terminal en natif, console sur le web).
  Diagnostic de la coque, coupé par défaut (`kLogViewport = true` dans
  `engine/platform/src/display.cpp` pour le réactiver) : deux lignes de plus sur le
  web, `viewport: window WxH, visual WxH at y, screen WxH, canvas WxH at y0..y1, dpr d`
  et `viewport css: html H overflow position, body …, svh/dvh/lvh, env t/r/b/l
  (valeurs brutes), hidden t/r/b/l (canvas hors de la zone visible), scroll
  y/hauteur, fixed (éléments fixes)`.
- Réglages de debug (constantes, recompiler) : `kShowSafeArea` (contour de la zone
  sûre dans le labo, `game/view/src/animation_lab_view.cpp`), `kLogViewport`
  (ci-dessus) ; en natif, `G2T_SAFE_AREA=iphone` ou `iphone-landscape`.
- Privé (`engine/platform/src/`) : `web::safe_area_css()` lit `env(safe-area-inset-*)`
  via une sonde cachée (`#g2t-safe-area-probe`, en `absolute`) et y ajoute le canvas
  caché, dans `bridge.cpp` ;
  `web::log_viewport()` ; `refresh_safe_area()` (`safe_area.hpp`), appelée par
  `app.cpp`.

## Tâches

- [x] T1 — **Coque web bord à bord** : trouver pourquoi le canvas s'arrête avant les
  barres sur Safari iOS (la page déclare déjà `viewport-fit=cover` et le canvas est en
  `position: fixed; inset: 0`) et le faire couvrir tout l'écran, rotation comprise.
  Crédits dans la zone sûre. *(critère : rien ne régresse en natif ni sur ordinateur ;
  hypothèse et correctif notés dans le journal, vérification sur téléphone à la pause)*
- [x] T2 — **Zone sûre transmise au jeu** : mesure dans le navigateur, pont web,
  fonction de `platform` (marges en pixels + rectangle normalisé), simulation en
  natif, journalisation de la zone sûre à chaque changement. *(critère : tests de la
  conversion marges → rectangle ; valeurs journalisées en natif simulé et dans le
  navigateur)*
- [x] ⏸ **Pause : validation par l'utilisateur avant T3** (sur téléphone : plus de
  bandes, zone sûre journalisée correcte en portrait et en paysage).
- [x] T3 — **Labo dans la zone sûre** : le fond couvre tout l'écran, les panneaux se
  rangent dans la zone sûre ; un contour discret de la zone sûre, désactivable, aide à
  vérifier. *(critère : agréable sur téléphone en portrait et en paysage, et en natif
  avec la zone simulée)*
- [x] T4 — **Documentation** : « Interfaces », `AGENT.md` §8 (coque web) et tableau
  « Réutiliser avant d'écrire », état du dépôt.

## Critères de fin

- Sur iPhone (Safari), le jeu occupe tout l'écran, sans bande en haut ni en bas, en
  portrait comme en paysage.
- Les panneaux du labo ne passent jamais sous l'encoche ni sous les barres.
- En natif, la zone sûre simulée montre la même mise en page.
- Les gestes et le blocage du zoom et du défilement (C03) marchent toujours.
- `just test` passe.

## Risques et questions ouvertes

- **Safari iOS récent** : la barre d'outils flottante et la hauteur de l'écran qui
  change selon les barres affichées rendent le comportement de `position: fixed` et des
  unités `vh` / `dvh` / `lvh` délicat. Il faudra peut-être quelques essais sur le
  téléphone de l'utilisateur.
- **Chrome Android** (l'utilisateur peut vérifier sur un appareil Android) : le bord à bord dépend de la version et du réglage de
  navigation du téléphone. À vérifier si l'utilisateur a un appareil Android ;
  sinon, on s'assure seulement que rien ne casse.
- **Zone sous la barre d'outils** : le navigateur peut y intercepter les gestes (retour
  arrière, barre d'accueil). Le décor peut y aller, mais pas de geste important ni de
  bouton.

## Journal

- 2026-12-06 — Fiche rédigée, en attente de validation.
- 2026-12-06 — Fiche validée par l'utilisateur, qui vérifiera sur iPhone et sur
  Android : chantier `Planifié`.
- 2026-12-06 — Chantier `En cours` : début de T1 (coque web bord à bord).
- 2026-12-06 — T1 faite (à vérifier sur téléphone). **Hypothèse retenue** pour les
  bandes : sokol_app ne fixe que la taille interne du canvas (`width`/`height` en
  pixels du framebuffer), jamais sa taille CSS ; c'est donc le CSS qui décide. Depuis
  iOS 26, Safari découpe les éléments `position: fixed` à la zone comprise entre la
  barre d'état et la barre d'outils flottante (bug WebKit signalé : le contenu fixe
  n'est pas dessiné sous les contrôles) et remplit les barres avec la couleur de la
  page : d'où les deux bandes `--sky`. Le contenu du flux normal, lui, est dessiné
  derrière les barres. **Correctif** (`web/src/style.css`) : sur iOS seulement
  (`@supports (-webkit-touch-callout: none)`), le canvas passe en
  `position: absolute; top: 0; left: 0; height: 100lvh` (repli `100vh`). Ailleurs
  (Chrome Android, ordinateur), la règle `fixed; inset: 0` reste : la barre de Chrome
  ne flotte pas, un canvas en `100lvh` y cacherait son bas. Le fond `--sky` et
  `theme-color` ne changent pas. **Plans B**, si les bandes restent : (1) bande du bas
  seule : `html { height: 100lvh }` et canvas en `height: 100%` ; (2) bande du haut
  seule : c'est sans doute la teinte de la barre d'état de Safari, pas un trou dans le
  canvas ; essayer `top: calc(-1 * env(safe-area-inset-top))`, sinon l'accepter (elle
  a la couleur du ciel) jusqu'au mode installé (C20) ; (3) `position: fixed` avec
  `bottom: calc(-1 * env(safe-area-inset-bottom))`. Les mesures journalisées par T2
  (`innerHeight`, `visualViewport`, `screen`, rectangle du canvas) diront laquelle
  essayer. Natif inchangé ; `bun run build` passe.
- 2026-12-06 — T2 faite. Zone sûre mesurée par une sonde CSS (`padding:
  env(safe-area-inset-*)`, lue avec `getComputedStyle`), convertie en pixels du
  framebuffer avec `sapp_dpi_scale()` (le facteur qu'utilise sokol_app pour la taille
  du canvas), mise en cache dans `display.cpp`, remesurée sur
  `SAPP_EVENTTYPE_RESIZED` : sokol_app possède déjà le rappel `resize` de la fenêtre
  (Emscripten n'en garde qu'un par cible), on ne l'enregistre donc pas une seconde
  fois. Vérifié : natif (`G2T_SAFE_AREA=iphone` → `top 118 bottom 68 px on
  2560x1440`), valeur inconnue → avertissement, Chrome sans tête en 390×844 (zone sûre
  nulle et ligne `viewport:` dans la console). Tests de la conversion dans
  `tests/platform/display_tests.cpp` (les tests lient désormais `g2t::platform`).
  **Reste** : la pause ⏸ (vérification sur iPhone et Android), puis T3 et T4.
  **Pièges** : clang-format reformate le JS des `EM_JS` et casse la vérification : les
  entourer de `// clang-format off/on`. Si Safari ne met pas à jour `env()` avant
  l'événement `resize` lors d'une rotation, la zone journalisée sera celle de
  l'orientation précédente : à surveiller dans la console (sinon, remesurer aussi
  quelques frames après le redimensionnement).
- 2026-12-06 — **Essai sur iPhone : T1 ne marche pas en portrait.** Safari 26, barre
  d'outils flottante en bas, WebGL2. Portrait : bande ciel d'environ 47 pt en haut
  (sous la barre d'état) et d'environ 94 pt en bas (derrière la barre d'outils) ;
  crédits collés au bas de la zone visible, panneaux du labo coupés net à cette
  limite. `safe area: top 0 right 0 bottom 0 left 0 px on 1170x2217 (scale 3.00)` ;
  `viewport: window 390x645, visual 390x645 at 0, screen 390x844, canvas 390x739 at 0,
  dpr 3`. Le canvas fait bien `100lvh` (739 pt) mais seuls 645 pt sont visibles, et la
  zone sûre l'ignore. Paysage correct (barre en haut, canvas jusqu'aux bords) :
  `top 0 right 141 bottom 60 left 141 px on 2532x1170`, `window 844x326, visual
  844x326 at 0, canvas 844x390 at 0`. Android (Chrome) correct, seule la barre de
  gestes reste bleu clair (accepté).
- 2026-12-06 — T1, 2ᵉ essai, et T2 corrigée (à vérifier sur téléphone).
  **Nouvelle hypothèse** pour la bande du bas : ce n'est pas le canvas qui s'arrête,
  c'est Safari qui peint par-dessus. Depuis iOS 26, dès qu'un élément `fixed` ou
  `sticky` touche un bord voisin d'une barre, Safari recouvre la barre d'une couleur
  unie prise dans la page, pour ne pas laisser de trou sous l'élément fixe au défilement
  (WebKit bug 301756, réponse de Wenson Hsieh). Le 1ᵉʳ essai n'avait sorti que le
  canvas du calque fixe : l'écran de chargement (ciel, `fixed; inset: 0`, seulement
  rendu transparent), les crédits et la sonde restaient fixes. Ça explique aussi que
  le paysage marche : aucune barre en bas. **Changements** : sur iOS, plus aucun
  élément fixe (canvas, chargement, crédits en `absolute`, crédits placés à
  `100svh`), `html` en `100lvh` (plan B1) ; la sonde est `absolute` partout ;
  l'écran de chargement est retiré du DOM après son fondu. **Variante `?edge=b`** :
  en plus, `overflow: visible` sur `html` et `body` (hypothèse 1 : la racine coupe ce
  qu'elle déborde) ; le défilement reste bloqué par `touch-action` et
  `overscroll-behavior`. **Zone sûre** : `safe_area_css()` ajoute à `env()` ce que le
  canvas dépasse de `visualViewport` de chaque côté ; attendu en portrait : `bottom
  282 px` (94 pt). API publique inchangée. **Console enrichie** : ligne `viewport
  css:` (hauteur, `overflow` et `position` calculés de `html` et `body`, svh/dvh/lvh,
  `env()` brut, canvas caché, défilement, éléments encore fixes). Vérifié dans Chrome
  sans tête (390×844, avec et sans `?edge=b`) : rien ne change hors iOS.
  **Bande du haut** : sans doute impossible à supprimer en mode onglet. Safari ne met
  pas la barre d'état dans la page (`env(safe-area-inset-top)` = 0 malgré
  `viewport-fit=cover`, canvas à 0 visible 47 pt plus bas), et depuis Safari 26
  `theme-color` est ignoré : la barre prend la couleur du fond de la page, le ciel.
  Acceptée jusqu'au mode installé (C20). **Hypothèses restantes** : (1) si la bande du
  bas reste dans les deux variantes, Safari ne dessine peut-être rien sous la barre
  pour une page qui ne défile pas ; essai suivant : laisser la page défiler de
  quelques pixels ; (2) en paysage, la console dira si les 64 pt de canvas hors de la
  zone visible sont en bas (hors écran) ou en haut (sous la barre de Safari) : la
  marge les compte en bas ; (3) quand Safari réduit ou rétablit sa barre sans
  événement `resize`, la zone sûre n'est pas remesurée.
- 2026-12-06 — Test du deuxième essai sur iPhone : bande du bas toujours là, avec ou
  sans `?edge=b`. Zone sûre en portrait désormais correcte (`bottom 282 px`, 94 pt
  cachés par la barre). Mais la console affichait `fixed loader credits` : le bloc
  `@supports` réservé à iOS était placé avant les règles `.loader` et `.credits`, qui
  le réécrasaient. L'hypothèse « aucun élément fixe » n'avait donc pas été testée.
  Correction : bloc iOS déplacé en fin de `style.css`. L'utilisateur refuse de
  laisser la page défiler ; si ce troisième essai échoue, les bandes sont acceptées
  en mode onglet et le plein écran passe au mode installé (C20).
- 2026-12-06 — Troisième essai validé sur iPhone (Safari 26, portrait) : plus aucun
  élément fixe (`fixed none`), le canvas est visible à travers la barre d'outils
  flottante, avec `?edge=b` comme sans. La variante `?edge=b` est donc inutile, à
  retirer en T3. Zone sûre correcte (`bottom 282 px`). Restent : la bande du haut
  (barre d'état, acceptée jusqu'au mode installé de C20) et une fine bande couleur
  ciel tout en bas, sous les coins arrondis de la barre d'outils.
- 2026-12-06 — Recherche externe fournie par l'utilisateur (Safari 26, Liquid Glass) :
  - bande du **haut** en mode onglet : aucun moyen fiable, confirmé (la zone sûre
    haute vaut 0 car le viewport commence sous la barre d'état) : acceptée ;
  - bande du **bas** sans défilement : la recherche ne trouvait pas de solution
    fiable ; la nôtre (aucun élément fixe, canvas en `absolute` et `100lvh`)
    marche sur l'iPhone de l'utilisateur. À surveiller : WebKit a eu plusieurs
    régressions sur ce sujet (bugs 297182, 301756, 312149) ;
  - les solutions par défilement (Playgama) sont écartées, l'utilisateur refuse le
    défilement ;
  - pour C20 : voir l'idée « mode installé » de la roadmap §7.
- 2026-12-06 — Pause levée : T1 et T2 validées, décisions validées. Suite : T3 et T4.
- 2026-12-06 — T3 faite (à vérifier sur téléphone). Le fond du labo (couleur
  d'effacement) couvre tout le canvas ; les panneaux se rangent dans
  `platform::safe_rect()`, relue à chaque frame : nouvelle fonction pure
  `view::lab_layout()` (`game/view/include/g2t/view/lab_layout.hpp`), testée dans
  `tests/view/lab_layout_tests.cpp` avec les mesures de l'iPhone (portrait 1170×2217,
  `bottom 282` ; paysage 2532×1170, `right 141 bottom 60 left 141`) : panneaux dans
  la zone sûre, carrés à l'écran, dans l'ordre. Les tests lient désormais `g2t::view`.
  Contour de la zone sûre (`kShowSafeArea`) ; lignes `viewport:` et `viewport css:`
  coupées par défaut (`kLogViewport`) ; interrupteur `?edge` retiré. Vérifié en
  natif : sans zone, `G2T_SAFE_AREA=iphone` (rect (0, 0.082)-(1, 0.953)) et
  `iphone-landscape` (rect (0.046, 0)-(0.954, 0.971)) démarrent sans erreur ; builds
  web et `bun run build` passent. **Essai bande du bas** : canvas `100lvh + 4rem` en
  portrait sur iOS (voir Décisions), non vérifiable sans l'iPhone. **Reste** : T4,
  puis l'essai de l'utilisateur. **Pièges** : `Vec2` n'a pas de division par un
  `Vec2` (multiplier par l'inverse) ; un panneau vide (zone sûre nulle) donnerait une
  échelle nulle : le labo ne dessine alors rien.
- 2026-12-06 — T4 faite : « Interfaces » (labo dans la zone sûre, réglages de debug),
  `AGENT.md` §1 (état du dépôt), §5 (tableau « Réutiliser avant d'écrire »), §8 (coque
  web : bord à bord, aucun `fixed` sur iOS, bloc iOS en fin de `style.css`, zone
  sûre). **Reste** : l'essai de l'utilisateur sur iPhone et Android (portrait et
  paysage, fine bande du bas), puis le passage à `Terminé` par l'utilisateur.
- 2026-12-06 — Essais de l'utilisateur sur iPhone : en onglet, portrait et paysage
  corrects, la fine bande du bas a disparu, les panneaux restent dans la zone sûre.
  Installé sur l'écran d'accueil (web app) : le bas est bien pris en compte, mais en
  haut, sous la barre d'état, un dégradé va du bleu ciel du fond de page vers le
  sombre du labo (effet de bord de Safari). Hors périmètre : noté pour C20.
- 2026-12-06 — Chantier validé par l'utilisateur : `Terminé`. Le dégradé sous la
  barre d'état en mode installé est confié à C20.
