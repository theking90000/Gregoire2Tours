# C12 — Framework d'interface et HUD

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J4 | C01 (rendu), C03 (entrées tactiles), C04 (animation), C11 (pièces), C21 (zones sûres) |

## Objectif

Pendant la partie, le joueur voit enfin son **score**, son **multiplicateur** et ses
**pièces**, avec un **bouton pause**, dans un style de jeu mobile soigné, inspiré des
runners du genre. Le texte est net sur tous les écrans, en portrait comme en paysage,
et l'interface évite l'encoche des téléphones. Le chantier pose aussi la **charte
visuelle** de toute l'interface, que les menus de C13 réutiliseront : mêmes couleurs,
même police, mêmes formes de panneaux et de boutons.

## Périmètre

**Dans le périmètre :**
- la charte visuelle de l'interface (couleurs, police, panneaux, boutons, icônes),
  écrite dans un guide pour C13 ;
- une police libre (licence OFL), transformée en atlas par un outil du dépôt ;
- la boîte à outils d'interface dans le moteur : texte net, formes (panneaux
  arrondis, contours, icônes simples), mise en page ancrée sur la zone sûre, boutons
  touchables ;
- le HUD : score avec multiplicateur, compteur de pièces avec icône, bouton pause ;
- une pause simple : le jeu se fige, on touche l'écran (ou une touche) pour reprendre ;
- les petites animations du HUD.

**Hors périmètre** (et chantier qui s'en charge) :
- écran titre, menu pause complet, fin de partie, réglages, hangar, crédits (C13) ;
- jauges des power-ups (C25) : leur place est seulement réservée ;
- meilleur score, monnaie sauvegardée, missions (C14) ;
- numéro de version affiché (C13).

## Décisions de conception

**Décisions 1 à 10 validées par l'utilisateur le 2026-12-12.**

1. **Une seule charte pour le HUD et les menus.** Elle est définie ici et décrite dans
   `docs/GUIDE-INTERFACE.md`. C13 n'invente pas de nouveau style : il réutilise les
   briques et les couleurs de C12.
2. **Style inspiré des runners mobiles, sans rien copier** (ni police, ni logo, ni
   icône d'un jeu existant) :
   - des « pilules » bleu nuit, arrondies et légèrement transparentes, en haut à droite ;
   - de gros chiffres blancs, arrondis et épais, avec un contour sombre ;
   - le multiplicateur « ×N » en jaune, avec une étoile dorée ;
   - le compteur de pièces sous le score, avec l'icône de notre pièce à l'étoile ;
   - un bouton pause carré bleu vif, bord clair et léger reflet, en haut à gauche.
3. **Police libre, ronde et épaisse** (licence OFL, crédit discret). Trois candidates
   sont comparées en image et l'utilisateur choisit (pause après T1). **Choix de
   l'utilisateur le 2026-12-12 : Titan One** (Rodrigo Fuenzalida, OFL 1.1), parmi
   Titan One, Lilita One et Fredoka Bold ; les deux autres sont retirées du dépôt.
4. **Texte en « SDF »** : un atlas généré une fois par un outil du dépôt, avec un
   résultat identique à chaque génération. Le texte reste net à toutes les tailles, et
   le contour et l'ombre ne coûtent presque rien.
5. **Formes dessinées par le shader**, sans images : panneaux arrondis, contours,
   dégradés, et icônes simples comme l'étoile, la pièce ou les barres de pause. Le
   rendu est net partout et il n'y a pas d'image à maintenir.
6. **Mise en page ancrée sur la zone sûre** (coins, bords, centre), à une échelle
   calculée sur le petit côté de l'écran, pour le portrait comme pour le paysage.
7. **Rangement** :
   - le générique dans le moteur (`engine/ui` : texte, formes, mise en page, boutons) ;
   - le HUD dans le jeu (couche vue) ;
   - toute l'interface en un seul dessin groupé par image, sans allocation en jeu.
8. **Animations** (avec `engine/anim`) :
   - le compteur de pièces « saute » à chaque pièce ;
   - le score défile ;
   - le multiplicateur pulse quand il change.
9. **Pause simple** :
   - le bouton, ou P / Échap, fige la partie ;
   - « Touchez pour reprendre » s'affiche, et une touche ou un toucher reprend ;
   - un toucher sur le bouton ne compte jamais comme un swipe.
10. **La ligne de debug reste** réservée à `--debug`. Le HUD s'affiche dans une partie
    normale.

**Choix faits en T1, validés par l'utilisateur le 2026-12-12** (avec le style de la
maquette) :

11. **SDF à un canal, pas de MSDF** : nos polices sont rondes, les angles vifs que le
    SDF arrondit n'existent presque pas ; un canal coûte trois fois moins de mémoire et
    le shader est plus simple. Le contour est obtenu par rastérisation suréchantillonnée
    (×8) puis transformée de distance exacte : robuste aux contours qui se chevauchent.
12. **Couleurs de l'interface en sRGB, mélangées telles quelles** (comme les lignes de
    debug, AGENT.md §7), sans passer par le linéaire : c'est ce que montre la maquette.
    **Tranché en T2** : la swapchain n'est jamais sRGB, la scène y écrit déjà des valeurs
    encodées (`encode_output`) ; l'interface s'y mélange donc en sRGB, exactement comme
    la maquette de three.js (elle aussi sur un canvas non sRGB) et comme `lines.glsl`.
    Passer par le linéaire demanderait une cible sRGB ou un mélange à la main, pour un
    rendu qui ne serait plus celui que l'utilisateur a validé. `ui::Rgba` porte un code
    `#RRGGBB` et une opacité (8 bits) ; le shader sort en prémultiplié.
