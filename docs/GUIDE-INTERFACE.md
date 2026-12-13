# Guide : l'interface du jeu

La charte de l'interface, posée par le HUD (C12) et à reprendre telle quelle pour les
menus (C13) : une seule police, les mêmes couleurs, les mêmes pilules et les mêmes
boutons. Puis comment dessiner un écran ou un bouton avec `engine/ui`. Le détail de
l'API est dans la fiche [`docs/chantiers/C12-interface-hud.md`](chantiers/C12-interface-hud.md),
section « Interfaces » ; les décisions (et leurs raisons), dans la même fiche.

## 1. En bref

- **Une seule source** : `tools/ui/style.mjs` (`UI_STYLE`), et pour ce que les menus
  ajoutent `tools/ui/menu-style.mjs` (`MENU_STYLE`, C13). Toute couleur, taille,
  marge ou durée de l'interface y est écrite, commentée. Le jeu en lit des copies,
  `view::kUiStyle` (`game/view/include/g2t/view/ui_style.hpp`) et `view::kMenuStyle`
  (`menu_style.hpp`). On **n'écrit pas** une
  couleur ou une taille en dur dans le code d'un écran : on l'ajoute à la charte.
- **On essaie dans la galerie** (`just gallery`, page « Interface ») avant le jeu.
- **Rien n'est une image** : texte SDF et formes dessinées par le shader. Tout est net
  à toutes les tailles, rien à exporter.
- **Tout en points**, y vers le bas, puis × l'**échelle** de l'écran. Tout se place
  dans la **zone sûre** (jamais sous l'encoche).
- **Un lot par image, un appel de dessin, aucune allocation en jeu.** Chaque écran remplit son lot ;
  l'app les met bout à bout (`ui::Batch::append`) et dessine une seule fois par image
  (le tampon du lot ne s'écrit qu'une fois par image).
- Inspiré des runners mobiles, **sans rien copier** : ni police, ni logo, ni icône d'un
  autre jeu.

## 2. Voir et essayer

```sh
just gallery          # puis la page « Interface » (/interface.html), lien depuis l'accueil
```

La page dessine le HUD comme le moteur, sur une vue de jeu, avec la vraie police :
portrait, paysage, petit téléphone, ordinateur, zone sûre simulée. Paramètres d'URL :
`?device=landscape&ambiance=pale&paused` ; les menus de C13 : `?screen=title|go|pause|countdown|over|news|credits`
(et `?at=1.5` pour figer un instant d'une transition, `?future` pour les boutons à venir du titre). Le code de la maquette
(`tools/gallery/ui-batch.js`, `drawHud` dans `tools/gallery/interface.js`) est le bon
endroit pour maquetter un écran de C13 avant de l'écrire en C++.

Dans le jeu, la zone sûre d'un téléphone se simule en natif : `G2T_SAFE_AREA=iphone`.

## 3. La charte

Les valeurs ci-dessous sont celles de `style.mjs` le 2026-12-12 ; en cas de doute,
c'est le fichier qui a raison.

### Police

- **Titan One** (Rodrigo Fuenzalida), ronde et très épaisse ; choisie par
  l'utilisateur. Atlas `assets/fonts/titan-one.{png,json}`, régénéré par
  `just font-atlas` (même résultat à chaque fois).
- **Crédit à afficher** (écran des crédits, C13), discret : « Titan One, Rodrigo
  Fuenzalida, SIL Open Font License 1.1 ».
- Caractères : ASCII, lettres accentuées françaises, `×`, guillemets « », tirets,
  `…`, `€`, `°`, `·`. Un caractère absent s'affiche `?` : pour en ajouter un, le mettre
  dans `CHARSET` (`tools/ui/fonts.mjs`) puis `just font-atlas`.
- Textes de l'interface **en français**.

### Échelle et zone sûre

- **Échelle** = petit côté de l'écran (points) / 390, bornée entre **0,85 et 1,6** :
  la même en portrait et en paysage ; un grand écran ne grossit pas l'interface à
  l'infini.
- Une longueur de la charte L se dessine L × échelle. Une taille de texte est une
  taille d'em, × échelle aussi ; **contour et ombre du texte sont en em** (ils suivent
  la taille).
- **Marge** de 12 depuis les bords de la zone sûre ; **écart** de 8 entre deux
  éléments empilés.
- Le haut est déjà pris pendant la partie : bouton pause en haut à gauche (avec, sous
  lui, la place des jauges de C25), score et pièces en haut à droite.

### Couleurs

En sRGB `#RRGGBB`, avec une opacité, mélangées telles quelles (comme la maquette).

| Rôle | Couleur |
|---|---|
| Texte | blanc `#FFFFFF`, contour `#0E1A36` (0,1 em), ombre `#06102A` à 45 % |
| Pilule (panneau sombre) | dégradé `#243F78` → `#0E1B3A`, opacité 0,72 ; bord `#0A1530` |
| Bouton | dégradé `#47AEFF` → `#1F6FE5`, bord clair `#E3F3FF`, liseré sombre `#0E1A36` |
| Accent (multiplicateur) | jaune `#FFD43B` ; étoile `#FFE45C` → `#F5A40E`, contour `#7A3F00` |
| Pièce | les couleurs du modèle de la pièce (C11), lues dans `tools/assets/modeling/palette.mjs` |
| Voile de pause | `#081226` à 45 % |

Le contour sombre du texte et des boutons le garde lisible sur un ciel pâle : ne pas
l'enlever.

### Formes

- **Pilule** : boîte au rayon = moitié de sa hauteur, dégradé vertical (plus clair en
  haut), bord fin, petite ombre. Pour tout ce qui **affiche** (score, pièces, et en
  C13 : panneaux, récapitulatifs).
- **Bouton** : carré ou rectangle arrondi (rayon 14 pour 52 de côté), bleu vif, bord
  clair épais (3), **reflet** sur la moitié haute, liseré sombre autour, ombre portée.
  Pour tout ce qui **se touche**. Conseil (validé) : un bouton d'au moins 44 de côté ; sa zone de
  toucher déborde de 6 (`HudTuning::touch_slop`).
- **Bouton tenu** : il s'enfonce d'une demi-ombre et perd son ombre (`Buttons::held`).
- **Icônes** : dessinées par le shader, jamais en image : étoile (`Batch::star`),
  pièce (`Batch::coin`), barres de pause (deux boîtes), et celles des menus
  (`Batch::icon`, `ui::Icon` : roue dentée, coupe, « + », drapeau, avion, liste,
  lecture, rejouer, maison, retour, ruban ; C13). Une nouvelle icône simple
  s'ajoute au shader `shaders/ui.glsl` (`icon_distance`) et à la maquette
  `ui-batch.js` (`ICONS`), au même numéro.

### Texte

- **Contour sombre et ombre douce**, toujours (`kUiStyle.text`).
- **Chiffres à chasse fixe** pour tout nombre qui change (score, pièces, compte à
  rebours) : `ui::Digits::Tabular`, sinon le nombre tremble.
- Tailles de la charte : score 36, pièces 28, multiplicateur 24, texte de pause 30.
  Conseil pour C13 (validé) : un titre peut aller plus gros, un texte secondaire pas sous ~18.
- Un texte trop long pour l'écran **rétrécit** pour tenir (comme « Touchez pour
  reprendre ») ou se **coupe** en lignes (`ui::wrap`).
