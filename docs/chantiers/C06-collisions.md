# C06 — Collisions et règles de partie

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 | C05 (livré), C02 (boîtes de collision du catalogue) |

## Objectif

Transformer la démo en **partie** : les obstacles comptent enfin. Quand le chantier
est fini, dans `just dev` et `just web` :
- foncer **de face** dans un obstacle, c'est le **crash** : l'avion s'écrase, la
  partie s'arrête, la distance parcourue s'affiche dans le journal, un tap (ou
  Espace) relance une partie ;
- toucher un obstacle **de côté** en changeant de couloir (ou heurter la paroi au
  bord de la grille), c'est un **heurt** : l'avion rebondit vers son couloir de
  départ et ralentit un instant ; **deux heurts rapprochés** mettent fin à la partie ;
- un obstacle **bas** se saute, un obstacle **en hauteur** se passe en se baissant,
  un obstacle qui bouche le couloir s'évite en changeant de couloir ;
- les collisions sont **justes** : l'avion n'est jamais puni pour une aile qui frôle
  le couloir voisin, et un ordre donné un poil trop tard est pardonné ;
- on **règle ensemble la durée du saut et la vitesse** (C05, décision 40), maintenant
  qu'il y a de vrais obstacles à franchir.

## Périmètre

**Dans le périmètre :**
- **collisions** (`sim`, sans rendu, déterministes, testées) : boîte de l'avion,
  boîtes des obstacles, contact de face ou de côté, flanc des toits (sol porteur de
  C05) ;
- **règles de partie** (nouveau module `game/rules`) : états de la partie, heurts et
  crash, fenêtre des deux heurts, ralentissement, score minimal (distance),
  relance ;
- **tolérance d'entrée tardive** (déplacée de C05, décision 8 de C05) ;
- obstacles de la **démo** revus pour qu'on puisse tout essayer : à sauter, à éviter
  de côté, sous lequel se baisser (motif simple, provisoire jusqu'à C07) ;
- à l'écran : rebond au heurt, **crash simple** (l'avion pique et s'arrête), état
  « prêt » et « fin de partie » visibles sans interface (avion figé, journal) ;
- option de lancement **invincible** pour essayer sans perdre ;
- réglage du **saut et de la vitesse** avec les obstacles (C05, décision 40).

**Hors périmètre** (et chantier qui s'en charge) :
- le jet de chasse qui se rapproche après un heurt (C10) : C06 fournit les heurts
  et la règle des deux heurts ;
- génération du monde, vrais obstacles et vrais toits (C07, C08) ;
- difficulté et courbe de vitesse définitive (C09) ;
- affichage du score, écran de fin, menus, décollage (C12, C13) ;
- explosion, particules, ralenti au crash (C18) ;
- l'avion qui « gigote » en vol (backlog, roadmap §7) ;
- réglage en direct (C19).

## Décisions de conception

Validées par l'utilisateur le 2026-12-07, avec les précisions 11 à 13 ; les valeurs
chiffrées sont des points de départ.

1. **Collisions par boîtes, pas par cases.** L'avion bouge en continu (arc du saut,
   rampes, choc contre la paroi) : des boîtes suivent ce mouvement exactement, des
   cases « couloir × hauteur » tomberaient faux entre deux cases. Les boîtes des
   obstacles viennent du **catalogue** (`collision`, mesurées par les outils et
   réglables par modèle), passées à la simulation au démarrage : `sim` ne dépend pas
   des assets, et la règle « les collisions ne dépendent jamais du chargement » de
   C02 tient.
2. **La boîte de l'avion est indulgente** : le fuselage et le début des ailes
   seulement (largeur ~40 % d'un couloir, à régler), pas l'envergure entière. À 46 m,
   les ailes frôlent le couloir voisin (C05) : le joueur ne doit jamais perdre pour
   un bout d'aile. Réglée en données, visible dans la galerie.
3. **De face = crash, de côté = heurt.** Si l'avion entre dans l'obstacle par sa
   face avant (ou par-dessus / par-dessous), c'est un crash ; s'il y entre par le
   côté en changeant de couloir, c'est un heurt : il rebondit vers son couloir de
   départ (comme dans le genre). Le **flanc d'un toit** (changer de couloir vers un
   toit plus haut, C05 décision 32) est un heurt ; la **paroi** au bord de la grille
   aussi (déjà signalée par C05).
4. **Deux heurts en moins de ~8 s = fin de partie**, et un heurt **ralentit**
   l'avion (~−15 % de vitesse, retrouvée en ~2 s). Réglable en données ; C10 y
   accrochera le jet de chasse, qui recule après un vol propre.
5. **Tolérance d'entrée tardive : un court délai de grâce (~0,1 s).** Au contact de
   face, le crash est retenu un instant : si un ordre arrivé pendant ce délai sort
   l'avion de l'obstacle (changement de couloir, saut, baissé), pas de crash. Les
   ordres sont datés au toucher (C03), donc c'est déterministe. Plus simple et plus
   prévisible qu'un retour en arrière de la simulation.
6. **États de la partie dans `game/rules`** : prêt (l'avion attend, le premier ordre
   lance la partie) → en vol → crash (animation ~1,5 s) → fin (un tap ou Espace
   relance avec une nouvelle seed) ; pause par-dessus. `sim` reste la physique,
   `rules` décide de ce qui compte : c'est le découpage prévu par `AGENT.md`.
7. **Score minimal : la distance**, en mètres, écrite dans le journal à la fin de la
   partie (pas d'affichage à l'écran avant C12). **Conçu dès maintenant comme
   distance × multiplicateur** (précision de l'utilisateur) : le multiplicateur vaut
   1 pour l'instant ; les x2, x3… x30 (missions, C15) et les power-ups (C11)
   viendront s'y brancher sans changer le calcul.
8. **Obstacles de démo revus**, toujours provisoires jusqu'à C07, avec les modèles
   existants : un obstacle **bas** à sauter, un obstacle **en hauteur** (ballon
   placé pour qu'on passe dessous en se baissant), un obstacle qui **bouche le
   couloir** (immeuble). Ils servent à juger l'équité et à régler saut et vitesse.
9. **Option `--invincible`** (`?invincible` dans le navigateur) : les contacts sont
   comptés et visibles dans le journal, mais la partie ne s'arrête pas. Provisoire,
   en attendant les outils de debug (C19).
10. **Saut et vitesse réglés ensemble à la pause** (C05, décision 40), avec les
    obstacles de démo : on mesure ce que le saut permet de franchir à chaque
    vitesse.

### Précisions de l'utilisateur à la validation (2026-12-07)

L'utilisateur demande de **ne pas bâcler le modèle de collision** : il doit être
digne d'un jeu vidéo C++ de qualité, et la tolérance (décision 5) doit être
implémentée proprement. D'où :

11. **Une étape de conception d'abord, validée avant d'écrire le code** (T1) : une
    note dans cette fiche décrit le moteur de collisions et la tolérance (formes,
    algorithmes, API, ce qui est testé, limites), avec les choix comparés. Exigences
    de départ, à confirmer ou corriger par la note :
    - **phase large puis phase fine** : les obstacles sont rangés par couloir et le
      long de z (le monde défile, une fenêtre glissante autour de l'avion suffit,
      sans allocation) ; seuls les proches sont testés finement ;
    - **formes** : boîtes alignées sur les axes (AABB) dans le repère de l'obstacle,
      et **plusieurs boîtes par modèle** quand une seule boîte serait injuste (une
      grue = mât + flèche, un pont = tablier + piles) : le catalogue (C02) n'en a
      qu'une par variante aujourd'hui, la note dit comment l'étendre (format,
      outils, galerie) ; obstacles tournés d'un quart de tour gérés ;
    - **test balayé** (le mouvement de l'avion pendant le pas, pas seulement sa
      position finale) : à 240 m/s, l'avion avance de 2 m par pas ; le balayage
      donne aussi **la face touchée** (normale du contact), ce qui décide proprement
      « de face = crash, de côté = heurt » au lieu de deviner d'après l'enfoncement ;
    - **obstacles mobiles** prévus dans l'API (ballons qui dérivent, avions en sens
      inverse, trains : C08) même si la démo n'en a pas : vitesse relative ;
    - **précision loin de l'origine** : calculs dans un repère centré sur l'avion
      (positions `f64` converties en relatif, comme le rendu de C01) ;
    - **déterminisme** et zéro allocation par pas ; tout testé sans rendu.
12. **Tolérance d'entrée tardive conçue proprement** : la note compare au moins
    (a) un **contact en suspens** (le crash attend un court délai ; un ordre arrivé
    pendant ce délai qui dégage l'avion l'annule ; l'avion traverse un instant
    l'obstacle à l'écran) et (b) un **retour en arrière** (la simulation garde
    quelques états ; un ordre arrivé juste après un contact est rejoué un peu plus
    tôt, comme en jeu en réseau : pas de traversée visible, mais plus de mécanique).
    Elle recommande l'une des deux avec ses tests ; l'utilisateur tranche.
13. **Nouvelles catégories d'obstacles : C08**, chantier déjà prévu (« Catalogue
    d'obstacles » : ponts, câbles, bras de grue, viaducs et trains aériens,
    avions en sens inverse…, chacun validé type par type, avec ses modèles). C06
    n'utilise que les modèles existants pour la démo ; son moteur doit simplement
    être prêt à les accueillir (décision 11).

### Précisions en réalisation (T2, 2026-12-07)

14. **Le pont catalogue → simulation est dans `view`** (`view::collision_shapes`) et non
    dans `app` comme le disait la note : `view` est le seul module qui voit à la fois
    `assets` et `sim`, et la fonction se teste ainsi sur le vrai catalogue. *Validé.*
