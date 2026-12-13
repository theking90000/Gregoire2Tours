# C13 — Menus et navigation

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| En cours | J4 | C12 (interface et charte), C04 (animation), C05 (caméra), C06 (règles), C16 (biome des cimes), C22 (atelier de modèles) |

## Objectif

Le jeu devient un vrai jeu : au lancement, on arrive sur un **écran titre posé sur la
scène vivante** de la partie qui vient (l'avion attend sur sa piste, le décor et
l'ambiance tirés au sort sont déjà là). On touche **« Jouer »** : le menu s'efface,
la caméra glisse derrière l'avion, l'avion **décolle en une à deux secondes** et le
joueur a la main dès qu'il est en l'air. En partie, la **pause** ouvre un petit menu
(reprendre, rejouer, menu). Après un crash, un écran de **fin de partie** montre le
score et les pièces, avec « Rejouer » en grand. Un écran **crédits** affiche les
auteurs, les licences et le numéro de version. Tout suit la charte de C12
(`docs/GUIDE-INTERFACE.md`), avec des transitions douces, sans écran noir.

## Périmètre

**Dans le périmètre :**
- l'enchaînement des écrans : titre → décollage → vol → pause ↔ vol → fin de partie
  → rejouer ou retour au titre ; crédits depuis le titre ;
- l'écran titre sur la scène vivante, avec une caméra de présentation ;
- la piste de départ du biome des cimes (un modèle de l'atelier) et le décollage
  court à chaque partie ;
- le menu pause (remplace la pause simple de C12) et l'écran de fin de partie ;
- l'écran crédits, avec le numéro de version injecté à la compilation (idée du §7) ;
- les briques d'interface réutilisables (panneau, bouton, titre) tirées du HUD ;
- les transitions entre écrans ;
- l'attribution des touches (Espace, Entrée, Échap, P) dans les menus et en jeu.

**Hors périmètre** (et chantier qui s'en charge) :
- le **hangar** et le choix de l'avion : il n'y a qu'un avion aujourd'hui (C15, avec
  les avions et les livrées) ;
- l'écran **réglages** : il n'y a encore rien à régler (son : C17, qualité : C20) ; le
  bouton arrive avec le premier réglage ;
- missions, boutique, meilleur score, monnaie sauvegardée (C14, C15) ;
- la relance par jeton sur l'écran de fin (C25 / C14) ;
- l'explosion et les effets du crash (C18) ; la musique et les sons des menus (C17) ;
- les pistes des autres biomes (C24, chacun la sienne) ;
- la navigation au clavier de bouton en bouton et la manette (§7).

## Décisions de conception

**Décisions 1 à 13 validées par l'utilisateur le 2026-12-13.**

1. **Les menus sont une surcouche sur la scène vivante**, jamais un écran à part : la
   partie suivante est déjà tirée au sort (graine, biome, ambiance) quand le titre
   s'affiche. Rien à charger ni à couper au moment de jouer (demande de l'utilisateur,
   C22).
2. **Le décollage fait partie de chaque partie**, même après « Rejouer » : une piste
   posée au début du monde, l'avion y accélère et décolle en **1,5 s** (réglable, à
   juger au ressenti), sans obstacle ni chasseur ; le joueur a la main dès que l'avion
   quitte le sol. Les ordres donnés pendant le roulage sont ignorés.
3. **Le décollage est une phase des règles** (`TakingOff`, entre `Ready` et `Flying`),
   à durée fixe et déterministe : une partie dépend toujours de sa seule graine et de
   ses ordres (replays, tests). La vue l'anime (roulage, rotation, montée) avec les
   courbes d'`anim`.
4. **Une piste par biome**, modèle de l'atelier (`docs/GUIDE-MODELES.md`) : pour les
   cimes, une piste d'altitude posée sur un sommet, dans la palette du biome. Le
   catalogue la marque indispensable (elle est à l'écran dès le titre).
5. **Caméra** : au titre, une caméra de présentation vue de trois quarts avant, qui
   tourne très lentement autour de l'avion ; « Jouer » la fait glisser jusqu'à la
   caméra de course pendant le décollage (même ressort ou même courbe, aucune coupure).
6. *(Remplacée par la décision 20, validée le 2026-12-13 : « Touchez pour jouer ».)* **Écran titre** : le nom du jeu en Titan One, un gros bouton « Jouer », un petit
   bouton « Crédits » ; toucher n'importe où ailleurs ne lance pas la partie (évite un
   départ par erreur). Espace ou Entrée = « Jouer ».
7. **Menu pause** : voile, panneau « Pause », boutons « Reprendre » (gros), « Rejouer »,
   « Menu ». En reprenant, un **compte à rebours 3-2-1 court** (≈ 1,5 s) laisse le
   temps de replacer son doigt (comme les runners du genre). Remplace les choix 16 et
   17 de C12 (toucher n'importe où reprend).
8. **Fin de partie** : après l'animation du crash, un panneau avec le score (qui
   défile jusqu'à sa valeur), la distance, les pièces gagnées ; « Rejouer » en gros
   (nouvelle graine, on repart directement au décollage, sans repasser par le titre),
   « Menu » en petit. Espace ou Entrée = « Rejouer ».
9. **Crédits** : un panneau qui défile si besoin, avec la police (Titan One, OFL), les
   modèles CC-BY, les bibliothèques (sokol, etc.) et le numéro de version (`0.N.0`,
   fourni par CMake à partir de la dernière étiquette git) ; « Retour » ou Échap.
10. **Touches** : Espace / Entrée = le bouton principal de l'écran ; Échap = retour
    (ou pause en vol) ; P = pause en vol. En vol, Espace ne fait toujours rien.
11. **Transitions** : panneaux et boutons arrivent et repartent en glissant et en
    fondu (≈ 0,25 s, courbes d'`anim`) ; le HUD apparaît au décollage et s'efface sous
    les menus. Un bouton tenu s'enfonce (comme le bouton pause de C12).
12. **Rangement** :
    - les briques de charte (pilule, panneau, bouton, styles de texte) sortent de
      `hud.cpp` dans un en-tête de `game/view` (note de C12), partagées par le HUD et
      les menus ;
    - l'enchaînement des écrans est une petite machine à états testable sans rendu
      (états, transitions, ordres) ;
    - chaque écran est une classe de la vue qui remplit le lot d'interface, comme
      `view::Hud` ;
    - `app/main.cpp` (≈ 1 250 lignes) ne grossit pas : on y retire le flux de partie
      qui part dans la machine à états.
13. **Maquette d'abord** : les écrans sont dessinés dans la page « Interface » de la
    galerie (portrait, paysage), comme pour le HUD de C12, et validés avant d'être
    écrits dans le moteur.

### Choix de la maquette, validés par l'utilisateur le 2026-12-13 (T1)

Les mentions « à confirmer » ci-dessous sont levées par cette validation.

Revus le 2026-12-13 après le premier retour de l'utilisateur (« l'interface et le départ
ne vont pas ») : style inspiré de l'écran titre d'un runner mobile, « avec moins de
slop », et départ rapide où l'avion décolle vraiment.

14. **Piste provisoire** (revue le 2026-12-13, deuxième retour) : en attendant le modèle
    de T3, un bloc gris sous le couloir du milieu, **courte (180 m, 60 m de large)** et
    **très basse : son dessus 100 m sous le plancher de vol** ; l'avion y attend roues
    posées (centre 8 m au-dessus des roues), 40 m après le début, et quitte le sol
    après ~38 m de roulage (~100 m de marge avant le bout). Elle se dresse seule : pas
    de tour de décor à moins de 160 m d'elle (ni dans les couloirs ni sur les côtés),
    pour que le titre la montre et que la montée se lise ; en T3 le monde devra garder
    ce dégagement. L'avion n'est pas pris dans le brouillard en hauteur, même bas (à
    confirmer).
15. **Décollage de 1,5 s** (réglage `GO.takeoff`), toute la phase `TakingOff` :
    accélération de 0 à 150 m/s (`FlightSettings::start_speed`) en 0,6 s, nez levé dès
    0,3 s (jusqu'à 18°, `sine-out`), roues en l'air à 0,55 s, **montée de 110 m en
    0,95 s** (`sine-in-out`), retour à plat à la fin ; le joueur a la main à la fin de
    la phase (à confirmer : la décision 2 la donnait « dès que l'avion quitte le sol »).
16. **Caméras** : au titre, trois quarts avant qui oscille lentement (±18° en 40 s) ; en
    paysage l'image est décalée pour mettre l'avion à droite du menu. Au départ, une
    seule courbe (0,55 s, `sine-in-out`) qui tourne autour de l'avion jusqu'à la caméra
    de course, en place au décollage ; la visée ne quitte l'avion qu'à la fin (blend⁴).
    Pendant la montée, la caméra de course suit la hauteur de l'avion avec 0,2 s de
    retard et reste plus haut d'une part de sa descente vers la piste (30 % en
    portrait, 10 % en paysage, où l'image plus plate doit garder l'avion) : l'avion
    roule bas dans l'image et y monte à sa place (à confirmer ; en T4, le ressort de
    la caméra de course).
17. **« Rejouer »** (pause, fin de partie) : le menu part et le monde de la partie
    suivante apparaît sous le voile, qui se lève ; caméra de course d'emblée (à
    confirmer).
18. **Compte à rebours** : la partie reste figée pendant 3-2-1, repart au « Go ! » ;
    chaque chiffre frappe (de ×2,2 à ×1 en 0,16 s, `back-out`), dans le style des
    titres ; le voile se lève pendant le décompte (à confirmer).
19. **Style** (demande de l'utilisateur, à confirmer sur la maquette) : titres et logo en
    dégradé jaune → orange, gros contour violet très foncé, copie sombre décalée
    dessous (relief), inclinés de 4° ; logo sur deux lignes (« Grégoire » / « 2Tours »
    décalée, « 2 » plus gros en dégradé bleu), ruban « C++ Édition » dessous (texte fixe, demande de l'utilisateur) ;
    gros boutons carrés colorés (vert, bleu, violet) au bord clair, reflet, icône
    sombre dessinée par le shader, libellé jaune à contour qui déborde du bas ; écrans
    pause et fin de partie sans grand panneau (titre, rangée de boutons ; en fin de
    partie une carte étroite pour le score), au-dessus de l'avion qui reste visible ;
    crédits en colonne (à gauche en paysage, l'avion à droite).
20. **Écran titre** : **remplace la décision 6** (à confirmer par l'utilisateur) :
    plus de bouton « Jouer » ; « Touchez pour jouer » pulse au-dessus de la rangée du
    bas et **toucher n'importe où hors des boutons lance la partie** (Espace ou Entrée
    aussi). Barre du haut : bouton rond « réglages » (roue dentée), meilleur score
    (coupe), pièces avec un « + » vert : maquette seulement, le meilleur score et la
    monnaie sauvegardée viennent de C14, les réglages de C17 / C20 (le bouton ne fait
    rien). Rangée du bas : « Crédits » seul aujourd'hui ; la place est prévue pour
    « Missions » (C14) et « Hangar » (C15), montrés par la case « Montrer les boutons à
    venir » de la galerie.
21. **Crédits** : les bibliothèques liées au jeu (sokol, cgltf, meshoptimizer, stb,
    yyjson ; pas doctest, qui ne sert qu'aux tests), auteur et licence ; la liste
    défile seule si elle ne tient pas, à la molette ou au doigt, en s'effaçant sur ses
    bords (à confirmer).

## Interfaces

### Maquettes des écrans (T1)

Page « Interface » de la galerie (`just gallery`, puis `/interface.html`), sélecteur
« Écran du jeu (C13) ». Paramètres d'URL : `?screen=hud|title|go|pause|countdown|over|credits`
(avec `device=portrait|landscape|small|desktop`, `ambiance=…` comme en C12) ; `at=1.5`
fige la ligne de temps de l'écran à 1,5 s (une image d'une transition) ; `future`
montre les boutons à venir du titre. « Rejouer la transition » rejoue l'écran ; « En
boucle » enchaîne. Les boutons de la maquette marchent comme `ui::Buttons` (enfoncés
quand on les tient, action au relâché dessus) ; au titre, un toucher ailleurs lance la
partie. Enchaînement de la décision 12 : titre → départ, titre ↔ crédits, pause →
reprise (compte à rebours) / rejouer (départ sans titre) / menu, fin de partie →
rejouer / menu ; touches de la décision 10.

- `tools/gallery/ui-batch.js` (le lot de la maquette, que T2 transcrit dans
  `ui::Batch` et `shaders/ui.glsl`) gagne : le **dégradé vertical du texte** (`text(…,
  { bottom })` : de la couleur au sommet des capitales à `bottom` sur la ligne de
  base) ; la **rotation d'un bloc** (`rotated(angle, cx, cy, draw)` : seuls les coins
  des quads tournent) ; les **icônes** dessinées par le shader (`icon(name, …)`,
  `ICONS` : gear, trophy, plus, flag, plane, list, play, replay, home, back, et le
  ruban aux bouts découpés).
- `tools/gallery/menus.js` : `makeKit` (briques : `title` / `titleCentred` (titres en
  dégradé, contour épais, relief), `square` et `row` (boutons carrés et leur
  rangée), `litBox` (la lumière du bouton pause sur une couleur), `pill`, `panel`,
  `veil`, `line`, `fit`, `coin`, `icon`), `presence` (arrivée en `back-out`, départ
  jeté en `cubic-in`, avec ou sans fondu), un écran par fonction : `drawTitle` (barre
  du haut, logo, ruban, « Touchez pour jouer », rangée), `drawPause`,
  `drawCountdown`, `drawOver`, `drawCredits` (+ `CREDITS(version)`).
- `tools/gallery/interface.js` : `compose(now)` (pose de l'avion, caméras, HUD, menus de
  l'écran courant) ; `GO` (durées du départ et de la reprise : pas des valeurs de
  charte, elles iront dans les réglages des règles et des caméras), `SAMPLE` (valeurs
  de C14 pour la barre du haut), `RIBBON` (« C++ Édition »), `RUNWAY` (la piste
  provisoire : `top` -100, `from` / `to` 180 m, `clearing` 160 m sans décor), `takeoff(u)`,
  `presentationRig`, `raceRig(aspect, lag)`, `setCamera` (avec décalage de l'image).
- `tools/ui/menu-style.mjs` : **`MENU_STYLE`**, la charte des menus (données
  commentées), à part d'`UI_STYLE` : `style-cpp.test.mjs` exige qu'`UI_STYLE` soit
  identique à `kUiStyle` du C++, qui n'a pas encore ces valeurs. T2 en fait une copie
  C++ (par ex. `kMenuStyle`) et étend le test de comparaison. Contenu : `title`
  (dégradé `#FFE45C` → `#FF8A1F`, contour `#24124F` de 0,13 em, relief 0,08 em,
  inclinaison -4°, taille 56), `logo` (lignes, taille 76 / 58 en paysage, décalage,
  « 2 » ×1,18 en `#9BE8FF` → `#2E8CFF`, ruban), `topBar` (pilules de 44, coupe, « + »
  vert), `button` (carrés de 88 et 112, rayon 0,25 × la taille, écart 30, icône
  `#1B1A45` à 0,85, libellé jaune `#FFE45C` de 22 / 26 ; couleurs vert, violet, bleu),
  `tapToPlay` (30, -3°, pulsation ±6 % en 1,1 s), `panel`, `label`, `body`,
  `heading`, `countdown` (140, pas 0,375 s, frappe de ×2,2 en 0,16 s `back-out`,
  effacement 0,1 s), `over` (score 56, défilement 0,9 s `cubic-out`), `credits`,
  `transition` (arrivée 0,3 s `back-out`, départ 0,18 s `cubic-in`, glissement 40,
  HUD 0,25 s `back-out`).
- `tools/ui/ease.mjs` : les courbes du moteur (`EASES`, `ease(name, t)`, mêmes noms
  que `parse_ease`) ; `tests/ease.test.mjs` vérifie les noms dans `engine/anim`.
- **Départ** (`GO`) : le doigt touche 0,12 s (« Touchez pour jouer » grossit), au lever
  tout est jeté hors de l'écran en 0,18 s (`cubic-in`, sans fondu : logo et barre vers
  le haut, rangée et texte vers le bas) ; caméra en 0,55 s (`sine-in-out`), puis
  suivi de la montée avec 0,2 s de retard (`GO.camera.lag`, `hold`) ; décollage de
  1,5 s (décision 15 : `accel` 0,6, `liftOff` 0,55, `climb` 0,95 s, `pitch` 18°) ; le HUD tombe du haut au décollage (0,5 s après le lever,
  0,25 s `back-out`). **Reprise** : « Reprendre » tenu 0,12 s, le menu part (0,18 s,
  le voile reste), 3-2-1-« Go ! » en 1,5 s, voile levé en `sine-in-out`.

## Tâches

- [x] T1 — **Maquettes** : dans la galerie (page « Interface »), l'écran titre, le menu
  pause avec le compte à rebours, la fin de partie et les crédits, sur la vue des
  cimes, en portrait et en paysage, avec leurs transitions. **Dont la transition
  « go »** (demandée par l'utilisateur) : l'appui sur « Jouer » (le menu s'efface, la
  caméra glisse derrière l'avion, le HUD apparaît, l'avion décolle) et la fin du
  compte à rebours de la pause (3-2-1, puis « Go ! »). *(critère : la page de la
  galerie ; `just test`)*
- ⏸ Pause : l'utilisateur valide le style et la disposition des écrans. *(franchie le
  2026-12-13, après deux reprises)*
- [ ] T2 — **Briques et enchaînement** : briques de charte partagées (HUD inchangé à
  l'œil), machine à états des écrans avec ses tests, touches (décision 10).
  *(critère : tests verts ; le jeu se joue comme avant)*
- [ ] T3 — **Piste et décollage** : modèle de la piste des cimes (atelier), posée au
  début du monde ; phase `TakingOff` dans les règles (tests) ; animation du roulage et
  de l'envol dans la vue. *(critère : tests et `just world-check` verts ; capture du
  décollage)*
- [ ] T4 — **Écran titre** : scène vivante derrière, caméra de présentation,
  « Jouer » → glissement de caméra et décollage. *(critère : visible dans `just dev`
  et `just web`)*
- ⏸ Pause : l'utilisateur joue le départ (titre, décollage, durée, caméra).
- [ ] T5 — **Pause, fin de partie, crédits** : menu pause et compte à rebours, écran de
  fin, crédits avec la version injectée par CMake, transitions. *(critère : visible
  dans `just dev` et `just web` ; tests de la machine à états)*
- [ ] T6 — **Réglages et guide** : ajustements avec l'utilisateur ;
  `docs/GUIDE-INTERFACE.md` complété (écrans, transitions, ajouter un écran) ;
  Interfaces. *(critère : tests verts)*
- ⏸ Pause : l'utilisateur valide l'ensemble, puis C13 est clos.

T1 (maquettes) et T3 (modèle de la piste) sont un travail de conception et de modèles,
T2, T4 et T5 du code de moteur et de jeu : un nouveau sous-agent à chaque changement
de nature (règle de pilotage).

## Critères de fin

- Au lancement, on voit l'avion sur sa piste dans le décor de la partie, sous un écran
  titre ; « Jouer » lance la partie sans coupure.
- Chaque partie commence par un décollage court, et on pilote dès qu'on est en l'air.
- La pause ouvre un menu ; on reprend après un court compte à rebours ; on peut
  rejouer ou revenir au titre.
- Après un crash, on voit son score et ses pièces, et « Rejouer » relance tout de
  suite.
- Les crédits montrent les auteurs, les licences et le numéro de version.
- Tout est lisible et touchable sur téléphone, en portrait comme en paysage.

## Risques et questions ouvertes

- **Le départ du monde** : la piste doit se raccorder au départ calme du générateur
  (`World::reset`, début sans obstacle) ; à vérifier avec `just world-check`.
- **Déterminisme** : la phase de décollage décale le temps de la partie ; la courbe de
  vitesse et les tests de C09 doivent partir du bon instant.
- **Taille de `app/main.cpp`** : le flux actuel (phases, pause, relance) y est mêlé au
  rendu ; le sortir proprement est la partie délicate de T2.
- **Chargement** : la piste et l'écran titre doivent être prêts avant le premier
  affichage ; le titre peut attendre la police (aujourd'hui le jeu tourne sans HUD
  tant qu'elle n'est pas arrivée).

## Journal

- 2026-12-12 — Fiche rédigée (Brouillon). Proposition : hangar reporté à C15 (un seul
  avion aujourd'hui), réglages reportés au premier réglage (C17 / C20).
- 2026-12-13 — **Planifié** : l'utilisateur valide les décisions 1 à 13 et demande que
  les maquettes montrent la transition « go » (départ après « Jouer », fin du compte à
  rebours).
- 2026-12-13 — **En cours** : début de T1 (maquettes des écrans dans la galerie).
- 2026-12-13 — **T1 faite** : maquettes des écrans dans la page « Interface »
  (`?screen=title|go|pause|countdown|over|credits`, `?at=` pour figer un instant), sur
  la vue des cimes, en portrait, paysage, petit téléphone et ordinateur ; transitions
  jouables en boucle, boutons qui marchent ; nouvelle charte `MENU_STYLE`
  (`tools/ui/menu-style.mjs`) et courbes du moteur en JS (`tools/ui/ease.mjs`). Choix à
  confirmer : 14 à 20. Reste : la pause ⏸ (validation du style), puis T2. Pièges :
  `UI_STYLE` doit rester identique au C++ (d'où `MENU_STYLE` à part) ; un glissement
  de caméra en ligne droite traverse l'avion (interpoler angle, distance, hauteur
  autour de lui, et ne lever la visée qu'à la fin) ; une piste trop basse sous le
  plancher donne une montée trop raide pour 1,5 s ; en paysage, un panneau centré
  cache l'avion (la hauteur manque).
- 2026-12-13 — **T1 reprise** après le retour de l'utilisateur (il n'aimait ni
  l'interface ni le départ) : nouveau style inspiré de l'écran titre d'un runner mobile
  (barre du haut, logo en dégradé incliné, « Touchez pour jouer », gros boutons carrés
  colorés à libellé jaune) appliqué à tous les écrans ; départ rapide (menus jetés en
  0,18 s, caméra en 0,55 s, décollage de 1,15 s avec une montée franche de 40 m).
  Shader de la maquette : dégradé du texte, rotation, icônes. Choix à confirmer : 14 à
  21 (dont 20, qui remplace la décision 6). Pièges : une caméra de course qui suit
  exactement la hauteur de l'avion cache la montée (elle suit à moitié, en retard) ;
  le contour et l'ombre d'un glyphe sont limités par la marge de l'atlas (0,16 em) :
  le relief du logo est une seconde copie du texte, pas une ombre.
- 2026-12-13 — **T1, deuxième retour** : ruban « C++ Édition » (« + » et « É » sont
  dans l'atlas) ; piste provisoire courte (180 m) et bien plus basse (100 m sous le
  plancher de vol), seule sur son sommet (pas de décor à moins de 160 m) ; décollage
  de 1,5 s avec une montée de 110 m en 0,95 s, que la caméra suit en retard et en
  partie pour qu'elle se voie. Pièges : à 100 m sous le plancher, la piste est au
  milieu des tours de décor (d'où le dégagement) et dans le brouillard en hauteur
  (l'avion en est exclu) ; en paysage la caméra de course doit suivre l'avion de plus
  près, sinon il sort par le bas de l'image pendant le roulage.
- 2026-12-13 — **Pause franchie.** L'utilisateur valide les maquettes et les choix 14
  à 21 (style inspiré des runners mobiles, « Touchez pour jouer », ruban
  « C++ Édition », piste courte 100 m sous le plancher de vol, décollage de 1,5 s avec
  montée visible). Prochaine étape : T2 (code), par un nouveau sous-agent.
