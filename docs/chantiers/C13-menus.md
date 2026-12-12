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

## Interfaces

*(à remplir au fil des tâches)*

## Tâches

- [ ] T1 — **Maquettes** : dans la galerie (page « Interface »), l'écran titre, le menu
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
