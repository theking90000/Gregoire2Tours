# C25 — Power-ups

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J3 | C11 (pièces, ramassage), C10 (jets), C07 (tronçons, case `*`), C12 (HUD, place des jauges), C18 (effets), C22 (atelier des modèles) |

## Objectif

Mettre des **bonus** sur le parcours. Quand le chantier est fini :

- de temps en temps, un objet coloré qui tourne dans une bulle lumineuse attend dans
  un couloir ; en passant dessus, l'avion le prend (pop, étincelles) ;
- cinq bonus existent, chacun avec son modèle et son effet visible :
  **postcombustion**, **aimant**, **score ×2**, **super-saut**, **bouclier** ;
- pendant qu'un bonus agit, son icône est affichée sous le bouton pause avec une
  jauge qui se vide ; plusieurs bonus différents peuvent agir en même temps ;
- on le **sent** : les pièces volent vers l'avion (aimant), le score affiche « ×2 »,
  les sauts montent jusqu'aux toits, une bulle protège l'avion, la postcombustion
  l'envoie au-dessus de tout.

Les **objets rares** (jeton de relance, boîte surprise) ne sont pas dans ce
chantier : voir « Hors périmètre » et la question 1.

## Périmètre

**Dans le périmètre :**
- les **modèles 3D** des cinq bonus et de leur bulle, inventés, dans l'atelier (C22),
  catégorie `pickup` (créée par C11), vus dans la vue couloirs autour de l'avion ;
- la **place des bonus dans le monde** : cases `*` des tronçons (réservées par C07),
  choix de celles qui portent vraiment un bonus et de quel bonus, à partir de la seed ;
  vérifiées par `world-check` ;
- les **règles** : ramassage, minuterie de chaque bonus, effets sur les pièces, le
  score, le saut, les chocs, les jets ; table des durées par niveau (6 niveaux, seul
  le niveau 1 sert) ;
- l'**affichage** : bonus qui tournent, ramassage, effet visible de chaque bonus sur
  l'avion ou les pièces, jauges dans le HUD ;
- une **option de debug** pour démarrer une partie avec un bonus donné (essais) ;
- le réglage avec l'utilisateur (fréquence, durées, tailles).

**Hors périmètre** (et chantier qui s'en charge) :
- jeton de relance, boîte surprise (C14 et C15 : ils supposent une réserve gardée
  d'une partie à l'autre et l'écran de fin) ;
- l'achat des niveaux 2 à 6 (C14, C15) ;
- les sons (C17) ;
- les missions qui multiplient le score (C15).

## Décisions de conception

Validées par l'utilisateur le 2026-12-13.

1. **Même découpage que les pièces** (C11, décision 1) : le monde dit **où** sont les
   bonus, les règles disent lesquels sont pris et ce qu'ils font, la vue les dessine.
   Ainsi tout se teste sans rendu et une partie rejouée donne le même résultat.
2. **Les bonus s'écrivent dans les tronçons** (`*` sur une case, déjà lu par le jeu)
   comme **emplacements possibles**, mis par l'auteur là où la route est sûre
   (respirations, routes bonus, jamais juste avant un passage difficile). Le générateur
   n'en **allume** qu'une partie, pour tenir la fréquence (décision 3), et tire le bonus
   à partir de la seed (jamais deux fois de suite le même). Un emplacement écrit ne
   garantit donc pas un bonus, mais un bonus n'apparaît jamais ailleurs.
3. **Fréquence réglable, mesurée en temps de vol**. L'utilisateur trouve peut-être
   « toutes les 20 à 30 s » trop fréquent. **Proposition : un premier bonus vers 20 s,
   puis un toutes les 30 à 45 s en moyenne**, à régler en jouant (T6). Le réglage est
   une valeur des données, pas du code.
4. **Durées par niveau dans une table** (6 niveaux, données) ; C25 n'utilise que le
   niveau 1. Reprendre le même bonus **remet sa durée au maximum** (pas de cumul).
   Plusieurs bonus **différents** agissent en même temps.

   | Bonus | Modèle | Effet | Durée niveau 1 (→ 6) |
   |---|---|---|---|
   | Postcombustion | tuyère et flamme, orange | décision 9 | 6 s (→ 12) |
   | Aimant | aimant en U, rouge et blanc | prend les pièces des trois couloirs ; elles volent vers l'avion | 10 s (→ 20) |
   | Score ×2 | un « 2 » en volume, violet | double le multiplicateur du score (le HUD affiche « ×2 ») ; les pièces ne doublent pas | 10 s (→ 20) |
   | Super-saut | flèche vers le haut à ailettes, verte | sauts plus hauts et plus longs : les toits deviennent accessibles d'un saut | 10 s (→ 20) |
   | Bouclier | écu, bleu | décision 8 | 1 choc, au plus 15 s (→ 30) |

5. **Style commun** : chaque bonus est un objet coloré d'environ **10 m** (la pièce
   fait 8 m), dans une **bulle ou un anneau lumineux**, qui tourne et flotte. La couleur
   dit le bonus avant même la forme, à 200-275 m/s. Ramassage : pop et étincelles,
   comme une pièce mais plus gros (outils de C18 : `anim::burst_spark`, particules).
6. **Ramassage par un volume autour de l'avion**, comme les pièces (C11, décision 4),
   même règles : pas pendant un crash ni pendant la capture par les jets.
7. **Points d'accroche déjà prêts** (C11) : `rules::coin_pickup` est le seul endroit
   qui donne le volume et la valeur d'une prise (l'aimant élargit le volume aux trois
   couloirs) ; `Score::multiplier` porte le ×2 ; l'aimant marque une pièce
   « attirée » pour que la vue la fasse voler vers l'avion au lieu d'un pop sur place.
8. **Bouclier** : une bulle bleue autour de l'avion. Il absorbe **un** choc :
   - un **heurt** (frottement, choc latéral) : pas de ralentissement, et il ne compte
     pas pour les jets (ils ne viennent pas) ;
   - un **crash** de face : l'avion traverse l'obstacle, invulnérable une seconde.

   La bulle éclate (effet), le bouclier s'arrête. S'il n'a rien absorbé, il s'arrête au
   bout de sa durée.
9. **Postcombustion** : flamme à la tuyère, l'avion **monte au-dessus de tout**
   (≈ +260 m, au-dessus des tours plafonnées à +220 m par C07), **vole seul** (les
   gestes changent seulement de couloir), il est **invulnérable**, et des **pièces en
   ligne** l'attendent là-haut. Les jets, s'ils sont là, décrochent (la fenêtre des
   heurts est effacée). À la fin, il **redescend** sur le sol porteur avec une seconde
   d'invulnérabilité, pour ne jamais atterrir dans un obstacle. C'est le bonus le plus
   délicat : il a sa propre tâche et sa propre pause (T5).
10. **HUD** : une icône par bonus actif sous le bouton pause, avec un **anneau qui se
    vide** ; elle clignote dans les 2 dernières secondes. La place réservée par C12 a
    3 cases : elle passe à 5 (les cinq bonus peuvent agir ensemble).
11. **Option de debug** (C19) : `--bonus=<nom>` (et `?bonus=` sur le web) démarre
    chaque partie avec ce bonus, pour l'essayer sans le chercher.