13. **Échelle** : petit côté de l'écran (en points) / 390, bornée entre 0,85 et 1,6
    (un grand écran ne grossit pas le HUD à l'infini).
14. **Chiffres à chasse fixe** pour le score et les pièces (chaque chiffre prend la
    largeur du plus large) : le nombre ne tremble pas quand il défile.
15. **Texte en deux passes dans le même lot** : contours et ombres de toute la ligne,
    puis les remplissages, pour qu'un contour ne mange pas la lettre voisine.

**Choix faits en T4, validés par l'utilisateur le 2026-12-12** (en jouant, à la pause ⏸) :

16. **En pause, toute touche ou tout toucher reprend, sans rien faire d'autre** : une
    flèche ou un swipe reprend sans bouger l'avion, Espace ne lance rien. P et Échap
    reprennent aussi (ils basculent).
17. **En pause, le bouton reste dessiné sous le voile mais n'est plus touchable** : un
    toucher dessus reprend, comme partout.
18. **Le bouton pause est là dès l'attente du départ et après la fin**, où il ne fait
    rien (les règles ignorent la pause avant le départ). Le cacher hors du vol est une
    option.
19. **Réglages hors charte** (`HudTuning`) : le score rattrape celui du jeu avec une
    demi-vie de 0,06 s ; le bouton se touche jusqu'à 6 points autour de lui.
20. **Tenu, le bouton s'enfonce** d'une demi-ombre (son ombre disparaît) : un retour
    que la maquette n'avait pas.
21. **« ×N » s'écrit comme le nombre le plus court** : « ×1 », « ×2 », « ×1.5 » (point
    décimal ; une virgule française serait à ajouter si le multiplicateur devient
    fractionnaire, C15 / C25).

## Interfaces

### Polices et atlas (T1)