- Écrire « ×N » comme le nombre le plus court (« ×1 », « ×1.5 ») ; une virgule
  française sera à ajouter si le multiplicateur devient fractionnaire.

### Animations

Courtes et douces, avec `engine/anim` :

- un nombre qui augmente **défile** (`anim::damp`, demi-vie 0,06 s) ;
- un compteur qui gagne **saute** (×1,3 sur 0,25 s, en demi-sinus : `anim::Tween`) ;
- une valeur importante qui change **pulse** (×1,25 sur 0,3 s) ;
- un message qui attend le joueur **respire** (± 5 % sur 1,2 s).

### Pause

Le bouton pause du HUD ouvre le menu pause de C13 (T5, `view::PauseScreen`) : voile
sombre, titre « Pause », « Reprendre » (grand), « Rejouer », « Menu » ; seuls ses
boutons et les touches agissent. « Reprendre » lance le compte à rebours 3-2-1-« Go ! »
sous le voile qui se lève. (La pause simple de C12, « Touchez pour reprendre », n'existe
plus.)

### Le score

Score = distance × **0,1 point par mètre** × multiplicateur, soit 15 à 28 points par
seconde à « ×1 ». Le facteur est un réglage des règles (`points_per_metre` dans
`rules::RulesSettings`, `game/rules/include/g2t/rules/game.hpp`), pas de la charte :
le HUD affiche ce que les règles lui donnent.

## 4. Ajouter un écran ou un bouton

Tout est dans `engine/ui` (`g2t::ui`), générique ; ce qui est propre au jeu va dans
`game/view` (comme `view::Hud`). Partir du HUD, `game/view/src/hud.cpp` : il fait
exactement ce qui suit.

1. **Le lot et le rendu** existent déjà dans l'app : un `ui::Renderer` (créé à
   l'arrivée de la police) et la police. Un écran possède son `ui::Batch` (1024 quads,
   `dropped()` compte le dépassement) et ses `ui::Buttons` (16 zones).