12. **Un anneau, pas une bulle ; un modèle à part** (T1, 2026-12-13 ; **validé par
    l'utilisateur le 2026-12-13**). Le rendu du monde n'a pas de transparence (`lit.glsl` : maillages
    opaques ; seuls l'interface et les lignes de debug mélangent) : une bulle pleine
    cacherait l'objet. D'où un **anneau** blanc et bleu glacier de 14 m, face à la
    caméra, avec quatre petites étincelles, qui encadre le bonus (10 m) ; la lueur
    viendra en T4 comme pour les pièces (`emphasis.z`). C'est **un modèle commun**
    (`pickup.halo`), pas une partie de chaque bonus : le jeu fait tourner le bonus
    dedans pendant que l'anneau reste face à la caméra (toujours un cercle entier), et
    un seul modèle sert aux cinq. Les deux se placent par leur centre.
13. **Style « jouet » brillant** (retouche de style demandée par l'utilisateur le
    2026-12-13, d'après des icônes de power-ups d'un runner mobile connu : le style
    seulement, nos objets restent inventés). **Style, aimant, score ×2, super-saut et
    bouclier validés par l'utilisateur le 2026-12-13** ; la postcombustion, retouchée
    ensuite (réacteur de jouet à grosse flamme), **validée aussi le 2026-12-13**.
    Volumes ronds, gonflés et trapus (biseaux, sections rondes), couleurs saturées en
    trois tons peints selon l'orientation de chaque face (clair dessus, ton de base vers
    la caméra, plus foncé et chaud sur les côtés et dessous), reflets blancs peints sur
    les matières brillantes, détails simples (cerclages, lèvre et collerette chromées,
    étoile en relief). Chaque objet remplit son anneau (≈ 9 à 10,4 m dans un anneau de
    14 m). Postcombustion : petit réacteur de jouet droit, tuyère vers le bas (corps
    rond orange en deux tons, cerclages chromés, prise d'air ronde sombre sur le dessus),
    d'où sort une grosse flamme plus large que lui, en trois couches qui ressortent
    l'une de l'autre (rouge orangé, orange, cœur jaune clair), en deux lames croisées
    pour se lire de tous les côtés ; la flamme garde le même ton de tous les côtés (elle
    luit). Deux versions écartées : une tuyère en tonneau inclinée (« toupie »,
    « carotte »), une goutte de flamme sous une cloche.
    Aimant : U à section ronde, rouge, pôles chromés un peu plus gros. Score ×2 : badge
    rond violet gonflé, « ×2 » crème épais en relief sur chaque face, chacun lisible de
    son côté (pas d'étoile jaune : c'est l'icône du jeu de référence). Super-saut :
    grosse flèche verte arrondie sur un ressort vert anis à spires épaisses, sur un
    socle chromé (pas de chaussure). Bouclier : écu bleu bombé dans un épais liseré
    clair, étoile claire en relief. Couleurs tenues loin de l'or des pièces, du corail
    et de l'ambre des obstacles et du cyan des flèches d'esquive. (Première version,
    remplacée : plaques plates découpées, 50 à 132 triangles.)
14. **La postcombustion attend T5** (T2, 2026-12-13, **validée par l'utilisateur le 2026-12-13**) : elle est dans toutes les tables
    (`PowerUp`, durées, couleurs, modèle), mais le monde ne la tire pas : la liste des
    bonus tirés est une donnée (`powerUps.kinds` de `difficulty.json`) ; T5 n'aura qu'à
    l'y ajouter. `--bonus=afterburner` est refusé d'ici là (sans effet, elle tromperait
    l'essai). **Levée par T5** : elle est tirée comme les autres et `--bonus=afterburner`
    est accepté.
15. **Fréquence en deux valeurs** (T2, 2026-12-13, **validée par l'utilisateur le 2026-12-13**) : `first` est le moment à partir
    duquel le premier emplacement est allumé, `gap` l'écart tiré avant le suivant ; s'y
    ajoute l'attente du prochain emplacement écrit. Pour un premier bonus vers 20 s et
    un toutes les 30 à 45 s (décision 3), les données disent `first` 8 s et `gap` 22 à
    34 s (mesuré : 19 s, puis 39 s en moyenne). À régler en jouant (T6).
16. **Le ×2 compte mètre par mètre** (T3, 2026-12-13, **validée par l'utilisateur le 2026-12-13**) : le score cumule les points de chaque mètre au multiplicateur du
    moment ; les mètres volés avant le ×2 gardent leur valeur, ceux volés pendant
    restent doublés après. Les pièces ne sont pas doublées.
17. **Bouclier** (T3, 2026-12-13, **validée par l'utilisateur le 2026-12-13**) : il absorbe le
    premier heurt (côté, mur) ou choc de face (obstacle, mât) et casse ; l'avion
    traverse ce qu'il a touché et reste intouchable 1 s (le temps de sortir de
    l'obstacle). Le crash de debug (`--crash-at`) passe à travers.
18. **Aimant** (T3, 2026-12-13, **validée par l'utilisateur le 2026-12-13**) : un volume de
    ±110 m en x (les trois couloirs depuis n'importe lequel), jusqu'à 52 m au-dessus
    (les pièces d'un toit vues du sol) et 90 m devant. Toutes les pièces qu'il prend en
    plus du ramassage normal volent vers l'avion en 0,25 s.
19. **Super-saut** (T3, 2026-12-13, **validée par l'utilisateur le 2026-12-13**) : hauteur
    ×1,6, temps en l'air ×1,25 (assez pour monter sur un toit depuis le sol). Il ne
    change qu'au sol : un saut garde la gravité de son décollage, même si le bonus
    finit en l'air.
20. **Jauges du HUD : une horloge** (T4, revu le 2026-12-13 après le retour de
    l'utilisateur, « pas de petits tirets » ; **validée par l'utilisateur le 2026-12-13**) : la
    pastille ronde (44 points) est un disque plein qui se vide comme une horloge ou un
    camembert. La part restante, un secteur proportionnel au temps qui reste, garde
    les couleurs du modèle ; la part écoulée, bleu nuit à 55 %, grandit dans le sens
    des aiguilles d'une montre depuis midi (plein à 100 %). Liseré blanc, contour
    sombre et ombre comme les autres pastilles ; par-dessus, un symbole blanc simple
    (aimant : un U épais ouvert vers le haut, les deux pôles
    séparés par une coupure, `ui::Icon::Magnet`, depuis le 2026-12-13 ; avant, un U
    renversé qui se lisait « n » ; ×2 : le texte ; super-saut : une flèche vers le haut ;
    bouclier : une étoile ; postcombustion : une flamme en goutte, cœur évidé,
    `ui::Icon::Flame`, depuis T5 ; avant, un avion). Les 2 dernières secondes, elle
    clignote. Les bonus actifs prennent les premières cases, dans l'ordre de
    `world::PowerUp`. Nouvelle forme de l'interface pour cela : `ui::Batch::pie`
    (`QuadKind::Pie` dans `ui.glsl`). Pour la capture, `--bonus=` prend aussi une
    liste (`--bonus=magnet,double,shield`).
21. **Effet du bouclier : une bulle d'énergie** (T4, revu le 2026-12-13 après le retour
    de l'utilisateur, « l'anneau autour de l'avion est ultra moche » ; **validée par l'utilisateur le 2026-12-13**). Le moteur n'avait aucune transparence dans le monde (particules,
    vent et traînées sont opaques ; seules les lignes de debug mélangent) : d'où un petit
    programme `bubble` dans `shaders/lit.glsl`, un seul dessin par image, sans ombre ni
    brouillard, après le ciel. Un carré face à la caméra, avancé vers elle de son rayon
    (la bulle passe toujours devant l'avion) et dimensionné au contour réel de la
    sphère ; le fragment calcule la sphère : bord lumineux bleu clair (effet de bord,
    `pow(1 - n·v, 2,6)`), centre presque invisible, fine ligne claire au contour, petit
    reflet en haut à gauche, ondes qui partent du centre et miroitement qui tourne sur
    le bord ; mélange prémultiplié, en partie additif. Rayon 28 m (envergure 46 m),
    centre 3 m sous celui de l'avion (la dérive est haute), courbée avec le monde. Elle
    respire (±2,5 % du rayon), clignote ses 2 dernières secondes (opacité 0,25) ;
    cassée, elle gonfle ×1,6 et s'efface en 0,25 s pendant que 28 éclats bleus
    (`upload_shard`) partent en étoile autour d'elle en tournoyant. Variantes
    essayées : rayon 33 m (déborde de l'écran), quad avancé sans correction de taille
    (bulle géante), bord blanc (peu lisible sur le ciel pâle), éclats en cône vers la
    caméra (énormes au premier plan). Retenue : bord bleu, rayon 28 m, éclats en étoile.
22. **Un choc pardonné est un heurt léger** (ajout demandé par l'utilisateur le
    2026-12-13, hors périmètre initial, touche une règle de C06 : sa décision 31 ;
    **validée par l'utilisateur le 2026-12-13**). Un contact de face tenu moins de `grace_time`
    puis évité (« late input ») était entièrement pardonné ; il compte maintenant
    comme un heurt latéral : ralentissement, il compte pour les chasseurs (deux dans
    la fenêtre finissent la partie), secousse du heurt de C18 (celle des heurts sans
    paroi). Le bouclier l'absorbe comme un heurt (en pratique il l'absorbe dès le
    contact de face : l'avion n'est jamais retenu). World-check et les validateurs ne
    dépendent pas de cette règle (ils vérifient la géométrie et les pièces, sans les
    règles de la partie).
23. **Postcombustion : le vol** (T5, 2026-12-13, **validée par l'utilisateur le 2026-12-13** : vitesse ×3 et difficulté qui suit la distance gardées).
    L'avion monte en 1,3 s (courbe douce, depuis où il est : un saut, un plongeon ou un
    toit sont quittés) jusqu'à 260 m (son centre, au-dessus du sol de la grille), y vole
    le temps du bonus (6 s au niveau 1), puis redescend en 1,1 s sur le sol porteur de
    son couloir (suivi s'il change pendant la descente). Là-haut, sauter et plonger ne
    font rien ; les changements de couloir restent. La simulation ne teste aucune
    collision pendant tout ce vol (montée, croisière, descente) : il passe au-dessus de
    tout, et à travers ce qu'il croise en montant ou en descendant. Invulnérable de la
    prise jusqu'à 1 s après l'atterrissage (`landing_grace`) : ce qu'il touche en
    arrivant (un obstacle sous lui), il le traverse, comme avec le bouclier.
    **Vitesse ×3** (retour de l'utilisateur du 2026-12-13 : « 2×, 3× plus vite, ou
    encore plus » ; **valeur exacte à confirmer par l'utilisateur**) : là-haut, l'avion
    vole `PowerUpRules::soar_speed` fois plus vite (3 par défaut). Le gain monte avec la
    montée et retombe avec la descente, sur la même courbe douce
    (`sim::Flight::soar_share`) : il atterrit à sa vitesse d'avant, jamais d'à-coup. Pour
    régler : `soar_speed` dans `PowerUpRules` (`g2t/rules/game.hpp`). Effets de bord :
    - **Score** : il compte la distance, donc ×3 pendant le bonus (environ +12 s de
      points au niveau 1). C'est voulu : il va plus loin.
    - **Progression du monde** (**choix à confirmer par l'utilisateur**) : le monde
      planifie ses blocs selon la distance (temps prévu à la vitesse normale). Une
      postcombustion le fait donc avancer d'environ 10 s de plus que le temps joué
      (mesuré : ≈ 19,5 s prévues pour 10 s jouées à l'atterrissage). Après coup, les
      paliers de difficulté arrivent environ 10 s plus tôt, et la vitesse prévue par
      les blocs dépasse un peu celle de l'avion (≈ 10 % au début de partie, moins
      ensuite). C'est sans danger : un avion plus lent que prévu a plus de temps, et
      les tronçons sont validés de 150 à 275 m/s. Choix retenu : garder la distance (le
      plus simple, rien à recaler, aucun trou). Plus juste mais plus lourd (pour T6 si
      l'utilisateur le veut) : que le monde planifie les blocs à venir à la vitesse
      boostée, pour que la progression suive le temps joué. Rejeté : décaler le plan
      d'un coup (un trou de 2 km de rue vide sous l'avion).
    - **Fréquence des bonus** : elle est en temps prévu, donc avec ×3, environ 18 s
      prévues défilent en 6 s. Au plus un emplacement allumé passe dessous (écart
      minimal de 22 s). S'il est dans son couloir, l'avion le prend d'en haut, car le
      volume de capture n'a pas de limite vers le bas (vu en test : un bouclier pris
      d'en haut). Pas de pluie de bonus. Les pièces de son couloir au sol sont aussi
      prises d'en haut, comme avant le ×3. **Changé en T6** (décisions 28 et 29) :
      écart minimal de 12 s, donc un ou deux allumés passent dessous, et ils ne sont
      plus pris d'en haut, ni les pièces du sol.
    - **Monde** : à ×3 (600 à 825 m/s, 10 à 14 m par pas), les blocs sont toujours
      posés au-delà de ce qui est dessiné (1 700 m devant, brouillard à 1 200 m),
      sans allocation (test).
24. **Postcombustion : les pièces là-haut** (T5, 2026-12-13, **validée par
    l'utilisateur le 2026-12-13**). Des lignes de 6 pièces espacées de 120 m (40 m avant le ×3 :
    à 600 m/s, 2 places vides faisaient 0,13 s pour changer de couloir, qui en demande
    0,2 ; à 120 m, 0,3 à 0,4 s ; décision 23), chacune dans un couloir,
    2 places vides, puis la suivante dans un couloir voisin (gauche ou droite tiré de
    la graine, renvoyé par les bords) ; de la fin de la montée au début de la descente
    (environ 25 pièces au niveau 1). Il faut changer de couloir pour toutes les prendre.
    Valeur d'une pièce. Une valeur dans l'état des règles (`world::SkyCoins`, au plus
    128, calculées pièce par pièce, sans allocation) ; reprise pendant qu'elle agit :
    durée pleine et lignes prolongées.
25. **Postcombustion : les jets décrochent** (T5, 2026-12-13, **à confirmer par
    l'utilisateur**) : à la prise, si les jets arrivent ou sont là, le dernier heurt
    est reculé d'une fenêtre (`bump_window`) : ils repartent aussitôt, et un heurt
    suivant ne finit pas la partie. Le nombre de heurts de la partie ne change pas.
26. **Postcombustion : caméra et effets** (T5, 2026-12-13, **validée par
    l'utilisateur le 2026-12-13**). La caméra de course cadre l'avion comme s'il roulait à sa
    hauteur, avec un ressort plus raide (7 Hz au lieu de 2,2) pendant la montée, la
    croisière et la descente : à 2,2 Hz, l'avion sortait de l'image en descendant. Une
    flamme à chaque réacteur : une bouffée de 6 boules toutes les 0,03 s, 0,2 s de
    vie, blanc puis jaune puis orange, qui suit l'avion (particules de C18) ; les
    traînées des ailes (C18) pendant la montée et la descente. Essayé : des boules de
    4,2 m jusqu'au rouge (lu comme une explosion) ; retenu : 3,4 m, sans rouge. Avec
    le ×3 (décision 23), la sensation de vitesse suit le gain : le champ de vision
    s'ouvre de 7° de plus (`RunnerCameraSettings::boost_fov`, en plus des 8° de la
    vitesse), les lignes de vent passent de 28 à 48 au plus
    (`WindLinesSettings::boosted_count`), allongées par la vitesse elle-même, et la
    flamme sort 1,5 fois plus vite (`PowerUpLook::flame_stretch`), donc plus longue.
27. **Rien ne dépasse le vol de la postcombustion** (T5, 2026-12-13) : world-check
    mesure le plus haut sommet des pièces posées dans les couloirs (ailes comprises),
    sur toutes ses graines : 225,2 m (`tower.obstacle`), sous le ventre de l'avion
    (253,5 m). La ligne `afterburner:` de son résumé le dit ; au-dessus, il échoue.

28. **Fréquence : un bonus toutes les 22 s environ** (T6, 2026-12-14, demandé par
    l'utilisateur le 2026-12-13 : « ≈ un toutes les 20 à 25 s, sans longue attente » ;
    **validé par l'utilisateur le 2026-12-14**). Deux moyens :
    - **Emplacements** : un `*` dans 9 familles de plus (26 sur 53 ; 26 sur les 44
      qui ne sont pas `intense`) : `crane-and-mast` (à gauche, après la flèche : le
      couloir de droite, vide, garde sa variante décalée), `helicopters-slalom`,
      `climb-roofs`, `foothold-roofs`, `roofs-slalom`, `scaffold-slalom`,
      `bridge-slalom`, `helicopter-switchbacks` (sur le couloir de sortie de la
      dernière rangée, après l'obstacle) et `stairs-roofs` (un de chaque côté du mât
      du toit central, pour rester symétrique : sinon son miroir serait un tronçon de
      plus ; un seul des deux est allumé). Les 18 autres familles calmes ou soutenues
      n'ont **aucune case libre sûre** : toutes leurs cases libres sont juste avant
      un obstacle de leur couloir, ou dans un couloir extérieur vide (variante
      décalée), ou portent des pièces. **Pas fait** (contenu validé en C11) :
      remplacer des pièces par un `*` (par exemple la dernière case d'une file sur
      un toit, `twin-ramps-mast`, `water-tank-roofs`, `stairs-side`,
      `roofs-or-carriers`, `skybridge-roofs`, `scaffold-roofs`) ; possible si
      l'utilisateur trouve encore les attentes trop longues.
    - **Réglages** : `first` 5 s, `gap` 12 à 18 s (au lieu de 8 et 22 à 34).
      Plus courts que les 10 s et 15 à 25 s proposés : s'y ajoute l'attente du
      prochain emplacement écrit (≈ 7 s en moyenne), et le résultat mesuré est
      dans la cible : premier bonus vers 8 s, puis un toutes les 22 à 23 s
      (`world-check`, voir le journal). Avec 15 à 25 s, l'écart mesuré était de
      27 s. Avec `first` 6, le premier passait à 14 s : peu d'emplacements au tout
      début (présentations des grues, passerelles).
29. **Postcombustion : là-haut, seulement les pièces du ciel** (T6, 2026-12-14,
    demandé par l'utilisateur le 2026-12-13 ; **validé par l'utilisateur le
    2026-12-14**). Pendant tout le vol de la postcombustion (montée, croisière,
    descente : `sim::Soar`), les volumes de capture des pièces, de l'aimant et des
    bonus ne descendent qu'à 30 m sous le centre de l'avion
    (`PowerUpRules::soar_reach`, la hauteur d'un saut au-dessus d'une ligne de
    pièces), au lieu de « sans limite » : là-haut il ne prend que les pièces du
    ciel. Au début de la montée et à la fin de la descente, il prend encore ce qu'il
    frôle près du sol. Conséquence : reprendre une postcombustion pendant qu'elle
    agit (décision 24) n'arrive plus qu'au tout début de la montée (rare) ; le
    mécanisme reste et son test garde une portée jusqu'au sol.
30. **Aimant et postcombustion ensemble : l'aimant attire les pièces du ciel** (T7,
    **validé par l'utilisateur le 2026-12-14**). Pendant le vol de la postcombustion,
    si l'aimant agit, son volume (±110 m en x, jusqu'à +52 m, 90 m devant, borné sous
    l'avion par `soar_reach` comme avant) prend aussi les pièces du ciel des trois
    couloirs ; celles qu'il prend seul volent vers l'avion comme au sol
    (`SkyCoins::Taking::attracted`). Les pièces et bonus du sol restent hors de portée
    là-haut (décision 29, inchangée). Réponses de l'utilisateur aux autres questions de
    T7 : la progression du monde qui suit la distance sous postcombustion (décision 23)
    est **gardée**, ainsi que les ombres des bonus et de leur anneau.
31. **Sous le ×2, le multiplicateur bat** (T7, demandé par l'utilisateur le
    2026-12-14 ; **corrigé par l'utilisateur le 2026-12-14** : le multiplicateur, pas
    le score) : tant que le ×2 agit, le « ×N » à côté de l'étoile, dans la pilule du
    score, grossit et rapetisse en boucle, avec la pulsation de « Touchez pour jouer »
    de l'écran titre (même courbe, un sinus, même amplitude ±6 % et même rythme 1,1 s :
    `kMenuStyle.tap_to_play.pulse`, par `view::beat`). Il bat autour de son propre
    centre : il ne pousse ni l'étoile ni le score, et reste dans sa pilule. Son petit
    saut quand la valeur change (C12) s'y multiplie. La pulsation arrive et repart en
    douceur (`HudTuning::double_half_life`, 0,1 s) : à la fin du ×2, il revient à sa
    taille sans à-coup. Le score garde sa taille.

## Interfaces

API publiques créées ou modifiées par ce chantier. Tenue à jour au fil des tâches.

- **Modèles** (T1, `tools/assets/models.mjs`, catégorie `pickup`, tous biomes, non
  indispensables, sans boîte de collision : le ramassage se fait par un volume, décision
  6) : `pickup.afterburner`, `pickup.magnet`, `pickup.double`, `pickup.super-jump`,
  `pickup.shield` (famille `power-up`, réglage `kind` : `afterburner`, `magnet`,
  `double`, `jump`, `shield` ; `size` 10 (échelle), `gloss` pour les reflets), et `pickup.halo` (famille `power-up-halo` : `size` 14 m, `tube`, `sides`,
  `sparkles`, `sparkleSize`). Tous posés sur y = 0 : **placer bonus et anneau par leur
  centre** (≈ 5 m et 7 m au-dessus de leur base). Faces des badges vers ±z ; le « ×2 »
  est en relief sur chaque face, lisible de son côté.

  | Modèle | Triangles | Taille (l × h × p, m) |
  |---|---|---|
  | `pickup.afterburner` | 498 | 7,1 × 10,6 × 7,1 |
  | `pickup.magnet` | 480 | 9,8 × 9,9 × 3,7 |
  | `pickup.double` | 482 | 10,4 × 10,4 × 3,5 |
  | `pickup.super-jump` | 472 | 8,7 × 10,3 × 5,7 |
  | `pickup.shield` | 424 | 9,6 × 10,0 × 4,5 |
  | `pickup.halo` | 256 | 14 × 14 × 0,9 |

- **Palette** (groupe `pickups`, `tools/assets/modeling/palette.mjs`) : des matières à
  trois tons, `<matière>`, `<matière>.light`, `<matière>.dark`, pour `afterburner`,
  `chrome`, `flame`, `blaze`, `ember`, `intake`, `magnet`, `double`, `glyph`, `superjump`, `spring`,
  `shield`, `rim` ; `gloss` (reflets) ; `halo`, `halo.shade` (anneau). La famille peint
  chaque face avec une matière, puis `shade()` choisit le ton selon son orientation.
- **Bibliothèque** : nouvelle forme `tube(path, { radius, sides, color, ends, up })`
  (`tools/assets/modeling/shapes.mjs`, avec ses tests) : une barre ronde le long d'un
  chemin de points (aimant, ressort).
- **Vue couloirs** (`tools/gallery/lanes.js`) : cases « Bonus » et « Anneau lumineux »,
  bouton « Vue des bonus » (`#powerups`), `?fold` replie le panneau (captures) ; les
  cinq à la hauteur de roulage, avant le premier obstacle, une pièce à côté de la
  postcombustion ; rotation 1 tour/s et flottement des pièces, l'anneau ne tourne pas.

- **Bonus dans le monde** (T2, `game/world/include/g2t/world/power_ups.hpp`,
  `world.hpp`, `src/world.cpp`) :
  - `PowerUp` (`Afterburner`, `Magnet`, `Double`, `SuperJump`, `Shield` : l'ordre des
    tables et du HUD), `kPowerUpCount`, ensemble `PowerUps` (`power_up_bit`,
    `kAllPowerUps`), noms `name(PowerUp)` / `parse_power_up` (`afterburner`, `magnet`,
    `double`, `super-jump`, `shield`), modèles `power_up_model(PowerUp)` et
    `kPowerUpHalo`.
  - `PowerUpSettings` (`WorldSettings::power_ups`, lu dans `difficulty.json`, clé
    facultative `powerUps` : `{"first": 5, "gap": [12, 18], "kinds": [...]}` depuis T6,
    `{"first": 8, "gap": [22, 34]}` avant) : le premier
    emplacement atteint après `first` secondes de vol prévu est allumé, puis le premier
    après un écart tiré dans `[gap_min, gap_max]` ; `kinds` : les bonus tirés (sans la
    postcombustion jusqu'à T5, décision 14). Avec l'attente du prochain emplacement
    écrit, cela donne (`world-check`, 2 000 seeds) un premier bonus vers **19 s** et un
    **toutes les 39 s** en moyenne (de 23 à 80 s) en T2 ; en T6 (décision 28), un
    premier vers **8 s** et un **toutes les 22 à 23 s** (mesures dans le journal).
  - `PowerUpSpot` (`centre` : où passe le centre de l'avion, à hauteur de vol ; `kind`,
    `lit`, `lane`, `row`, `time` prévu depuis la remise à zéro), `PowerUpRef` (`block` =
    rang, `index`). Placés avec les pièces de leur bloc, en mémoire fixe
    (`kMaxBlockPowerUps` 6, `Block::power_up_spots()`, `dropped_power_ups`) : au milieu
    du tronçon libre de la case, de l'instant où l'avion roule à nouveau jusqu'à
    `CoinSettings::clearance` avant la manœuvre suivante du couloir
    (`LaneMoves::line_end(row, false)`). Allumés (`World::light_power_ups`) dans l'ordre
    où l'avion les atteint : `place_next` place désormais les pièces de la dernière
    rangée du bloc précédent **avant** celles du nouveau bloc (même résultat pour les
    pièces). Tirage : `mix64(mix64(seed, 0xC25), allumés)`, indépendant des tirages du
    monde (le monde d'une seed ne change pas).
  - `World::for_each_power_up(from, to, visit(PowerUpRef, const PowerUpSpot&))` (les
    allumés seulement), `World::power_up(PowerUpRef)` (nul si le bloc est recyclé).
  - `TakenPowerUps` (pour l'état des règles, lu par la vue) : les 8 dernières prises
    (`Taking` : `power_up`, `kind`, `time`), `contains`, `take`, `for_each_recent`,
    `clear`. Trivialement copiable.
  - Lecture des tronçons : `*` refusé sur une case occupée (« a power-up waits in a free
    cell only »).
- **Validateur** (T2, `feasibility.hpp`) : `check_coins` vole aussi chaque emplacement,
  allumé ou non, comme une pièce d'une ligne (`CoinRun::power_up`, départ 0,2 s avant,
  rien touché jusqu'à `clearance` après) ; un emplacement sans place est un problème
  (« a power-up at … m: … ») ; `CoinCheck::power_ups` (emplacements), `CoinCheck::lit`
  (instants des allumés). `world-check` : `powerUps` par tronçon, `seeds.powerUps`
  (`places`, `lit`, `meanFirst`, `meanGap`, `leastGap`, `mostGap` ; depuis T6,
  `gap90` et `gap99` : l'écart que 9 et 99 écarts sur 100 ne dépassent pas, et
  `mostGapSeed`, `mostGapAt` : la seed et l'instant de fin du plus long, pour aller
  le voir) et une ligne `power-ups:` en fin de sortie.
- **Tronçons** (T2) : 17 familles ont un emplacement (un chacune, tronçons `calm` et
  `steady`, sur le couloir qui évite l'obstacle ou après lui) : `breather-ramp`,
  `crane-over-roofs`, `high-step`, `skybridge-trial`, `scaffold-trial`, `scaffold-sides`,
  `scaffold-gate`, `skybridge-or-roofs`, `stairs-over-the-site`, `towers-under-bridges`,
  `roofs-site-dive`, `crane-alone`, `crane-past-tower`, `ramp-trial`,
  `low-scaffold-pair`, `low-scaffold-masts`, `high-scaffold-pair`. Pas dans
  `crane-and-mast` (le couloir libre aurait supprimé sa variante décalée). Règle
  d'écriture : `docs/GUIDE-TRONCONS.md` §2 et §4 (règle 12), mesures §7.
  **T6** : 9 familles de plus (26 en tout, décision 28) : `crane-and-mast` (à
  gauche), `helicopters-slalom`, `climb-roofs`, `foothold-roofs`, `roofs-slalom`,
  `scaffold-slalom`, `bridge-slalom`, `helicopter-switchbacks`, `stairs-roofs` (deux,
  symétriques) ; toujours 104 tronçons.

- **Règles** (T3, `g2t/rules/game.hpp`) :
  - `PowerUpRules` (`RulesSettings::power_ups`) : `durations` (un tableau par bonus,
    6 niveaux, `kPowerUpLevels`), `level` (1), `duration(PowerUp)` ; `capture` (±16 m
    en x, sans limite dessous, +14 m dessus, −25 à +27 m en z : un bonus fait 10 m ;
    depuis T6, `power_up_capture(settings, soar)` le donne, borné pendant la
    postcombustion) ;
    `magnet` (volume des pièces sous aimant : ±110 m en x, les trois couloirs depuis
    n'importe lequel, jusqu'à +52 m (les pièces d'un toit vu du sol), +90 m devant) ;
    `multiplier` (2) ; `super_jump` (`sim::JumpBoost` : hauteur ×1,6, temps ×1,25) ;
    `shield_grace` (1 s) ; `start` (l'option `--bonus=`).
  - `GameState::power_ups` (`PowerUpTimes` : secondes restantes par bonus, sur le temps
    joué), `acts(PowerUp)`, `taken_power_ups` (`world::TakenPowerUps`),
    `untouchable_until` et `shield_broke` (bouclier), `jump_boosted`.
  - Ramassage dans `Game::collect` (après les pièces, même balayage
    `world::captures`, en vol seulement) ; reprendre un bonus qui agit lui rend sa
    durée pleine. `run_power_ups` décompte chaque pas, puis applique : multiplicateur
    du score, sauts de la simulation (changés au sol seulement : un saut garde la
    gravité de son décollage).
  - `CoinPickup::attract` : le volume de l'aimant ; une pièce prise par lui seul est
    `TakenCoins::Taking::attracted` (la vue la fait voler vers l'avion).
  - `Score` cumule les points mètre par mètre (`earned`, `fly_to`) : le ×2 ne compte
    que pour les mètres volés pendant qu'il agit (avant, `points()` multipliait toute
    la distance).
  - Bouclier (`Game::absorbed`) : un heurt (côté, mur, heurt de debug) ou un choc de
    face casse le bouclier : pas de heurt compté (ni ralentissement ni jets), l'avion
    traverse (comme `--invincible`) et reste intouchable `shield_grace` ; le crash de
    debug (`--crash-at`) n'est pas absorbé.
  - `sim::JumpBoost`, `Simulation::boost_jump`, `jump_boost()`, `flying()` (réglages
    du vol en cours : les sauts multipliés).
  - Tests `tests/rules/power_ups_tests.cpp` (préfixe `power-ups:`) : prise dans son
    couloir, manquée d'un autre, durée qui s'écoule ; reprise = durée pleine ; deux
    ensemble ; aimant (trois couloirs, pièces attirées) ; ×2 (score doublé pendant, les
    pièces non) ; super-saut (×1,6 en haut, ×1,25 en l'air, un toit atteint du sol,
    jamais sans) ; bouclier contre un heurt puis contre un crash ; partie rejouée =
    mêmes bonus, sans allocation.

- **Affichage** (T4) :
  - `view::PowerUpLook` (`g2t/view/scene_view.hpp`) : rotation et flottement, lueurs
    (bonus 0,3 ; anneau 0,6), éclatement, étincelles, pièces attirées
    (`attract_time`, `attract_scale`), bulle du bouclier (rayon, couleur, bord,
    ondes, respiration, clignotement, éclatement, éclats).
  - `gfx::Bubble` (`FrameParams::bubble`, rayon 0 : aucune) : une bulle d'énergie,
    programme `bubble` de `shaders/lit.glsl`, dessinée par `SceneRenderer::draw`
    après le ciel, en un appel. Code dans `game/view/src/scene_power_ups.cpp`
    (`SceneView::add_power_ups`, `add_shield`).
  - `FrameContext::taken_power_ups`, `shield_left`, `shield_broke` (donnés par l'app).
  - `HudFrame::power_ups` et `durations` (secondes restantes et durées pleines, dans
    l'ordre de `world::PowerUp`) ; `Hud::draw_power_ups`. Style : `powerUps` de
    `tools/ui/style.mjs` (`slots` 5, `face` avec `spent`, `symbol`, `blink`, `kinds`),
    reflété dans `ui_style.hpp`. L'horloge : `ui::Batch::pie(centre, diamètre, part,
    ui::PieStyle)`.
  - Option `--bonus=<nom>[,<nom>…]` (natif, `Options::bonus`) et `?bonus=` (web) :
    `RulesSettings::power_ups.start` (`world::PowerUps`, un bit par bonus), pris au
    départ de chaque partie ; `afterburner` accepté depuis T5.

- **Postcombustion** (T5) :
  - Simulation : `sim::Soar` (`None`, `Rise`, `Cruise`, `Fall`) et `Flight::soar`,
    `soar_from`, `soar_progress` ; `Flight::soar_up` / `soar_down` ;
    `FlightSettings::soar_height` (260 m), `soar_rise_time` (1,3 s), `soar_fall_time`
    (1,1 s), `soar_ease`. `Simulation::soar_up` / `soar_down` ; pas de collision tant
    que l'avion n'a pas reposé sur son sol. Monté, `Up` et `Down` sont refusés.
  - Monde : `world::SkyCoins` (`g2t/world/power_ups.hpp`) : lignes de pièces en
    altitude, calculées par indice (`count`, `lane`, `z`, `centre`, `taken`, `take`,
    `extend_to`, `for_each_recent`), copiable telle quelle ; depuis T7,
    `for_each_between(from, to, visit(index, centre))` : celles non prises d'une
    tranche de z, couloirs suivis ligne par ligne (règles à chaque pas, vue à chaque
    image).
    `take(index, time, attracted)` et `Taking::attracted` (T7, décision 30) : prise
    par l'aimant seul, la vue la fait voler vers l'avion.
  - Règles : `PowerUpRules::landing_grace` (1 s), `soar_speed` (×3, appliqué au pas
    de la simulation selon `Flight::soar_share`), `sky_coin_spacing` (120 m) ;
    `soar_reach` (T6, 30 m : pendant tout le vol de la postcombustion, `sim::Soar`
    autre que `None`, les volumes des pièces, de l'aimant et des bonus ne descendent
    pas plus bas sous l'avion ; décision 29) : `coin_pickup(state, settings, soar)`
    (troisième argument facultatif, `sim::Soar::None` par défaut) et
    `power_up_capture(settings, soar)`, appelés par `Game::collect` avec le vol en
    cours ;
    `GameState::sky_coins` ; `Game::soar` (à la prise : montée, intouchable jusqu'à
    l'atterrissage plus `landing_grace`, pièces, jets qui décrochent) ; la fin du temps
    fait redescendre (`run_power_ups`) ; `collect_sky_coins` après les pièces.
  - Vue : `FrameContext::afterburner_left`, `sky_coins` ; `PowerUpLook::nozzle`,
    `flame_period`, `flame`, `flame_colors`, `flame_glow` ;
    `SceneView::add_afterburner` ; pièces là-haut dans `add_coins` ;
    `RunnerCameraSettings::soar_frequency` et `RunnerCamera::update(…, soaring)` ;
    gain : `RunnerCameraSettings::boost_fov` (le facteur de vitesse de la caméra va
    au-delà de 1 jusqu'à 2), `WindLinesSettings::boosted_count`, `add_wind(…, boost)`,
    `PowerUpLook::flame_stretch`.
    HUD : `ui::Icon::Flame`.
  - Battement (T7, décision 31) : `view::beat(clock, MenuStyle::Pulse)` et
    `beat_clock` (`g2t/view/ui_bricks.hpp`), partagés par « Touchez pour jouer » et le
    « ×N » sous le ×2 ; `HudTuning::double_half_life`.
  - Données : `afterburner` dans `powerUps.kinds` de `difficulty.json`.
  - World-check : ligne `afterburner:` (le plus haut sommet dans les couloirs, sous le
    ventre de l'avion à `soar_height`).
  - Tests `power-ups:` : montée, croisière et descente ; gestes là-haut ;
    invulnérable puis atterrissage dans un mât sans heurt ; pièces en lignes, toutes
    prises en suivant les lignes ; jets qui décrochent ; reprise pendant qu'elle agit ;
    partie rejouée = même résultat, sans allocation ; vitesse ×3 là-haut, montée et
    descente sans à-coup, retour à la vitesse normale ; monde posé hors de vue à ×3,
    sans allocation, avance du plan mesurée ; là-haut, seulement les pièces du ciel,
    ni pièces ni bonus du sol, avec et sans l'aimant, puis ceux du sol à nouveau une
    fois redescendu (T6).

## Tâches

Chaque tâche tient dans une session et laisse le dépôt compilable, testé et jouable.

- [x] T1 — **Modèles** des cinq bonus et de la bulle dans l'atelier (catégorie
  `pickup`, catalogue) ; dans la vue couloirs, les cinq posés autour de l'avion, avec
  le décor et une pièce pour comparer. *(critère : visibles dans la galerie ;
  captures)*
- ⏸ Pause : validation des modèles par l'utilisateur. **Validé le 2026-12-13** (style
  « jouet », anneau commun, cinq modèles).
- [x] T2 — **Bonus dans le monde** : emplacements `*` ajoutés aux tronçons sûrs, règle
  d'écriture dans `GUIDE-TRONCONS.md` ; le générateur allume les emplacements selon la
  fréquence et tire le bonus (seed) ; `world-check` vérifie qu'ils sont attrapables et
  montre l'écart moyen entre deux bonus dans son rapport. *(critère : `just world-check`
  vert, mêmes bonus pour une même seed)*
- [x] T3 — **Règles** de l'aimant, du ×2, du super-saut et du bouclier : ramassage,
  minuteries, table des durées, effets. Tests : chaque effet, reprise d'un même bonus,
  deux bonus ensemble, bouclier contre un heurt puis contre un crash, partie rejouée =
  même résultat. *(critère : tests verts)*
- [x] T4 — **Affichage** des quatre : bonus qui tournent, ramassage, pièces qui volent
  vers l'avion, « ×2 », anneau du bouclier (décision 21), jauges du HUD ; option `--bonus`.
  *(critère : visible dans `just dev` ; captures)*
- ⏸ Pause : validation par l'utilisateur (il joue avec les quatre premiers bonus). **Validé le 2026-12-13**
  (les quatre bonus, la bulle du bouclier, les jauges en horloge, le heurt léger ;
  décisions 14 à 22).
- [x] T5 — **Postcombustion** : règles (montée, vol seul, invulnérable, jets qui
  décrochent, descente protégée), pièces en altitude, flamme et caméra ; tests.
  *(critère : tests verts ; visible dans `just dev`)*
- ⏸ Pause : validation par l'utilisateur (il essaie la postcombustion). **Validé le
  2026-12-13** (vitesse ×3 comprise).
- [x] T6 — **Réglages et documentation** : fréquence, durées, tailles ajustées avec
  l'utilisateur ; Interfaces ; AGENT.md si un outil réutilisable est ajouté.
  **À faire en T6, demandé par l'utilisateur le 2026-12-13** (pas avant) :
  - **plus de bonus visibles** : objectif ≈ un bonus toutes les 20 à 25 s de vol, sans
    longue attente (mesuré : premier vers 20 s, puis ≈ 40 s en moyenne, jusqu'à 107 s) ;
    deux moyens, les deux à faire : (a) **ajouter des emplacements `*`** dans beaucoup
    plus de tronçons sûrs (règle de `GUIDE-TRONCONS.md`), (b) **raccourcir les réglages**
    de `powerUps` (`difficulty.json`) : premier bonus vers 10 s, écart ≈ 15 à 25 s ;
    vérifier avec `world-check` (écart moyen et pire écart) ;
  - **pendant la postcombustion, ne ramasser que les pièces du ciel** : ni les pièces ni
    les bonus du sol de son couloir, 250 m plus bas (aujourd'hui le volume de capture
    n'a pas de limite vers le bas).

  Fait le 2026-12-14 (décisions 28 et 29) ; durées et tailles inchangées.
- ⏸ Pause : l'utilisateur joue pour juger la fréquence. **Validé le 2026-12-14.**
- [x] T7 — **Relecture qualité** par un sous-agent neuf, qui n'a pas écrit le code :
  respect d'AGENT.md, zéro allocation par image, coût sur téléphone (dessins), solidité
  pour la boutique (niveaux 2 à 6) ; corrections, puis rapport. *Faite le 2026-12-14
  (journal).*
- ⏸ Pause : validation finale par l'utilisateur. **Validé le 2026-12-14.**

Découpage des sous-agents : un pour T1 (modèles), un autre pour T2 à T6 (code), un
troisième, neuf, pour T7.

## Critères de fin

- Des bonus apparaissent régulièrement, toujours sur une route praticable, jamais
  juste avant un passage difficile.
- Chacun des cinq se reconnaît de loin et fait ce qu'il annonce, de façon visible.
- Les jauges du HUD montrent ce qui agit et ce qu'il reste.
- Le jeu reste fluide sur téléphone.

## Risques et questions ouvertes

1. **Objets rares** (jeton de relance, boîte surprise) : hors de C25, avec
   la sauvegarde (C14) et la boutique (C15) ; validé par l'utilisateur le 2026-12-13.
2. **Fréquence** : un bonus toutes les 30 à 45 s, est-ce trop rare ? Réglé en T6
   (décision 28) : un toutes les 22 s environ ; reste à juger en jouant.
3. **Postcombustion et monde** : vérifier qu'aucun décor ou obstacle ne dépasse
   l'altitude de vol, dans tous les tronçons (C07 plafonne les tours à +220 m).
4. **Super-saut** : un saut plus long peut atterrir sur un obstacle que le saut normal
   évitait. Le validateur ne le vérifie pas (le bonus n'ajoute que des choix) ; à
   surveiller en jouant.
5. **Lisibilité** : un bonus de 10 m devant un obstacle peut le masquer ; les
   emplacements sont choisis loin des obstacles (décision 2).

## Journal

- 2026-12-13 — Fiche écrite par le chef de projet (Brouillon). L'utilisateur a validé
  les cinq bonus ; la fréquence reste à décider en jouant.
- 2026-12-13 — Fiche validée par l'utilisateur (décisions 1 à 11, objets rares hors
  de C25) : Planifié.
- 2026-12-13 — Chantier démarré (statut `En cours`) : T1, modèles des cinq bonus et
  de leur bulle.
- 2026-12-13 — **T1 faite** (modèles, vue couloirs). Famille `power-up` (cinq
  `kind`) et `power-up-halo`, six modèles `pickup.*` (tableau dans « Interfaces »),
  50 à 256 triangles, 20 rôles de palette. Vue couloirs : les cinq dans leur anneau
  autour de l'avion, avec décor, pièce à côté, bouton « Vue des bonus ». Captures
  (Chrome sans écran, `?still&fold`) : vue de jeu en paysage et en portrait, vue des
  bonus en paysage et en portrait, cartes de la galerie (dans `build/captures/c25-t1/`) ;
  `just check` passe. Décisions 12 (anneau à part,
  pas de bulle) et 13 (formes, couleurs) **à confirmer par l'utilisateur**. **Pièges** :
  les rôles de palette n'ont qu'un point (`magnet.side`, pas `powerup.magnet.side` :
  test « palette is well-formed ») ; une postcombustion en goutte avait la silhouette
  de l'écu, une flèche aux larges ailettes celle d'un sapin ; un « 2 » extrudé se lit à
  l'envers depuis la caméra s'il n'est pas retourné en x. Le blanc de l'anneau paraît
  gris à l'ombre : la lueur de T4 devrait le relever. **Reste** : ⏸ validation des
  modèles par l'utilisateur (formes, couleurs, anneau, taille), puis T2.
- 2026-12-13 — **T1, retouche de style demandée par l'utilisateur** (icônes de jeu
  mobile, cartoon, épais et joyeux ; le style d'un runner connu, pas ses objets). Les
  cinq bonus sont refaits avec les mêmes identifiants (décision 13 mise à jour) :
  volumes ronds et gonflés, trois tons par matière selon l'orientation des faces,
  reflets peints, cerclages chromés ; 336 à 482 triangles (≈ 50 à 130 avant), chacun
  remplit son anneau (le « 2 » et la flèche étaient trop petits). Nouvelle forme
  `tube` dans la bibliothèque (avec tests). Palette des bonus refaite (matières à trois
  tons). Anneau inchangé. Captures refaites aux mêmes chemins, plus une vue rapprochée
  tournée de 40° (`lanes-powerups-turned.png`). **Pièges** : un tube ou un tour qui
  n'est pas incliné ne montre pas sa rotation ; une tuyère en tonneau ressemblait à un
  gland, d'où la cloche et la flamme en goutte allongée ; la flamme peinte dans un seul
  jaune paraissait orange sur ses flancs (ton foncé), d'où un `flame.dark` jaune chaud.
  La postcombustion reste le bonus le moins évident de loin. **Reste** : ⏸ validation
  des modèles par l'utilisateur, puis T2.
- 2026-12-13 — **Validation de l'utilisateur** : score ×2, bouclier, aimant et
  super-saut validés tels quels, ainsi que l'anneau commun et le style « jouet »
  (décisions 12 et 13) ; ces quatre modèles ne bougent plus. **Retouche de la
  postcombustion** (elle se lisait comme une toupie ou une carotte) : petit réacteur de
  jouet droit, tuyère vers le bas, prise d'air sombre dessus, grosse flamme en trois
  couches (rouge orangé, orange, cœur jaune clair) en deux lames croisées, plus large
  que le corps ; 498 triangles, 7,1 × 10,6 m. Nouvelles matières `ember` et `intake`,
  `flame` et `blaze` éclaircis ; les matières de flamme gardent leur ton de face sur
  tous les côtés (`shade()`). Les quatre modèles validés sont identiques à l'octet près.
  Captures refaites, plus `afterburner-close.png`. **Reste** : ⏸ validation de la
  postcombustion par l'utilisateur, puis T2.
- 2026-12-13 — Postcombustion validée par l'utilisateur : les cinq modèles et l'anneau
  sont validés, fin de la pause après T1. Suite : T2 à T4 (code), nouveau sous-agent.
- 2026-12-13 — T2 à T4 démarrées (nouveau sous-agent, code) : bonus dans le monde, règles
  et affichage de l'aimant, du score ×2, du super-saut et du bouclier ; arrêt à la pause
  qui suit T4.
- 2026-12-13 — **T2 faite** (bonus dans le monde). `world/power_ups.hpp` (`PowerUp`,
  `PowerUpSettings`, `PowerUpSpot`, `PowerUpRef`, `TakenPowerUps`), emplacements `*`
  placés avec les pièces et allumés selon la fréquence (en secondes de vol prévu),
  tirés de la seed sans deux fois le même ; clé `powerUps` de `difficulty.json` ;
  emplacements dans 17 familles ; `world-check` les vole et donne la fréquence (2 000
  seeds : premier à 20 s en moyenne, puis un toutes les 39 s, de 22 à 107 s) ;
  `just check world` passe. Décisions 14 (postcombustion pas tirée avant T5) et 15
  (fréquence en deux valeurs) **à confirmer par l'utilisateur**. **Pièges** : un `*`
  dans un couloir extérieur vide supprime la variante décalée (`crane-and-mast` : 103
  tronçons au lieu de 104, retiré) ; avec peu d'emplacements au début de partie,
  `first` 20 donnait un premier bonus à 37 s : `first` vaut 8 ; `std::ranges::find`
  sur un `std::array` ne rend pas un pointeur avec la bibliothèque d'Emscripten.
- 2026-12-13 — **T3 faite** (règles). `PowerUpRules` (durées par niveau, volumes,
  ×2, super-saut, bouclier), temps restants dans `GameState`, ramassage après les
  pièces, aimant (`CoinPickup::attract`, pièces `attracted`), score cumulé mètre par
  mètre, `sim::JumpBoost`, bouclier (`Game::absorbed`) ; 9 tests ; `just check` passe.
  **Pièges** : l'ancien `Score::points()` multipliait toute la distance (un ×2
  aurait doublé le passé, puis l'aurait repris) ; sous l'aimant, les pièces de son
  propre couloir sont prises plus loin devant (90 m) et volent aussi vers l'avion ; un
  toit derrière un tronçon de test se termine vite (raccord) : on vérifie que l'avion
  y a roulé, pas qu'il y est encore.
- 2026-12-13 — **T4 faite** (affichage), arrêt à la pause avant T5. Bonus qui tourne
  et flotte dans son anneau face à la caméra, lueurs, éclatement et étincelles ;
  pièces attirées qui volent vers l'avion ; anneau du bouclier autour de l'avion
  (clignote, éclate) ; jauges du HUD (5 cases) ; `--bonus=` / `?bonus=`. Captures
  vérifiées (bouclier, aimant). `just check` et `just check web` passent.
  **Reste** : T5 (postcombustion : la jauge, la couleur et le symbole existent déjà ;
  l'ajouter à `powerUps.kinds` de `difficulty.json` et lever le refus de
  `--bonus=afterburner`), T6, T7. **Pièges** : les anneaux de tirets débordent de la
  pastille : l'écart entre cases passe de 8 à 18 points ; la vue ne connaît pas les
  règles : l'app passe temps restants et durées (`HudFrame`, `FrameContext`).
  Décisions 16 à 21 à confirmer en jouant.
- 2026-12-13 — **Retours de l'utilisateur sur T4**, trois corrections : bouclier
  refait en bulle d'énergie (programme `bubble` de `lit.glsl`, décision 21), jauges
  en horloge (`ui::Batch::pie`, décision 20, `--bonus=` en liste), choc pardonné =
  heurt léger (décision 22, règle de C06). **Pièges** : un carré avancé vers la caméra
  doit être rétréci au contour réel de la sphère, sinon la bulle grossit ; la bulle
  doit suivre la courbure du monde (`gfx::bent`), sinon elle flotte au-dessus de
  l'avion ; l'avion retenu reste un poil avant la face (269,999 m) : un test qui
  « avance jusqu'au contact » doit viser un peu avant.
- 2026-12-13 — Décisions 14 à 22 et la pause après T4 **validées par l'utilisateur**.
  Jauge de l'aimant refaite en vrai U (ouvert vers le haut, pôles coupés).
- 2026-12-13 — **T5 faite** (postcombustion), arrêt à la pause. Montée à 260 m, vol
  sans collision, gestes limités aux couloirs, descente sur le sol porteur et 1 s
  d'invulnérabilité ; pièces en lignes là-haut (`world::SkyCoins`) ; jets qui
  décrochent ; tirée par le monde, `--bonus=afterburner` ; flamme aux réacteurs,
  traînées, caméra raidie, jauge à flamme ; world-check vérifie que rien ne dépasse
  (225 m contre 253 m). 6 tests. `just check world` et `just check web` passent.
  **Pièges** : `--after=` compte le temps de vol (la postcombustion de `--bonus`
  finit vers 6 s) ; à 2,2 Hz le ressort de la caméra perd l'avion dans la descente
  (240 m en 1,1 s) ; de grosses boules rouges se lisent comme une explosion ; un mur
  de tours dans un tronçon de test arrête la boucle : les tests d'obstacle utilisent
  un mât. Décisions 23 à 26 à confirmer en jouant.
- 2026-12-13 — **Retour de l'utilisateur sur T5** : la postcombustion lui plaît, mais
  « beaucoup plus vite ». ×3 là-haut (`soar_speed`), amené et retiré en douceur
  avec la montée et la descente ; pièces espacées de 120 m ; champ de vision, vent et
  flamme suivent. Monde vérifié à ×3 (posé hors de vue, sans allocation). Choix à
  confirmer : la progression suit la distance (≈ +10 s par postcombustion, décision
  23). **Pièges** : les tests qui volent « pendant N secondes » par la distance ne
  marchent plus à ×3 : ceux de la postcombustion volent au temps joué (`fly_time`) ;
  le volume de capture sans limite vers le bas fait prendre d'en haut les bonus et
  les pièces de son couloir.
- 2026-12-13 — Postcombustion validée par l'utilisateur (×3, difficulté qui suit la
  distance gardée ; décisions 23, 24, 26). Notés pour T6, à faire plus tard : plus de
  bonus (emplacements `*` et réglages, ≈ un toutes les 20 à 25 s) et ramassage limité
  aux pièces du ciel pendant la postcombustion.
- 2026-12-14 — **T6 faite** (fréquence et ramassage pendant la postcombustion), arrêt
  à la pause : l'utilisateur joue pour juger la fréquence. **Plus de bonus**
  (décision 28) : un `*` dans 9 familles de plus (26 sur 53), réglages `first` 5,
  `gap` 12 à 18 ; `world-check` (2 000 seeds × 180 s) : avant, premier à 20,1 s,
  puis un toutes les 38,7 s (22,2 à 106,6 s) ; après, premier à **8,3 s**, puis un
  toutes les **22,6 s** (12,1 à 72,4 s ; 9 sur 10 en moins de 31,6 s, 99 sur 100 en
  moins de 44 s ; 36 188 emplacements volés au lieu de ≈ 24 800). `world-check`
  donne désormais aussi `gap90`, `gap99` et la seed et l'instant du plus long écart.
  **Là-haut, seulement les pièces du ciel** (décision 29) : `PowerUpRules::soar_reach`
  (30 m) borne les volumes de capture pendant le vol de la postcombustion ; un test.
  Durées et tailles inchangées. `just check world` passe (0 alerte, 0 seed bloquée,
  lint sans avertissement). **Reste** : ⏸ l'utilisateur juge la fréquence (et, s'il
  veut moins d'attentes longues, remplacer des pièces par des `*` dans les 18
  familles sans case libre sûre), puis T7. **Pièges** : `first` est très sensible
  au début de partie (5 → premier à 8 s, 6 → 14 s : peu d'emplacements dans les
  premiers tronçons) ; le pire écart vient de suites de tronçons sans emplacement
  (`intense` surtout), pas des réglages ; un tronçon symétrique qui reçoit un seul
  `*` gagne un miroir (d'où deux `*` dans `stairs-roofs`) ; une ligne de pièces
  dans la dernière rangée d'un tronçon de test est courte (sa case finit avec le
  tronçon) ; pendant la descente, à moins de 30 m du sol, l'avion prend encore pièces
  et bonus : un test du « seulement le ciel » s'arrête au début de la descente.
- 2026-12-14 — T6 **validée par l'utilisateur** (décisions 28 et 29 : réglages
  `first` 5 s, `gap` 12 à 18 s, 9 familles avec un `*`, capture limitée à 30 m sous
  l'avion en postcombustion). Pas de pièces remplacées par des `*` pour l'instant.
  **Reste** : T7, relecture qualité par un sous-agent neuf.
- 2026-12-14 — **T7 faite** (relecture qualité par un sous-agent neuf), arrêt à la
  pause finale. **Corrigé** (trois commits, sans rien changer au ressenti) :
  - bulle du bouclier : les phases des ondes et du miroitement sont calculées dans le
    vertex shader (précision pleine) ; le fragment, en demi-précision sur téléphone,
    ne tenait plus le temps de jeu qu'au quart de seconde après quelques minutes
    (ondes saccadées) ;
  - pièces du ciel : `SkyCoins::for_each_between` (couloirs suivis ligne par ligne).
    Les règles à chaque pas et la vue à chaque image parcouraient toutes les pièces,
    chacune refaisant le tirage de toutes les lignes d'avant (jusqu'à ≈ 1 300
    hachages par pas), et cela jusqu'à la fin de la partie ; mêmes pièces prises
    (test) ;
  - lignes de vent : un `boosted_count` plus petit que `count` bouclait (u32) ;
  - tests : les cinq jauges du HUD sans allocation ; postcombustion aux six niveaux à
    275 m/s : pièces du ciel sous `SkyCoins::kMax` (≈ 56 au niveau 6) et lignes
    jusqu'au début de la descente ;
  - commentaire du symbole de la postcombustion (une flamme, plus un avion).

  **Constats** : aucune allocation par image dans les règles, le monde, la vue et le
  HUD de C25 (tests d'allocation des règles, du HUD, du lot de l'interface) ; coût de
  dessin modeste : un appel instancié par modèle de bonus visible et un pour l'anneau
  (plus leurs ombres), étincelles, éclats, trois pour la flamme (≈ 120 boules de 20
  triangles, dans le budget des particules), un pour la bulle (un seul carré mélangé,
  ≈ 30 opérations par pixel). **Proposé, pas fait** (ressenti ou boutique, à décider) :
  - boutique (C15) : `PowerUpRules::level` est un seul niveau pour les cinq bonus (il
    en faudra un par bonus) ; seules les durées ont une table par niveau : portée de
    l'aimant, hauteur du super-saut, espacement des pièces du ciel n'en ont pas ;
    `SkyCoins::kRun`, `kGap` sont des constantes ; un niveau hors de 1 à 6 est ramené
    sans alerte ;
  - à durée plus longue, une postcombustion fait avancer le monde d'autant plus
    (≈ +10 s de progression au niveau 1, ≈ +22 s au niveau 6 : décision 23) et passe
    au-dessus d'un ou deux bonus de plus (décision 29) ;
  - sous l'aimant, les pièces du ciel ne sont pas attirées (volume normal là-haut) ;
  - les bonus et leur anneau projettent une ombre (deux appels de plus dans la passe
    d'ombre quand un bonus est en vue) : à garder ou non selon le rendu.
  **Pièges** : un `varying` en demi-précision ne tient pas un temps de jeu en
  secondes (passer des phases) ; une borne en z avant `world::captures` doit compter
  le déplacement du pas, d'où une marge d'un mètre.
- 2026-12-14 — **Réponses de l'utilisateur à la relecture** : aimant + postcombustion
  attire les pièces du ciel (décision 30, fait : règles, vue, un test : pièces des
  couloirs voisins prises en restant dans le sien, rien du sol, sans allocation) ;
  progression du monde sous postcombustion et ombres des bonus gardées.
- 2026-12-14 — **Le score bat sous le ×2** (décision 31, demandé par l'utilisateur) :
  la pulsation de « Touchez pour jouer » est sortie dans `view::beat` / `beat_clock`
  (l'écran titre s'en sert, même résultat) et le HUD l'applique au score tant que le
  ×2 agit, amenée et retirée en douceur ; test (bat de ±6 %, bord droit dans sa pilule,
  revient à sa taille sans à-coup) ; le test « sans allocation » du HUD a le ×2 actif.
  Pour le voir : `just dev --bonus=double`.
- 2026-12-14 — **Chantier terminé**, validé par l'utilisateur (relecture T7, aimant
  qui attire les pièces du ciel, score qui bat sous le ×2). Version 0.19.0.
- 2026-12-14 — **Correction de l'utilisateur** : sous le ×2, c'est le multiplicateur
  (« ×N ») qui bat, autour de son centre, son saut au changement de valeur compris ;
  le score reprend sa taille fixe (décision 31 corrigée, test du HUD adapté : « ×N »
  bat de ±6 % sans bouger son centre ni toucher le score, le score immobile, sans
  allocation). Pour le voir : `just dev --bonus=double`.