- **Sources** : `assets-src/fonts/<id>/` (fichier de police + `OFL.txt`), listées dans
  `tools/ui/fonts.mjs` (`FONTS` : id, nom, fichier, auteur, source, licence ; `CHARSET` :
  ASCII imprimable, lettres accentuées françaises, `×`, guillemets, tirets, `…`, `€`,
  `°`, `·` ; `ATLAS` : réglages).

  | id | Police | Style | Auteur | Source | Licence |
  |---|---|---|---|---|---|
  | `titan-one` | Titan One | très épaisse, ronde et large, « cartoon » | Rodrigo Fuenzalida | [google/fonts ofl/titanone](https://github.com/google/fonts/tree/main/ofl/titanone) | OFL 1.1 (nom réservé « Titan ») |

  À créditer (crédit discret, C13) : « Titan One, Rodrigo Fuenzalida, SIL Open Font
  License 1.1 ». Le nom réservé « Titan » interdit seulement de *modifier* la police en
  gardant son nom ; un atlas tiré de la police est un usage. Les candidates écartées
  (Lilita One, Fredoka Bold) ont été retirées le 2026-12-12.
- **Commande** : `just font-atlas` (`bun tools/ui/font-atlas.mjs`, < 1 s) écrit pour
  chaque police `assets/fonts/<id>.png` et `assets/fonts/<id>.json`. Deux générations
  donnent les mêmes octets ; `just test` le vérifie (`tools/ui/tests/`), ainsi que les
  atlas versionnés à jour.
- **Image** : PNG gris 8 bits, 512 px de large (≈ 700 de haut, ≈ 90 Kio), lisible par
  `stb_image.h` (même dépôt stb que `stb_image_write`, déjà téléchargé par CPM). Texel
  v = 255 × (0,5 + d / distanceRange), d la distance signée au contour en texels
  (positive dedans) : le contour est à v = 127,5. Réglages : 48 px par em,
  `distanceRange` 16 (± 8 texels : contour + décalage de l'ombre ≤ 0,16 em),
  9 texels de marge autour de chaque glyphe, 1 texel vide entre deux glyphes.
- **JSON** (`format: "g2t-font-atlas"`, `version: 1`, nombres arrondis à 1e-5, une
  ligne par glyphe) :
  - `font` : id, nom, fichier, auteur, source, licence ;
  - `atlas` : `image`, `type: "sdf"`, `width`, `height`, `size` (texels par em),
    `distanceRange` (texels), `yOrigin: "top"` ;
  - `metrics` (em, y vers le haut depuis la ligne de base) : `lineHeight`, `ascender`,
    `descender` (négatif), `capHeight`, `xHeight` ;
  - `glyphs` (par point de code) : `unicode`, `advance` (em) ; pour un glyphe avec de
    l'encre, `planeBounds` (em : left, bottom, right, top, le quad autour de la plume,
    marge comprise) et `atlasBounds` (texels depuis le haut à gauche : left, top, right,
    bottom) : les deux rectangles se correspondent texel pour texel ;
  - `kerning` : paires (`unicode1`, `unicode2`, `advance` en em, ajouté à l'avance du
    premier) d'au moins 0,01 em ; crénage du script latin (certaines polices n'en ont
    pas dans le script par défaut). Titan One : 71 paires, JSON de 28 Kio.

### Charte (T1)

`tools/ui/style.mjs` (`UI_STYLE`, données pures, commentées) : police, échelle
(`reference` 390, `min`, `max`), marge à la zone sûre, écart entre éléments, texte
(couleur, contour et ombre en em), pilules (dégradé bleu nuit, opacité, bord, ombre),
score (hauteur, marges, tailles, multiplicateur jaune, étoile), pièces (icône aux
couleurs du modèle de C11, lues dans `tools/assets/modeling/palette.mjs`), bouton pause
(dégradé, bord clair, reflet, liseré sombre, barres), place des jauges (C25), pause
(voile, texte, pulsation). Longueurs en points de l'écran de référence × l'échelle ;
couleurs `#RRGGBB` + opacité. C'est la source de la charte : T2 à T4 la transcrivent,
T5 l'écrit dans `docs/GUIDE-INTERFACE.md`, C13 la reprend. Testée par
`tools/ui/tests/style.test.mjs` (couleurs, opacités, police connue).

### Maquette (T1)