15. **Boîte de l'avion mesurée sur le modèle** : fuselage et moteurs, de 1,2 à 7,1 m
    au-dessus des roues ; le centre de l'avion (celui des bornes, dérive comprise) est à
    7,75 m, donc la boîte va de −6,55 à −0,65 m autour du centre, et non −4 à +2 m comme
    l'estimait la note. Conséquence : au sommet d'un saut depuis la rue, le dessous de
    l'avion est à 35,45 m, juste sous un toit de 36 m (1 m de marge comprise : le saut de
    côté sur le toit de démo passe de justesse, sinon c'est le flanc). À revoir au
    réglage (T5). *Validé* ; le saut plus haut de T5 (décision 27) donne de la marge.
16. **Catalogue en version 2** (le format de `collision` change) : `just assets`
    réécrit `catalog.json`, rien d'autre à migrer.

### Précisions en réalisation (T3, T4, 2026-12-07)

17. **En « prêt », le premier ordre lance la partie** : un déplacement (flèche,
    glissement) lance et s'applique aussitôt ; `Action` lance seulement ; la pause
    (perte de focus comprise) ne lance rien. *Validé.*
18. **La vue ne dépend pas de `rules`** (graphe §3 : `view → sim`) : l'app lui passe
    la progression du crash (`FrameContext::crash`). Pendant le crash et la fin, la
    simulation n'avance plus : l'avion plonge (nez bas, roulis, s'enfonce vers le sol)
    mais la caméra reste figée, sans secousse (elle suit le temps de jeu). Animation
    provisoire, les effets sont à C18.
19. **Une paroi peut renvoyer l'avion dans le flanc d'un obstacle** : ordre vers la
    paroi pendant qu'il est retenu contre une face → heurt de paroi, l'avion sort de
    la face, puis revient dans le flanc de l'obstacle → deuxième heurt, fin de partie
    (testé). *Validé, puis adouci par la décision 23.*
20. **Le jeu démarre quand le catalogue est chargé** : avant, les ordres sont
    ignorés (l'écran de chargement est encore là). La classe de l'app s'appelle
    désormais `App` (plus de collision de nom avec `rules::Game`).

### Retours du premier essai (pause avant T5, 2026-12-07)

Décisions 14 à 20 validées par l'utilisateur (dont 17 : le premier ordre lance la
partie et s'applique). Changements demandés pour T5 :

21. **Poser l'avion sur un obstacle bas** : retomber sur le dessus d'un obstacle bas
    (sauté trop tôt) ne crashe plus ; l'avion s'y pose et continue, comme sur le toit
    d'un train. Corrige la décision 4 (question 4 de la conception) : jugé trop injuste
    à l'essai.
22. **Dessus ou dessous d'un ballon (obstacle en hauteur) = heurt**, pas crash : seul
    le choc de face reste un crash.
23. **Cas sévère de la décision 19 adouci** : paroi puis flanc d'obstacle pendant la
    retenue ne comptent qu'**un seul heurt**.
24. **Plus vite, plus serré, saut plus long et plus énergique** : vitesse ~+30 %
    (départ et maximum), obstacles de démo ~2× plus serrés, saut qui couvre plus de
    distance et moins « mou » (montée plus vive, retombée plus franche). Option de
    lancement provisoire `--tempo 1|2|3` (`?tempo=` dans le navigateur) pour comparer
    trois réglages ; l'utilisateur choisit. Espacement définitif : C07, C09.
25. **Explosion au crash : C18**, pas C06 (l'utilisateur trouve l'animation de fin
    actuelle très insuffisante ; priorité de C18). La caméra figée au crash va aussi à
    C18.

### Précisions en réalisation (T5, 2026-12-07)

26. **Se poser sur un obstacle bas (21) : une surface « dessus » propre à l'avion**,
    pas le sol porteur. Le sol porteur (`Ground`) est par couloir entier et sans
    temps : un pylône fin y deviendrait un mur de toute la largeur du couloir, et un
    obstacle mobile (train, C08) n'y entre pas. À la place, un contact « dessus » avec
    une boîte **posée sur le sol** (son bas à moins de 1 m de la surface sous elle)
    pose l'avion : `Flight::perch` (`Perch` : hauteur, fin le long de z, étendue en x,
    vitesse de l'obstacle). L'avion y roule **boîte contre boîte** (le dessous de sa
    boîte sur le dessus), sans remonter de 11 m comme sur un toit (hauteur de roulage
    au-dessus du sol), ce qui aurait fait un rebond à l'atterrissage. Il en tombe par
    la gravité quand l'arrière de sa boîte dépasse la fin du dessus ou qu'il en sort
    de côté (changement de couloir) ; il peut y sauter ; il ne peut pas s'y baisser.
    Ensuite, le même chemin que le sol : `advance` prend le plus haut des deux.
    Contact `landed`, ni heurt ni crash. *Validé par l'utilisateur au deuxième essai.*
27. **Rythme (24) : tempo 1 retenu par l'utilisateur le 2026-12-07.** Trois réglages
    complets ont été comparés à l'essai (option provisoire `--tempo`, retirée
    depuis) ; le tempo 1 est devenu les valeurs par défaut de `FlightSettings`
    (vitesse, saut) et de `Lanes` (`jump_height` 27 m, `obstacle_spacing` 110 m, aussi
    dans `tools/assets/lanes.mjs`). Le saut monte plus haut qu'en C05 : plus de distance
    sans plus de flottement demande un arc plus haut sur des gravités plus fortes. Les
    trois, pour C09 (courbe de vitesse et espacement avec les vrais obstacles) et C19
    (réglages en direct) :

    | Tempo | Vitesse départ → max | Espacement | Saut : hauteur, durée (montée + chute) | Distance d'un saut (départ / max) |
    |---|---|---|---|---|
    | C05 (avant) | 130 → 240 m/s | 150 m | 24 m, 0,90 s (0,35 + 0,55) | 117 m / 216 m |
    | **1 (retenu)** | 150 → 275 m/s | 110 m | 27 m, 0,84 s (0,34 + 0,50) | 126 m / 231 m |
    | 2 | 170 → 312 m/s | 75 m | 30 m, 0,82 s (0,34 + 0,48) | 139 m / 256 m |
    | 3 | 195 → 360 m/s | 65 m | 33 m, 0,76 s (0,32 + 0,44) ; couloir en 0,18 s | 148 m / 274 m |

    Gravités au tempo 1 : montée 467 m/s², chute 216 m/s² (C05 : 392 et 159) : départ
    plus vif, retombée plus franche. *Validé.*
28. **Dessus et dessous d'un obstacle flottant (22)** : rebond physique
    (`Flight::bounce`, `FlightSettings::bounce_speed` 30 m/s, vers le haut sur un
    dessus, vers le bas sous un dessous) et heurt dans les règles. Sur un long dessus
    flottant, l'avion peut rebondir plusieurs fois : un seul heurt (décision 29).
29. **Un seul heurt pour une même bousculade (23)** : un heurt moins de
    `bump_merge` (0,6 s) après le précédent est le même ; chaque nouveau contact
    prolonge ce délai. Couvre la paroi puis le flanc, l'avion coincé entre paroi et
    bloc qui touche plusieurs fois le flanc, les rebonds sur un dessus flottant.
    *Validé.*
30. **Correction : heurt de côté loin de l'obstacle**. Le rebond d'un heurt sans
    changement de couloir visait une position fixe (½ impact) au lieu de s'éloigner
    de la position courante : après un choc contre la paroi, il ramenait l'avion dans
    le flanc, ce qui faisait un heurt à chaque pas.
31. **Ajout du 2026-12-13 (demandé par l'utilisateur, pendant C25) : un contact
    pardonné est un heurt léger.** Un contact de face tenu moins de `grace_time` puis
    dégagé n'est plus « rien » : il compte comme un heurt latéral (ralentissement,
    chasseurs, deux dans la fenêtre de heurts finissent la partie, secousse de C18) ;
    le bouclier de C25 l'absorbe comme un heurt. `forgiven` compte toujours ces
    contacts. Voir la décision 22 de la fiche
    [C25](C25-power-ups.md). *Validé par l'utilisateur le 2026-12-13.*

## Conception

Note de conception de T1 (2026-12-07), à valider avant d'écrire le code (pause ⏸).
Elle répond point par point à la décision 11 et compare les deux tolérances de la
décision 12. Les questions à trancher sont numérotées à la fin (Q1 à Q8).

### Vocabulaire

- **Boîte (AABB)** : un pavé droit dont les faces sont parallèles aux axes x, y, z,
  décrit par deux coins `min` et `max` (le type `Box` de `core` existe déjà). Tester
  si deux AABB se touchent revient à comparer six nombres : c'est le test le plus
  rapide et le plus fiable qui soit.
- **Repère de l'obstacle** : les coordonnées du modèle 3D tel qu'il sort des outils
  (base centrée sur l'origine, avant vers +z, C02). Le catalogue y mesure ses boîtes ;
  la simulation les déplace à la position de l'obstacle dans le monde.
- **Quart de tour** : rotation de 90°, 180° ou 270° autour de l'axe vertical. Une AABB
  tournée d'un quart de tour reste une AABB (on échange x et z) : c'est pour ça qu'on
  s'y limite.
- **Phase large / phase fine** : d'abord on élimine à très bas prix presque tous les
  obstacles (trop loin, autre couloir) ; ensuite on fait le calcul exact sur les
  quelques survivants.
- **Test balayé** : au lieu de regarder seulement où est l'avion à la fin du pas, on
  regarde tout le trajet qu'il a fait pendant le pas. Sinon un obstacle plus mince que
  ce trajet peut être « sauté » sans être vu (on parle d'effet tunnel).
- **Normale du contact** : la direction de la face touchée (avant, côté, dessus,
  dessous). C'est elle qui dit « de face » ou « de côté ».
- **Somme de Minkowski** : astuce classique : tester « la boîte de l'avion touche la
  boîte de l'obstacle » revient à tester « le **centre** de l'avion entre dans la
  boîte de l'obstacle **grossie** de la demi-taille de l'avion ». Un point qui se
  déplace en ligne droite contre une boîte : c'est un calcul de quelques lignes.
- **Pas** : un pas fixe de simulation, `kStep` = 1/60 s. *Correction de la fiche* : à
  240 m/s l'avion avance de **4 m par pas** (pas 2 m) ; face à un avion qui arrive en
  sens inverse (C08), la vitesse relative peut dépasser 400 m/s, soit ~7 m par pas.

### Vue d'ensemble

```
           monde (démo aujourd'hui, C07 demain)
             │  Ground::surface(couloir, z)       sol porteur (C05)
             │  Obstacles::gather(de, à, temps)   obstacles proches (nouveau)
             ▼
 ┌──────────────────────── sim (physique) ─────────────────────────┐
 │ Flight::advance  →  trajet de l'avion pendant le pas            │
 │ phase large : fenêtre en z + masque de couloirs                 │
 │ phase fine  : test balayé boîte contre boîtes → instant + face  │
 │ réponse physique : rebond (côté), retenue contre la face (face) │
 │ → State::contacts (ce qui s'est passé pendant ce pas)           │
 └──────────────────────────────────┬──────────────────────────────┘
                                    ▼
 ┌──────────────────── rules (ce qui compte) ──────────────────────┐
 │ états prêt / en vol / crash / fin, délai de grâce, heurts,      │
 │ fenêtre des deux heurts, ralentissement, score, invincible      │
 └─────────────────────────────────────────────────────────────────┘
```

Partage des rôles (décision 6) : `sim` dit **ce qui s'est passé** (« à tel instant,
l'avion a touché la face avant de tel obstacle ») et applique la physique qui en
découle (l'avion ne traverse pas un mur, il rebondit sur un côté). `rules` décide de
**ce que ça veut dire** (crash ou pas, heurt compté ou pas, fin de partie). Ainsi
l'option `--invincible`, le délai de grâce ou le jet de chasse (C10) ne touchent
jamais à la géométrie.

### 1. Phase large : où sont les obstacles proches

**Exigence** : obstacles rangés par couloir et le long de z, fenêtre glissante, zéro
allocation.

**Choix proposé** : la simulation ne **stocke pas** les obstacles. Comme pour le sol
porteur (`Ground`), le monde les lui **fournit à la demande** par une interface :

```cpp
// Le monde remplit `out` avec les obstacles dont la boîte touche [from, to] en z,
// à l'instant `time`, triés par identifiant ; renvoie leur nombre. Déterministe.
virtual usize gather(f64 from, f64 to, Seconds time, std::span<Obstacle> out) const noexcept = 0;
```

À chaque pas, la simulation demande la **fenêtre** qui va de l'arrière de l'avion à
son nez plus le trajet du pas (et la course maximale d'un obstacle mobile pendant ce
pas, quelques mètres) : une cinquantaine de mètres, donc **0 à 3 obstacles** avec
l'espacement actuel (un tous les 150 m). Le tableau `out` est sur la pile, de taille
fixe (`kMaxNearObstacles` = 32) : aucune allocation.

- **Le long de z** : c'est le monde qui sait trouver vite ses obstacles, parce qu'il
  les range déjà par tronçons le long de z (le décor de démo par blocs de 30 m, C07
  par tronçons recyclés, `AGENT.md` §6). La fenêtre glissante, c'est simplement
  `[distance − arrière, distance + avant + trajet]` qui avance avec l'avion.
- **Par couloir** : chaque obstacle porte un **masque de couloirs** (3 bits : quels
  couloirs sa boîte recouvre, calculé une fois à sa pose). L'avion a le sien (les
  couloirs que son trajet traverse). Si les deux masques ne se croisent pas, on passe
  à l'obstacle suivant sans calcul.

Pourquoi un masque plutôt que trois listes séparées (une par couloir) : un pont ou un
train qui couvre deux couloirs (C08) serait dupliqué dans deux listes, et il faudrait
dédoublonner. Un octet par obstacle suffit et reste exact. Une grille, un arbre de
boîtes (BVH) ou une table de hachage seraient démesurés : il y a au plus une poignée
d'obstacles près de l'avion.

**Avantage décisif pour la suite** : la simulation ne garde aucun état d'obstacle. Un
obstacle mobile a une position **calculée** à partir du temps (voir §5), donc
« rejouer » une partie (tests, replay) ne demande que la seed et les ordres, comme
aujourd'hui.

### 2. Formes : des boîtes dans le repère de l'obstacle

**L'obstacle placé** (donné par le monde) :

```cpp
struct Obstacle {
    ObstacleId  id;          // stable (tronçon, rang) : suivi d'un contact, journal
    ShapeId     shape;       // ses boîtes, dans la table des formes
    Vec3d       position;    // sa base dans le monde, à l'instant `epoch` (f64)
    QuarterTurn turn;        // 0, 1, 2 ou 3 quarts de tour autour de y
    Vec3        velocity{};  // m/s, nul pour un obstacle fixe (C08)
    Seconds     epoch = 0.0; // l'instant où il est à `position`
    u8          lanes = 0;   // masque des couloirs couverts (phase large)
};
```

**La table des formes** (`sim::ShapeTable`) : pour chaque modèle et variante, une à
huit boîtes dans le repère du modèle, plus leur boîte englobante (rejet rapide). Elle
est remplie **une fois au démarrage**, à partir du catalogue, par `app` (qui a le
droit de voir `assets` et `sim`) ; `sim` ne dépend toujours pas de `assets`, et les
collisions ne dépendent pas du chargement des modèles (règle de C02) : seul le
catalogue, déjà chargé avant le premier écran, est nécessaire. Capacité fixe
(`kMaxShapes` 128, `kMaxShapeBoxes` 512), tableaux simples : aucune allocation après
le démarrage. Les tests construisent leur propre table, sans catalogue.

Pour que le monde (et la démo dans `sim`) désignent un modèle, il leur faut
l'identifiant `AssetId` (« obstacle.crane ») ; il vit aujourd'hui dans `assets`. Je
propose de le **déplacer dans `core`** (c'est un simple hachage `constexpr` de
30 lignes, sans dépendance) : voir Q6.

**Plusieurs boîtes par modèle** (une grue = mât + flèche + contre-flèche, un pont =
tablier + piles). Évolution du catalogue :

| Où | Aujourd'hui | Proposé |
|---|---|---|
| `models.mjs` | `collision: { min, max }` (facultatif) | `collision: { min, max }` **ou** une liste `[{ min, max }, …]` (au plus 8) ; absent = les `bounds` |
| `catalog.json` | `"collision": { "min", "max" }` | toujours une **liste** `"collision": [{ "min", "max" }, …]`, écrite seulement si réglée |
| `catalog.cpp` / `catalog.hpp` | `Box collision` | `std::vector<Box> collision` (jamais vide : `[bounds]` par défaut) ; erreur claire si plus de 8 boîtes ou boîte vide |
| `catalog.mjs` | vérifie que la boîte tient dans le modèle | idem pour chaque boîte (avertit si une boîte dépasse) |
| galerie | « collision réglée » en texte | boîtes de collision **dessinées en fil de fer** (fiche du modèle et vue couloirs `/lanes.html`, en T4), boîte de l'avion comprise |

Compatibilité : aucun modèle actuel ne règle sa collision, et `catalog.json` est
toujours régénéré par `just assets` : rien à migrer. La forme courte « une seule
boîte » reste acceptée dans `models.mjs` pour le confort d'écriture.

**Quarts de tour** : `quarter_turned(box, turn)` échange et retourne x et z (exact,
sans trigonométrie). Un obstacle tourné d'un angle quelconque n'est **pas** pris en
charge (assertion) : le décor tourné librement (arbres) ne heurte jamais, et le monde
pose ses obstacles alignés sur la grille. Si C08 a un jour besoin d'un obstacle en
biais, on ajoutera des boîtes orientées (OBB), plus coûteuses : limite connue.

**La boîte de l'avion** (décision 2) : c'est la boîte de collision du modèle
`plane.airliner` **réglée dans le catalogue** (`collision` dans `models.mjs`). Elle
est donc en données, visible dans la galerie, et la simulation la reçoit comme les
autres (recentrée sur le centre de l'avion, que `Flight::x/y` désigne). Valeurs de
départ, par rapport au centre de l'avion (envergure 46,4 m, longueur 48 m, hauteur
15,5 m) :

| Axe | Valeurs | Ce qu'elle couvre |
|---|---|---|
| x | ±9 m (18 m, ~40 % d'un couloir) | fuselage et racine des ailes, moteurs compris ; pas les bouts d'aile |
| y | −4 m à +2 m | fuselage et moteurs ; ni la dérive ni le train |
| z | −20 m à +21 m | du nez au début de la queue |

Ces chiffres sont à mesurer sur le modèle dans la galerie en T2, puis à régler à la
pause. Ce qu'ils donnent avec la grille : un immeuble de 23 m de large dans le couloir
voisin laisse **25 m** de marge à la boîte (les ailes, elles, le frôlent : c'est
voulu) ; en vol normal la boîte va de 14 à 20 m de haut, baissé de 8 à 14 m, au
sommet d'un saut de 38 à 44 m.

### 3. Phase fine : le test balayé et la face touchée

Pour chaque obstacle retenu, et chacune de ses boîtes :

```
  vue de dessus, l'avion avance vers +z (vers le haut du schéma)

            ┌─────────────┐  ← boîte de l'obstacle grossie de la demi-taille
            │  ┌───────┐  │    de l'avion (Minkowski)
            │  │obstacle│ │
            │  └───────┘  │
            └──────▲──────┘
                   │ ← face d'entrée : avant (normale −z) → « de face »
                   │
                   ●  centre de l'avion au début du pas, trajet = segment
```

1. **Repère centré sur l'avion** : l'origine est la position de l'avion au début du
   pas (`Vec3d`). La position de l'obstacle (`f64`) est ramenée en `f32` relatif par
   `relative_to` (`core`), exactement comme le rendu (C01). Tous les calculs se font
   ensuite sur des nombres de quelques dizaines de mètres : la précision est la même
   au kilomètre 0 et au kilomètre 100 000 (§6).
2. **Trajet relatif** : le déplacement de l'avion pendant le pas (x, y, z, rebond et
   saut compris) **moins** celui de l'obstacle (§5). On le prend en ligne droite entre
   le début et la fin du pas : l'avion courbe un peu (fin d'un changement de couloir,
   parabole du saut), mais l'écart reste sous **10 cm** par pas, bien en dessous de
   l'indulgence de la boîte.
3. **Test d'un point contre une boîte** (méthode des « tranches ») : sur chaque axe on
   calcule à quel moment du pas le centre entre dans la tranche de la boîte grossie et
   quand il en sort. Le contact commence au **plus tard des trois instants d'entrée**,
   s'il est avant le premier instant de sortie et dans le pas. **L'axe de ce dernier
   instant d'entrée donne la face touchée** (la normale) : on n'a jamais à deviner
   d'après l'enfoncement.
4. **Le plus tôt gagne** : parmi toutes les boîtes de tous les obstacles, on garde le
   contact le plus précoce dans le pas (à égalité : le plus petit identifiant, pour le
   déterminisme). On applique sa réponse ; un autre contact du même pas sera revu au
   pas suivant avec la trajectoire corrigée.

**De la face à la décision** (la normale pointe de l'obstacle vers l'avion) :

| Face touchée | Normale | Sens | Réponse de `sim` | Décision de `rules` |
|---|---|---|---|---|
| avant | −z | l'avion fonce dedans | retenue contre la face (§8) | **crash**, après le délai de grâce |
| côté | ±x | changement de couloir, obstacle qui dérive | rebond | **heurt** |
| dessus | +y | l'avion retombe dessus | arrêt | **crash** immédiat |
| dessous | −y | l'avion saute dedans par en dessous | arrêt | **crash** immédiat |
| arrière | +z | un obstacle plus rapide le rattrape (C08) | rebond | heurt |

**Cas limites** :

- **Coin** : si deux axes entrent presque au même instant (écart équivalent à moins de
  `corner_margin` = 0,5 m de trajet), on choisit la face **la plus indulgente** :
  côté (heurt) avant face avant (crash avec délai de grâce) avant dessus/dessous
  (crash immédiat). Raser le coin d'un immeuble en changeant de couloir est un heurt,
  pas un crash ; frôler l'arête haute d'un obstacle en sautant est « de face », donc
  rattrapable par le délai de grâce (le saut qui continue dégage l'avion).
- **Faces qui se touchent sans s'enfoncer** : pas de contact (inégalités strictes).
  Voler pile le long d'un obstacle n'est jamais puni.
- **Deux contacts dans le même pas** : le plus tôt est traité, l'ordre est fixé
  (instant, puis identifiant) : déterministe.
- **Départ déjà en contact** (l'avion est dans la boîte au début du pas : obstacle
  mobile arrivé de biais, rebond incomplet, erreur du monde) : on prend l'axe du
  **plus petit enfoncement** pour la face, et on pousse l'avion dehors le long de cet
  axe. Une petite mémoire des obstacles « en contact » (4 identifiants dans `State`)
  évite de compter le même contact à chaque pas tant que les boîtes restent mêlées.
  Le monde doit garantir une zone libre au départ (C07) ; en debug, un obstacle posé
  sur l'avion déclenche une assertion.
- **Rampes** : une rampe est du **sol porteur** (`Ground`), pas un obstacle : l'avion
  la suit (C05), il n'y a pas de collision avec elle.
- **Flanc d'un toit** (décision 3) : quand le trajet de l'avion entre dans un couloir
  voisin, la simulation lit `ground.surface(voisin, z)` et forme une **boîte
  temporaire** : la colonne du toit (largeur du couloir, de 0 à la hauteur du toit, un
  peu de longueur autour de l'avion). Même test balayé : entrée par le côté = **heurt**
  (source « toit »). Si le dessous de la boîte de l'avion est déjà au-dessus du toit
  (à `step_tolerance` = 1 m près), pas de colonne : l'avion **se pose** sur le toit
  par le côté, comme aujourd'hui (on peut donc sauter de côté sur un toit). De même,
  un sol qui monte d'un coup **dans son propre couloir** plus haut que le dessous de
  l'avion (un toit sans rampe, C07) donne une colonne frappée de face : crash.
  L'étage de test (`SwitchFloor`) reste invisible et sans collision.
- **Paroi** au bord de la grille : `Flight` la gère déjà (ordre refusé, choc,
  `edge_bumps`). La simulation transforme chaque nouveau choc en contact (source
  « paroi », face côté) : `rules` le compte comme un heurt, sans géométrie de plus.

### 4. Réponse physique dans `sim`

- **Heurt (côté)** : l'avion est ramené au point de contact (il ne s'enfonce pas),
  puis repart vers son **couloir de départ** avec la même courbe que le retour du
  choc contre la paroi (`impact_back_time`, `BackOut` : léger dépassement). `Flight`
  retient pour cela le couloir quitté. S'il ne changeait pas de couloir (obstacle qui
  dérive vers lui), il fait le même aller-retour que contre la paroi.
- **Contact de face** : l'avion est **retenu** contre la face (sa distance cesse
  d'avancer, il garde sa vitesse « de consigne »), mais il bouge encore en x et y : un
  changement de couloir, un saut ou un baissé continuent. Dès que sa boîte ne recouvre
  plus la face de l'obstacle (en x ou en y), la retenue cesse et il repart. Combien de
  temps on attend, c'est `rules` qui le décide (délai de grâce, §8) ; `sim` signale
  seulement « retenu par tel obstacle depuis tel pas » et « dégagé ».
- **Dessus, dessous** : arrêt sur place ; le crash est immédiat.
- **Libérer** : `Simulation::release(id)` rend un obstacle « fantôme » pour l'avion
  jusqu'à ce qu'il soit derrière lui : c'est ce qu'utilise `--invincible` (la partie
  continue à travers l'obstacle, dès le contact).

### 5. Obstacles mobiles

Un obstacle mobile a une **trajectoire calculée** : `position + velocity × (t −
epoch)`, en `f64`, avec `t = tick × kStep`. Jamais de position cumulée pas à pas :
pas d'erreur qui s'accumule, et une même seed redonne exactement la même partie.

Le test balayé prend le **mouvement relatif** : trajet de l'avion moins trajet de
l'obstacle pendant le pas. Un avion en sens inverse à 200 m/s face à notre avion à
240 m/s, c'est un trajet relatif de 7,3 m par pas : le test balayé ne le rate pas,
même s'il est mince. Un ballon qui dérive dans le couloir de l'avion le touche **de
côté** : heurt. La fenêtre de la phase large est élargie de la course maximale d'un
obstacle (`kMaxObstacleSpeed` × pas).

Pour C08 : trajectoires en ligne droite d'abord (ballon, avion, train) ; une
trajectoire courbe se découpera en morceaux droits. Un obstacle mobile ne tourne pas.
Cas à trancher avec C08 : un contact de face avec un obstacle **qui vient vers
l'avion** pendant la retenue (proposé : l'avion est poussé avec la face, donc le crash
reste lisible).

### 6. Précision loin de l'origine

Les positions du monde restent en `f64` (`Flight::distance`, `Obstacle::position`) ;
tout le calcul de collision se fait en `f32` **relatif à la position de l'avion au
début du pas** (étape 1 du §3), avec `relative_to` de `core`, déjà prouvé pour le
rendu à 100 et 1 000 km. Les nombres manipulés restent sous ~100 m, donc précis au
dixième de millimètre. Test : le même scénario au km 0, au km 1 000 et au
km 100 000 donne le même contact (instant et face identiques, distance à 1 cm près).

### 7. Déterminisme et zéro allocation

- Ordre de parcours fixe (obstacles triés par identifiant par le monde, boîtes dans
  l'ordre du catalogue), égalités départagées par identifiant ; pas de conteneur non
  ordonné ; durées comptées en **pas** (entiers), pas en secondes cumulées.
- Seulement des additions, multiplications, divisions et comparaisons : même résultat
  à chaque exécution sur une même machine. *Limite* : le même calcul peut différer au
  dernier bit entre natif ARM et Wasm (instructions FMA, `sin` des courbes de C04) ;
  ça ne gêne pas le jeu, seulement un replay échangé entre machines (pas prévu ; à
  traiter le jour où on en voudrait un, par `-ffp-contract=off` sur `sim`/`rules`).
- Aucun `new` par pas : obstacles proches dans un `std::array` sur la pile, contacts
  du pas dans un tableau fixe de `State`, table des formes remplie au démarrage.
  Prouvé par un test avec `allocation_count()`.

### 8. Tolérance d'entrée tardive : (a) contre (b)

**Le besoin** : l'avion touche la face avant d'un obstacle, le joueur glisse une
fraction de seconde trop tard. Si cet ordre aurait suffi « un poil plus tôt », on
pardonne. Les ordres sont datés au toucher (C03), donc la décision est déterministe
dans les deux cas.

**Ce que la fiche ne disait pas** : quelle que soit la méthode, au moment du contact
on **ne sait pas encore** si un ordre va arriver. Pendant le délai, il faut donc
montrer *quelque chose* : soit l'avion **traverse** l'obstacle (jusqu'à 0,1 s ×
240 m/s = **24 m**, la moitié de l'avion, plus que l'épaisseur d'un ballon), soit il
est **retenu** contre la face (une courte pause du défilement, que les jeux d'action
utilisent volontiers pour qu'un choc « se sente », le *hit-stop*). La remarque « (b) :
pas de traversée visible » de la décision 12 n'est vraie qu'avec la retenue, que (a)
peut avoir aussi. *À confirmer par l'utilisateur* (Q2).

**(a) Contact en suspens.** Au contact de face, `sim` retient l'avion ; `rules` arme
un délai. Si, avant la fin du délai, l'avion est **dégagé** (sa boîte ne recouvre
plus la face, grâce à un ordre arrivé pendant le délai ou juste avant), il repart :
pardonné. Sinon : crash, qui part de la face.

**(b) Retour en arrière.** `rules` garde les derniers états (simulation + règles) dans
un anneau. Si un ordre arrive pendant le délai, on revient à l'état d'un délai plus
tôt, on rejoue tous les ordres de la fenêtre en avançant celui-là d'un délai, et on
re-simule jusqu'à maintenant. Si cette version de la partie évite l'obstacle, elle
remplace l'autre ; sinon, crash.

| | (a) contact en suspens (avec retenue) | (b) retour en arrière |
|---|---|---|
| Calcul | rien de plus qu'un pas normal | re-simuler ≤ 9 pas, seulement après un contact de face suivi d'un ordre (rare) : négligeable |
| Mémoire | un identifiant et un numéro de pas | anneau de ~10 états (`sim::State` + état des règles, ~4 Ko) et journal des ordres de la fenêtre, taille fixe |
| À l'écran, crash | l'avion s'arrête contre la face, puis le crash part de là | pareil si (b) retient aussi ; sinon traversée, puis crash 24 m trop loin ou recul |
| À l'écran, pardon | l'avion, arrêté ~0,1 s, glisse hors de l'obstacle et repart : un « ouf » visible | l'avion **saute** d'un coup à sa nouvelle position (jusqu'à 24 m en avant et de côté) : à lisser dans la vue, comme en jeu en réseau |
| Juste ? | l'ordre agit à son vrai moment, mais l'avion **arrêté** a tout le délai pour se dégager : la marge réelle est délai − temps de la manœuvre (dégager de côté ~0,05 s, se baisser ~0,04 s, sauter ~0,07 s) | exacte : « l'ordre donné un délai plus tôt aurait-il évité l'obstacle ? », identique pour toutes les manœuvres |
| Heurts, paroi pendant le délai | naturels : ce qui arrive pendant la retenue arrive vraiment (un ordre vers la paroi est refusé → heurt, et l'avion reste bloqué → crash) | exacts aussi, mais tout ce qui s'est passé dans la fenêtre peut être annulé : compteurs qui reculent (secousses de la vue rejouées), journal à corriger |
| Complexité | ~50 lignes : un état « retenu » dans `sim`, un délai dans `rules` | ~200 lignes : restaurer un état, journal d'ordres, re-simulation, lissage de la correction dans la vue, compteurs « annulables » ; un chemin de code rare, donc peu essayé en vrai |
| Tests | directs : ordre juste à temps / juste trop tard, chaque manœuvre | très propres aussi : « la partie rattrapée = la partie où l'ordre est donné un délai plus tôt » |

**Recommandation : (a), avec la retenue contre la face.** Elle tient la promesse de
l'utilisateur (« pas de traversée ») sans la mécanique du retour en arrière, qui sert
surtout quand la vérité est ailleurs (un serveur, un autre joueur) ; ici elle est
locale. Le crash, cas de loin le plus fréquent, est **mieux montré** (l'avion s'arrête
là où il a touché), et le pardon se voit comme un frôlement réussi. La légère inégalité
entre manœuvres (le saut, plus lent à dégager, a ~0,03 s de marge de moins) se
compense en réglant le délai.

Réglages de départ (`rules::RulesSettings`) : `grace_time` **0,15 s** (9 pas), un peu
plus que les ~0,1 s de la décision 5 parce que le délai doit couvrir l'ordre **et**
la manœuvre qui dégage. Marges réelles qui en découlent : ~0,10 s pour un changement
de couloir, ~0,11 s pour un baissé, ~0,08 s pour un saut. Seuls les contacts **de
face** ont ce délai (c'est le cas « j'ai réagi trop tard ») ; dessus et dessous sont
des crashs immédiats.

Si l'utilisateur préfère (b), le partage des rôles reste le même ; seul `rules`
change (anneau d'états, re-simulation) et la vue gagne un lissage de correction.

### 9. API proposée

Esquisses, noms à affiner en T2/T3.

**`core`** (boîte à outils, avec tests) — `g2t/core/math/box.hpp` et un nouvel
en-tête `g2t/core/math/sweep.hpp` :

```cpp
[[nodiscard]] constexpr bool overlaps(const Box& a, const Box& b) noexcept;  // strict
[[nodiscard]] constexpr Box  translated(const Box& box, Vec3 offset) noexcept;
[[nodiscard]] constexpr Box  inflated(const Box& box, Vec3 half_extents) noexcept; // Minkowski
[[nodiscard]] constexpr Box  quarter_turned(const Box& box, u8 turns) noexcept;    // about y

struct SweepHit {
    f32  time = 0.0f;  // fraction of the motion, 0 to 1
    Vec3 normal{};     // of the face hit, pointing out of `fixed`
    bool started_inside = false; // overlapping at time 0: normal of least penetration
};
// `moving` travels by `motion`; the first moment it touches `fixed`, if any.
[[nodiscard]] std::optional<SweepHit> sweep(const Box& moving, Vec3 motion,
                                            const Box& fixed, f32 corner_margin) noexcept;
```

**`sim`** — nouvel en-tête `g2t/sim/collision.hpp` (et `obstacles.hpp` pour
l'interface du monde) :

```cpp
using ShapeId = u16;
struct ObstacleId { u32 value = 0; /* <=> */ };
enum class QuarterTurn : u8 { None, Quarter, Half, ThreeQuarters };

class ShapeTable {                      // filled at startup, fixed capacity
public:
    std::optional<ShapeId> add(AssetId model, u8 variant, std::span<const Box> boxes);
    std::optional<ShapeId> find(AssetId model, u8 variant) const noexcept;
    std::span<const Box>   boxes(ShapeId shape) const noexcept;
    const Box&             bounds(ShapeId shape) const noexcept;
};

struct Obstacle { /* §2 */ };

class Obstacles {                       // provided by the world, like Ground
public:
    virtual usize gather(f64 from, f64 to, Seconds time,
                         std::span<Obstacle> out) const noexcept = 0;
};
class NoObstacles final : public Obstacles { /* empty: C05's tests keep working */ };

struct CollisionSettings {
    Box plane_box;               // around the plane's centre (from the catalog)
    f32 corner_margin  = 0.5f;   // m: near-tie of two faces → the kinder one
    f32 step_tolerance = 1.0f;   // m: a roof this little above the plane's belly is landed on
};

enum class ContactSource : u8 { Obstacle, Roof, Wall };
enum class Face : u8 { Front, Side, Top, Bottom, Back };
struct Contact {
    ContactSource source = ContactSource::Obstacle;
    Face          face   = Face::Front;
    ObstacleId    obstacle;       // when source == Obstacle
    Vec3          normal{};
    f64           distance = 0.0; // where the plane touched, along z
};
inline constexpr usize kMaxContactsPerStep = 4;
```

Changements de l'existant :

```cpp
struct State {          // sim::State gains (still trivially copyable)
    // ... C05 fields ...
    std::array<Contact, kMaxContactsPerStep> contacts{}; // during the last step
    u8         contact_count = 0;
    ObstacleId held_by;        // front contact: the plane is held (§4)
    u64        held_since = 0; // tick
    std::array<ObstacleId, 4> touching{}; // contacts already reported, ghosts
};

// The world the simulation flies through; must outlive it.
struct Environment {
    const Ground*     ground    = &kFlatGround;
    const Obstacles*  obstacles = &kNoObstacles;
    const ShapeTable* shapes    = &kNoShapes;
};

Simulation(u64 seed, const FlightSettings&, const CollisionSettings&,
           f64 start_distance, Environment);
void step(Seconds dt, f32 speed_scale = 1.0f); // speed_scale: the rules' slowdown
void release(ObstacleId obstacle) noexcept;    // ghost it (invincible)
```

`Flight` gagne le couloir quitté (pour le rebond) et un compteur `side_bumps` (comme
`edge_bumps`, pour les secousses de la vue).

**`game/rules`** — nouveau module, `rules → world, sim` (`AGENT.md` §4 ; `world`
n'existe pas encore, `rules` ne dépend que de `sim` pour l'instant) :

```cpp
namespace g2t::rules {

enum class Phase : u8 { Ready, Flying, Crashing, Over };

struct RulesSettings {
    Seconds grace_time        = 0.15; // front contact → crash (§8)
    Seconds bump_window       = 8.0;  // two bumps within → game over
    f32     bump_slowdown     = 0.15f;
    Seconds slowdown_recovery = 2.0;
    Seconds crash_time        = 1.5;  // the crash animation, then Over
    Seconds restart_guard     = 0.5;  // a panicked tap at the crash never restarts
    bool    invincible        = false;
};

struct Score {
    f64 distance   = 0.0; // metres flown this run
    f32 multiplier = 1.0f; // missions (C15), power-ups (C11) plug in here
    [[nodiscard]] f64 points() const noexcept { return distance * multiplier; }
};

struct GameState {      // trivially copyable
    Phase phase = Phase::Ready;
    u32   run = 0;  u64 seed = 0;
    u32   bumps = 0;  u64 last_bump_tick = 0;  u32 contacts_seen = 0;
    f32   speed_scale = 1.0f;
    u64   phase_tick = 0;  // when the phase began (crash animation, guard)
    Score score;
};

class Game {
public:
    Game(u64 seed, const sim::FlightSettings&, const sim::CollisionSettings&,
         sim::Environment, const RulesSettings&, f64 start_distance = 0.0);
    bool push(sim::TimedCommand command) noexcept; // read through the phase
    void step(Seconds dt) noexcept;
    const GameState&       state() const noexcept;
    const sim::Simulation& simulation() const noexcept;
};

} // namespace g2t::rules
```

**Les phases** (décision 6) :

```
 Prêt ──premier ordre──▶ En vol ──crash confirmé / 2ᵉ heurt──▶ Crash ──1,5 s──▶ Fin
  ▲                       │  ▲                                                   │
  │                       ▼  │ Pause (par-dessus, toutes phases sauf Fin)         │
  └────────────── Action (tap, Espace) après 0,5 s : nouvelle seed ◀─────────────┘
```

En « prêt », la simulation n'avance pas : l'avion attend, figé ; le premier ordre
lance la partie (un ordre de déplacement est aussi appliqué). Le deuxième heurt
rapproché joue la même animation de crash en attendant le jet de chasse (C10). La
relance recrée la simulation avec une seed dérivée (`seed`, numéro de partie).

**Le tap.** Aujourd'hui le tap donne `Command::SwitchFloor` (test de C05) et Espace
donne `Pause`. Proposition : une commande **`Command::Action`** (« le geste principal
»), donnée par le **tap**, **Espace** et **Entrée**. `rules` la lit selon la phase :
prêt → lance ; fin → relance ; en vol → bascule d'étage (le test de C05, tant qu'il
existe ; F le fait aussi). La pause reste sur Échap, P et la perte de focus. Il faut
distinguer `Action` de `Pause` : sans cela, une perte de focus (qui donne `Pause`)
relancerait une partie terminée. Conséquence : **Espace ne met plus en pause** (Q7).

**Branchement dans `app`** : la simulation tourne aujourd'hui dès le lancement,
pendant le chargement. Avec C06, `app` crée le `rules::Game` **quand le catalogue est
prêt** : il remplit alors la `ShapeTable` et la boîte de l'avion à partir du
catalogue. Avant, rien ne tourne (l'écran de chargement est affiché de toute façon).

**Le décor de démo** (`demo_scenery`, provisoire) implémente `Obstacles`
(`DemoObstacles`) : les obstacles des cases, avec leur `ShapeId`, leur masque de
couloirs et leur identifiant (le numéro de rangée). Le décor des trottoirs n'est pas
renvoyé (hors de la grille, jamais touché). Les obstacles revus de la décision 8 se
placent d'après la boîte de l'avion : par exemple le ballon « à passer dessous » posé
à ~17 m (au-dessus de la boîte baissée, 14 m ; dans la boîte en vol normal, 20 m).

### 10. Tests prévus

**T2 — `core`** (`tests/core/`) :
- `sweep` : contact de face (instant et normale −z), de côté (±x), dessus, dessous ;
  pas de contact en passant à côté ou en parallèle ; faces qui se touchent sans
  s'enfoncer ; trajet nul ; départ déjà en contact (axe du plus petit enfoncement) ;
  coin (choix de la face indulgente) ; objet très mince traversé en un pas (pas
  d'effet tunnel).
- `quarter_turned` : 4 quarts de tour = identité, échange de x et z ; `overlaps`,
  `inflated`, `translated`.

**T2 — `sim`** (`tests/sim/collision_tests.cpp`, sans rendu) :
- table des formes : ajout, recherche, plusieurs boîtes, capacité ;
- **crash de face** contre un ballon dans le couloir : contact au bon endroit (1 cm),
  avion retenu ;
- **sauter un obstacle bas** : saut à temps = aucun contact ; trop tard = face avant ;
- **passer sous un obstacle haut** en se baissant ; sans se baisser = face avant ;
- **heurt de côté** : changement de couloir dans le flanc d'un immeuble = côté, retour
  au couloir de départ ; **coin** = côté ;
- **aile qui frôle** : immeuble dans le couloir voisin, l'avion passe sans contact
  (les ailes recouvrent, pas la boîte) ;
- **flanc de toit** : changer de couloir vers le toit de démo = heurt (source toit) ;
  sauter de côté sur le toit = posé, pas de contact ; monter la rampe = rien ; toit
  sans rampe dans son couloir = face avant ;
- **paroi** : un choc donne un contact « paroi » ;
- **obstacle tourné** et **plusieurs boîtes** : la grue tournée d'un quart de tour, on
  passe sous la flèche, on heurte le mât ;
- **obstacle mobile** : un avion en sens inverse touché au bon instant (vitesse
  relative, pas d'effet tunnel), un ballon qui dérive = côté ;
- **loin de l'origine** : même scénario aux km 0, 1 000 et 100 000 ;
- **deux contacts dans un pas** : le plus tôt d'abord, ordre fixe ; **départ en
  contact** : compté une seule fois ;
- **déterminisme** : deux parties avec la même seed et les mêmes ordres donnent des
  états identiques à chaque pas ;
- **zéro allocation** pendant 1 000 pas avec obstacles (`allocation_count()`).

**T2 — `assets` et outils** : lecture de `collision` en liste, défaut `[bounds]`,
erreurs (liste vide, plus de 8 boîtes, boîte vide) ; test des outils (`bun test`) :
forme courte normalisée en liste, boîte hors du modèle signalée.

**T3 — `rules`** (`tests/rules/`, sans rendu) :
- chaque transition : prêt → en vol au premier ordre, en vol → crash → fin
  (1,5 s), fin → relance par `Action` (pas avant 0,5 s), pause et reprise, pause
  ignorée en fin de partie, perte de focus ne relance jamais ;
- **tolérance** : pour chaque manœuvre (couloir, saut, baissé), ordre **juste à
  temps** dans le délai = pardonné et l'avion repart ; **juste trop tard** = crash au
  pas `contact + grace` ; sans ordre = crash ; ordre vers la paroi pendant la retenue
  = heurt puis crash ; dessus/dessous = crash immédiat ;
- **heurts** : un heurt ralentit de 15 % puis la vitesse revient en 2 s ; deux heurts
  à 7,9 s = fin ; à 8,1 s = la partie continue ; paroi et flanc de toit comptent ;
- **score** : distance de la partie (sans le départ de `--start-km`) × 1, écrite à la
  fin ;
- **invincible** : contacts comptés, la partie ne s'arrête jamais, l'avion traverse ;
- **partie rejouée** : la même seed et les mêmes ordres datés donnent la même partie
  (états, contacts, score), quel que soit le découpage en images.

### 11. Limites connues, et ce qui revient à d'autres chantiers

- Boîtes alignées et quarts de tour seulement (pas d'obstacle en biais) ; l'avion ne
  s'incline pas dans la simulation (roulis et tangage sont de la vue, C05) : sa boîte
  reste droite, ce qui est plus juste pour le joueur.
- Trajet droit pendant un pas (écart < 10 cm) ; flancs de toit lus une fois par pas
  sur `Ground` (un toit plus court qu'un pas, ~4 m, serait mal vu : aucun n'est prévu).
- Déterminisme garanti sur une machine, pas au bit près entre natif et Wasm (§7).
- **C07** : vrais obstacles et toits, `gather` par tronçons, zone libre au départ.
- **C08** : nouvelles catégories et leurs boîtes multiples, trajectoires des
  obstacles mobiles, contact de face avec un obstacle qui arrive (§5), boîtes
  orientées si un obstacle en biais est indispensable.
- **C10** : le jet de chasse s'accroche aux heurts et à `bump_window`.
- **C12** : score et fin de partie à l'écran ; **C18** : explosion, particules ;
  **C19** : réglage en direct de `CollisionSettings` et `RulesSettings`, boîtes
  affichées en jeu.

### Questions à trancher par l'utilisateur

**Tranchées le 2026-12-07 : toutes les recommandations sont validées par l'utilisateur.**
Pour la question 7, Espace devient la touche « action », mais c'est **provisoire** : on
revoit l'attribution des touches avec les menus et la pause à l'écran (C12, C13).

1. **Tolérance : (a) contact en suspens ou (b) retour en arrière ?** — Recommandé :
   **(a)**, plus simple, aussi juste à l'usage, et mieux montré au crash (§8).
2. **Pendant le délai, l'avion est-il retenu contre la face ou traverse-t-il ?** —
   Recommandé : **retenu** (court arrêt du défilement, « hit-stop »). La traversée
   montrerait jusqu'à 24 m d'avion dans l'obstacle. Ceci corrige la décision 12
   (« (b) sans traversée ») : la retenue vaut pour les deux méthodes.
3. **Délai de grâce de 0,15 s** (au lieu de ~0,1 s), parce qu'il doit couvrir l'ordre
   et la manœuvre qui dégage ? — Recommandé : **oui**, à régler à la pause.
4. **Retomber sur le dessus d'un obstacle ou le toucher par en dessous = crash
   immédiat, sans délai de grâce** (décision 3) ? Le délai ne vaut que de face. —
   Recommandé : **oui** (les toits sur lesquels on se pose sont du sol porteur).
5. **Boîte de l'avion réglée dans le catalogue** (`collision` de `plane.airliner`),
   départ ±9 m × −4/+2 m × −20/+21 m autour du centre ? — Recommandé : **oui** (en
   données, visible dans la galerie, même chemin que les obstacles).
6. **Déplacer `AssetId` de `assets` vers `core`**, pour que la simulation et le monde
   désignent un modèle sans dépendre de `assets` ? — Recommandé : **oui** (30 lignes,
   aucune dépendance).
7. **`Command::Action` (tap, Espace, Entrée)** : lance en « prêt », relance en fin,
   bascule d'étage en vol (test de C05) ; **Espace ne met plus en pause** (Échap, P et
   perte de focus restent) ? — Recommandé : **oui**. Autre choix : garder Espace pour
   la pause et ne relancer qu'au tap ou à Entrée.
8. **Format du catalogue** : `collision` devient toujours une liste dans
   `catalog.json` (au plus 8 boîtes), la forme courte reste permise dans
   `models.mjs` ? — Recommandé : **oui**.

## Interfaces

### Géométrie — `core` (T2)

- `g2t/core/math/box.hpp` : `overlaps(a, b)` (volume partagé, des faces qui se touchent
  ne comptent pas), `translated(box, offset)`, `inflated(box, half_extents)` (somme de
  Minkowski), `quarter_turned(box, turns)` (quarts de tour autour de +y, comme
  `Quat::from_axis_angle(kUp, n·π/2)`).
- `g2t/core/math/sweep.hpp` : `sweep(moving, motion, fixed)` → `std::optional<SweepHit>`
  { `time` (fraction du trajet), `normal` (face touchée, sortant de `fixed`), `entry`
  (instant d'entrée par axe, pour les coins), `started_inside` (normale = sortie la plus
  courte) }.
- `g2t/core/math/vec.hpp` : `component(v, axis)`, `along_axis(axis, length)`.
- `g2t/core/asset_id.hpp` : `AssetId` / `asset_id()` ont quitté `assets` pour `core`
  (question 6) : `g2t::AssetId`.

### Collisions — `g2t/sim/collision.hpp` (namespace `g2t::sim`, T2)

- `ShapeTable` : les boîtes de chaque modèle et variante (`add(model, variant, boxes)`,
  `find(model, variant)` qui boucle sur les variantes comme la vue, `boxes(shape)`,
  `bounds(shape)`), capacité fixe (`kMaxShapes` 128, `kMaxShapeBoxes` 512, 8 boîtes par
  forme). Remplie au démarrage depuis le catalogue par `view::collision_shapes` (voir
  plus bas) ; les tests la remplissent à la main.
- `Obstacle` { `id` (`ObstacleId`, 0 = aucun), `shape`, `position` (`Vec3d`, base à
  l'instant `epoch`), `turn` (`QuarterTurn`), `velocity`, `epoch`, `lanes` (masque) } ;
  `position_at(time)` ; `quarter_turn(yaw)` ; `lane_mask(min_x, max_x, lanes)`.
- `class Obstacles` (fourni par le monde, comme `Ground`) :
  `gather(from, to, time, span<Obstacle>)` → nombre, par identifiant croissant, sans
  allocation. `NoObstacles` / `kNoObstacles`.
- `CollisionSettings` { `plane_box` (autour du centre de l'avion), `corner_margin`
  0,5 m, `step_tolerance` 1 m } ; la valeur par défaut de `plane_box` est celle du
  catalogue, recentrée : **x ±9, y −6,55 à −0,65, z −20 à +23** (le centre des bornes
  du modèle est haut, à cause de la dérive : le fuselage est sous le centre).
- `Contact` { `source` (`Obstacle`, `Roof`, `Wall`), `face` (`Front`, `Side`, `Top`,
  `Bottom`, `Back`), `obstacle`, `lane` (toit), `normal`, `distance`, `landed` (dessus
  d'un obstacle posé au sol : l'avion s'y pose, T5) } ; `Contacts`
  (4 par pas) ; `name(source)`, `name(face)`.

### Simulation — `g2t/sim/simulation.hpp` (T2)

- `Environment` { `ground`, `obstacles`, `shapes` } (pointeurs non possédés) remplace
  le paramètre `ground` : `Simulation(seed, settings, start_distance, environment,
  collision_settings)`.
- `step(dt, speed_scale = 1)` : le ralentissement des règles. `release(id)` : l'avion
  traverse cet obstacle jusqu'à l'avoir laissé derrière (`--invincible`), et il est
  lâché s'il était retenu.
- `State` : `contacts` (ceux du dernier pas, la paroi comprise), `blocker` et
  `held_since` (contact de face qui retient l'avion), `ghosts`, `touching`.
- `Flight` : `held` (retenu : la distance n'avance plus), `from_lane` (couloir quitté),
  `side_bumps` / `last_side_bump` (pour la vue), `advance(dt, settings, ground,
  speed_scale)`, `bump_side(touch_x, away, settings)`.

```cpp
sim::DemoObstacles obstacles(shapes.table);
sim::Simulation simulation(seed, {}, 0.0,
                           {.ground = &ground, .obstacles = &obstacles, .shapes = &shapes.table},
                           {.plane_box = shapes.plane_box});
simulation.step(kStep, speed_scale);
for (const sim::Contact& contact : simulation.current().contacts.view()) { /* rules */ }
```

### Démo et catalogue (T2)

- `demo_scenery.hpp` : `DemoObject::obstacle` (identifiant de rangée, seulement pour ce
  qui se heurte), `demo_model(kind)` (le modèle du catalogue, utilisé aussi par la vue),
  `DemoObstacles(shapes, lanes)` (les obstacles de la démo pour la simulation),
  `kDemoDuckBalloonBase` (14,5 m). Une rangée tous les 150 m : immeuble ou pylône qui
  bouche le couloir, petit immeuble à sauter, ballon à passer dessous, ballon à hauteur
  de vol, grue au bord de la grille, flèche au-dessus d'un couloir extérieur.
- Catalogue **version 2** : `collision` est une liste de boîtes (1 à 8,
  `assets::kMaxCollisionBoxes`) ; `Model::collision` est un `std::vector<Box>`
  (`[bounds]` par défaut). `models.mjs` accepte une boîte ou une liste. Réglées : l'avion
  (`plane.airliner`) et la grue (mât, flèche, crochet, contre-flèche).
- `g2t/view/collision_shapes.hpp` : `collision_shapes(catalog, plane)` →
  `CollisionShapes { ShapeTable table; Box plane_box; }` : les bâtiments et obstacles du
  catalogue, et la boîte de l'avion recentrée.

### À l'écran — `view`, `app`, galerie (T4)

- `view::FrameContext::crash` : progression du crash, 0 à 1 (1 en fin de partie),
  `nullopt` en vol ; `view::CrashSettings` (tangage −40°, roulis 30°, enfoncement
  12 m au plus, jamais sous le sol) ; `view::kPlaneModel`.
- `PlaneAttitude::jolt(towards)` : l'à-coup d'un heurt (paroi ou flanc d'obstacle) ;
  la vue le déclenche à chaque nouveau `Flight::side_bumps`, avec la secousse de
  caméra.
- Une simulation qui recommence (nouvelle partie : son temps de jeu repart de 0)
  remet à zéro l'attitude, la caméra et les compteurs de heurts de la vue.
- App : `rules::Game` créé quand le catalogue est prêt, avec
  `view::collision_shapes` et `sim::DemoObstacles` ; options `--invincible` (natif)
  et `?invincible` (web).
- Galerie : boîtes de collision en fil de fer rouge sur chaque modèle (cartes et vue
  agrandie, avion de référence compris) et dans la vue couloirs (case « Boîtes de
  collision ») ; `collisionBoxes(variant.collision)` dans `tools/gallery/render.js`.

### Réglages de T5

- `sim::Perch` et `Flight::perch`, `Flight::land_on(top)`, `Flight::bounce(touch_y,
  up, settings)`, `FlightSettings::bounce_speed` ; `Contact::landed` ; `Face::Top`
  et `Bottom` ne retiennent plus l'avion.
- Valeurs par défaut du tempo 1 (décision 27) : `FlightSettings::start_speed` 150,
  `top_speed` 275, `jump_rise_time` 0,34, `jump_fall_time` 0,50 ; `Lanes::jump_height`
  27, `obstacle_spacing` 110.
- `RulesSettings::bump_merge` ; `GameState::merge_until` ; seul un contact de face
  est un crash.
- `rules::Game::blend_alpha(alpha)` : le facteur de mélange des états de la
  simulation pour la vue (1 dès que la partie ne vole plus).

### Règles de partie — `g2t/rules/game.hpp` (namespace `g2t::rules`, nouveau module `game/rules`, T3)

`rules → core, sim` pour l'instant (`world` n'existe pas encore). Le module possède la
simulation et décide de ce qui compte.

- `Phase` : `Ready` (l'avion attend, figé ; le premier ordre lance la partie, et un
  déplacement est aussitôt appliqué), `Flying`, `Crashing` (`crash_time`), `Over`
  (`Action` après `restart_guard` relance une partie). `Ending` : `None`, `Crash`,
  `Bumps`. `name(phase)`, `name(ending)`.
- `RulesSettings` : `grace_time` 0,15 s (9 pas), `bump_window` 8 s, `bump_slowdown`
  0,15, `slowdown_recovery` 2 s, `crash_time` 1,5 s, `restart_guard` 0,5 s,
  `invincible`.
- `Score` { `distance`, `multiplier` = 1 ; `points()` }.
- `GameState` (copiable trivialement, précédent et courant comme la simulation) :
  `tick`, `time` (l'horloge des ordres, continue d'une partie à l'autre), `phase`,
  `ending`, `paused` (pendant le crash), `phase_time`, `game` (numéro), `seed`
  (dérivée de la première à chaque partie), `start_time`, `bumps`, `last_bump_time`,
  `speed_scale`, `held_steps`, `forgiven`, `contacts`, `score`.
- `Game(seed, flight_settings, environment, collision_settings, rules_settings,
  start_distance)` ; `push(TimedCommand)` (daté sur `state().time`, lu selon la phase
  au pas où il tombe) ; `step(dt)` ; `state()`, `previous()`, `simulation()`,
  `settings()`.
- Ce que fait chaque contact (après T5) : de face → l'avion est retenu, **crash**
  après `grace_time` s'il n'est pas dégagé (sinon `forgiven`) ; dessus d'un obstacle
  posé au sol → **posé**, rien ne compte ; tout le reste (côté, arrière, paroi, dessus
  ou dessous d'un obstacle flottant) → **heurt** (le deuxième en moins de
  `bump_window` termine la partie, `Ending::Bumps` ; deux heurts à moins de
  `bump_merge` n'en font qu'un). En invincible, tout est compté et écrit au journal,
  l'avion traverse (`Simulation::release`, `let_go`).
- Journal : début et fin de chaque partie (cause, distance, score), heurts, contacts
  pardonnés.
- `sim::Command::Action` (tap, Espace, Entrée ; Espace **provisoire**, à revoir avec
  C12/C13) : lance en `Ready`, relance en `Over`, bascule d'étage en vol (test de C05,
  la touche F aussi). Espace ne met plus en pause (Échap, P, perte de focus).

```cpp
rules::Game game(seed, {}, {.ground = &ground, .obstacles = &obstacles, .shapes = &shapes.table},
                 {.plane_box = shapes.plane_box}, {.invincible = options.invincible});
game.push({command, command_clock.to_sim_time(event.time)}); // sur game.state().time
game.step(kStep);
if (game.state().phase == rules::Phase::Crashing) { /* la vue joue le crash */ }
```

## Tâches

- [x] T1 — **Conception du moteur de collisions et de la tolérance** (décisions 11
  et 12) : note dans cette fiche (section « Conception »), avec schémas en texte si
  utile, API proposée, algorithmes, choix comparés et recommandés, liste des tests,
  évolution du catalogue pour plusieurs boîtes. Pas de code de jeu. *(critère : la
  note répond à chaque exigence de la décision 11 et compare (a) et (b))*
- [x] ⏸ **Pause : validation de la conception par l'utilisateur** (2026-12-07).
- [x] T2 — **Collisions** (`sim`, et catalogue si plusieurs boîtes) : boîte de
  l'avion en données, obstacles de la démo avec leurs boîtes (fournies par le
  catalogue au démarrage), phase large et fine, test balayé, face touchée, flanc des
  toits, paroi ; obstacles de démo revus (décision 8). *(critère : tests sans
  rendu : sauter un obstacle bas, passer sous un obstacle haut, heurt de côté, crash
  de face, aile qui frôle sans contact, flanc de toit, obstacle tourné, obstacle
  mobile, loin de l'origine, déterminisme)*
- [x] T3 — **Règles de partie** (`game/rules`, nouveau module) : états, heurts et
  ralentissement, fenêtre des deux heurts, crash, tolérance (méthode validée),
  score = distance × multiplicateur, relance, pause. *(critère : tests sans rendu
  de chaque transition, de la tolérance (ordre juste à temps, juste trop tard) et
  du déterminisme d'une partie rejouée)*
- [x] T4 — **À l'écran** (`view`, `app`) : rebond au heurt, crash simple, avion figé
  en « prêt » et en « fin », relance au tap ou à Espace, option `--invincible` ;
  boîtes de l'avion et des obstacles visibles dans la vue couloirs de la galerie.
  *(critère : `just dev` et `just web` (WebGPU et WebGL2) ; une partie complète
  jouable)*
- [x] ⏸ **Pause : validation par l'utilisateur** (2026-12-07) : équité des collisions, heurts et
  crash, tolérance, et réglage du saut et de la vitesse (ordinateur et téléphone).
- [x] T5 — **Réglages** (décisions 26 à 30, tempo 1 retenu) suivant les retours : boîtes, tolérance, ralentissement,
  fenêtre des deux heurts, durée du saut et vitesse. *(critère : `just test` passe ;
  l'utilisateur valide)*
- [x] T6 — **Documentation** : « Interfaces », `AGENT.md` (§1, §3 graphe des modules,
  §5, §9), roadmap.

## Critères de fin

- Tu fais une partie complète : tu évites, sautes et passes sous les obstacles ; un
  choc de face t'arrête, un heurt de côté te fait rebondir, deux heurts rapprochés
  te font perdre ; tu relances d'un tap.
- Tu ne te sens jamais puni injustement (aile qui frôle, ordre donné juste à temps).
- La durée du saut et la vitesse te conviennent avec les obstacles.
- `just test` passe, y compris une partie rejouée à l'identique.

## Risques et questions ouvertes

- **Équité** : la boîte de l'avion et le délai de grâce se règlent à l'œil ; trop
  indulgents, le jeu paraît mou ; trop stricts, injuste.
- **Boîtes du catalogue** : une boîte englobante est grossière pour une grue ou une
  antenne (beaucoup de vide) ; si c'est injuste à la pause, réduire la boîte de
  collision de ces modèles dans le catalogue (le champ existe), ou attendre C08.
- **Sans jet de chasse ni interface**, l'état « un heurt de plus et c'est perdu »
  ne se voit pas encore : journal seulement, jusqu'à C10 et C12.

## Journal

- 2026-12-07 — Fiche rédigée (Brouillon), en attente de validation par
  l'utilisateur.
- 2026-12-07 — Fiche validée par l'utilisateur (Planifié), avec trois précisions :
  modèle de collision soigné, conçu et validé avant le code (décision 11, tâche T1 et
  pause) ; tolérance implémentée proprement, deux méthodes comparées (décision 12) ;
  score = distance × multiplicateur (décision 7) ; nouvelles catégories d'obstacles
  en C08 (décision 13). Réalisation dans une nouvelle conversation.
- 2026-12-07 — Chantier commencé (En cours). T1 faite : section « Conception »
  (phase large par fenêtre en z et masque de couloirs, fournie par le monde comme le
  sol porteur ; boîtes dans le repère de l'obstacle, plusieurs par modèle, quarts de
  tour ; test balayé et face touchée ; obstacles mobiles par mouvement relatif ;
  calcul relatif à l'avion ; API `core` / `sim` / `rules` ; tolérance (a) et (b)
  comparées, (a) recommandée avec l'avion retenu contre la face ; tests de T2 et T3).
  Correction : à 240 m/s l'avion avance de 4 m par pas (60 Hz), pas 2 m. En attente
  de validation (pause ⏸) ; questions Q1 à Q8 ouvertes.
- 2026-12-07 — Conception validée par l'utilisateur : toutes les recommandations
  (tolérance (a) avec l'avion retenu, délai de 0,15 s, crash immédiat dessus ou
  dessous, boîte de l'avion dans le catalogue, `AssetId` dans `core`,
  `Command::Action`, `collision` en liste). Espace = action **à titre provisoire**,
  à revoir avec C12/C13. Suite : T2 à T4.
- 2026-12-07 — T2 à T4 faites (commits « Add swept box collisions to the simulation »,
  « Add the rules module… », « Show bumps and crashes… »). Fait : collisions dans
  `sim` (test balayé, faces, avion retenu, rebond de côté, flancs de toit, obstacles
  mobiles, catalogue v2 à plusieurs boîtes, `AssetId` dans `core`) ; module `rules`
  (phases, heurts et ralentissement, deux heurts en 8 s, délai de grâce 0,15 s,
  score, relance, invincible) ; `Command::Action` (tap, Espace provisoire, Entrée) ;
  à l'écran : à-coup au heurt, plongeon au crash, relance, `--invincible`, boîtes dans
  la galerie. Décisions 14 à 20, dont 14, 15, 17 et 19 à confirmer. Pièges : un
  `std::ranges::find` sur `std::array` rend un pointeur avec la libc++ native mais un
  itérateur enveloppé avec Emscripten (ne pas écrire `auto*`) ; les tests des outils
  mesurent les modèles non recentrés (les boîtes de collision sont dans le repère
  recentré de `fitModel`) ; ne pas lancer la fenêtre native pendant que l'utilisateur
  tape (elle prend le focus et reçoit ses touches). Reste : pause ⏸ de validation,
  puis T5 (réglages) et T6 (documentation).
- 2026-12-07 — Premier essai par l'utilisateur : décisions 14 à 20 validées ; demandes
  21 à 25 (se poser sur un obstacle bas, heurt au ballon, un seul heurt paroi + flanc,
  plus vite et plus serré, saut plus long et énergique, option `--tempo` ; explosion
  renvoyée à C18). Suite : T5.
- 2026-12-07 — T5 faite, en attente du deuxième essai. Décisions 14 à 20 validées.
  Fait : se poser sur un obstacle bas (26) ; dessus et dessous d'un ballon = heurt
  avec rebond (28) ; heurts rapprochés fusionnés (29) ; tempos 1 à 3 (27) ;
  correction du rebond de côté (30). Tests : atterrissage et chute en fin de dessus,
  rebonds, heurt unique paroi + flanc, faisabilité de chaque obstacle de démo à chaque
  tempo (vrai catalogue, à la vitesse de départ et à la vitesse max : fenêtre d'au
  moins 0,1 s, en pratique 0,37 s pour le baissé et plus de 0,75 s pour le saut).
  **Bug corrigé (avion qui part de côté, caméra qui se « téléporte » au crash)** :
  pendant le crash et la fin, la simulation ne fait plus de pas, mais l'app mélangeait
  toujours ses deux derniers états avec le facteur de l'horloge, qui varie d'une
  image à l'autre. L'avion dessiné faisait donc des allers-retours entre deux
  positions (d'autant plus visibles pendant un changement de couloir ou un rebond),
  et son temps de jeu reculait. La vue y voyait une nouvelle partie et remettait à
  zéro la caméra et l'attitude : d'où la téléportation. Correction :
  `rules::Game::blend_alpha` (1 dès que la partie ne vole plus). Test sans rendu : la
  position dessinée image par image, à des cadences irrégulières, pendant un crash
  de face en changement de couloir, contre la paroi et après un heurt, ne recule
  jamais et ne saute pas (le test échoue sans la correction). Reste : la faisabilité
  d'une suite d'obstacles serrés (75 m) n'est testée qu'obstacle par obstacle ; à
  juger à l'essai.
- 2026-12-07 — Deuxième essai : tout convient à l'utilisateur. Tempo 1 retenu, se
  poser sur un obstacle bas validé, décisions 26, 27 et 29 confirmées. T5 terminée :
  le tempo 1 devient les valeurs par défaut (`FlightSettings` 150 → 275 m/s, saut
  0,34 + 0,50 s ; `Lanes` saut 27 m, obstacles tous les 110 m, aussi dans
  `lanes.mjs`) ; l'option `--tempo` et les tempos 2 et 3 sont retirés du code (leurs
  valeurs restent dans la décision 27 pour C09 et C19) ; le test de faisabilité porte
  sur les valeurs par défaut. T6 faite : « Interfaces », `AGENT.md` (§1, graphe des
  modules, §5, coque web, commandes), `ROADMAP.md` (C06 livré, point de départ de C09).
- 2026-12-07 — Chantier **terminé**, validé par l'utilisateur après le deuxième essai
  (tempo 1, se poser sur un obstacle bas, crash sans saut de caméra). Explosion au
  crash : C18.
- 2026-12-13 — **Règle modifiée** (pendant C25, demandée par l'utilisateur) : un
  ordre tardif pardonné compte maintenant comme un heurt léger (décision 31 ;
  `Game::bump(nullptr, true)` quand l'avion est dégagé avant `grace_time`). Tests :
  le cas « pardonné » vérifie le heurt compté et les chasseurs ; deux pardons dans la
  fenêtre finissent la partie.