2. **L'écran** : `ui::Screen::of(platform::framebuffer_size(), platform::pixel_scale(),
   platform::safe_rect(), view::kUiStyle.scale)` donne la taille en points, la zone
   sûre et l'échelle.
3. **Placer** sur la zone sûre, jamais en coordonnées fixes :
   `ui::anchored(screen.safe, ui::Anchor::TopRight, taille, marge)` (9 ancrages),
   `ui::below(au_dessus, taille, écart, ui::Align::End)` pour empiler,
   `ui::aligned` pour un seul axe. Tailles et marges = charte × `screen.scale`.
4. **Dessiner** à chaque image : `batch.clear()`, puis `box`, `star`, `coin`, `text`
   (le stylo sur la ligne de base), dans l'ordre du fond vers l'avant.
   ```cpp
   batch.box(panel, pill(panel, scale));              // le style de la charte
   batch.text(font, "Rejouer", pen, text_style(28.0f * scale, kUiStyle.text.color,
                                                ui::Digits::Proportional));
   renderer.draw(batch, screen.size);                 // dans la passe, après la scène
   ```
   `pill`, `text_style`, `outline`, `shadow` traduisent la charte en styles du lot ;
   avec ceux des menus (`title_style` et `relief_style`, `panel`, `veil`, `button` et
   `button_sink`), ce sont les **briques** de `g2t/view/ui_bricks.hpp` (C13), partagées
   par le HUD et les menus : s'en servir plutôt que de recopier une couleur. Un titre
   incliné se dessine dans `batch.rotated(radians(kMenuStyle.title.tilt), centre, …)` ;
   un élément qui apparaît s'estompe avec `ui::faded(style, alpha)`.
5. **Rendre touchable** : à chaque mise en page, `buttons.clear()` puis
   `buttons.add(id, screen.normalized(inflated(zone, 6 × échelle)))`. À l'image
   suivante, **chaque événement passe d'abord par les boutons** :
   ```cpp
   const ui::ButtonResult touch = buttons.feed(event);
   if (touch.pressed == kReplay) { ... }   // relâché sur le bouton
   if (touch.claimed) continue;            // jamais un geste du jeu
   ```
   Un toucher posé sur un bouton n'est jamais un swipe ; glissé hors du bouton et
   relâché, il ne fait rien. `held(id)` dit s'il faut le dessiner enfoncé.
6. **Tester** la mise en page en portrait et en paysage, avec une encoche (modèle :
   `tests/view/hud_tests.cpp`, `tests/ui/layout_tests.cpp`) : dans la zone sûre, rien
   ne se chevauche.

## 5. Modifier la charte

1. **D'abord `tools/ui/style.mjs`** : la valeur, commentée (unité, rôle).
2. **Regarder** dans la galerie (`just gallery`, page « Interface ») ; si la maquette
   doit dessiner la nouveauté, l'ajouter dans `tools/gallery/interface.js`.
3. **Puis `game/view/include/g2t/view/ui_style.hpp`** : le même arbre, en snake_case,
   couleurs `0xRRGGBB`, nombres en `f32` (`minWidth` → `min_width`).
4. **`just test`** : `tools/ui/tests/style-cpp.test.mjs` compare les deux (et
   `MENU_STYLE` avec `kMenuStyle`, dont les courbes sont des `anim::Ease` :
   `"back-out"` s'écrit `anim::Ease::BackOut`) et échoue à la moindre différence, `style.test.mjs` vérifie couleurs, opacités et police.

Un réglage qui n'est pas visuel (vitesse du défilement, marge de toucher) va dans un
réglage du code (`HudTuning`), pas dans la charte.

## 6. Pièges

- **Ne rien allouer** dans une image : textes courts dans un tableau fixe
  (`ShortText` du HUD), pas de `std::string` construite à chaque image.
- Une `string_view` sur un tableau membre casse à la copie : garder la longueur.
- La libc++ d'Emscripten enveloppe les itérateurs de `std::array` : pas de `auto*` sur
  un `find_if`.
- `-Wmissing-designated-field-initializers` : un `{}` par défaut aux membres
  structurés d'un style.
- Shader : en WGSL, `fwidth` doit être en flot uniforme (avant tout choix sur la sorte
  de quad) ; le mot `half` est réservé en GLSL ES 3. Tester natif **et** web
  (`just check web`).
- Le texte de debug (`--debug`) commence sous la rangée du haut du HUD : un nouvel
  élément en haut doit être compté dans `overlay_area()` (`app/main.cpp`).