Page « Interface » de la galerie (`just gallery`, puis `/interface.html` ; lien depuis
l'accueil). `tools/gallery/ui-batch.js` dessine comme le moteur le fera : un lot de
quads par écran, un shader (types : glyphe SDF avec remplissage, contour et ombre ;
boîte arrondie avec dégradé, bord, reflet, liseré, ombre ; étoile ; pièce), un appel de
dessin ; `Font` lit l'atlas et met en page (crénage, chiffres à chasse fixe).
`drawHud` dans `tools/gallery/interface.js` : l'ancrage sur la zone sûre et l'échelle
que T3 écrira. La page montre la police de la charte (`UI_STYLE.font`). Paramètres
d'URL : `?device=landscape&ambiance=pale&paused`.

### Texte et formes dans le moteur (T2)

Module **`engine/ui`** (`g2t::ui`, dépend de `core`, `input` (T3), `gfx`, `platform` ; yyjson et
stb_image en privé). Générique : il ne connaît ni score ni pièces. Tout est en points de
l'écran, y vers le bas depuis le haut à gauche.

- **Couleur** (`g2t/ui/color.hpp`) : `ui::Rgba` (sRGB, 8 bits, opacité non
  prémultipliée), `ui::rgba(0x243F78, 0.72f)` (constexpr), `kClear`.
- **Police** (`g2t/ui/font.hpp`) : `ui::Font::parse(json, source)` → `std::expected<Font,
  FontError>` (vérifie `format`, `version`, un atlas SDF avec y depuis le haut, la
  présence du point d'interrogation) ; `metrics()`, `atlas()` (`AtlasInfo` : taille,
  texels par em, `distance_range`, nom de l'image), `glyph(code)` (le `?` pour un
  caractère absent ; `Glyph` : `advance`, `inked`, `bounds` en em, `uv` normalisé),
  `kerning(a, b)`, `digit_advance()` (le plus large des chiffres). Recherches par
  dichotomie, sans allocation. `ui::decode_font_image(png, source)` → `FontImage` (un
  octet par texel).
- **Chargement** (`g2t/ui/font_loader.hpp`) : `ui::FontLoader("fonts/titan-one.json")`,
  `poll(files)` une fois par image avec le `platform::FileLoader` (disque ou `fetch`) :
  rien tant que les fichiers arrivent, puis une seule fois un `FontResult` =
  `LoadedFont { font, image }` ou l'erreur lisible. L'image est cherchée à côté du JSON.
- **Texte** (`g2t/ui/text.hpp`) : `ui::decode_utf8(text, at)` (U+FFFD pour une suite
  invalide), `ui::layout_line(font, text, size, digits, visit)` (gabarit : appelle
  `visit(glyph, pen)` pour chaque glyphe, crénage appliqué, renvoie la largeur),
  `ui::measure(font, text, size, digits)`, `ui::wrap(font, text, size, width, lines)`
  (coupe aux espaces et aux retours à la ligne, un mot trop long reste seul sur sa
  ligne ; des vues dans le texte, sans allocation). `ui::Digits::Tabular` : chaque
  chiffre prend la chasse du plus large, centré, sans crénage entre deux chiffres
  (décision 14).
- **Lot** (`g2t/ui/batch.hpp`) : `ui::Batch` (capacité fixe `kCapacity` = 512 quads,
  dépassement compté par `dropped()`, jamais d'allocation) : `clear()`, `box(rect,
  BoxStyle)` (dégradé haut/bas, rayon, `border` dedans, `outline` dehors, `shadow`
  décalée et floue, `sheen` : moitié haute éclaircie vers le blanc), `star(centre,
  diamètre, StarStyle)`, `coin(centre, diamètre, CoinStyle)` (bord, rainure, disque,
  étoile, contour), `text(font, texte, pen, TextStyle)` (pen sur la ligne de base ;
  taille, couleur, `outline` et `shadow` en em, `digits` ; deux passes : contours et
  ombres de la ligne, puis remplissages, décision 15 ; renvoie la largeur). Les barres
  de pause sont deux boîtes. `ui::Quad` est l'instance lue par le GPU (88 octets).
- **Rendu** (`g2t/ui/renderer.hpp`) : `ui::Renderer(device, font, image)` envoie l'atlas
  une fois (R8, filtre linéaire, sans mipmaps), crée un pipeline et un tampon de
  `kCapacity` quads réécrit à chaque image ; `draw(batch, taille de l'écran en points)`
  dans la passe, après la scène : **un seul appel de dessin**, instancié (une bande de
  4 sommets par quad), sans test de profondeur, jamais éliminé (en y vers le bas, les
  quads tournent dans le sens horaire). Shader `shaders/ui.glsl` (programme `ui`), la
  transcription de celui de la maquette ; les dérivées (`fwidth`) sont prises avant la
  branche sur la sorte de quad, et l'atlas est lu par `textureLod` (WGSL exige un flot
  uniforme pour les dérivées). Natif (Metal), WebGPU et WebGL2.

### Mise en page et boutons (T3)

- **Échelle et écran** (`g2t/ui/layout.hpp`) : `ui::ScaleRule { reference, min, max }`
  (la charte : 390, 0,85, 1,6 ; décision 13), `ui::layout_scale(taille, règle)` (petit
  côté / référence, borné : la même en portrait et en paysage) ; `ui::Screen { size,
  safe, scale }` en points, `Screen::of(framebuffer, pixel_scale, safe_rect, règle)`
  depuis `platform::framebuffer_size()`, `pixel_scale()` et `safe_rect()` ;
  `screen.normalized(rect)` ramène des points aux coordonnées des événements.
- **Ancrages** : `ui::anchored(zone, Anchor, taille, marge)` (`TopLeft`, `Top`,
  `TopRight`, `Left`, `Center`, `Right`, `BottomLeft`, `Bottom`, `BottomRight` ; la marge
  depuis les bords d'ancrage, aucune sur un axe centré) ; `ui::below(au-dessus, taille,
  écart, Align)` empile (`Start`, `Center`, `End`) ; `ui::aligned` sur un seul axe.
  `inflated(Rect, d)` (`g2t/core/math/rect.hpp`) agrandit une zone (zone de toucher).
- **Boutons** (`g2t/ui/buttons.hpp`) : `ui::Buttons` (16 zones, 4 contacts, sans
  allocation). À chaque mise en page : `clear()`, puis `add(id, zone normalisée)` ; à
  l'image suivante, chaque événement passe d'abord par `feed(event)` → `ButtonResult {
  claimed, pressed }`. Un contact posé sur une zone lui appartient jusqu'à sa fin : ses
  événements sont `claimed` et ne vont pas au `sim::Controls`, si bien qu'un toucher
  sur un bouton ne devient jamais un swipe (décision 9) ; relâché sur la zone, le bouton
  est `pressed` ; glissé hors de la zone et relâché, rien. Un contact posé ailleurs
  n'est jamais pris, même s'il passe ensuite sur un bouton : les swipes près du bouton
  restent au jeu. Chaque doigt suit sa zone (un doigt glisse pendant qu'un autre presse
  le bouton). `held(id)` : un contact est posé sur le bouton et encore dessus (pour le
  dessiner enfoncé). La perte du focus oublie les contacts sans être prise (le jeu se met
  en pause). Le `GestureRecognizer` n'a pas changé : le tri se fait avant lui.

```cpp
for (const input::Event& event : events) {
    const ui::ButtonResult touch = buttons.feed(event);
    if (touch.pressed == kPause) { ... }
    if (touch.claimed) continue;       // jamais un geste du jeu
    if (auto command = controls.feed(event)) { ... }
}
```

Usage (C13 fera de même pour ses menus) :

```cpp
ui::Batch batch;                        // une fois ; puis à chaque image :
batch.clear();
batch.box(panel, {.top = ui::rgba(0x243F78, 0.72f), .bottom = ..., .radius = 26.0f});
batch.text(font, "Rejouer", pen, {.size = 28.0f, .color = ui::rgba(0xFFFFFF),
                                  .outline = {0.1f, ui::rgba(0x0E1A36)}});
renderer.draw(batch, screen_size_in_points); // dans la passe, après la scène
```

### HUD et pause (T4)

- **Charte côté jeu** (`g2t/view/ui_style.hpp`) : `view::kUiStyle`, copie membre à
  membre de `UI_STYLE` (snake_case, couleurs `0xRRGGBB`, `f32`) ; l'échelle est un
  `ui::ScaleRule`. `tools/ui/tests/style-cpp.test.mjs` (lancé par `just test`) lit
  l'initialiseur C++ et le compare à `UI_STYLE` : modifier `style.mjs` d'abord, puis le
  header. T4 a sorti dans la charte trois valeurs que la maquette codait en dur :
  `score.multiplier.bump` et `coins.bump` (amplitude, durée), `pause.bars.outline`,
  `coins.icon.offset` (le décalage de l'icône).
- **HUD** (`g2t/view/hud.hpp`) : `view::Hud(font, HudTuning)` possède la police, un
  `ui::Batch` et des `ui::Buttons`.
  - `feed(event)` → `HudInput { claimed, command }` : le bouton pause donne
    `Command::Pause` ; ses touchers sont pris (jamais un geste). En pause, le bouton
    n'est pas touchable : un toucher n'importe où va aux `sim::Controls`, qui reprennent.
  - `update(HudFrame { score, multiplier, coins, paused }, dt)` : l'app donne ce que la
    vue montre des règles (la vue ne dépend pas de `rules`). Le score défile
    (`anim::damp`, `HudTuning::score_half_life`, et il redescend d'un coup pour une
    nouvelle partie) ; « ×N » et l'étoile pulsent quand le multiplicateur change ;
    l'icône et le nombre de pièces sautent à chaque pièce (`anim::Tween`, demi-sinus
    comme dans la maquette) ; « Touchez pour reprendre » pulse en pause.
  - `build(ui::Screen)` met en page sur la zone sûre et remplit le lot : pilule du score
    en haut à droite (étoile, « ×N », score en chiffres à chasse fixe, largeur qui suit
    le nombre), pilule des pièces dessous, bouton pause en haut à gauche (il s'enfonce
    quand on le tient), et en pause un voile sur tout l'écran et le texte centré, réduit
    s'il ne tient pas en largeur.
  - `layout()` → `HudLayout` : `score`, `coins`, `pause`, `pause_touch` (le bouton
    agrandi de `HudTuning::touch_slop`), et `power_ups` : **la place des power-ups (C25)**,
    une colonne de 3 sous le bouton, réservée et non dessinée.
- **Pause** : `sim::Command::Resume` ne fait que reprendre (ni bouger, ni lancer une
  partie). `sim::Controls::feed(event, paused)` : en pause, toute touche (P et Échap
  compris), tout tap et tout swipe donnent `Resume` ; la perte du focus donne toujours
  `Pause`. `rules::Game::paused()` : la partie est figée (la simulation en vol, les
  règles pendant le crash). Avant T4, un tap ne reprenait pas (l'action n'est pas
  transmise en vol).
- **App** : la police (`fonts/<UI_STYLE.font>.json`) arrive par `ui::FontLoader` ; le HUD
  et son `ui::Renderer` naissent à son arrivée (sans elle, le jeu tourne sans HUD). Les
  événements passent par `Hud::feed` avant `controls_.feed(event, game.paused())`. Ordre
  du dessin : scène, dessins de debug, HUD, texte de debug ; le texte de debug
  (`--debug`, `--perf`) commence sous la rangée du haut du HUD.

### Score et guide (T5)

- **Vitesse du score** : `rules::RulesSettings::points_per_metre` (`f64`, **0,1**, choix
  de l'utilisateur), à côté des autres réglages des règles. Chaque partie le copie dans
  `Score::points_per_metre` ; `Score::points()` = `distance × points_per_metre ×
  multiplier`. À ×1 : 15 à 28 points par seconde (150 à 275 m/s ; test
  `rules: at x1, the score climbs 15 to 28 points a second`). Le multiplicateur reste
  1 et le HUD affiche « ×1 » ; le ×2 de C25 et les multiplicateurs de C15 / C14
  s'appliquent par-dessus. L'app ne change pas (`HudFrame::score =
  state.score.points()`) ; le HUD arrondit vers le bas et défile toujours
  (`anim::damp`, demi-vie 0,06 s : environ 2 points de retard à 28 points/s). Le log
  de fin de partie donne aussi les points par mètre. L'app construit
  `RulesSettings{.invincible = …}` : la valeur par défaut s'applique.
- **Guide** : [`docs/GUIDE-INTERFACE.md`](../GUIDE-INTERFACE.md), la charte pour C13
  (police et crédit, échelle, zone sûre, couleurs, pilules, boutons, texte, icônes,
  animations, pause, score) ; ajouter un écran ou un bouton avec `engine/ui` ; modifier
  la charte (`style.mjs` d'abord, puis `ui_style.hpp`, vérifié par `just test`) ; la
  galerie. Il conseille à C13 de sortir dans un en-tête de `game/view` les traducteurs
  charte → styles du lot (`pill`, `text_style`, `outline`, `shadow`), privés à
  `hud.cpp` aujourd'hui.

## Tâches

- [x] T1 — **Charte et polices** :
  - outil qui génère l'atlas SDF d'une police libre ;
  - trois polices candidates ;
  - dans la galerie, une page « Interface » qui montre le HUD maquetté sur une vue de
    jeu, avec chaque police, en portrait et en paysage.

  *(critère : la page de la galerie ; deux générations donnent des atlas identiques)*
- ⏸ Pause : l'utilisateur choisit la police et valide le style. *(franchie le
  2026-12-12 : Titan One, style validé)*
- [x] T2 — **Texte et formes dans le moteur** : rendu groupé du texte SDF (contour,
  ombre) et des formes, en natif et en WebGL2. Tests : mesure du texte, coupure des
  lignes, atlas. *(critère : tests verts)*
- [x] T3 — **Mise en page et boutons** : ancrages sur la zone sûre, échelle, zones
  touchables, toucher sur un bouton distinct d'un swipe. Tests de mise en page en
  portrait et en paysage. *(critère : tests verts)*
- [x] T4 — **HUD et pause** : score, multiplicateur, pièces, bouton pause, pause
  simple, animations, en natif et en web. *(critère : visible dans `just dev` et
  `just web`)*
- ⏸ Pause : l'utilisateur joue et valide le HUD. *(franchie le 2026-12-12 : HUD et
  choix 16 à 21 validés ; score jugé trop rapide, à régler en T5)*
- [x] T5 — **Réglages et guide** :
  - **vitesse du score** (demande de l'utilisateur) : un réglage des règles
    `points_per_metre` = **0,1** (choix de l'utilisateur le 2026-12-12) ; points =
    distance × 0,1 × multiplicateur, le HUD affiche toujours « ×1 » ;
  - tailles, couleurs et animations ajustés avec l'utilisateur *(aucun : l'interface
    a été jugée bien à la pause de T4)* ;
  - `docs/GUIDE-INTERFACE.md` (la charte pour C13) ; Interfaces.

  *(critère : tests verts ; à ×1, 15 à 28 points par seconde)*
- ⏸ Pause : l'utilisateur valide le score et le guide, puis C12 est clos. *(franchie
  le 2026-12-12)*

## Critères de fin

- En jouant, on voit son score, son multiplicateur et ses pièces, qui réagissent à
  chaque pièce prise.
- Le texte est net sur un téléphone comme sur un grand écran, en portrait et en
  paysage, sans être caché par l'encoche.
- Le bouton pause fige la partie, et on reprend d'un toucher.
- Le jeu reste fluide sur téléphone.

## Risques et questions ouvertes

- **Outil SDF** : aucun générateur d'atlas n'est installé. Il faudra l'écrire dans
  l'atelier JS (lecture de la police, puis calcul de distance), ou en ajouter un.
- **Lisibilité** sur les ambiances claires : le contour sombre et la pilule doivent
  suffire, à vérifier dans chaque ambiance.
- **Tactile** : un toucher près du bouton pause pendant un swipe ; à tester sur
  téléphone.

## Journal

- 2026-12-12 — Fiche rédigée (Brouillon). L'utilisateur demande un style inspiré des
  interfaces des runners mobiles (captures fournies : pilules sombres du score et des
  pièces, bouton pause bleu, gros chiffres blancs), et que menus et HUD partagent la
  même charte.
- 2026-12-12 — **Planifié** : l'utilisateur valide les décisions 1 à 10. La mise en
  œuvre sera menée par un nouveau chef de projet, dans une autre session, en
  commençant par T1 (charte et polices dans la galerie, sans lancer le jeu).
- 2026-12-12 — **En cours** : T1 commence (outil d'atlas SDF, trois polices
  candidates, page « Interface » de la galerie), sans toucher au code du jeu.
- 2026-12-12 — **T1 faite.** Outil d'atlas SDF (`tools/ui/`, `just font-atlas`,
  opentype.js 1.3.4 pour lire la police, distance maison), trois polices OFL (Titan One,
  Lilita One, Fredoka Bold) et leurs atlas dans `assets/fonts/`, charte
  `tools/ui/style.mjs`, page « Interface » de la galerie (HUD sur la vue des cimes,
  chaque police, portrait / paysage / petit téléphone / ordinateur, zone sûre simulée
  comme `G2T_SAFE_AREA`, ambiances des cimes et une très pâle, pause « Touchez pour
  reprendre », +1 pièce, multiplicateur, score qui défile). Choix 11 à 15 à confirmer.
  Reste : l'utilisateur choisit la police (⏸) ; ensuite retirer les deux autres de
  `FONTS`, d'`assets-src/fonts/` et d'`assets/fonts/` (les trois atlas partent pour
  l'instant dans `dist/` avec `assets/`), et mettre `UI_STYLE.font`. Pièges : le mot
  `half` est réservé en GLSL ES 3 ; les quads en y vers le bas tournent dans le sens
  horaire (three.js les écartait : `DoubleSide`, à retenir pour la pipeline de T2) ;
  opentype.js ne trouve le crénage de Fredoka que dans le script `latn`.
- 2026-12-12 — **Pause franchie.** L'utilisateur choisit **Titan One**, valide le style
  de la maquette et les choix 11 à 15. Avec son accord, Lilita One et Fredoka Bold sont
  retirées (`FONTS`, `assets-src/fonts/`, `assets/fonts/`, sélecteur de la page
  « Interface ») ; `UI_STYLE.font` = `titan-one`. Prochaine étape : T2 (texte et formes
  dans le moteur).
- 2026-12-12 — **T2, T3 et T4 faites ; pause ⏸ : l'utilisateur joue et valide le HUD.**
  T2 : module `engine/ui` (police SDF lue par `FontLoader`, mise en page du texte, lot
  de quads `Batch`, `Renderer` en un appel de dessin, shader `ui.glsl`), décision 12
  tranchée (sRGB tel quel, sortie prémultipliée). T3 : `ui::Screen`, ancrages,
  `ui::Buttons` (un toucher posé sur un bouton n'est jamais un geste ; un swipe parti à
  côté reste au jeu). T4 : `view::Hud`, charte `kUiStyle` vérifiée contre `style.mjs`,
  `Command::Resume`, `Game::paused()`, routage dans l'app ; une capture native
  (`G2T_SAFE_AREA=iphone`, fenêtre paysage) montre le HUD comme la maquette. Choix 16
  à 21 à confirmer. Reste : T5 (réglages avec l'utilisateur, guide). Pièges : en WGSL
  les dérivées doivent être en contrôle de flux uniforme (`fwidth` avant le choix du
  type de quad, atlas lu en `textureLod`) ; la libc++ d'Emscripten enveloppe les
  itérateurs de `std::array` (pas de `auto*` sur un `find_if`) ; une vue
  (`string_view`) sur un tableau membre casse la copie : garder la longueur ;
  `-Wmissing-designated-field-initializers` veut un `{}` par défaut aux membres
  structurés ; jamais cocher une tâche avant que `just check web` passe.
- 2026-12-12 — **Pause franchie.** L'utilisateur a joué : l'interface lui convient et
  il valide les choix 16 à 21. Seul retour : le score monte beaucoup trop vite, même à
  ×1 (aujourd'hui 1 point par mètre, soit 150 à 275 points par seconde). Il demande
  qu'un « ×1 » affiché vaille en interne une fraction de la distance ; le facteur
  exact est à fixer avec lui en T5.
- 2026-12-12 — L'utilisateur fixe le facteur : **0,1 point par mètre** à ×1. T5
  commence.
- 2026-12-12 — **T5 faite ; pause ⏸ : l'utilisateur valide le score et le guide.**
  Fait : `RulesSettings::points_per_metre` (0,1), copié dans `Score` à chaque partie,
  `Score::points()` = distance × points par mètre × multiplicateur ; tests adaptés et
  test « 15 à 28 points par seconde » sur les vitesses de `FlightSettings` ; log de fin
  de partie ; ROADMAP (C06, C12, C14) et AGENT.md mis à jour. HUD inchangé : il arrondit
  vers le bas et défile toujours, lisible à ces vitesses. `docs/GUIDE-INTERFACE.md`
  écrit et référencé (AGENT.md §3, §5, §7 ; ROADMAP C12). Aucun autre réglage visuel.
  Reste : la validation de l'utilisateur, puis la clôture de C12 par le chef de projet.
  Pièges : aucun nouveau ; pour C13, sortir de `hud.cpp` les traducteurs charte →
  styles (`pill`, `text_style`…) avant d'écrire un menu.
- 2026-12-12 — **Terminé** (version 0.16.0). L'utilisateur valide le score à 0,1 point
  par mètre, le guide `docs/GUIDE-INTERFACE.md` et ses deux conseils (bouton d'au moins
  44 de côté, texte secondaire pas sous ~18). Pour C13 : sortir de `hud.cpp` les
  fonctions qui traduisent la charte en styles (`pill`, `text_style`, `outline`,
  `shadow`) ; créditer Titan One (le pied de page web ne crédite encore que Fixel).
