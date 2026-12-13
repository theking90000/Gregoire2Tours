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
6. **Écran titre** : le nom du jeu en Titan One, un gros bouton « Jouer », un petit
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

### Choix de la maquette, à confirmer par l'utilisateur (T1)

14. **Piste provisoire** : en attendant le modèle de T3, un bloc gris sous le couloir du
    milieu, son dessus 12 m sous le plancher de vol ; l'avion y attend roues posées
    (centre à 8 m au-dessus des roues) et monte à sa hauteur de vol pendant le
    décollage. La hauteur de la vraie piste reste à fixer en T3 (à confirmer).
15. **Décollage de 1,5 s** compris comme toute la phase `TakingOff` : roulage de 0 à
    150 m/s (`FlightSettings::start_speed`), roues en l'air à 0,85 s, hauteur de vol
    atteinte à 1,5 s ; le joueur a la main à la fin de la phase (à confirmer).
16. **Caméra de présentation** : trois quarts avant, qui **oscille** lentement de part
    et d'autre (±18° en 40 s) au lieu d'un tour complet, pour rester devant l'avion
    sous le titre ; au départ, elle tourne autour de l'avion vers l'arrière (angle,
    distance, hauteur interpolés), la visée ne quitte l'avion qu'à la fin (à
    confirmer).
17. **« Rejouer »** (pause, fin de partie) : le panneau part et le monde de la partie
    suivante apparaît sous le voile, qui se lève ; la caméra de course est déjà en
    place, pas de caméra de présentation (à confirmer).
18. **Compte à rebours** : la partie reste figée pendant 3-2-1, repart au « Go ! » ; le
    voile se lève pendant le décompte (à confirmer).
19. **Disposition** : au titre, « Crédits » sous « Jouer » en portrait, dans le coin bas
    droit en paysage ; en fin de partie, « Rejouer » et « Menu » côte à côte en
    paysage (la hauteur ne suffit pas à les empiler) ; le « 2 » du nom en jaune
    d'accent ; un panneau = la pilule de C12 au rayon fixe (26), plus opaque (0,84)
    (à confirmer).
20. **Crédits** : les bibliothèques liées au jeu (sokol, cgltf, meshoptimizer, stb,
    yyjson ; pas doctest, qui ne sert qu'aux tests), auteur et licence ; la liste
    défile seule si elle ne tient pas (petit téléphone, paysage), à la molette ou au
    doigt, en s'effaçant sur ses bords (à confirmer).

## Interfaces

### Maquettes des écrans (T1)

Page « Interface » de la galerie (`just gallery`, puis `/interface.html`), sélecteur
« Écran du jeu (C13) ». Paramètres d'URL : `?screen=hud|title|go|pause|countdown|over|credits`
(avec `device=portrait|landscape|small|desktop`, `ambiance=…` comme en C12) ; `at=1.5`
fige la ligne de temps de l'écran à 1,5 s (une image d'une transition). « Rejouer la
transition » rejoue l'écran ; « En boucle » enchaîne. Les boutons de la maquette
marchent comme `ui::Buttons` (enfoncés quand on les tient, action au relâché dessus)
et suivent l'enchaînement de la décision 12 : titre → départ, titre ↔ crédits, pause →
reprise (compte à rebours) / rejouer (départ sans titre) / menu, fin de partie →
rejouer / menu ; touches de la décision 10.

- `tools/gallery/menus.js` : `makeKit` (les briques que T2 sort de `hud.cpp` : `pill`,
  `panel`, `button` avec son état tenu, `veil`, `line`, `fit`, `coin`), `presence`
  (arrivée et départ : glissement + fondu), et un écran par fonction : `drawTitle`,
  `drawPause`, `drawCountdown`, `drawOver`, `drawCredits` (+ `CREDITS(version)`, les
  lignes).
- `tools/gallery/interface.js` : `compose(now)` donne pour l'écran courant la pose de
  l'avion, la caméra (une ou deux et un mélange), le HUD (valeurs, présence) et les
  menus ; `GO` (durées du départ et de la reprise : pas des valeurs de charte, elles
  iront dans les réglages des règles et des caméras), `RUNWAY` (la piste provisoire),
  `takeoff(u)`, `presentationRig`, `raceRig`, `setCamera`.
- `tools/ui/menu-style.mjs` : **`MENU_STYLE`**, la charte des menus (données
  commentées), à part d'`UI_STYLE` : `style-cpp.test.mjs` exige qu'`UI_STYLE` soit
  identique à `kUiStyle` du C++, qui n'a pas encore ces valeurs. T2 en fait une copie
  C++ (par ex. `kMenuStyle`) et étend le test de comparaison. Valeurs : panneau
  (largeur 320, rayon 26, marge 20, opacité 0,84, titre 36), boutons (principal
  224 × 66, rayon 18, texte 34 ; secondaire 168 × 50, rayon 15, texte 24 ; écart 12 ;
  tenu : s'enfonce de 0,6 × l'ombre), nom du jeu (64, « 2 » en accent), texte
  secondaire (20, `#BFD4F5`), corps (20, interligne 1,3), intertitres (24, accent),
  compte à rebours (132, pas de 0,375 s, arrivée de ×1,7 en `back-out` sur 0,25 s,
  effacement `quad-in` sur 0,12 s, « Go ! » 104 en accent), fin de partie (score 56,
  défilement 1 s `cubic-out` après 0,2 s, pastilles 44 de haut, texte 26), crédits
  (effacement des bords sur 24), transitions (0,25 s, glissement 28, `cubic-out` à
  l'arrivée, `cubic-in` au départ). Tout le reste vient d'`UI_STYLE` (couleurs des
  pilules, bouton bleu du bouton pause, texte, voile, accent jaune).
- `tools/ui/ease.mjs` : les courbes du moteur (`EASES`, `ease(name, t)`, mêmes noms
  que `parse_ease`) ; `tests/ease.test.mjs` vérifie les noms dans `engine/anim`.
- **Durées et courbes du départ** (`GO`) : « Jouer » tenu 0,15 s ; au relâché, le titre
  part (0,25 s, `cubic-in`), la caméra glisse de la présentation à la course en 1,3 s
  (`sine-in-out`), l'avion décolle en 1,5 s (vitesse linéaire de 0 à 150 m/s, montée
  `sine-in-out` de 0,85 à 1,5 s, nez levé de 10° en demi-sinus), le HUD descend du
  haut à +1,0 s (0,25 s, `cubic-out`). **Reprise** : « Reprendre » tenu 0,15 s, le
  panneau part (0,25 s, le voile reste), 3-2-1-« Go ! » en 1,5 s, voile levé en
  `sine-in-out` pendant le décompte.

## Tâches

- [x] T1 — **Maquettes** : dans la galerie (page « Interface »), l'écran titre, le menu
  pause avec le compte à rebours, la fin de partie et les crédits, sur la vue des
  cimes, en portrait et en paysage, avec leurs transitions. **Dont la transition
  « go »** (demandée par l'utilisateur) : l'appui sur « Jouer » (le menu s'efface, la
  caméra glisse derrière l'avion, le HUD apparaît, l'avion décolle) et la fin du
  compte à rebours de la pause (3-2-1, puis « Go ! »). *(critère : la page de la
  galerie ; `just test`)*
- ⏸ Pause : l'utilisateur valide le style et la disposition des écrans.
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
