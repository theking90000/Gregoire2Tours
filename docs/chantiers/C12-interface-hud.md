# C12 — Framework d'interface et HUD

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J4 | C01 (rendu), C03 (entrées tactiles), C04 (animation), C11 (pièces), C21 (zones sûres) |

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
    debug, AGENT.md §7), sans passer par le linéaire : c'est ce que montre la maquette ;
    à trancher en T2.
13. **Échelle** : petit côté de l'écran (en points) / 390, bornée entre 0,85 et 1,6
    (un grand écran ne grossit pas le HUD à l'infini).
14. **Chiffres à chasse fixe** pour le score et les pièces (chaque chiffre prend la
    largeur du plus large) : le nombre ne tremble pas quand il défile.
15. **Texte en deux passes dans le même lot** : contours et ombres de toute la ligne,
    puis les remplissages, pour qu'un contour ne mange pas la lettre voisine.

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

## Tâches

- [x] T1 — **Charte et polices** :
  - outil qui génère l'atlas SDF d'une police libre ;
  - trois polices candidates ;
  - dans la galerie, une page « Interface » qui montre le HUD maquetté sur une vue de
    jeu, avec chaque police, en portrait et en paysage.

  *(critère : la page de la galerie ; deux générations donnent des atlas identiques)*
- ⏸ Pause : l'utilisateur choisit la police et valide le style. *(franchie le
  2026-12-12 : Titan One, style validé)*
- [ ] T2 — **Texte et formes dans le moteur** : rendu groupé du texte SDF (contour,
  ombre) et des formes, en natif et en WebGL2. Tests : mesure du texte, coupure des
  lignes, atlas. *(critère : tests verts)*
- [ ] T3 — **Mise en page et boutons** : ancrages sur la zone sûre, échelle, zones
  touchables, toucher sur un bouton distinct d'un swipe. Tests de mise en page en
  portrait et en paysage. *(critère : tests verts)*
- [ ] T4 — **HUD et pause** : score, multiplicateur, pièces, bouton pause, pause
  simple, animations, en natif et en web. *(critère : visible dans `just dev` et
  `just web`)*
- ⏸ Pause : l'utilisateur joue et valide le HUD.
- [ ] T5 — **Réglages et guide** : tailles, couleurs et animations ajustés avec
  l'utilisateur ; `docs/GUIDE-INTERFACE.md` (la charte pour C13) ; Interfaces.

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
