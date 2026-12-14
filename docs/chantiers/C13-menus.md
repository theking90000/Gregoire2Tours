# C13 — Menus et navigation

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J4 | C12 (interface et charte), C04 (animation), C05 (caméra), C06 (règles), C16 (biome des cimes), C22 (atelier de modèles) |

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
  bouton arrive avec le premier réglage ; l'écran **crédits** ira dans les réglages
  (décision 38) ;
- missions, boutique, meilleur score, monnaie sauvegardée (C14, C15) ;
- la relance par jeton sur l'écran de fin (C25 / C14) ;
- l'explosion et les effets du crash (C18) ; la musique et les sons des menus (C17) ;
- les pistes des autres biomes (C24, chacun la sienne) ;
- la navigation au clavier de bouton en bouton et la manette (§7).

## Décisions de conception

**Toutes les décisions (1 à 47) sont validées par l'utilisateur au plus tard le
2026-12-13, à la clôture : les mentions « à confirmer » qui restent plus bas sont
levées.**

**Décisions 1 à 13 validées par l'utilisateur le 2026-12-13.**

1. **Les menus sont une surcouche sur la scène vivante**, jamais un écran à part : la
   partie suivante est déjà tirée au sort (graine, biome, ambiance) quand le titre
   s'affiche. Rien à charger ni à couper au moment de jouer (demande de l'utilisateur,
   C22).
