# Guide : l'interface du jeu

La charte de l'interface, posée par le HUD (C12) et reprise telle quelle par les
menus (C13) : une seule police, les mêmes couleurs, les mêmes pilules et les mêmes
boutons. Puis les menus et leur enchaînement, et comment ajouter un écran ou un bouton
avec `engine/ui`. Le détail de l'API est dans les fiches
[`C12-interface-hud.md`](chantiers/C12-interface-hud.md) et
[`C13-menus.md`](chantiers/C13-menus.md), sections « Interfaces » ; les décisions (et
leurs raisons), dans les mêmes fiches.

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
`?device=landscape&ambiance=pale&paused` ; les menus de C13 : `?screen=title|go|pause|countdown|over|news|credits` (et `settings` de C32, `shop` : la boutique de C15, avec `&shop=start|some|rich&livery=<id>&confirm&loading&devices`)
(et `?at=1.5` pour figer un instant d'une transition, `?future` pour les boutons à venir du titre). Le code de la maquette
(`tools/gallery/ui-batch.js` pour le lot, `drawHud` dans `tools/gallery/interface.js`,
les briques `makeKit` et un `draw…` par écran dans `tools/gallery/menus.js`, la ligne
de temps des écrans dans `compose`) est le bon endroit pour maquetter un écran avant
de l'écrire en C++.

Dans le jeu, la zone sûre d'un téléphone se simule en natif : `G2T_SAFE_AREA=iphone`.

## 3. La charte

Les valeurs ci-dessous sont celles de `style.mjs` le 2026-12-12 ; en cas de doute,
c'est le fichier qui a raison.

### Police

- **Titan One** (Rodrigo Fuenzalida), ronde et très épaisse ; choisie par
  l'utilisateur. Atlas `assets/fonts/titan-one.{png,json}`, régénéré par
  `just font-atlas` (même résultat à chaque fois).
- **Crédit** (licence OFL) : « police Titan One (Rodrigo Fuenzalida, SIL OFL 1.1) »
  dans le pied de page web (`web/index.html`), en petit et gris ; l'écran des crédits
  viendra avec les réglages (voir §4).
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
  Seule exception, à la demande de l'utilisateur : le panneau des nouveautés
  (`MENU_STYLE.news.text` : lignes 16, versions 20, dates 14).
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

### Hoverboard (C46)

« Améliorations » ouvre l'onglet « Bonus ». La ligne « Hoverboard » indique
le stock commun aux appareils et permet d'en acheter un à la fois.

À la fin du tutoriel, montrer « Hoverboard » et « Double tap » sur écran
tactile ou « Double clic » à la souris. L'essai est gratuit.

En vol ordinaire, E, un double clic ou deux touchers rapprochés sur la
piste déploient un Hoverboard. Un glissement reste une esquive, y compris
au départ d'un bouton d'achat. Les deux offres de C47, même grisées,
ne comptent jamais dans le double toucher.

Garder le stock et le prix en boutique. À stock vide, le même geste
achète et déploie un Hoverboard sans interrompre le vol si le solde
le permet. Le défi du jour exclut les Hoverboards.

Afficher l'icône, la jauge et les secondes restantes uniquement pendant
la protection. Suspendre le temps en pause et pendant la postcombustion.
À la rupture ou à l'expiration, retirer l'ensemble sans laisser de zone
tactile réservée, de raccourci ni de prix à l'écran.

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

## 4. Les menus (C13)

### Les écrans

Tous dessinés par-dessus le jeu vivant (l'avion attend sur sa piste au titre) :

| Écran (`view::GameScreen`) | Classe (`game/view`) | Ce qu'on voit | Touches |
|---|---|---|---|
| Titre (`Title`) | `TitleScreen` | logo, « Touchez pour jouer », grille Missions, Nouveautés, Skins et Améliorations | Espace, Entrée, un toucher hors des boutons : jouer |
| Hangar (`Shop`) | `ShopScreen` | Skins ouvre Appareils, Améliorations ouvre Bonus | Tab change d’onglet, Entrée ouvre puis confirme l’achat, Échap annule ou revient à l’accueil |
| Classement (`Ranking`) | `AccountScreen` | Les dix meilleurs scores publics depuis le trophée de l'accueil. Le joueur connecté voit aussi son rang personnel. | Retour à l'accueil, actualisation |
| Compte (`Account`) | `AccountScreen` | Création, pseudo, liaison et sécurité du compte depuis les réglages. | Pavé tactile ou clavier pour le pseudo, retour aux réglages |
| Départ (`Departure`) | (titre qui part, HUD qui tombe) | le menu est jeté hors de l'écran, la caméra glisse derrière l'avion, il décolle | — |
| Vol (`Flying`) | `Hud` | score, pièces, pause, jauges, offres au départ et Hoverboard en vol ordinaire | Échap ou P pour la pause, E pour l’Hoverboard |
| Pause (`Pause`) | `PauseScreen` | voile, « Pause », « Reprendre » (grand), « Rejouer », « Menu » ; le HUD sous le voile | Espace, Entrée, Échap, P : reprendre |
| Compte à rebours (`Countdown`) | `PauseScreen` | le menu part, puis 3, 2, 1, « Go ! » (chaque chiffre frappe), le voile se lève ; jeu figé | Échap ou P : retour en pause |
| Fin (`Over`) | `OverScreen` | « Partie terminée », carte (score, distance, pièces qui défilent), « Rejouer » (grand), « Menu » | Espace, Entrée : rejouer ; Échap : menu |
| Nouveautés (`News`) | `NewsScreen` | `CHANGELOG.md` mis en forme, version du jeu, liste qui défile (molette, doigt) | Échap, Espace, Entrée : retour |

En pause et en fin de partie, un toucher hors des boutons ne fait rien. Les boutons
agissent **relâchés** sur eux, jamais à l'appui.

### L'enchaînement

- **`view::Flow`** (`g2t/view/flow.hpp`) est la machine à états, sans rendu : elle
  reçoit des **intentions** (`FlowIntent` : `Primary`, `Back`, `Pause`, `Resume`,
  `News`, `Replay`, `Menu`), l'état des règles à chaque image (`GameStatus`), et rend
  des **ordres** pour le jeu (`FlowOrder` : `Start`, `Replay`, `ToTitle`, `Pause`,
  `Resume`). `key(touche)` traduit Espace, Entrée, Échap et P ; `screen()`,
  `previous()` et `time()` disent aux écrans quoi montrer et depuis quand ;
  `moves()` si les déplacements vont à l'avion.
- **`app::GameFlow`** (`app/game_flow.hpp`) route chaque événement (boutons des
  écrans, puis touches des écrans, puis contrôles de l'avion) et obéit aux ordres en
  envoyant des ordres horodatés aux règles. « Rejouer » et « Menu » abandonnent la
  partie en cours (`sim::Command::Abandon`, déterministe), puis « Rejouer » relance
  (`Action`).
- **`app::Interface`** (`app/interface.hpp`) possède le HUD et tous les écrans, créés
  à l'arrivée de la police ; `feed(event)` donne l'événement aux écrans puis au HUD ;
  `build(…)` met chacun à jour et les assemble en **un seul lot**.
- Chaque écran a la même forme : `feed(event)` → `ScreenInput{claimed, intent}` ;
  `update(écran, précédent, dt)` (sa propre horloge, `ScreenClock`) ;
  `build(ui::Screen)` ; `batch()` ; `layout()` pour les tests. Il ne décide de rien :
  il dessine ce que `Flow` dit et renvoie l'intention de ses boutons.

### Les transitions

- **Présence** (`view::presence(temps, arrivée, départ, Slide)` dans `ui_bricks.hpp`,
  `presence` dans `menus.js`) : opacité et décalage d'un élément qui arrive ou part.
- Durées et courbes dans `kMenuStyle.transition` : arrivée **0,3 s `back-out`** (un
  petit rebond), départ **0,18 s `cubic-in`** (jeté, en accélérant), glissement de
  40 points ; le HUD tombe du haut en 0,25 s `back-out`. Le compte à rebours :
  `kMenuStyle.countdown` (pas de 0,375 s, frappe ×2,2 en 0,16 s). Le score de fin :
  `kMenuStyle.celebration.over.tally` (C37 : le score qui compte, puis les réussites l'une après
  l'autre, `view::over_plan`).
- Les délais propres à un écran (qui arrive après qui) sont dans son `…Tuning`, pas
  dans la charte. Tout ce qui bouge passe par `engine/anim` (`anim::ease`,
  `anim::damp`).
- Un bouton tenu s'enfonce (`button_sink`) ; relâché ailleurs, il ne fait rien.

### Plus tard

Les **réglages** (son, sensibilité…) et l'écran des **crédits** (police, modèles,
bibliothèques) viendront avec l'écran des réglages (C17 / C20) : plus de crédits sur
le titre (décision 38 de C13). La maquette des crédits est gardée dans la galerie
(`?screen=credits`, `drawCredits`, `CREDITS`) ; la place du bouton réglages est
gardée en haut du titre (`TitleLayout::top_bar`).

## 5. Ajouter un écran ou un bouton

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

### Un nouvel écran de menu, pas à pas

1. **Charte** : ses couleurs, tailles et durées nouvelles dans
   `tools/ui/menu-style.mjs` (`MENU_STYLE`), commentées ; réutiliser `panel`,
   `button`, `title`, `label`, `body`, `transition` plutôt que d'en créer.
2. **C++ de la charte** : le même arbre dans `kMenuStyle` (`menu_style.hpp`) ;
   `just test` les compare (§6).
3. **Maquette** : un `drawMonEcran(kit, …, look, held)` dans `tools/gallery/menus.js`
   (avec les briques de `makeKit`), son entrée dans `SCREENS`, `NOTES`, `act` et
   `compose` de `interface.js`, et `?screen=` ; la regarder en portrait, paysage, petit
   téléphone, ordinateur.
4. **Le flux** : son `GameScreen` (et son nom dans `name`), l'intention qui y mène
   (`FlowIntent`), ses transitions dans `Flow::feed` et ses touches ; tests dans
   `tests/view/flow_tests.cpp`. S'il touche à la partie, un ordre (`FlowOrder`) que
   `GameFlow::obey` traduit en ordres des règles, testés dans les règles.
5. **La classe de la vue** : `game/view/include/g2t/view/mon_ecran.hpp` et
   `src/mon_ecran.cpp`, sur le modèle de `PauseScreen` (le plus simple) : un `…Layout`
   (rectangles, pour les tests), un `…Tuning`, `ScreenClock`, `ui::Buttons`, son lot ;
   les briques `centred_title`, `centred_text`, `square_button`, `square_row`,
   `presence`, `panel`, `veil`.
6. **Branchement** : un membre de plus dans `app::Interface::Screens`, sa ligne dans
   `feed` (avant le HUD) et dans `build` (`update`, `build`, `batch_.append`).
7. **Tests** (`tests/view/mon_ecran_tests.cpp`, aides dans `tests/view/menu_screens.hpp`) :
   tout dans la zone sûre sur les quatre écrans, boutons sans chevauchement et d'au
   moins 44, chaque bouton donne son intention, arrivée et départ, `dropped() == 0`,
   aucune allocation par image (`testing::allocation_count`).
8. **Fiche et AGENT.md** : section « Interfaces » de la fiche, ligne du tableau
   « Réutiliser avant d'écrire ».

## 6. Modifier la charte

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

## 7. Pièges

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
- **Un seul lot par image** : le tampon du lot (« write-transient » de sokol) ne
  s'écrit qu'une fois par image ; deux `draw` dans la même image n'en montrent qu'un.
  Chaque écran remplit son lot, `app::Interface` les met bout à bout
  (`Batch::append`).
- **1024 quads** par lot : un texte à contour et ombre coûte 2 quads par lettre, un
  texte plat 1. Une longue liste ne dessine que ses lignes visibles, en texte plat
  (nouveautés), et sa hauteur est bornée ; un test vérifie `dropped() == 0` au pire.
- Ce qui est lu au chargement (le changelog) est analysé et replié **une fois** ; les
  rangées sont réservées d'avance (aucune allocation en défilant).
- Les vues (`string_view`) sur un `std::string` déplacé ne survivent pas : garder le
  texte dans un `unique_ptr` (`view::Changelog`).
- clang-tidy veut une virgule finale dans une liste d'initialisation sur plusieurs
  lignes, et pas d'arithmétique de pointeurs (`std::next`).
- Le texte de debug (`--debug`) commence sous la rangée du haut du HUD : un nouvel
  élément en haut doit être compté dans `overlay_area()` (`app/main.cpp`).