2. **Le décollage fait partie de chaque partie**, même après « Rejouer » : une piste
   posée au début du monde, l'avion y accélère et décolle en **1,5 s** (1,2 s depuis le 2026-12-13, décision 15 ; réglable, à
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
15. **Décollage de 1,2 s** (réglage `GO.takeoff`, `RulesSettings::takeoff_time`), toute
    la phase `TakingOff`. **Revu trois fois à la demande de l'utilisateur, 2026-12-13**
    (« vitesse initiale quasi déjà la vitesse de croisière », « très rapide, quitte à
    freiner après », puis « ça manque de frames : qu'il monte moins vite mais qu'il
    avance plus vite, avec un pic de vitesse ») : la puissance est dans la vitesse vers
    l'avant. L'avion part **déjà à 90 % de sa vitesse** (135 m/s), **pousse jusqu'à
    330 m/s** (2,2 × `FlightSettings::start_speed`) en 0,35 s, puis **freine jusqu'à
    150 m/s** à la fin (freinage quadratique, sans à-coup ; visuel : la simulation part
    à 150 m/s) ; roues en l'air à **0,15 s** (~27 m de roulage) ; **montée de 110 m en
    1,05 s**, jusqu'à la fin de la phase (une Bézier cubique `0,25 0,45 0,45 1` : elle
    part franchement, sans lenteur au départ, et **arrondit le haut** ; jamais plus de
    ~3,5 m par image à 60 Hz) ; **le nez suit la pente de la trajectoire** (≈ 37° au
    plus), un peu en retard (moyenne sur 0,15 s), levé sur la piste jusqu'à cette pente,
    et **revient à plat en douceur** dès la fin du pic, sur les 0,9 dernières secondes
    (`sine-in` : il descend à un rythme régulier, au plus ≈ 60°/s, qui ralentit jusqu'à
    la fin), jamais sous l'horizon (quatrième retour, 2026-12-13 : « un peu moins piquer
    sur la fin de la montée » ; cinquième, après T4 : « il faut qu'il pique moins vers la
    fin » : avant, 0,3 s en `sine-in-out`, le nez tombait à 100°/s 0,2 s avant la fin) ; le joueur a la main à la fin de la phase (à confirmer : la décision 2 la
    donnait « dès que l'avion quitte le sol »). Avant : de 0 à 150 m/s, montée en
    0,95 s `sine-in-out`, 1,5 s ; puis 1 s ; puis pic à 240 m/s, montée de 0,5 s
    `cubic-out` (jusqu'à 11 m par image : l'effet de saccade), 0,8 s.
16. **Caméras** : au titre, trois quarts avant qui oscille lentement (±18° en 40 s) ; en
    paysage l'image est décalée pour mettre l'avion à droite du menu. Au départ, une
    seule courbe (0,55 s, `sine-in-out` ; 0,5 s depuis T4, choix 33) qui tourne autour de l'avion jusqu'à la caméra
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

### Choix de T2, à confirmer par l'utilisateur

22. **Touches et touchers par écran** (décision 10 précisée) : au titre, un swipe ou une
    flèche lancent aussi la partie (« toucher n'importe où », décision 20), sans
    déplacer l'avion ; en fin de partie, **Échap = « Menu »** (retour au titre) ; en
    pause, **P reprend** comme Échap, Espace et Entrée (comme en C12) ; une perte du
    focus ne reprend jamais. La pause est possible pendant le décollage (T3) et y
    ramène.
23. **En attendant les écrans** (T4, T5), le jeu se joue comme avant, à trois
    différences près : « Rejouer » (toucher, Espace, Entrée en fin de partie) relance
    **directement** une partie (décision 8 ; avant, un toucher ramenait l'avion à
    l'arrêt, un second le lançait) ; Échap en fin de partie ramène l'avion à l'arrêt,
    sous le futur titre ; au départ, une flèche lance la partie sans déplacer l'avion.
    Le compte à rebours est coupé (`FlowSettings::countdown = 0`) et la pause reste
    celle de C12 (« Touchez pour reprendre ») jusqu'à T5.

### Choix de T3 (modèle de la piste), à confirmer par l'utilisateur

24. **Le socle est une tour, pas un piton rocheux** : les cimes sont une ville de
    gratte-ciel au-dessus d'une mer de brume, sans aucun rocher ; un rocher y serait le
    seul de tout le biome. La piste est donc le toit d'une tour à elle, dans le
    vocabulaire des tours des cimes (béton clair, bandes de verre, ailettes aux angles)
    mais reconnaissable : un fût qui s'affine en montant, puis une **couronne évasée de
    verre sombre tenue par des nervures claires** qui porte le tablier, en « T » ; un
    liseré ambre sous le bord du tablier, comme les toits où l'avion roule.
25. **Marquages sobres** : tarmac `cimes.graphite`, peinture blanche (`obstacle.white`,
    rôle réutilisé plutôt qu'un nouveau) : lignes de bord, barre et bandes de seuil
    aux deux bouts (6 de chaque côté de l'axe), axe en tirets, deux marques de visée au
    milieu ; **pas de numéro** (des triangles et du bruit pour peu de lecture) ;
    balises ambre (`cimes.marking`) tous les 20 m sur les deux bords, rouges
    (`beacon`) en travers du bout d'envol.
26. **Collision** : une boîte, le tablier seul (la surface où l'avion roule), au lieu
    de la boîte englobante qui ferait de toute la tour un obstacle ; le jeu n'a pas à
    la tester (la piste est un décor, l'avion y roule avant le début de la course).

### Choix de T3 (code : piste et décollage), à confirmer par l'utilisateur

27. **Pendant le décollage, la simulation attend** : la phase `TakingOff` des règles ne
    compte que son temps (1,2 s, `RulesSettings::takeoff_time`, décision 15) ; le vol (distance,
    temps de vol, courbe de vitesse de C09, score, pièces, chasseurs) commence **à la
    fin du décollage**, l'avion au départ du monde à sa hauteur de vol et à 150 m/s.
    La piste est donc posée **avant** le départ du monde (l'avion attend 259,875 m avant),
    et c'est la vue qui anime le roulage et la montée jusque-là. Le plus simple qui
    reste déterministe : rien ne change pour la simulation, le monde, ses temps
    planifiés ni les tests de C09 (le départ calme de 2,5 s commence en haut de la
    montée : premier obstacle ≥ 375 m plus loin). Le score reste à 0 pendant le
    décollage (la maquette le faisait compter depuis la piste).
28. **Ordres pendant le décollage** : toute commande (toucher, flèche, swipe) lance le
    décollage depuis `Ready` sans déplacer l'avion ; pendant la phase, seules la pause
    et la reprise comptent (un déplacement ne reprend pas, contrairement au vol). La
    pause arrête le décollage où il en est. Le pas de la commande est le premier pas du
    décollage : 72 pas, puis le vol au pas suivant.
29. **Retour à plat** : l'avion est à plat **à la fin** du décollage (le nez suit la
    pente, nulle en haut de la montée) ; il se lève autour des roues, comme dans la
    maquette. La caméra
    ne suit plus la montée que 0,05 s en retard (au lieu de 0,2 : elle « mangeait » la
    montée, demande de l'utilisateur, 2026-12-13) et son champ s'élargit avec le pic de
    vitesse (comme en vol, `speed_fov` : +8° dès 275 m/s, donc tout le pic), puis revient. La caméra passe de « 0 % portrait » à « 100 %
    paysage » progressivement (`portrait_amount`), comme les autres réglages de la
    caméra de course, au lieu du seuil de la maquette.
30. **Dégagement** : comme la maquette, pas de tour de décor à moins de 160 m de la
    piste le long de z, et jusqu'à 400 m de son axe en travers (2,5 × 160 m : quasi
    toute la largeur de la ville des côtés).

### Choix de T4 (écran titre et départ), à confirmer par l'utilisateur

31. *(Choix 31 à 37 validés par l'utilisateur le 2026-12-13.)*
    **Barre du haut absente** : ses valeurs (meilleur score, pièces, réglages) n'existent
    pas encore (C14, C17, C20) ; le jeu n'affiche pas de valeurs d'exemple. Sa place est
    gardée : le logo commence sous elle, comme dans la maquette (`TitleLayout::top_bar`).
32. **« Crédits » revient tout de suite au titre** en attendant l'écran de T5 : le bouton
    s'enfonce, mène à l'état `Credits` de `view::Flow` puis aussitôt « Retour »
    (`app::GameFlow::route`) ; le menu du titre repart et revient (0,3 s), seul signe
    visible. Le plus simple qui garde le câblage de T5.
33. **Glissement de caméra de 0,5 s** (au lieu de 0,55 s), `sine-in-out`, **depuis le
    début du décollage** (le lever du doigt) : il finit à 0,5 s, après le pic de vitesse
    (0,35 s), vers le tiers de la montée, sur la caméra de course qui suit déjà la
    montée (avec son retard et sa part tenue) ; la visée ne quitte l'avion qu'à la fin
    (blend⁴), angle, distance, hauteur, champ et décalage de l'image mélangés autour de
    l'avion ; son inclinaison passe de celle de la présentation à celle de la course à
    un rythme régulier (viser l'avion depuis l'œil qui monte faisait plonger la vue à
    mi-chemin, jusqu'à 24° en portrait). Son horloge est le temps du décollage des
    règles : il s'arrête avec la pause. Le test vérifie l'avion dans l'image (15 à 85 %) tout du long, sans saut,
    jamais à moins de 40 m de la caméra. `GO.camera.duration` de la maquette suit.
34. **Portrait et paysage mélangés** progressivement (`portrait_amount`) pour la caméra
    de présentation, comme la caméra de course (choix 29), au lieu du seuil de la
    maquette.
35. **Mise en page du titre** : les nombres de `drawTitle` qui ne sont pas dans la
    charte (colonne à 28 % en paysage, écarts, place du logo, délais d'arrivée,
    distances du jet hors de l'écran, « Touchez pour jouer » ×1,12 sous le doigt) vont
    dans `view::TitleTuning`, et la chute du HUD (70 points) dans `HudTuning::drop`,
    plutôt que dans `MENU_STYLE` (on ne retouche pas la charte validée).
36. **Le décor derrière l'avion** est dessiné jusqu'au brouillard pendant la
    présentation et le glissement (la caméra regarde vers l'arrière ; en course,
    150 m suffisent).
37. **Avant la police**, la scène seule (caméra de présentation, ni titre ni HUD) ; un
    toucher y lance déjà la partie (sans police, le jeu reste jouable, comme en C12).

### Décision prise à la pause après T4

38. **Pas de crédits sur l'écran titre** (demande de l'utilisateur, 2026-12-13) : les
    crédits iront dans l'écran des réglages, quand il existera (C17 / C20). Le bouton
    « Crédits » du titre est retiré en T5 ; l'écran crédits n'est pas écrit dans C13
    (la maquette de la galerie le garde pour plus tard). En attendant, le crédit de
    Titan One (OFL) rejoint celui des modèles dans le pied de page web. Remplace les
    décisions 9, 21 et 32 pour le jeu.

### Choix de T5 (pause, fin de partie, nouveautés), à confirmer par l'utilisateur

39. **Compte à rebours de 1,68 s** (`FlowSettings::countdown`) : le menu part d'abord
    (0,18 s, le voile reste entier), puis 3, 2, 1, « Go ! » (4 × 0,375 s), comme la
    maquette ; la partie repart à la fin du « Go ! ». Pendant le décompte, Échap ou P
    rouvrent la pause.
40. **Le HUD reste sous le voile de la pause**, tel quel (comme la maquette), sans son
    bouton pause touchable. En fin de partie, il part vers le haut en s'effaçant
    (0,25 s), pendant que l'écran de fin arrive.
41. **Hors des boutons, un toucher ne fait rien** en pause et en fin de partie (la pause
    de C12 reprenait au moindre toucher) : seuls les boutons et les touches (Espace,
    Entrée, Échap, P) agissent (décision 7).
42. **Abandon dans les règles** : « Rejouer » et « Menu » envoient
    `sim::Command::Abandon` (accepté dans toute phase, même en pause : la partie
    suivante est prête, déterministe), puis « Rejouer » envoie `Action` (décollage).
43. **Écran de fin** : titre « Partie terminée », carte avec « Score » au-dessus du
    score qui défile (0,9 s `cubic-out`, puis il pulse), deux pastilles (distance en
    mètres jusqu'à 10 km puis « 12,4 km », pièces « +37 ») ; les valeurs sont gardées
    pendant que l'écran part (sinon les zéros de la partie suivante s'y verraient).
44. **Nouveautés, texte du panneau sans contour ni ombre** (1 quad par lettre au lieu
    de 2) et aligné à gauche : la liste repliée tient dans le lot de 1024 quads avec le
    titre qui part (au plus ≈ 410 quads sur une tablette). Couleurs : sections et
    versions en jaune titre, « À venir » en bleu clair (`news.upcoming`), date en
    libellé, puces jaunes rondes, éléments « À venir » en couleur de libellé.
    Nouveaux nombres de charte dans `MENU_STYLE.news` (largeur 340, écart 6).
    **Texte plus petit, à ses propres tailles** (demande de l'utilisateur, 2026-12-13,
    qui passe outre le conseil du guide « pas sous ~18 » pour cet écran seulement) :
    lignes 16, versions et sections 20, dates 14, interligne 1,4, 12 au-dessus d'un
    titre, puces 6 + 8 (`MENU_STYLE.news.text`, `bullet`) ; les crédits et les autres
    écrans gardent `body`, `heading`, `label`. La liste s'arrête à 560 points de
    haut (`NewsTuning::max_list`) : au plus ≈ 490 quads visibles (grand écran haut à
    l'échelle 1,6), ≈ 620 avec le titre qui part.
45. **Version cachée sans tag** : sans git (ou sans tag `v0.N.P`), la ligne
    « Version … » n'est pas affichée. Le fichier est demandé comme
    `../CHANGELOG.md` relatif aux assets (natif : la racine du dépôt ; web :
    `<base>CHANGELOG.md`, servi par Vite en dev et copié dans `dist/`). Sans le
    fichier, le panneau est vide (un avertissement au journal).
46. **Molette** : 24 points de la charte par cran de `scroll_y` de sokol ; un lancer au
    doigt garde la vitesse du glissé et s'amortit (`NewsTuning`). À régler en jouant.
47. **Le crédit de la police Fixel** reste dans le pied de page web (celle du shell
    web), à côté de celui de Titan One.

## Interfaces

### Maquettes des écrans (T1)

Page « Interface » de la galerie (`just gallery`, puis `/interface.html`), sélecteur
« Écran du jeu (C13) ». Paramètres d'URL : `?screen=hud|title|go|pause|countdown|over|news|credits`
(avec `device=portrait|landscape|small|desktop`, `ambiance=…` comme en C12) ; `at=1.5`
fige la ligne de temps de l'écran à 1,5 s (une image d'une transition) ; `future`
montre les boutons à venir du titre. « Rejouer la transition » rejoue l'écran ; « En
boucle » enchaîne. Les boutons de la maquette marchent comme `ui::Buttons` (enfoncés
quand on les tient, action au relâché dessus) ; au titre, un toucher ailleurs lance la
partie. Enchaînement de la décision 12 : titre → départ, titre ↔ nouveautés (T5 ; les
crédits restent maquettés pour les réglages, décision 38), pause →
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
  `drawCountdown`, `drawOver`, `drawNews` (+ `parseChangelog`, T5), `drawCredits` (+
  `CREDITS(version)`, pour les réglages plus tard).
- `tools/gallery/interface.js` : `compose(now)` (pose de l'avion, caméras, HUD, menus de
  l'écran courant) ; `GO` (durées du départ et de la reprise : pas des valeurs de
  charte, elles iront dans les réglages des règles et des caméras), `SAMPLE` (valeurs d'exemple de la barre du haut ; en C14, les cas `RECORDS`), `RIBBON` (« C++ Édition »), `RUNWAY` (la piste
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
  le haut, rangée et texte vers le bas) ; caméra en 0,5 s (`sine-in-out`, 0,55 avant T4), puis
  suivi de la montée avec 0,2 s de retard (`GO.camera.lag`, `hold`) ; décollage de
  1,2 s (décision 15, revue le 2026-12-13 : `start` 0,9, `peak` 2,2, `boost` 0,35, `liftOff` 0,15, `climb` 1,05 s en Bézier `[0,25, 0,45, 0,45, 1]`, le nez sur la pente de la trajectoire lissée puis remis à plat (`smoothing` 0,15, `level` 0,3), caméra `lag` 0,05 et `fov` +8° à la vitesse maximale) ; le HUD tombe du haut au décollage (0,15 s après le lever,
  0,25 s `back-out`). **Reprise** : « Reprendre » tenu 0,12 s, le menu part (0,18 s,
  le voile reste), 3-2-1-« Go ! » en 1,5 s, voile levé en `sine-in-out`.

### Briques et enchaînement (T2)

- **Charte des menus en C++** (`g2t/view/menu_style.hpp`) : `view::kMenuStyle`, copie
  membre à membre de `MENU_STYLE` (snake_case, couleurs `0xRRGGBB`, courbes en
  `anim::Ease` : `"back-out"` s'écrit `anim::Ease::BackOut`). `style-cpp.test.mjs`
  compare désormais les deux chartes à leurs copies (le lecteur d'initialiseur lit les
  `anim::Ease::…`). `MenuStyle::Outline` est `UiStyle::Outline`. Les règles à garder
  (compte à rebours ≈ 1,5 s, boutons ≥ 44, texte ≥ 18, contour du titre < 0,16 em, bouton
  bleu = bouton pause) : `tests/view/menu_style_tests.cpp`.
- **Briques de charte** (`g2t/view/ui_bricks.hpp`, décision 12), sorties de `hud.cpp`
  et partagées par le HUD (inchangé à l'œil, vérifié par capture) et les menus :
  `text_style(taille, couleur, chiffres, contour)` (contour et ombre de la charte ; le
  contour épais des titres pour les libellés jaunes), `title_style(taille, chiffres,
  haut, bas)` (dégradé jaune → orange, contour violet foncé, sans ombre) et
  `relief_style` (la copie sombre, à dessiner `title.relief` em plus bas, d'abord),
  `pill(rect, échelle)`, `panel(échelle)` (pilule plus opaque à rayon fixe), `veil()`,
  `button(face, rayon, tenu, échelle)` (la lumière du bouton pause sur une face :
  `pause_face()`, `menu_face(kMenuStyle.button.colors.green)`) et `button_sink(tenu,
  part, échelle)` (½ pour le HUD, `button.held.sink` pour les menus), `outline`,
  `shadow`, `digits_of`. Les longueurs sont × l'échelle, les tailles de texte déjà
  multipliées.
- **Ce que `ui::Batch` sait dessiner en plus** (transcription de `ui-batch.js`) :
  - `TextStyle::bottom` : quand elle n'est pas transparente, le remplissage est un
    dégradé vertical, `color` au sommet des capitales, `bottom` sur la ligne de base
    (le quad du glyphe porte sa position dans le dégradé en haut et en bas, `half`, et
    la couleur du bas en `colors[3]`) ;
  - `rotated(angle, pivot, dessin)` : ce que `dessin()` ajoute tourne de `angle`
    radians (sens horaire à l'écran) autour de `pivot` ; seuls les coins tournent
    (`Quad::angle`, `pivot`, tournés par le vertex shader), un angle nul garde la
    rotation en cours, les rotations ne s'additionnent pas ;
  - `icon(ui::Icon, centre, taille, IconStyle{haut, bas, contour})` : `Gear`, `Trophy`,
    `Plus`, `Flag`, `Plane`, `List`, `Play`, `Replay`, `Home`, `Back` (carrées) et
    `Ribbon` (bande aux bouts en V, à ses propres proportions), mêmes numéros et mêmes
    formes que `ICONS` de la maquette (`icon_distance` dans `shaders/ui.glsl`) ;
  - `ui::faded(style, alpha)` (`BoxStyle`, `TextStyle`, `IconStyle`, `Rgba`) : un
    style estompé pour les transitions (décision 11).
  Toujours un seul appel de dessin, aucune allocation. `ui::Quad` passe à 100 octets
  (attribut `extra` du shader : reflet, angle, pivot). **Capacité : 1024 quads** (au
  lieu de 512) : l'écran titre en prend ≈ 190, des crédits maquettés en prendraient
  ≈ 570 (contours et remplissages de leurs ≈ 260 lettres) ; les nouveautés de T5 sont en
  texte plat (≈ 490 au plus). Compilé pour Metal, WebGPU et WebGL2.
- **Machine à états des écrans** (`g2t/view/flow.hpp`, décision 12), sans rendu ni
  règles : `view::Flow(FlowSettings{countdown})`.
  - États (`GameScreen`) : `Title`, `News` (`Credits` jusqu'à T5), `Departure` (menus qui partent, caméra,
    décollage), `Flying`, `Pause`, `Countdown`, `Over` ; `screen()`, `previous()`,
    `time()` (secondes sur cet écran, pour les transitions de T4-T5), `moves()` (les
    déplacements vont à la partie : départ et vol).
  - Intentions du joueur (`FlowIntent`) : `Primary` (bouton principal : Espace,
    Entrée, un toucher au titre), `Back` (Échap), `Pause`, `Resume`, `News`, `Replay`,
    `Menu` (les boutons de T4-T5). `feed(intent)` renvoie l'ordre (`FlowOrder`) à
    donner à la partie : `Start`, `Replay` (nouvelle partie, droit au décollage),
    `ToTitle` (nouvelle partie qui attend sous le titre), `Pause`, `Resume`.
  - `update(dt, GameStatus{stage, restartable})` une fois par image : la fin du compte
    à rebours (`Resume`), et l'écran suit la partie (`GameStage` : `Waiting`,
    `TakingOff` (T3), `Flying`, `Ending`, `Over`) : décollage fini → vol, partie finie
    (après l'animation du crash) → fin. Après un ordre qui change la partie, l'écran ne
    suit pas tant qu'elle n'a pas quitté son étape (une image peut n'avoir aucun pas
    de simulation). En fin de partie, les boutons attendent `restartable` (le
    `restart_guard` des règles), pour que l'écran ne devance jamais la partie.
  - Touches (décision 10) : `key(input::Key)` → Espace, Entrée = `Primary` (rien en
    vol), Échap = `Back` (la pause en vol, le titre en fin de partie, la reprise en
    pause), P = `Pause` (`Resume` en pause) ; les autres touches sont celles du jeu.
    `intent(sim::Command)` : `Pause` et `Resume` eux-mêmes ; au titre seulement, un
    toucher (`Action`) ou un swipe est `Primary` (choix 22) ; ailleurs rien (T5 : en
    pause et en fin de partie, seuls les boutons agissent) ; `Abandon` n'est jamais
    une intention du joueur.
  - Tests : `tests/view/flow_tests.cpp` (enchaînements, compte à rebours, pause pendant
    le décompte ou le décollage, fin de partie, touches, sans allocation).
- **Dans l'app** (`app/game_flow.hpp`, `app::GameFlow`) : le flux de partie quitte
  `app/main.cpp`. `route(event, temps, interface, game)` (forme de T5) : boutons des
  écrans et du HUD d'abord (`app::Interface::feed`), puis touches des écrans, puis
  `sim::Controls` dont les déplacements vont à la partie si `moves()`, le reste aux
  écrans ; `update(dt, temps, game)` avant les pas de la partie. Les ordres deviennent
  des commandes des règles : `Start` = `Action`, `Replay` = `Abandon` puis `Action`,
  `ToTitle` = `Abandon` (T5 : de toute phase, même en pause), `Pause`, `Resume`. Les
  écrans changent au journal (`screens: …`).
- **Contrôles** : Espace, Entrée, Échap et P quittent `sim::kKeyBindings` (ils sont aux
  écrans) ; `Command::Action` reste le toucher.

### Piste des cimes (T3, modèle)

- **Modèle `runway.cimes`** (catégorie `building`, biome `cimes`, **indispensable** :
  `essential: true` comme l'avion et les tours, donc chargé avant le premier écran),
  famille `tools/assets/families/cimes-runway.mjs`, fichier `assets/models/runway-cimes.glb`,
  **976 triangles** (plafond conseillé 2 500), 15 Ko, une seule version.
- **Cotes** : `CIMES.runway` dans `tools/assets/cimes.mjs` (référence de l'atelier et de
  la galerie, comme les autres hauteurs des cimes) : `top` -100 (dessus de la piste
  sous le plancher de vol), `length` 180 (z), `width` 60 (x), `start` 40 (où l'avion
  attend, depuis le début de la piste), `clearing` 160 (pas de tour de décor plus
  près). Boîte du modèle : 60,2 × 160,5 × 180,2 m (le liseré ambre dépasse de 0,1 m,
  les balises de 0,5 m).
- **Repère** (comme toutes les tours des cimes) : origine au **centre de la base**, et
  la base est **la coupe dans la brume** (`CIMES.cut`, 260 m sous le plancher) ; x et z
  centrés. Donc :
  - **la poser** à `x` = le couloir du milieu, `y = -CIMES.cut` (-260), `z` = le
    **milieu** de la piste ; sans rotation : le **début** de la piste est à `-z`
    (z local -90), le **bout d'envol** à `+z` (+90), l'avion roule vers `+z` comme en
    course ;
  - **dessus de la piste** à y local 160 = 100 m sous le plancher de vol (y monde
    -100) ;
  - **l'avion attend** au milieu de la largeur, **roues posées** sur y monde -100,
    son centre 8 m plus haut (`WHEELS` de la maquette ; à mesurer sur le modèle de
    l'avion : bas de sa boîte = roues), à **z local -50** (40 m après le début) ; il
    quitte le sol vers z local -12 (~38 m de roulage) et il reste ~100 m de piste.
  - Dans la maquette : `RUNWAY` (`tools/gallery/interface.js`) se déduit de
    `CIMES.runway`, la piste commence à z = -1020 ; `place("runway.cimes", [couloir du
    milieu, -CIMES.cut, (from + to) / 2])`.
- **Collision** : une boîte, le tablier (`min [-30, 157, -90]`, `max [30, 160, 90]` en
  coordonnées du modèle) : la piste n'est pas un obstacle, le jeu ne la teste pas
  (choix 26).
- **Ce que le C++ doit faire** (seconde moitié de T3) : la poser au début du monde
  comme un décor (pas dans un tronçon d'obstacles, aucun test de collision), garder
  le dégagement de 160 m sans tour de décor autour (couloirs et côtés), y poser l'avion
  pendant `Ready` et `TakingOff`. Le jeu n'a pas encore de lien biome → piste : l'id
  `runway.cimes` peut être une constante tant qu'il n'y a qu'un biome (avec un
  deuxième biome, une clé `runway` dans `assets/world/biomes/<biome>.json`). La brume
  en hauteur couvre déjà la piste (100 m sous le plancher, au-dessus de la coupe) :
  c'est voulu, elle s'y fond par le bas ; l'avion, lui, en est exclu (décision 14).
- **Galerie** : la carte `runway.cimes` (`just gallery`, `#runway.cimes`) montre la piste
  sur sa tour avec l'avion posé à son point d'attente ; la page « Interface »
  (`/interface.html?screen=title`, `?screen=go`) utilise le vrai modèle à la place du
  bloc gris.

### Piste et décollage (T3, code)

- **Pose de la piste** (`g2t/world/runway.hpp`) : `world::RunwaySettings` (dans
  `WorldSettings::runway`, valeurs de `CIMES.runway` : `model` = `world::kCimesRunway`,
  `top` -100, `length` 180, `width` 60, `wait` 40, `run` 259,875 (de l'attente au départ
  du monde : autant que 1,7325 s à 150 m/s ; l'avion quitte le sol ~27 m après
  l'attente, la montée finit ~120 m après le bout de la piste, dans le dégagement), `clearing` 160, `clearing_across`
  400) ; `World::runway()` → `world::Runway` (`model`, `position` = base du modèle :
  couloir du milieu, `-Heights::cut`, milieu de la piste ; `start`, `end`, `wait` en z,
  `top`), calculé depuis `start_distance()`. `Runway::in_clearing(point, réglages)` :
  `decor_block` laisse de côté les tours de décor dans le dégagement (après leurs
  tirages : les autres ne bougent pas). La piste n'est ni un bloc ni une pièce : la
  simulation ne la voit pas ; `SceneView::add_world` la dessine. **Lien biome → piste**
  : une constante tant qu'il n'y a qu'un biome (avec un deuxième, une clé `runway` dans
  `assets/world/biomes/<biome>.json`). Tests : `tests/world/world_tests.cpp`
  (« runway: … »).
- **Phase des règles** (`rules::Phase::TakingOff`, entre `Ready` et `Flying`) :
  `RulesSettings::takeoff_time` (1,2 s ; 0 = pas de décollage, le premier ordre lance le
  vol et un déplacement déplace : les tests du vol). Ordres ignorés sauf `Pause` /
  `Resume` (`GameState::paused`, `Game::paused()`), ni obstacle ni chasseur, la
  simulation ne fait pas de pas ; `phase_time` = temps de décollage joué. Choix 27, 28.
  `app::game_status` donne `GameStage::TakingOff` à `view::Flow` (« Départ » jusqu'au
  vol). « Rejouer » (deux `Action`) : fin → prête → décollage. Tests :
  `tests/rules/game_tests.cpp` (« rules: the take-off… », ordres ignorés, pause,
  nouvelle partie) ; les tests du vol créent leurs parties avec `takeoff_time = 0`.
- **Animation** (`g2t/view/takeoff.hpp`) : `view::TakeoffLook` (réglages de la vue, pas
  de la charte : `length` 1,2 s, vitesse en parts de la vitesse de départ
  `start_share` 0,9 → `peak_share` 2,2 en `boost` 0,35 s puis freinage jusqu'à 1,
  `lift_off` 0,15, `climb` 1,05 s sur `climb_curve` (`anim::CubicBezier{0,25, 0,45,
  0,45, 1}`), nez sur la pente de la trajectoire (levé sur la piste dès `pitch_from` 0,
  `SineOut` ; moyenne sur `pitch_smoothing` 0,15 s ; remis à plat sur les `level` 0,9
  dernières secondes, `level_ease` `SineIn` depuis T4 (0,3 s `SineInOut` avant)), `wheels` 8 m si le modèle manque ; `camera_lag` 0,05 s, `portrait_hold` 0,3, `landscape_hold` 0,1) ;
  `takeoff_pose(temps, durée, run, drop)` → `TakeoffPose{behind, below, pitch, speed}`
  (en arrière du départ, sous la hauteur de vol, nez levé, part de la vitesse ; nul et
  1 à la fin ; le champ de la caméra s'élargit avec `speed` comme en vol) ; une autre durée des règles étire tous les temps.
  `FrameContext::takeoff` (temps de décollage mélangé, 0 en attente, `nullopt` en vol)
  et `takeoff_time`, remplis par `app/main.cpp` (`takeoff_time()`). `SceneView` pose
  l'avion depuis `world.runway().wait` (roues sur `top`, centre à la moitié de la
  hauteur du modèle), le fait tourner autour de ses roues, et avance ses animations
  sur le temps du décollage (`animation_step`). Tests : `tests/view/takeoff_tests.cpp`.
- **Caméra de course pendant la montée** : `takeoff_camera_below(…, aspect)` (hauteur
  de l'avion 0,05 s plus tôt, moins la part tenue ; depuis T4, jamais sous l'avion : en
  paysage le retard l'y mettait, et l'avion redescendait à sa place en haut) ; `RunnerCamera::update(…, height)`
  : la caméra se centre exactement sur cette hauteur, et son ressort repart de là, à
  la vitesse qu'elle avait, quand l'avion vole. Pendant ce temps son inclinaison reste
  fixe (`runner_camera(…, steady_tilt)`, T4) : le champ qui s'élargit avec le pic puis
  revient ne la fait plus basculer vers le bas ; elle monte un peu pour garder l'avion à
  sa place. En attendant T4 la partie commence
  en caméra de course, l'avion sur la piste.

### Écran titre et départ (T4)

- **Écran titre** (`g2t/view/title_screen.hpp`, `view::TitleScreen`, comme `view::Hud`) :
  `feed(event)` → `TitleInput{claimed, intent}` (= `ScreenInput` depuis T5 ; « Nouveautés »
  → `FlowIntent::News`, « Crédits » jusqu'à T5 ;
  un toucher ailleurs n'est pas pris : il va aux contrôles, `Action` = `Primary`) ;
  `update(flow.screen(), flow.previous(), dt)` (sa propre horloge : l'arrivée se joue
  dès qu'il est montré, même après le chargement de la police) ; `build(ui::Screen)`
  remplit son lot (125 quads). Selon l'écran : `Title` arrive (logo d'en haut,
  « Touchez pour jouer » et la rangée d'en bas, `presence`), `Departure` après `Title`
  le jette hors de l'écran (0,18 s `cubic-in`, sans fondu : logo en haut, le reste en
  bas), `News` le fait partir (fondu) ; rien ailleurs. Bouton touchable au titre
  seulement. Logo (`kMenuStyle.logo` : deux lignes, « 2 » en bleu ×1,18, relief, contour,
  incliné de -4°, taille ajustée à la place), ruban `kRibbonText` (« C++ Édition »),
  « Touchez pour jouer » qui pulse (et grossit ×1,12 sous le doigt), bouton carré violet
  « Nouveautés » (icône liste, libellé jaune ; « Crédits » jusqu'à T5). `TitleLayout` (place gardée de la barre du
  haut, logo, ruban, texte, bouton) et `TitleTuning` (nombres de la maquette, choix 35).
  Tests : `tests/view/title_screen_tests.cpp`.
- **Briques** (`ui_bricks.hpp`) : `Presence{alpha, dy}`, `Slide{side, slide, fade}`,
  `presence(temps, arrivée, départ, slide)` (la `presence` de la maquette, courbes de
  `kMenuStyle.transition`) : pour les écrans de T5. **`ui::Batch::append`** : les lots de
  l'image (HUD puis titre) sont dessinés en un seul (un tampon « write-transient » de
  sokol ne s'écrit qu'une fois par image avant d'être lié) ; `ui::faded` pour
  `StarStyle` et `CoinStyle`.
- **HUD** : `HudFrame::presence` (opacité, décalage en points de la charte) ;
  `view::hud_presence(écran, temps sur l'écran, temps du décollage, envol)` (forme de
  T5) : caché au titre et aux nouveautés, au départ il tombe du haut à l'envol
  (`TakeoffLook::lift_off`, 0,25 s `back-out`, de `HudTuning::drop` = 70 points), en
  fin de partie il remonte en s'effaçant (T5), là ailleurs. Caché, il n'a pas de
  bouton ; sous le menu pause (`HudFrame::paused`), son bouton n'est pas touchable.
- **Caméra de présentation et glissement** (`g2t/view/title_camera.hpp`) :
  `TitleCameraSettings` (valeurs de `presentationRig` : 35° ± 18° en 40 s, 92 / 78 m,
  10 / 9 m plus haut, visée `{0, 2, -4}`, champ 64 / 50°, image décalée de 0 / 20 %
  de sa largeur ; glissement `glide` 0,5 s `SineInOut`, `aim_power` 4,
  `race_aim_ahead` 160 m) ; `Orbit` (une caméra décrite autour de l'avion),
  `presentation_orbit`, `orbit_of(caméra de course, avion)`, `title_glide(temps du
  décollage)`, `title_camera(avion, horloge, glissement, caméra de course, zone sûre)`
  (à 1 : la caméra de course elle-même). Tests : `tests/view/title_camera_tests.cpp`
  (avion visible, glissement le long du vrai décollage).
- **Dans la vue** : `FrameContext::shot` (`CameraShot::Race`, `Title`, `Departure`) ;
  `SceneView` calcule toujours la caméra de course (son ressort reste à jour) puis la
  remplace par la présentation (`Title`) ou le glissement (`Departure`, sur
  `FrameContext::takeoff`) ; décor dessiné jusqu'au brouillard derrière l'avion tant
  que la présentation se voit (choix 36).
- **Dans l'app** : `app::GameFlow::route` (boutons du titre d'abord ; depuis T5 par
  `app::Interface`) ; `GameFlow::shot(game)` : `Title` au titre et aux nouveautés,
  `Departure` pour une partie lancée du titre tant qu'elle est prête ou décolle,
  `Race` sinon (« Rejouer » : caméra de course d'emblée) ; à l'arrivée de la police,
  `app::Interface` (T5) crée le HUD et les écrans et les dessine en un lot.

### Pause, fin de partie, nouveautés (T5)

- **Règles** : `sim::Command::Abandon` → `rules::Game::apply` abandonne la partie
  en cours depuis toute phase sauf `Ready` (même en pause) et prépare la suivante
  (`start_game(game + 1)`, graine suivante : même partie pour les mêmes ordres).
  Tests : `tests/rules/game_tests.cpp`.
- **Enchaînement** : `GameScreen::News` et `FlowIntent::News` remplacent `Credits` ;
  `FlowSettings::countdown` = départ du menu + 4 pas (1,68 s) ; `Flow::intent(command)` :
  `Pause`, `Resume`, et `Action` ou un déplacement → `Primary` au titre seulement.
- **Briques** (`ui_bricks.hpp`) : `ScreenClock` (temps sur l'écran, rattrapé au
  premier `update`), `ScreenInput{claimed, intent}`, `centred_text`, `centred_title`
  (relief puis lettres en dégradé, incliné), `SquareButton{face, icon, label, big}`,
  `square_button`, `square_row` (rangée centrée, rectangles rendus), `square_size`,
  `label_hang`, `moved`, `centred`.
- **Menu pause** (`g2t/view/pause_screen.hpp`, `view::PauseScreen`) : `feed`,
  `update(écran, précédent, dt)`, `build(ui::Screen)`, `batch()`, `layout()`
  (`PauseLayout` : titre, trois boutons, zones touchables ; `PauseTuning`). Boutons :
  « Reprendre » (grand, vert) → `Resume`, « Rejouer » (bleu) → `Replay`, « Menu »
  (violet) → `Menu`. Le compte à rebours est dessiné par lui (`Countdown` après
  `Pause`) : chiffres tabulaires, frappe ×2,2 → ×1 en 0,16 s `back-out`, voile qui se
  lève (`sine-in-out`). Tests : `tests/view/pause_screen_tests.cpp`.
- **Écran de fin** (`g2t/view/over_screen.hpp`, `view::OverScreen`) :
  `update(écran, précédent, OverFrame{score, distance, coins}, dt)` (valeurs gardées
  sur `Over`), `score_text()`, `distance_text()`, `coins_text()`,
  `format_distance(mètres, km dès, tampon)` ; `OverLayout` (titre, carte, pastilles,
  deux boutons), `OverTuning`. Tests : `tests/view/over_screen_tests.cpp`.
- **Nouveautés** : `view::Changelog::parse(texte)` (`title()`, `lines()` :
  `ChangelogLine{kind, text, date, upcoming}`, `words()` ; textes gardés dans un
  tampon à part, les vues survivent au déplacement) ; `view::NewsScreen(font,
  version)` : `set_changelog` (réserve les rangées une fois), `feed` (molette
  `EventType::Scroll`, glissé et lancer sur le panneau, « Retour » → `Back`),
  `update`, `build` (repli `ui::wrap` quand la largeur change, aux tailles de
  `kMenuStyle.news.text`, liste bornée à `NewsTuning::max_list`, seules les rangées
  visibles dessinées, bords effacés), `rows()`, `range()`, `scroll()`, `layout()`.
  Tests : `tests/view/changelog_tests.cpp` (dont le vrai `CHANGELOG.md` et toutes
  ses lettres dans l'atlas de Titan One), `tests/view/news_screen_tests.cpp`.
- **Entrées** : `input::EventType::Scroll` et `Event::scroll` (molette, trackpad ;
  `SAPP_EVENTTYPE_MOUSE_SCROLL`).
- **Version** : `cmake/Version.cmake` lit le dernier tag `v0.N.P` (`git describe`),
  reconfiguré quand les tags changent ; `G2T_VERSION` (vide sans git) passé à `app`.
- **Dans l'app** : `app::Interface` (`app/interface.hpp`) possède le HUD et les
  quatre écrans, créés à l'arrivée de la police ; `load(files)` lit
  `CHANGELOG.md` une fois ; `feed(event)` → `InterfaceInput{claimed, intent,
  command}` (écrans d'abord, puis HUD) ; `build(flow, game, Takeoff, dt, screen)` →
  un seul lot. `GameFlow::route(event, temps, interface, game)` ; « Rejouer » =
  `Abandon` + `Action`, « Menu » = `Abandon`. Web : `web/vite.config.ts` sert et
  copie `CHANGELOG.md`.
- **Galerie** : `?screen=news` (`drawNews`, `parseChangelog` dans `menus.js`).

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
- [x] T2 — **Briques et enchaînement** : briques de charte partagées (HUD inchangé à
  l'œil), machine à états des écrans avec ses tests, touches (décision 10).
  *(critère : tests verts ; le jeu se joue comme avant)*
- [x] T3 — **Piste et décollage** : modèle de la piste des cimes (atelier), posée au
  début du monde ; phase `TakingOff` dans les règles (tests) ; animation du roulage et
  de l'envol dans la vue. *(critère : tests et `just world-check` verts ; capture du
  décollage)*
- [x] T4 — **Écran titre** : scène vivante derrière, caméra de présentation,
  « Jouer » → glissement de caméra et décollage. *(critère : visible dans `just dev`
  et `just web`)*
- ⏸ Pause : l'utilisateur joue le départ (titre, décollage, durée, caméra). *(franchie
  le 2026-12-13)*
- [x] T5 — **Pause, fin de partie, nouveautés** : menu pause et compte à rebours, écran
  de fin, **écran « Nouveautés »** (demande de l'utilisateur, 2026-12-13 : un bouton
  sur le titre, qui affiche `CHANGELOG.md` mis en forme : versions en titres, dates,
  listes à puces ; le fichier est lu tel quel, jamais recopié à la main ; le numéro de
  version, injecté par CMake, y est affiché), transitions. **Plus de bouton
  « Crédits » sur le titre** (décision 38) ; crédit de Titan One ajouté au pied de
  page web. *(critère : visible dans `just dev` et `just web` ; tests de la machine à
  états)*
- [x] T6 — **Réglages et guide** : ajustements avec l'utilisateur ;
  `docs/GUIDE-INTERFACE.md` complété (écrans, transitions, ajouter un écran) ;
  Interfaces. *(critère : tests verts)*
  *(fait le 2026-12-13 : aucun réglage demandé par l'utilisateur, hors la taille du
  texte des nouveautés ; le smoke n'est pas lancé, à la demande de l'utilisateur)*
- ⏸ Pause : l'utilisateur valide l'ensemble, puis C13 est clos. *(franchie le
  2026-12-13)*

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
- L'écran « Nouveautés » montre le journal des versions et le numéro de version.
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
- 2026-12-13 — **T2 faite** : charte des menus en C++ (`view::kMenuStyle`, comparée à
  `MENU_STYLE` par `style-cpp.test.mjs`) ; briques de charte partagées
  (`g2t/view/ui_bricks.hpp`, HUD inchangé, vérifié par une capture avant / après) ;
  `ui::Batch` et `shaders/ui.glsl` dessinent le dégradé du texte, les blocs tournés,
  les icônes de la maquette et estompent un style (`ui::faded`), capacité portée à
  1024 quads (crédits ≈ 570) ; machine à états des écrans (`view::Flow`) et touches de
  la décision 10, testées sans rendu ; `app::GameFlow` sort le flux de partie de
  `app/main.cpp`. Choix à confirmer : 22 et 23. Reste : T3 (piste, `TakingOff`, qui
  donnera l'étape `GameStage::TakingOff`), T4 (titre : dessiner l'écran sur
  `Flow::screen()`, ses boutons donnent les `FlowIntent`), T5 (pause, compte à
  rebours à remettre dans `FlowSettings`, fin, crédits ; « Rejouer » et « Menu » en
  pleine partie demandent aux règles d'abandonner une partie). Pièges : le flux ne
  doit pas suivre l'étape de la partie juste après un ordre (une image sans pas de
  simulation le ramènerait en arrière : d'où le verrou `ordered_from_`) ; la garde de
  relance des règles (0,5 s) ignorerait un « Rejouer » trop tôt, d'où `restartable` ;
  le lint veut une virgule finale aux initialiseurs sur plusieurs lignes (la charte) ;
  avant l'arrivée de la partie (chargement), les événements sont ignorés, sinon un
  toucher passerait le flux en « départ » sans partie. Une seconde capture native,
  pour la machine à états, n'a pas pu être prise : la fenêtre restait dans la boucle
  d'événements de macOS sans première image (sans doute l'écran en veille) ; les
  tests la couvrent, à vérifier en jouant.
- 2026-12-13 — **T3, première moitié (modèle de la piste)** : `runway.cimes` dans
  l'atelier (famille `cimes-runway`, 976 triangles, indispensable), cotes dans
  `CIMES.runway` ; une piste de 180 × 60 m sur une tour en « T » (fût à bandes de
  verre, couronne évasée de verre sombre, tablier en tarmac, marquages blancs,
  balises ambre et rouges) ; la galerie la montre avec l'avion posé dessus, et la page
  « Interface » l'utilise à la place du bloc gris (titre et départ). Choix à
  confirmer : 24 à 26 (tour plutôt que rocher, marquages, boîte de collision). Reste
  (seconde moitié, C++) : poser la piste au début du monde avec son dégagement, la
  phase `TakingOff` des règles et ses tests, l'animation du roulage et de l'envol ;
  puis cocher T3 (`just world-check`). Pièges : le modèle est recentré par l'atelier
  (boîte centrée en x et z) : tout ce qui dépasse d'un seul côté décalerait l'origine
  du centre de la piste, d'où un modèle symétrique ; la page « Interface » ne charge
  que les modèles de sa liste `IDS` (y ajouter un modèle qu'elle pose).
- 2026-12-13 — **T3 faite** (seconde moitié, code) : la piste `runway.cimes` est posée
  avant le départ du monde (`World::runway()`, l'avion attend devant le départ),
  seule dans son dégagement (pas de tour de décor à moins de 160 m le long, 400 m en
  travers) ; phase `TakingOff` des règles (ordres ignorés, pause possible) ;
  animation du roulage, du nez levé et de la montée de 110 m (`view::TakeoffLook`,
  valeurs de `GO`) ; caméra de course qui suit la montée avec 0,2 s de retard et en
  partie. Au lancement, l'avion attend sur la piste en caméra de course ; la première
  commande lance le décollage ; on pilote en haut de la montée. Choix à confirmer : 27
  à 30. Reste : T4 (titre sur la scène vivante, caméra de présentation et son
  glissement vers la caméra de course pendant le décollage : `RunnerCamera` reçoit déjà
  la hauteur de la montée, il faudra mélanger les deux caméras), puis T5. Pièges : la
  simulation ne fait aucun pas pendant le décollage, donc l'horloge des animations de
  la vue (temps de jeu) est figée : il faut lui ajouter le temps du décollage ; les
  tests du vol supposaient un départ immédiat (d'où `takeoff_time = 0` pour eux) ; le
  dégagement change le décor près du départ (`long_distance_tests` compte ses tours
  plus loin) ; le lint plafonne la complexité de `SceneView::prepare` (le décollage
  en sort dans `takeoff_frame`). Capture du décollage : la capture native est restée
  bloquée avant la première image (comme en T2) : à regarder en jouant.
- 2026-12-13 — **Décollage accéléré** (demande de l'utilisateur après T3 : « que sa
  vitesse initiale soit quasi déjà la vitesse de croisière ») : l'avion part à 135 m/s
  (90 %), atteint 150 m/s en 0,4 s, lève le nez tout de suite, quitte la piste à 0,2 s
  (~28 m roulés, bien avant le bout : le point d'attente ne bouge pas), monte de 110 m
  en 0,8 s ; phase de 1 s au lieu de 1,5 (`RulesSettings::takeoff_time`,
  `view::TakeoffLook`, `RunwaySettings::run` 147 m) ; décision 15 et `GO` de la
  maquette mis à jour. Reste pour T4 : la courbe de caméra de la maquette (0,55 s, « en
  place à l'envol ») dure maintenant plus que l'envol (0,2 s) : à revoir en écrivant le
  glissement de caméra.
- 2026-12-13 — **Montée refaite** (retour de l'utilisateur : « l'animation de montée est
  mauvaise, il faut que ça soit très rapide, quitte à freiner après ») : la montée
  `sine-in-out` en 0,8 s paraissait molle (lente au départ et à l'arrivée, étirée par la
  caméra en retard). Maintenant : 135 m/s au premier ordre, pic à 240 m/s en 0,3 s,
  freinage jusqu'à 150 m/s à la fin (visuel : la simulation ne change pas) ; envol à
  0,12 s ; montée de 110 m en 0,5 s `cubic-out` ; nez à 22° puis à plat avec un petit
  creux (`back-out`) ; phase de 0,8 s (`RulesSettings::takeoff_time`,
  `view::TakeoffLook`, `RunwaySettings::run` 146,25 m) ; caméra en retard de 0,05 s,
  champ élargi avec le pic de vitesse. Maquette (`GO`, `takeoff(u)`, `rolled(k)`) à
  jour : à juger dans la galerie, `/interface.html?screen=go`. Piège : la montée en
  0,5 s est raide (≈ 160 m/s de vitesse verticale moyenne pour 150 à 240 m/s vers
  l'avant) ; si elle paraît « ascenseur », lever `pitch` ou allonger `climb`.
- 2026-12-13 — **Montée plus lente, avance plus rapide** (retour de l'utilisateur : « ça
  manque de frames ; qu'il monte moins vite mais qu'il avance plus vite, avec un pic de
  vitesse ») : pic à 330 m/s (2,2 × 150) en 0,35 s puis freinage jusqu'à 150 m/s ;
  envol à 0,15 s ; montée de 110 m en 1 s `sine-out` ; nez sur la pente de la
  trajectoire (plus d'« ascenseur ») ; phase de 1,2 s ; `RunwaySettings::run`
  259,875 m (l'avion attend plus loin du départ, la piste et son point d'attente ne
  bougent pas). **Manque d'images** : rien trouvé dans le code au premier ordre — la
  simulation ne fait aucun pas pendant le décollage, le monde est assemblé au
  `World::reset` (avant le titre), aucune allocation ni chargement n'est déclenché par
  l'ordre ; l'avion, la piste et les tours basses du décor sont indispensables (sur le
  GPU avant la première image), les autres modèles (tours hautes, la plupart des
  obstacles) arrivent en arrière-plan, silhouette d'abord, sans lien avec l'ordre ;
  le passage décollage → vol est continu (temps mélangé, puis la simulation qui part
  du même point). La saccade venait de la courbe : la montée `cubic-out` de 0,5 s
  partait à 660 m/s à la verticale, soit 11 m par image à 60 Hz (et la caméra la
  suivait presque sans retard) ; maintenant ≤ 3 m par image (test). À vérifier en
  jouant avec `--perf` (pire image des 5 dernières secondes) si l'impression reste.
- 2026-12-13 — **Haut de la montée adouci** (retour de l'utilisateur : « un peu moins
  piquer sur la fin de la montée ») : la montée `sine-out` gardait une pente de ~20° à
  10 m du haut puis s'aplatissait d'un coup, et le nez la suivait (de 17° à 0 en
  0,15 s, puis 0,05 s à plat). Maintenant la hauteur suit une Bézier cubique jusqu'à la
  fin de la phase (1,05 s), qui arrondit le haut ; le nez suit la pente lissée (0,15 s)
  et revient à plat sur les 0,3 dernières secondes, sans passer sous l'horizon (au plus
  ~1,6° par image, la pente elle-même). La caméra suit la même hauteur (0,05 s en
  retard) : elle arrive en douceur, sans plonger. Pic de vitesse, durée (1,2 s) et
  cadrage inchangés. Maquette : `bezier()` dans `interface.js` (même courbe que
  `anim::CubicBezier`).
- 2026-12-13 — L'utilisateur valide le décollage après quatre réglages (départ presque
  lancé, pic à 330 m/s puis freinage, montée de 110 m en ≈ 1 s arrondie en haut, nez
  qui suit la pente sans piquer). T4 commence.
- 2026-12-13 — **T4 faite** : écran titre sur la scène vivante (`view::TitleScreen` :
  logo en dégradé incliné avec relief, ruban « C++ Édition », « Touchez pour jouer »
  qui pulse, bouton « Crédits » ; arrivée en `back-out`), caméra de présentation de
  trois quarts avant qui oscille (±18° en 40 s ; en paysage l'avion à droite du menu),
  départ « go » : au toucher le menu est jeté hors de l'écran (0,18 s), le décollage
  part, la caméra tourne autour de l'avion jusqu'à la caméra de course en 0,5 s, le HUD
  tombe du haut à l'envol. « Rejouer » reste direct (caméra de course) ; Échap en fin de
  partie ramène au titre et à sa caméra. Choix à confirmer : 31 à 37 (dont la barre du
  haut absente, « Crédits » qui revient aussitôt, glissement de 0,5 s). Reste pour T5 :
  menu pause et compte à rebours (`FlowSettings::countdown`), écran de fin (le HUD y
  reste affiché, sa sortie est à faire), crédits (retirer le retour immédiat de
  `GameFlow::route`), « Rejouer » et « Menu » en pleine partie ; les écrans de T5
  peuvent reprendre `presence` et l'ajout de lots (`Batch::append`). Pièges : le
  tampon du lot d'interface ne s'écrit qu'une fois par image (un second `draw` serait
  une erreur de validation de sokol), d'où un seul lot ; la caméra de présentation
  regarde vers l'arrière, où le décor n'était dessiné que sur 150 m ; un glissement
  calé sur le temps de l'écran continuerait pendant une pause, d'où le temps du
  décollage des règles. Aucune capture prise (règle : l'utilisateur joue) : la mise
  en page et la caméra sont couvertes par les tests (zone sûre, ordre, colonne de
  gauche en paysage, avion dans l'image tout le long du glissement).
- 2026-12-13 — **Pause après T4, premier retour.** L'utilisateur valide le HUD qui tombe
  à l'envol. Il demande un bouton **« Nouveautés »** sur le titre, à côté de
  « Crédits », qui affiche `CHANGELOG.md` mis en forme (ajouté à T5), et que l'avion
  **pique encore moins** en fin de montée (à reprendre avant de franchir la pause).
- 2026-12-13 — **Piqué de fin de montée** (retour de l'utilisateur sur T4 : il valide le
  HUD qui tombe ; « il faut qu'il pique moins vers la fin »). Causes mesurées (assiette,
  hauteur et inclinaison de la caméra, position de l'avion et de l'horizon à l'écran,
  image par image) : le nez, remis à plat sur 0,3 s, tombait encore à 100°/s 0,2 s avant
  la fin ; en paysage la caméra, en retard, passait sous l'avion, qui redescendait à sa
  place à l'écran ; le champ qui revient après le pic faisait basculer la caméra de
  course vers le bas (≈ 2,3°, l'horizon qui monte) ; au milieu du glissement, la visée
  sur l'avion depuis l'œil qui monte plongeait (24° en portrait, puis remontait).
  Changé : nez remis à plat sur 0,9 s en `sine-in` (au plus ≈ 60°/s, de plus en plus
  lent jusqu'à la fin ; décision 15) ; caméra du décollage jamais sous l'avion ;
  inclinaison fixe pendant le décollage (`steady_tilt`) ; inclinaison du glissement
  mélangée régulièrement. Durée (1,2 s), pic de vitesse, hauteur inchangés ; maquette
  (`GO.pitch`, `compose`, `setCamera`) à jour. Reste : en portrait, l'horizon monte
  encore un peu (≈ 3 % de l'image sur 0,7 s) quand le champ revient (le zoom lui-même).
- 2026-12-13 — **Pause franchie.** L'utilisateur valide le départ (piqué corrigé) et les
  choix 31 à 37. Il retire les crédits de l'écran titre : ils iront dans les réglages,
  plus tard (décision 38). T5 commence.
- 2026-12-13 — **T5 fait.** Menu pause (« Reprendre », « Rejouer », « Menu ») à la
  place de la pause simple de C12 ; compte à rebours 3-2-1-« Go ! » sous le voile qui
  se lève ; abandon de la partie dans les règles (`Command::Abandon`, testé) ; écran
  de fin (score, distance, pièces qui défilent ; « Rejouer », « Menu ») ; HUD qui part
  à la fin ; « Nouveautés » à la place de « Crédits » sur le titre : `CHANGELOG.md` lu
  tel quel (natif sur disque, web par `fetch`, servi et copié par Vite), analysé une
  fois, replié, défilant à la molette et au doigt, version du dernier tag git ;
  crédit de Titan One dans le pied de page web ; maquette `?screen=news`. Choix 39 à
  47 à confirmer. Pièges : un lot de 1024 quads ne tient pas tout le journal en texte
  à contour (d'où le texte plat et seules les lignes visibles) ; les vues d'un
  `std::string` déplacé ne survivent pas (tampon dans un `unique_ptr`) ; clang-tidy
  veut des virgules finales dans les listes d'initialisation sur plusieurs lignes.
  Pas encore vu à l'écran dans le jeu (aucune capture native) : à regarder avec
  `just dev` et `just web`. Reste pour T6 : réglages avec l'utilisateur (durées,
  molette, couleurs des nouveautés), `docs/GUIDE-INTERFACE.md` (écrans, transitions,
  ajouter un écran).
- 2026-12-13 — **Texte des nouveautés plus petit** (demande de l'utilisateur) : tailles
  propres à l'écran (`MENU_STYLE.news.text` : 16, 20, 14 ; interligne 1,4 ; puces 6 + 8),
  maquette `?screen=news` à jour. Plus de lignes visibles à la fois : liste bornée à
  560 points de haut, sinon un écran haut à l'échelle 1,6 en dessinait ≈ 940 quads
  (plus le titre qui part, au-delà de 1024). Au pire ≈ 490 quads, ≈ 620 avec le titre.
- 2026-12-13 — **T5 jouée** par l'utilisateur : tout est bon, aucun réglage demandé.
- 2026-12-13 — **T6 fait** (documentation seulement) : `docs/GUIDE-INTERFACE.md`
  complété (§4 « Les menus » : écrans et touches, enchaînement `view::Flow` /
  `app::GameFlow` / `app::Interface`, transitions et leurs durées, réglages et crédits
  pour plus tard ; nouvel écran de menu pas à pas ; pièges du lot) ; Interfaces relues
  de bout en bout (crédits → nouveautés, `route` et `hud_presence` à leur forme de T5,
  « Rejouer » et « Menu » par `Abandon`). `just check web` vert ; smoke non lancé (à la
  demande de l'utilisateur). **Encore marqués « à confirmer »** : 22 et 23 (T2 ; 23
  dépassé depuis T5), 24 à 26 (modèle de la piste), 27 à 30 (décollage, joué et validé
  dans les faits le 2026-12-13), 39 à 47 (T5, jouée sans remarque). C13 reste « En
  cours » : la clôture se fait avec l'utilisateur.
- 2026-12-13 — **Terminé** (version 0.17.0). L'utilisateur valide l'ensemble et toutes
  les décisions encore à confirmer (22 à 30, 39 à 47). Smoke non lancé, à sa demande.
