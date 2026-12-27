# C07 — Génération du monde

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 (base), J2 | C06 (livré : collisions, `Obstacles`, `Ground`, règles) |

## Objectif

Remplacer la démo qui se répète par un **vrai monde**, généré à l'infini, et **bien
conçu pour jouer**. Quand le chantier est fini, dans `just dev` et `just web` :
- on vole **au-dessus des toits d'une ville de gratte-ciel**, sans rue : en dessous,
  le vide et les tours plus basses qui défilent ; autour, une forêt de tours ;
- les tours **plus hautes** que l'avion bouchent un couloir, les **toits à hauteur**
  de l'avion servent de route où se poser, les **antennes, grues et ballons** des
  sommets se sautent ou se passent dessous ;
- les obstacles arrivent en **enchaînements pensés** (choisir le bon couloir, sauter
  puis se baisser, une route par les toits…), jamais au hasard pur, **toujours
  franchissables**, avec assez de temps pour réagir ;
- chaque partie est différente (seed), mais une seed donnée redonne exactement le même
  monde (`--seed`) ;
- on peut **regarder les enchaînements dans la galerie** (vue couloirs) avant de les
  jouer.

## Périmètre

**Dans le périmètre :**
- **conception du gameplay d'abord** (T1, validée avant le code) : familles
  d'obstacles du monde des cimes, enchaînements, règles d'un bon niveau, temps de
  réaction ;
- nouveau module **`game/world`** : tronçons conçus à la main en données, assemblés de
  façon seedée, qui fournissent à la simulation le **sol porteur** (`sim::Ground`) et
  les **obstacles** (`sim::Obstacles`) de C05 et C06 ;
- **validateur de faisabilité** : un chemin existe toujours, avec un temps de réaction
  suffisant à la vitesse du moment ; testé sur des milliers de seeds ;
- **premiers tronçons** (une quinzaine), écrits selon la conception, prévisualisés
  dans la vue couloirs de la galerie ;
- le **monde des cimes** à l'écran : altitude de vol au-dessus des toits, tours de
  décor en dessous et sur les côtés, générées et recyclées sans allocation en partie ;
- **les modèles du monde des cimes revus** après la conception (décision 14) : un style
  propre à ce monde (de **très hauts gratte-ciel**, une palette plutôt grise), tours
  pour les trois rôles (décor, toit, obstacle), avec l'atelier C22 ;
- une **méthode de production des tronçons** par Claude, en lots, vérifiée par les
  outils (décision 15), et une **trentaine de tronçons** pour la base ;
- les **transitions entre tronçons** (décision 16) ;
- retrait de la **démo** (`demo_scenery`, `DemoGround`, `DemoObstacles`) et de la
  **commande de test « changer d'étage »** (tap, F) : c'est le monde qui fait changer
  d'étage, par ses toits ;
- option **`--seed`** (`?seed=` dans le navigateur) pour rejouer un monde.

**Hors périmètre** (et chantier qui s'en charge) :
- nouveaux types d'obstacles et leurs modèles (passerelles, câbles, trains aériens,
  obstacles mobiles…) : **C08**, type par type ; C07 dit ce dont il aura besoin ;
- courbe de difficulté (paliers, répit selon la distance, déblocages) : **C09** ; C07
  pose les marqueurs de difficulté dans les tronçons et un choix simple ;
- pièces et power-ups : **C11** ; le format des tronçons garde une place pour eux ;
- lumière, ciel et brouillard du biome, autres biomes et **transitions entre
  biomes** : **C16** (le format des tronçons les prévoit, décision 16) ;
- éditeur de tronçons dans le jeu : idée de §7 ; réglage en direct : **C19**.

## Décisions de conception

Validées par l'utilisateur le 2026-12-07 (décisions 1 à 16), puis 17 (2026-12-07),
18 et 19 (2026-12-08). Toutes sont validées ; aucune n'est ouverte. Les points encore
ouverts pour la suite sont dans « Risques et questions ouvertes » et dans la roadmap
(C08, C09, C11, C16).

1. **Premier monde : « les cimes »** (nom provisoire), au-dessus des toits d'une ville
   de gratte-ciel, sans rue. *Accepté par l'utilisateur* ; il remplace la ville
   portuaire comme premier biome (ROADMAP §6). Le générateur ne connaît pas le biome :
   un autre monde (canyon, mer de nuages…) réutilisera le même principe.
2. **L'avion ne tombe jamais dans le vide** : quitter un toit le ramène à son
   **altitude de vol** ; on ne perd qu'en heurtant un obstacle (règles de C06).
   *Accepté par l'utilisateur.*
3. **La conception du gameplay passe avant le code** (T1, puis pause). *Accepté par
   l'utilisateur.*
4. **Trois rôles pour une tour, selon la hauteur de son toit** : nettement plus bas que
   l'altitude de vol = **décor** (sous l'avion, jamais touché) ; à hauteur de vol =
   **toit** où l'on se pose et roule (l'étage haut de C05, sol porteur) ; plus haut =
   **obstacle** qui bouche le couloir. Une seule règle, lisible d'un coup d'œil par le
   joueur.
5. **L'altitude de vol est le « sol » de C05** : le monde fournit un `sim::Ground` dont
   la surface de base est un plancher invisible au-dessus des tours basses, et dont les
   toits à hauteur de vol sont l'étage haut. Rien ne change dans le pilotage de C05 ni
   dans les collisions de C06 : on réutilise `Ground`, `Obstacles` et `Flight::perch`.
6. **Le monde est fait de tronçons écrits à la main** (décision de ROADMAP §3), décrits
   en données : obstacles par couloir et par distance, toits, marqueurs de difficulté,
   place réservée aux pièces (C11). Ils sont écrits dans une liste en JavaScript
   (comme les modèles de C22) qui produit un fichier de données lu par le jeu **et**
   par la galerie : une seule source, prévisualisable. Le format exact est fixé par la
   note de T1.
7. **L'espacement se compte en temps de réaction, pas en mètres** : à 275 m/s, 110 m
   ne laissent que 0,4 s. Un tronçon dit « il faut au moins X s entre ces deux
   manœuvres » ; l'assembleur et le validateur convertissent en mètres selon la
   vitesse. C'est la base de C09.
8. **Assemblage seedé et validé** : le générateur choisit les tronçons au hasard
   (seed), en respectant des règles de raccord (le couloir libre à la sortie d'un
   tronçon est atteignable à l'entrée du suivant) ; le **validateur** vérifie qu'un
   chemin existe toujours. Il est testé sur des milliers de seeds, et refuse un
   tronçon mal écrit dès les tests.
9. **Décor procédural séparé des obstacles** : les tours de décor (en dessous, sur les
   côtés) viennent d'un générateur à part, jamais d'un tronçon ; elles ne comptent pas
   pour les collisions. Le joueur voit une ville dense sans que le jeu en devienne
   illisible.
10. **Zéro allocation en partie, précision loin de l'origine** : tronçons et décor sont
    recyclés (fenêtre glissante devant l'avion), positions en `f64` converties en
    relatif comme le rendu (C01) et les collisions (C06).
11. **Le monde est déterministe** : même seed, même monde, sur la même machine (limite
    déjà notée en C06). Option `--seed` / `?seed=` pour rejouer.
12. **Fin de la commande « changer d'étage »** (`Command::SwitchFloor`, tap et F) :
    demandé par l'utilisateur, c'était devenu de la triche. On monte sur un toit en le
    rejoignant (de côté ou en sautant), comme prévu par C05. *Depuis T7b (décision 19) :
    par la rampe, l'escalier ou un saut depuis un appui ; plus de saut depuis le
    plancher.* En vol, `Action` ne fait
    plus rien.
13. **Pas de nouveau type d'obstacle dans C07** : tours, antennes, grues, ballons
    seulement. Les nouveaux types (passerelles entre tours, câbles, trains aériens…)
    sont pour **C08**, chacun validé par l'utilisateur (*accepté par l'utilisateur*).
14. **Des modèles adaptés au monde des cimes**, revus juste après la conception
    (demandé par l'utilisateur) : de très hauts gratte-ciel, un style et une palette
    propres à ce monde (plutôt gris, à confirmer), des variantes pour les trois rôles
    de la décision 4 et pour la variété du décor. Avec l'atelier C22, validés dans la
    galerie **avec l'avion et la grille** (on juge un modèle en situation). **Tours sans base** (précisé par l'utilisateur) : le
    bas des tours se perd dans un brouillard sous l'avion, donc les modèles s'arrêtent
    sous la limite du brouillard (moins de triangles, des tours aussi hautes qu'on
    veut). Il faut alors un **brouillard en hauteur** (de plus en plus dense vers le
    bas), en plus du brouillard de distance de C01 : une version simple en T6, réglée
    par biome en C16. La lumière et l'ambiance complètes restent pour C16.
15. **Beaucoup de tronçons, produits par Claude avec une méthode outillée** (demandé
    par l'utilisateur) : la note de T1 définit des **motifs** (petits enchaînements
    nommés, réutilisables) et des règles de composition ; Claude écrit les tronçons
    **par lots** à partir des motifs ; chaque lot passe automatiquement le validateur
    et des mesures (variété, difficulté, temps de réaction), puis l'utilisateur le
    regarde dans la galerie (une planche de tous les tronçons du lot). Des variantes
    automatiques (miroir gauche-droite, décalage de couloir) multiplient le nombre sans
    effort. On s'inspire des **principes** du genre (Subway Surfers : lisibilité, choix
    de chemin, routes par les toits, rythme) sans recopier ses tronçons. Objectif : une
    trentaine pour la base de C07, davantage avec C08 et C09.
16. **Transitions soignées** (demandé par l'utilisateur) : chaque tronçon déclare son
    entrée et sa sortie (couloirs libres, étage, intensité) ; l'assembleur ne colle que
    des tronçons compatibles et place des **zones de respiration** et des accès aux
    toits (rampes, toits en escalier) pour que l'enchaînement reste fluide et lisible.
    Le format prévoit aussi les transitions entre biomes (C16).
17. **Retours sur la note de conception** (validée par l'utilisateur le 2026-12-07) :
    - **plus de ballons dans le monde des cimes** : des **hélicoptères en vol
      stationnaire** reprennent leurs deux rôles (l'hélico seul, haut : passer dessous ;
      l'hélico porteur, sa charge suspendue à hauteur de vol : sauter ou changer de
      couloir). Immobiles dans C07 ; s'ils bougent un jour, c'est C08. Ce n'est pas un
      nouveau type au sens de la décision 13 : le même rôle, un autre modèle ;
    - **grues revues** : de vraies **grues de chantier hautes** (mât de tour qui monte
      du brouillard, flèche), cohérentes avec les gratte-ciel ; on passe toujours sous
      la flèche ;
    - **immeubles allongés avec une rampe à l'avant**, comme les trains d'un runner :
      c'est la forme principale du toit (route des toits, montée…), en longueurs
      variées ; on y monte par la rampe, le saut de face reste un bonus (question 1) ;
    - **questions 1 à 13 tranchées** selon les recommandations de la note.
18. **Réglages du lot 1 de T7** (validés par l'utilisateur le 2026-12-08, après avoir
    rejoué : « ça devrait aller ») : un changement de couloir forcé laisse une
    **fenêtre d'au moins 0,5 s**, et **0,7 s juste après un autre** ; `mast-corridor`
    en difficulté 2, classe normale ; l'avion **reste baissé tant qu'un obstacle est
    au-dessus**, mais un baissé lancé beaucoup trop tôt (plus de 0,62 s) remonte quand
    même avant l'obstacle ; identifiants des données en anglais (valeurs comprises).
19. **Réglages du lot 2 de T7** (validés par l'utilisateur le 2026-12-08, après avoir
    rejoué) : **toit à +44 m** (hors de portée d'un saut depuis le plancher, ventre à
    38,5 m) et **trois marches de 11 m** (+11, +22, +33) ; on monte sur un toit par la
    rampe, l'escalier ou un saut depuis un **appui** (mât, château d'eau) ; les **flancs
    des rampes et des escaliers sont des murs** (parapets), heurt de côté sans crash ;
    **difficulté estimée** = 1 + 2 × manœuvres par seconde du chemin le plus simple (le
    moins de manœuvres) + une par classe plus serrée que normal ; **classe mesurée avec
    un préavis** (on répond à une rangée une fois la précédente passée). Ceci remplace
    le « saut de côté » sur un toit des décisions 12 et 17.

## Conception

Note de T1 (2026-12-07), **validée par l'utilisateur** le 2026-12-07 avec les retours
de la décision 17 (hélicoptères, grues hautes, immeubles allongés à rampe), déjà
intégrés ci-dessous. Elle s'appuie sur les décisions 1 à 16 et sur le rythme de C06 (tempo 1 : 150 → 275 m/s, saut de 27 m en
0,84 s). La partie A décrit le jeu, sans code ; la partie B dit comment le construire ;
les questions à trancher sont à la fin.

### A. Gameplay

#### A1. Le monde vu par le joueur

L'avion vole à son **altitude de vol** : pour la simulation, c'est un plancher
invisible (y = 0) ; dessous, le vide et les toits des tours basses qui défilent, de
plus en plus noyés dans le brouillard. Une tour a **trois hauteurs possibles, pas
plus** (décision 4), comptées depuis ce plancher :

| Rôle | Hauteur du toit | Pour le joueur |
|---|---|---|
| **Décor** | 20 m sous le plancher ou plus bas | jamais touché, il défile en dessous |
| **Toit** | +44 m (l'étage haut de C05 ; +36 m jusqu'à T7a) | un **immeuble allongé**, comme un train : une route où l'on roule, rejointe par la **rampe** à son avant, l'**escalier**, ou un saut depuis un **appui** (mât) ; sans rampe, **sa face avant est un mur** quand on arrive par le bas ; **hors de portée d'un saut depuis le plancher** (T7b) |
| **Tour-obstacle** | +120 à +220 m | bouche le couloir à toutes les hauteurs : changer de couloir |

Repères (centre de l'avion, boîte de collision de C06) : en roulant, le ventre est à
11,5 m au-dessus de la surface et le dos à 17,4 m ; baissé, le dos descend à 11,4 m ;
au sommet d'un saut, le ventre est à 38,5 m : sous le toit (+44 m), avec 5,5 m de
marge ; depuis un mât (+20 m) ou un château d'eau (+22 m), où l'avion est posé, il
monte à 47 ou 49 m : au-dessus du toit, avec 3 à 5 m de marge (l'**appui**, T7b,
demandé par l'utilisateur). Les objets ci-dessous sont placés par
rapport à la surface où ils se trouvent (le plancher ou un toit) : un même objet a la
même hauteur partout.

#### A2. Familles d'obstacles (aucun nouveau type, décision 13)

| Lettre | Famille | Où | Hauteur (au-dessus de la surface) | Esquive | Modèle (T2) |
|---|---|---|---|---|---|
| `##` | **Tour-obstacle** | un couloir entier | sommet à +120 m ou plus | changer de couloir | gratte-ciel élancé, sommet qui sort de l'écran |
| `==` | **Toit** (immeuble allongé) | un couloir, sur une longueur | surface à +44 m | y monter (rampe, escalier, saut depuis un mât) ou l'éviter ; de face par le bas = crash ; un saut depuis le plancher ne l'atteint pas, ni de face ni de côté | immeuble allongé : sections de 60 à 120 m mises bout à bout, dessus clair balisé |
| `A` | **Tour télécom** (mât trapu) | sort d'une tour basse, ou posée sur un toit | cabine à +20 m, pointe à +25 m | **sauter** ; retomber dessus = se poser (C06) | pylône trapu de 18 à 24 m de large au pied, bandes rouges et blanches, grosses paraboles |
| `W` | **Château d'eau** | sur un toit seulement | sommet à +22 m | **sauter** | grosse cuve rouge de 22 m de large sur quatre pieds épais |
| `H` | **Hélicoptère** (seul, en stationnaire) | au-dessus d'un couloir | bas de sa charge à +14,5 m, haut de la cabine vers +43 m (T6 : ne se saute plus) | **se baisser** (ou changer de couloir) | hélico trapu (cabine de 11 m, rotor de 31 m, à peu près un couloir), nez vers l'avion ; sous lui pend un gros **module technique** de 24 m de large et 12 m de haut, bas rayé jaune et noir |
| `h` | **Hélicoptère porteur** | au-dessus d'un couloir, sa charge pend à hauteur de vol | charge de +2 à +11 m, haut de la cabine vers +27 m | **sauter** ou changer de couloir | le même hélico, sa charge : un panneau de façade de 30 m de large |
| `G` | **Flèche de grue** | une grue de chantier haute dont le mât monte du brouillard au bord de la grille ; sa flèche traverse un ou deux couloirs | bas à +14,5 m | **se baisser** (ou changer de couloir) | grue à tour, jaune, flèche épaisse et lisible |

Deux accès aux toits complètent la liste ; ce ne sont pas des obstacles :

| Lettre | Accès | Effet |
|---|---|---|
| `/` | **Rampe** | l'avant d'un immeuble allongé : 180 m de pente (14°) jusqu'au toit ; **ses flancs sont des murs** (parapets) : on n'y entre que par son pied, à l'avant (T7b) ; d'une rampe voisine à la même hauteur, on passe |
| `1`, `2`, `3` | **Marches** (+11, +22, +33 m) | un « toit en escalier » : quatre montées de 11 m que l'avion monte sans sauter (vol soulevé en douceur, C05) ; flancs = murs, comme la rampe |

Ce qu'on peut faire avec si peu de types : choisir un couloir (tours), sauter
(antennes, hélicos porteurs), se baisser (hélicos, grues), **changer d'étage** (toits,
rampes, escaliers, fins de toit) et **choisir une route** (en haut ou en bas). C'est
assez pour une trentaine de tronçons distincts ; au-delà, les enchaînements se
ressembleront : c'est ce qu'apportera C08 (A5).

#### A3. Comment lire un enchaînement

Une grille par enchaînement, comme l'écran du joueur : **l'avion arrive par le bas** et
lit vers le haut. Trois colonnes : G (gauche), C (centre), D (droite). Une case fait
deux caractères : le **sol** puis l'**objet**.

- Sol : `.` plancher (le vide dessous), `=` toit, `/` rampe (un immeuble allongé
  commence ici par sa rampe), `1` `2` marches, `#` tour-obstacle (`##`).
- Objet : `.` rien, `A` antenne, `W` château d'eau, `H` hélicoptère, `h` hélicoptère
  porteur, `G` flèche de grue.
- Exemples : `..` vide ; `.A` antenne sur le plancher ; `=H` hélico au-dessus d'un
  toit ; `==` toit nu.
- La colonne de gauche est l'**écart avec la rangée du dessous, en secondes** (à la
  vitesse du moment ; décision 7). Une case `==` répétée d'une rangée à l'autre est un
  toit continu : le même immeuble allongé. Un `==` qui suit un `..` commence un
  immeuble sans rampe (un mur de face).

Le **temps de réaction** `tr` est le temps libre du joueur : entre la fin de la
manœuvre précédente (ou l'entrée dans le tronçon) et l'instant où il doit commencer la
suivante. Quatre classes, réglables d'un seul endroit (C09) :

| Classe | `tr` | à 150 m/s | à 275 m/s | Usage |
|---|---|---|---|---|
| large | 1,0 s | 150 m | 275 m | un choix de route à lire, début de partie |
| normal | 0,7 s | 105 m | 193 m | le cas courant (≈ les 110 m de C06 au départ) |
| serré | 0,5 s | 75 m | 138 m | deuxième manœuvre d'un enchaînement connu |
| réflexe | 0,35 s | 53 m | 96 m | seulement la suite d'un geste déjà engagé ; **jamais en dessous** |

Durées des manœuvres (C05, C06) : un couloir 0,2 s, deux couloirs 0,3 s, saut 0,84 s,
baissé 0,62 s, chute d'un toit 0,64 s (0,58 s avec le toit à +36 m). Le passage d'une tour (36 m de profondeur plus
les 43 m de l'avion) prend 0,53 s à 150 m/s et 0,29 s à 275 m/s : on ne change pas
de couloir avant de l'avoir dépassée. Un saut franchit au plus 45 m de profondeur
d'obstacle à 150 m/s : les obstacles à sauter en font moins de 30.

#### A4. Les enchaînements (motifs)

Chacun est un **motif** nommé, la brique des tronçons (B7) ; entre parenthèses, son
identifiant dans les données (`tools/world/motifs.mjs`, en anglais comme tous les
identifiants des données). Pour chacun : la
manœuvre attendue, le `tr` minimal et l'écart à écrire entre ses rangées (seconde,
puis mètres à 150 et 275 m/s).

**1. La porte** (`gate`) — deux tours, un passage.
```
+0.9  ## .. ##
```
Aller au centre. `tr` normal (0,7 s : 105 / 193 m) depuis l'entrée ; écart 0,9 s
(135 / 248 m). Le motif le plus simple, pour débuter et pour les respirations.

**2. Le slalom** (`slalom`) — à gauche, puis tout à droite.
```
+1.4  ## ## ..
+0.9  .. ## ##
```
Couloir G, puis deux couloirs vers D une fois la tour dépassée. `tr` serré (0,5 s :
75 / 138 m) ; écart 1,4 s (210 / 385 m) = passage 0,53 + deux couloirs 0,3 + 0,5.

**3. Le zigzag** (`zigzag`) — trois rangées qui obligent à zigzaguer.
```
+1.3  .. ## ##
+1.3  ## .. ##
+0.9  ## ## ..
```
D, C, G, un couloir à la fois. `tr` serré ; écart 1,3 s (195 / 358 m).

**4. La barrière** (`barrier`) — des antennes partout.
```
+1.0  .A .A .A
```
Sauter. `tr` normal (105 / 193 m) ; écart 1,0 s (150 / 275 m). Sauter trop tôt fait
retomber sur l'antenne : on s'y pose (C06, décision 21), pas de crash.

**5. Sous les hélicos** (`helicopters`) — passer dessous, ou chercher le trou.
```
+1.0  .H .H ##
```
Se baisser en G ou en C. `tr` normal ; écart 1,0 s.

**6. La vague** (`wave`) — sauter, puis se baisser.
```
+1.5  .H .H .H
+1.0  .A .A .A
```
Sauter les antennes, se baisser sous les hélicos à la retombée (le joueur habile fait
« bas » pendant le saut pour retomber plus vite). `tr` serré (75 / 138 m) après
l'atterrissage ; écart 1,5 s (225 / 413 m) = saut 0,84 + 0,5 + marge.

**7. Haut ou bas ?** (`high-low`) — deux esquives différentes côte à côte.
```
+1.0  .A .H ##
```
Sauter en G ou se baisser en C : on lit la hauteur avant de choisir. `tr` normal ;
écart 1,0 s. C'est le motif qui teste la lisibilité des hauteurs (A6).

**8. L'hélico porteur** (`carrier`) — une charge suspendue à hauteur de vol.
```
+0.9  .. .h ..
```
Sauter par-dessus la charge ou changer de couloir. `tr` normal. Pour les débuts et les
respirations.

**9. La montée** (`climb`) — un immeuble allongé et sa rampe.
```
+1.4  == == ==
+1.0  .. // ..
```
Rejoindre C avant le pied de la rampe, puis monter : en haut, trois toits côte à côte
où l'on change de couloir librement. Les immeubles G et D commencent par un mur : il
faut être en C. `tr` normal avant la rampe. La rampe fait toujours 180 m (c'est un
modèle) : 1,2 s à 150 m/s, 0,65 s à 275 m/s ; la rangée qui suit un `/` est donc au
moins 1,2 s plus loin.

**10. L'escalier** (`stairs`) — trois marches de 11 m, l'autre façon de monter.
```
+0.5  .. == ..
+0.5  .. 3. ..
+0.5  .. 2. ..
+1.0  .. 1. ..
```
Rester en C : l'avion est soulevé de marche en marche, sans sauter. Écart 0,5 s par
marche (75 / 138 m). Accès plus court qu'une rampe, moins lisible : à juger (question 3).

**11. La route des toits** (`roofs`) — rouler sur les toits et y esquiver.
```
+1.0  == =A ==
+1.0  =H == =W
+1.0  == == ==
```
Sur les toits : se baisser sous l'hélico en G ou changer de couloir, puis sauter le
château d'eau ou changer de couloir. Les mêmes esquives qu'en bas, 44 m plus haut.
`tr` normal ; écart 1,0 s.

**12. Le plongeon** (`dive`) — la fin du toit, puis un obstacle en bas.
```
+1.3  .A ## ##
+0.5  .. .. ..      ← le toit s'arrête : chute de 44 m
+1.0  == == ==
```
L'avion tombe (0,64 s), puis va à gauche et saute. **Rien dans la zone de chute** ;
`tr` normal après l'atterrissage : 1,3 s (195 / 358 m) entre la fin du toit et
l'obstacle.

**13. La marche haute (l'appui)** (`high-step`) — se poser sur un mât pour sauter sur
un toit (revu en T7b : un saut depuis le plancher n'atteint plus les toits).
```
+1.0  == .A ##
+0.6  == .. ..
+1.0  .A .. ..
```
En G, sauter pour se poser sur le mât, puis sauter de nouveau depuis le mât : on
monte sur le toit G qui commence 0,6 s plus loin (le ventre passe au-dessus du toit
pendant 0,3 s environ, de face ou de côté). Sinon, en bas, sauter le mât en C. Route
**bonus** seulement (pièces, C11), jamais la seule sortie. `tr` normal.

**14. La fourche** (`fork`) — deux routes, à choisir.
```
+1.5  =A ## .H
+1.4  == .. .A
+1.0  // ## ..
```
À gauche, la rampe puis les toits (une antenne à sauter) ; à droite, en bas, sauter
puis se baisser (une vague). Les deux passent ; celle du haut rapportera plus (C11).
`tr` large (1,0 s : 150 / 275 m) pour lire le choix dès la première tour centrale.

**15. La respiration** (`breather`) — rien à éviter pendant 1,5 à 3 s ; le décor fait le spectacle
(une très haute tour qui passe au bord de la grille, une trouée dans la ville). Elle
sert aussi de **raccord** entre deux tronçons (B2).

#### A5. Règles d'un bon niveau

1. **Toujours une sortie.** Chaque rangée laisse au moins un passage : un couloir
   libre, un saut ou un baissé possibles ; jamais `## ## ##` ; jamais un obstacle à
   sauter sous un autre qui empêche le saut. Le validateur le prouve (B4).
2. **Le temps de réaction d'abord.** Entre deux manœuvres obligées, au moins la classe
   déclarée, et jamais moins de 0,35 s, **à toutes les vitesses** : les écarts sont en
   secondes, convertis en mètres à la vitesse du moment. **Un changement de couloir
   forcé** (un obstacle dans le couloir à la rangée suivante) laisse une **fenêtre**
   d'au moins 0,5 s (serré), et d'au moins **0,7 s (normal) s'il suit un autre
   changement forcé** (gauche-droite-gauche entre des mâts) : la fenêtre est le temps
   réel pour commencer le changement, entre le moment où l'arrière de l'avion a passé
   l'obstacle d'avant et celui où son nez arriverait sur le suivant. La longueur de
   l'avion (43 m) et la profondeur des obstacles (22 m pour un mât) en mangent une
   bonne part : à 150 m/s, deux rangées de mâts à 0,9 s ne laissent que 0,5 s
   (T7a, demandé par l'utilisateur).
3. **Pas de piège invisible.** Tout ce qui oblige à agir est visible au moins 1,5 s
   avant (brouillard de distance : 450 m de vue nette à 275 m/s, c'est juste) ; rien
   dans la zone de chute d'un toit ; pas d'obstacle obligatoire caché derrière une
   tour dans le couloir où il faut aller ; pas de **cul-de-sac** : une route qui
   paraît bonne ne se ferme pas avec moins de `tr` pour en sortir.
4. **La hauteur se lit d'un coup d'œil** : trois hauteurs de tour seulement (A1), une
   lettre = une hauteur partout, une forme et une couleur par rôle (B8).
5. **De la variété** : au moins deux manœuvres différentes par tronçon ; sur cinq
   tronçons de suite, toutes les familles (couloir, saut, baissé, toit) ; pas le même
   tronçon (ni son miroir) dans les six derniers.
6. **Tension et répit en alternance** : chaque tronçon a une intensité (calme,
   soutenu, intense) ; après un ou deux intenses, un calme ou une respiration ; une
   respiration au moins toutes les 30 s environ (C09 réglera).
7. **Des choix** : les meilleurs tronçons offrent deux routes (sûre ou payante :
   toits, pièces), pas une seule bonne réponse.
8. **Un début doux** : le premier tronçon d'une partie est calme (décollage, C13).

#### A6. Ce que C07 demande aux autres chantiers

- **C08 (catalogue d'obstacles)** : des types qui changent les **hauteurs** et les
  **longueurs**, ce qui manque le plus : passerelles entre tours (se baisser sur deux
  ou trois couloirs), câbles (sauter ou se baisser), bras de grue haut qui interdit le
  saut, trains aériens (un toit qui bouge), hélicoptères qui se déplacent d'un couloir à
  l'autre (décision 17), toits à deux étages
  (+72 m). Chaque type ajoute **une lettre** à la notation, sa règle dans le
  validateur et son modèle.
  **Plus de variété « à passer dessous »** (remarque de l'utilisateur après T2) : dans
  les cimes, seuls l'hélicoptère seul et la flèche de grue s'esquivent en se baissant.
  Il en faut d'autres : passerelles entre tours, câbles tendus, enseignes ou panneaux
  suspendus, nacelles de laveurs de vitres…
- **C09 (difficulté)** : régler les quatre classes de `tr` selon la vitesse, la
  courbe de vitesse, les paliers qui débloquent les tronçons de difficulté 3 à 5, la
  fréquence des respirations et l'alternance des intensités. C07 fournit les
  marqueurs (difficulté 1 à 5, intensité, motifs) et les mesures (B7).
- **C11 (pièces et power-ups)** : le format garde une place pour les pièces dans
  chaque case (B1) ; par défaut, des pièces le long du **chemin trouvé par le
  validateur** (elles guident vers une sortie) et sur les routes bonus. La
  **postcombustion** (vol au-dessus de tout) demande soit des tours-obstacles plafonnées
  sous son altitude, soit un passage sans obstacles pendant qu'elle dure (question 10).

### B. Technique

#### B1. Format des tronçons

Une seule source (décision 6) : des fichiers JavaScript dans `tools/world/segments/`
(un par lot), comme les modèles de C22. `just segments` (appelé aussi par
`just assets`) les lit, fabrique les variantes, les vérifie et écrit
`assets/world/segments.json`, lu par le jeu **et** par la galerie.

```js
// tools/world/segments/lot-01.mjs
export const LOT = [
  {
    id: "short-slalom",     // identifiants en anglais (AGENT.md §5)
    idea: "une tour à droite, puis deux à gauche : zigzag de base",
    motifs: ["slalom"],
    difficulty: 2,          // 1 (facile) à 5 (expert) : marqueur pour C09
    intensity: "steady",    // calm | steady | intense (calme, soutenu, intense)
    reaction: "tight",      // wide | normal | tight | reflex (A3 : large … réflexe) :
                            // la classe la plus serrée voulue ; mesurée et vérifiée
    biomes: ["cimes"],      // ou "*" : tout biome (C16)
    variants: ["mirror"],   // variantes automatiques (B7) : mirror, shift
    grid: `
      +1.4  ## ## ..
      +0.9  .. ## ##
    `,
  },
];
```

- **La grille est la notation de A3**, recopiée telle quelle : ce qu'on lit dans
  cette note est ce qu'on écrit. Une case peut porter un **troisième caractère**,
  réservé à C11 (`o` pièces, `*` power-up) : `==o`.
- **Écarts en secondes**, convertis en mètres par l'assembleur (B3). S'étirent avec la
  vitesse : les écarts et la longueur des immeubles allongés (des sections de 60, 90 et
  120 m mises bout à bout, la dernière étirée le long de z d'au plus 25 %). Ne
  s'étirent pas : les obstacles et la rampe (180 m), qui sont des modèles ; la rangée
  qui suit un `/` est au moins à 1,2 s.
- **Entrée et sortie** (décision 16) calculées par l'outil depuis la première et la
  dernière rangée, écrites dans le JSON : couloirs libres, étage de chaque couloir
  (plancher ou toit), intensité. Un auteur peut les restreindre (`entry: { lanes: "C" }`).
- **Biome et transitions** : `biomes` dit où un tronçon peut sortir ;
  `kind: "transition"` (réservé à C16) marquera les tronçons de passage d'un biome à
  l'autre. Le générateur ne connaît pas les biomes autrement (décision 1).
- Le choix du **modèle** (variante) de chaque lettre est fait par le monde, seedé :
  la lettre fixe le rôle et la hauteur, la variante n'apporte que de la variété.

#### B2. Raccords et transitions (décision 16)

Entre deux tronçons, l'assembleur place toujours un **raccord** : une respiration de
0,6 à 3 s selon l'intensité de sortie et d'entrée. Sa durée minimale est calculée :
la distance entre les couloirs libres de la sortie et ceux de l'entrée (0, 1 ou 2
couloirs : 0, 0,2, 0,3 s) plus `tr` normal ; plus la chute (0,58 s) si l'on quitte un
toit.

- **Toits** : un tronçon qui finit sur les toits ne s'enchaîne qu'avec un tronçon qui
  commence sur les toits dans les mêmes couloirs (la route continue), ou avec un
  raccord « fin de toit » (motif 12) ; un tronçon qui commence sur les toits est
  précédé d'un raccord « accès » : rampe (motif 9) ou escalier (motif 10) dans un
  couloir libre de la sortie précédente.
- **Intensité** : pas deux intenses de suite sans raccord long ; un tronçon calme
  après deux intenses.
- **Biomes (C16)** : un tronçon `transition` entre deux biomes, plus tard.

#### B3. Assemblage seedé

- **Hasard** : le hachage splitmix64 existe déjà, **en deux copies** (`game/sim/src/demo_scenery.cpp`
  et `game/rules/src/game.cpp`). T3 le déplace dans `core` (`g2t/core/random.hpp` :
  `mix64`, et un petit générateur `Random` avec `next()`, `below(n)`, `unit()`), avec
  ses tests, et retire les copies (AGENT.md §5, « Réutiliser avant d'écrire »).
- **Choix du tronçon suivant**, à partir de `mix64(seed, numéro du tronçon)` (même
  seed, même suite) : parmi les tronçons du biome, compatibles avec la sortie
  précédente, de difficulté autorisée à cette distance (un choix simple pour C07 :
  1–2 au départ, jusqu'à 3 après 1 km, jusqu'à 5 après 3 km ; C09 le remplacera),
  hors des six derniers, pondérés pour l'alternance des intensités et la variété des
  motifs.
- **Secondes → mètres** avec la vitesse **prévue** à cet endroit : celle de la courbe
  de `FlightSettings` sans aucun heurt. C'est une borne haute (un heurt ne fait que
  ralentir, donc donne plus de temps) et elle ne dépend que de la seed et du départ :
  le monde reste déterministe (décision 11).
- `--seed` (natif) et `?seed=` (navigateur) fixent la seed de la première partie ;
  `rules::Game` dérive déjà celle des suivantes.

#### B4. Validateur : prouver qu'un chemin existe

Deux étages, l'un rapide pour chercher, l'autre exact pour vérifier.

1. **Recherche sur une grille abstraite.** L'état du joueur : couloir (ou entre deux
   couloirs), étage (plancher, marche, toit), phase verticale (roule, saut à l'instant
   k, baissé à l'instant k, chute), temps depuis sa dernière décision. Le temps avance
   par pas de 1/60 s le long du tronçon assemblé, converti en mètres à la vitesse
   choisie. À chaque pas, le joueur peut ne rien faire ou décider (gauche, droite,
   deux couloirs, sauter, se baisser, sauter + couloir), **mais au plus une décision
   tous les `tr`** (la classe déclarée par le tronçon) : c'est le temps de réaction,
   intégré au modèle du joueur. Un état
   est éliminé s'il touche une boîte d'obstacle (gonflée d'une marge de 1 m) ou une
   face de toit. La recherche en largeur, avec fusion des états identiques, garde
   quelques centaines d'états par pas : un tronçon se vérifie en quelques
   millisecondes. Elle rend le **chemin** (la liste des décisions datées), le `tr`
   le plus serré rencontré et le nombre de routes distinctes.
2. **Rejeu dans la vraie simulation.** Le chemin trouvé est rejoué en ordres datés
   dans `sim::Simulation`, avec le `Ground` et les `Obstacles` du monde : aucun
   contact autre que « posé » ne doit arriver. Si le rejeu échoue alors que la grille
   disait oui, c'est la grille qui se trompe : le test échoue et le montre.

Vitesses vérifiées : **150 et 275 m/s** constantes (les obstacles passent plus
lentement à 150, les sauts couvrent plus à 275 : les deux extrêmes comptent), et la
**courbe prévue** pour les seeds. Les tests passent **chaque tronçon** (et ses
variantes) à 150 et 275, **chaque paire de raccords possible**, et **plusieurs
milliers de seeds** sur trois minutes de jeu chacune. Un tronçon infranchissable
écrit exprès (`## ## ##`, ou une vague trop serrée) doit être refusé avec un message
lisible : tronçon, rangée, couloir, raison.

Le validateur est écrit en **C++ seulement**, dans `game/world` (une seule vérité,
la même que le jeu) ; un petit programme natif `tools/world-check` le lance pour
`just segments` et écrit un rapport (`segments-report.json` : mesures et chemins) que
la galerie affiche.

#### B5. Module `game/world`, recyclage et API envisagée

Place dans le graphe (AGENT.md §4, déjà prévue) : `world → core, sim` ; `rules → core,
world, sim`. Nouveau : **`view → world`** pour dessiner toits, rampes, obstacles et
décor (question 7). Lecture du JSON avec yyjson en dépendance privée (comme
`assets`) ; l'app charge le fichier avec `FileLoader` et passe les octets : `world`
ne voit ni plateforme ni GPU.

**Fenêtre glissante, sans allocation.** Un anneau de 8 tronçons placés (assez pour
couvrir 150 m derrière l'avion et la fin du brouillard, 1 400 m, devant) ; chaque
tronçon placé a des tableaux de capacité fixe (obstacles, toits, rampes). Quand
l'avion dépasse un tronçon, sa place est réutilisée pour le suivant. Positions de
départ en `f64` ; dans un tronçon, tout est en `f32` relatif à son départ (quelques
km au plus) ; `Ground::surface(lane, z)` soustrait d'abord le départ, comme le rendu
(C01) et les collisions (C06). Identifiants d'obstacles croissants le long de z :
`gather` les rend déjà dans l'ordre demandé.

```cpp
namespace g2t::world {

// Parsed once at startup from assets/world/segments.json.
class SegmentLibrary {
public:
    static std::expected<SegmentLibrary, ParseError> parse(std::span<const std::byte> json,
                                                           const sim::ShapeTable& shapes);
};

struct WorldSettings { /* reaction classes, window ahead/behind, difficulty by distance */ };

class World {
public:
    World(const SegmentLibrary& library, const sim::ShapeTable& shapes,
          const sim::FlightSettings& flight, const WorldSettings& settings = {});

    void reset(u64 seed, f64 start_distance) noexcept; // a new game
    void advance(f64 plane_distance) noexcept;         // recycle behind, assemble ahead

    [[nodiscard]] const sim::Ground&    ground() const noexcept;    // roofs, ramps, steps
    [[nodiscard]] const sim::Obstacles& obstacles() const noexcept; // towers, antennas...
    [[nodiscard]] sim::Environment      environment() const noexcept;

    // For the view and the gallery: placed segments, their pieces and models.
    template <typename Visit> void for_each_piece(f64 from, f64 to, const Visit& visit) const;
};

// Decor (decision 9): stateless, from (seed, block); never collides.
template <typename Visit>
void for_each_skyline_tower(u64 seed, f64 from, f64 to, const World& world, const Visit& visit);

// Validator (B4).
[[nodiscard]] Feasibility check(const SegmentLibrary& library, SegmentIndex segment, f32 speed);
[[nodiscard]] Feasibility check(const World& world, f64 from, f64 to);

} // namespace g2t::world
```

**Branchement** : `rules::Game` prend un `world::World&` à la place de
`sim::Environment` ; à chaque nouvelle partie, il appelle `world.reset(seed, départ)`
(la seed de la partie, qu'il dérive déjà) ; avant chaque pas de simulation,
`world.advance(distance de l'avion)`. La simulation reçoit `world.environment()` :
**rien ne change** dans `sim::Flight` ni dans les collisions (décision 5). Le toit
vaut `upper_height − ground_height` (44 m depuis T7b) de `Lanes`, les marches un
quart, la moitié et trois quarts : pas de nombre recopié. `Lanes::obstacle_spacing` (110 m de la démo) disparaît
avec la démo.

#### B6. Décor procédural, séparé (décision 9)

Un générateur sans état : la ville est découpée en blocs (un bloc = 60 m de long sur
une bande de couloir) ; chaque tour de décor se déduit de `mix64(seed, bloc)` (modèle,
variante, hauteur, rotation), sans rien garder en mémoire, comme le décor de démo.

- **Sous la grille** : des toits de décor à −20 m et plus bas, là où le tronçon a une
  case `..` ; sous les toits et les tours du tronçon, rien (ils ont déjà leur tour).
- **Sur les côtés**, jusqu'à ±600 m : une forêt de tours, quelques-unes **plus hautes
  que le vol**, hors des couloirs (elles donnent l'impression de hauteur sans gêner).
- Rien du décor n'est donné à la simulation. Budget : instancing de C01, un appel de
  dessin par modèle ; mesuré sur téléphone à la pause de T6.

#### B7. Méthode de production des tronçons (décision 15)

1. **Motifs** : les quinze de A4, rangés dans `tools/world/motifs.mjs` (nom, grille,
   manœuvres, `tr`). Un tronçon se compose de **deux à cinq motifs** (4 à 10 s), avec
   une **idée** en une phrase ; au plus une combinaison nouvelle par tronçon.
2. **Règles de composition** : celles de A5, plus : jamais deux fois le même motif
   d'affilée (sauf le zigzag) ; la difficulté d'un tronçon = celle de son motif le
   plus dur, +1 si deux motifs serrés se suivent ; finir sur une rangée qui laisse au
   moins deux couloirs libres (raccords plus faciles).
3. **Lots** : Claude écrit un lot de 10 à 15 tronçons dans un fichier ; `just segments`
   le vérifie et le mesure ; une erreur s'affiche avec tronçon, rangée et couloir.
4. **Variantes automatiques** : **miroir** G↔D (`.mirror`), et **décalage** d'un
   couloir quand le motif n'occupe que deux couloirs (`.shift-left`, `.shift-right`) ; une variante identique à un tronçon existant est
   ignorée. Un lot de 15 donne ainsi 30 à 45 tronçons.
5. **Mesures** (dans le rapport, par tronçon et par lot) : faisable à 150 et 275 m/s,
   `tr` le plus serré, nombre de routes, manœuvres demandées (couloir, saut, baissé,
   toit), obstacles par seconde, temps passé sur les toits, difficulté estimée contre
   difficulté déclarée (alerte si l'écart dépasse 1), ressemblance avec les autres
   tronçons (alerte si presque identiques).
6. **Planche du lot dans la galerie** (`tools/gallery/segments.html`) : chaque tronçon
   en petite grille vue de dessus, le chemin du validateur tracé, ses mesures dessous ;
   un clic l'ouvre dans la vue couloirs en 3D avec les vrais modèles, l'avion et les
   boîtes ; un mode « seed » montre la suite assemblée d'une seed (écrite par
   `tools/world-check`). L'utilisateur regarde la planche à chaque pause.

On s'inspire des **principes** du genre (lisibilité, choix de route, routes par les
toits, rythme) ; aucun tronçon n'est recopié d'un jeu existant.

#### B8. Direction des modèles (décisions 14 et 17, pour T2)

- **Silhouettes** : des gratte-ciel **très hauts et élancés** (retraits, couronnes,
  flèches) ; les tours-obstacles plus fines et plus sombres, leur sommet sort de
  l'écran ; les **immeubles allongés** massifs et plats, leur dessus bien visible, une
  rampe à l'avant ou un mur ; le décor plus simple (peu de triangles, beaucoup
  d'instances).
- **Tours sans base** : chaque tour s'arrête à **−260 m** sous le plancher, là où le
  **brouillard en hauteur** est opaque (il commence vers −30 m et s'épaissit vers le
  bas : version simple en T6, réglée par biome en C16). Les détails (bandes de
  fenêtres) ne sont dessinés que là où on les voit : de 80 m sous le plancher jusqu'au
  sommet.
- **Palette « gris pour le décor, couleur pour ce qui compte »** : gris béton, ardoise,
  graphite, verre gris-bleu pour toutes les tours ; un **dessus de toit clair et
  chaud**, balisé d'ambre (bords et chevrons), pour dire « ici on roule » ; les feux
  rouges et blancs des mâts ; les hélicos et les grues en couleurs vives. Rôles de
  couleur `cimes.*` dans `palette.mjs` (jamais de code couleur dans un modèle).
- **Hauteurs** dans `tools/assets/cimes.mjs` (coupe à −260 m, toit à +44 m tiré de
  `lanes.mjs` — +36 m jusqu'à T7a —, marches +11, +22, +33 m, rampe) : les modèles en dérivent, comme le jeu le fera en T3.
- **Modèles à faire en T2** (atelier C22, jugés dans la galerie avec l'avion et la
  grille). Leur base est la coupe dans le brouillard : le monde les pose à −260 m.

  | Modèle | Variantes | Rôle et contraintes |
  |---|---|---|
  | `tower.obstacle` | 4 | `##` : sommet de +130 à +220 m, 34 à 38 m de large (remplit le couloir), boîte = le fût |
  | `tower.ramp` | 2 | `/` : l'avant d'un immeuble allongé, rampe de 180 m du plancher à +44 m, 40 m de large, parapets de 2,5 m sur les flancs (T7b) |
  | `tower.roof` | 3 (60, 90, 120 m) | `==` : sections d'immeuble allongé, dessus à +44 m, mises bout à bout |
  | `tower.step` | 3 (+11, +22, +33 m) | `1` `2` `3` : marches de 50 m, même style (la 3e ajoutée en T7b) |
  | `tower.decor` | 6 | décor sous la grille et sur les côtés : sommets de −20 à −200 m, budget bas |
  | `tower.skyline` | 3 | décor sur les côtés, plus haut que le vol (+80 à +260 m), jamais dans un couloir |
  | `obstacle.mast` | 2 | `A` sur le plancher : tour télécom trapue (22 à 24 m au pied) sur le toit d'une tour basse (−12 ou −30 m), pointe à +25 m ; boîte du plancher au haut de la cabine, +20 m (question 2) |
  | `obstacle.roof-mast` | 1 | `A` sur un toit : la même, 18 m au pied, boîte jusqu'à +20 m |
  | `obstacle.water-tank` | 1 | `W` : château d'eau sur un toit, 22 m de large, sommet +22 m |
  | `obstacle.tower-crane` | 2 (un ou deux couloirs) | `G` : grue de chantier, mât hors de la grille, flèche épaisse (3,5 m) dont le dessous est à +14,5 m |
  | `obstacle.helicopter` | 2 couleurs | `H` : rotor de 31 m ; (T6) un module technique suspendu de +14,5 à +27,7 m, l'hélico au-dessus jusqu'à +43 m ; boîtes = module, élingues, cabine et patins, pas les pales ni la queue |
  | `obstacle.helicopter-load` | 1 | `h` : panneau de 30 m de large de +2 à +11 m sous l'hélico ; boîtes jusqu'à +27 m, 17 m de profondeur |

#### B9. Tests prévus

- **Format** : lecture d'un JSON valide et d'erreurs lisibles (lettre inconnue, case
  de trois caractères mal formée, rampe sans toit derrière) ; test JS de la notation
  et du miroir (`tools/assets/tests/`).
- **Déterminisme** : même seed, même suite de tronçons et mêmes obstacles ; seeds
  différentes, mondes différents ; `reset` puis rejeu identique.
- **Zéro allocation** : `advance`, `gather`, `surface` et le décor
  (`allocation_count`).
- **Loin de l'origine** : à 1 000 km, surfaces et obstacles exacts au centimètre.
- **Sol** : hauteur d'un toit, d'une rampe (linéaire), des marches ; chute à la fin
  d'un toit ; mur à l'avant d'un toit.
- **Raccords** : sur 10 000 seeds, toute paire voisine compatible, intensités
  alternées, pas de répétition dans les six derniers.
- **Validateur** : un tronçon impossible refusé, un faisable accepté ; chemin rejoué
  dans `sim::Simulation` sans contact (150 et 275 m/s) ; tous les tronçons et leurs
  variantes ; quelques milliers de seeds sur trois minutes.
- **Règles** : une partie complète sans entrée dans un monde de répits ne heurte rien ;
  une nouvelle partie remet le monde à zéro avec sa seed.

### Questions à trancher

*Tranchées par l'utilisateur le 2026-12-07 : toutes selon la recommandation
(décision 17).*

1. **Le plancher et l'étage du toit** *(revu en T7b, décision 19 : toit à +44 m, hors
   de portée d'un saut depuis le plancher ; on y monte par la rampe, l'escalier ou un
   appui)* : je garde la décision 5 à la lettre (toit à
   +36 m = l'étage haut de C05). Conséquence : en bas, un toit est un **mur** de face,
   comme un train ; on y monte par une rampe, un escalier ou un saut de côté. Le saut
   **de face** sur un toit ne laisse qu'une fenêtre de ~0,25 s (le ventre ne dépasse
   le toit que de 2,5 m) : *recommandation* : ne jamais l'exiger, seulement en route
   bonus (motif 13).
2. **Se poser sur une antenne qui sort d'en dessous** : C06 pose l'avion sur un objet
   « posé au sol » (le bas de sa boîte à moins de 1 m de la surface). Une antenne qui
   sort d'une tour basse a son pied bien plus bas. *Recommandation* : sa boîte de
   collision commence au plancher, donc retomber dessus = se poser, comme en C06
   (décision 21) ; à vérifier en T3.
3. *(T7b : trois marches de 11 m, +11, +22, +33 m, décision 19)* **Les marches (+12,
   +24 m) sont une 4e et 5e hauteur**, ce qui écorne la règle des
   trois hauteurs (décision 4). *Recommandation* : les garder comme accès seulement,
   toujours trois marches collées à un toit (lisibles comme un escalier) ; vérifier en
   T3 que le vol de C05 les monte bien en douceur (marche ≤ ventre + 1 m ? sinon 3
   marches de 11 m) ; à juger dans la galerie, sinon rampes seules.
4. **Les classes de temps de réaction** (1,0 / 0,7 / 0,5 / 0,35 s) et le plancher de
   0,35 s. *Recommandation* : oui comme départ, réglées à la pause de T6, puis par C09.
5. **Secondes → mètres avec la vitesse prévue sans heurt.** *Recommandation* : oui
   (borne haute, déterministe).
6. **Données : JSON lu au démarrage** (comme le catalogue) ou en-tête C++ généré.
   *Recommandation* : JSON, la galerie le lit directement et C19 pourra le recharger
   en direct.
7. **`view → world` dans le graphe des modules** (pour dessiner toits, rampes et
   décor). *Recommandation* : oui ; sinon l'app recopierait tout pour la vue.
8. **`rules::Game` tient le monde** (reset à chaque partie, `advance` avant chaque
   pas) plutôt que l'app. *Recommandation* : oui, la seed de chaque partie est déjà
   dans `rules`.
9. **Validateur en C++ seulement**, avec un petit programme natif qui écrit le rapport
   pour la galerie (`just segments` demande donc une compilation native).
   *Recommandation* : oui, plutôt que deux validateurs (C++ et JS) qui finiraient par
   diverger.
10. **Hauteur des tours-obstacles et postcombustion (C11)**. *Recommandation* : les
    plafonner à +220 m dès T2 et décider en C11 entre voler au-dessus ou un passage
    libre.
11. **Un seul étage haut dans C07** (toits à +72 m pour C08). *Recommandation* : oui.
    *Note de T7b* : avec le toit à +44 m, un saut depuis un toit monte le ventre à
    82,5 m : un deuxième étage à +72 m s'atteindrait d'un saut ; à revoir en C08
    (≈ +88 m pour garder la règle de T7b, ou l'accepter).
12. **Couleur des toits praticables** (dessus clair et chaud) plutôt qu'un gris
    uniforme. *Recommandation* : oui, c'est le principal repère de hauteur avant la
    lumière de C16 ; à juger en T2.
13. **Notation** : l'avion en bas, écarts en secondes en tête de rangée, cases de deux
    caractères. *Recommandation* : la garder ; c'est aussi le format de données.

## Interfaces

Réutilise : `sim::Ground` (`ground.hpp`), `sim::Obstacles` / `Obstacle` / `ShapeTable`
(`collision.hpp`), `Flight::perch`, `rules::Game` et `Environment`, la grille
`lanes.hpp` / `lanes.mjs`, la vue couloirs de la galerie (`tools/gallery/lanes.html`),
l'atelier C22 (`docs/GUIDE-MODELES.md`).

**Méthode de production des tronçons, pas à pas : [`docs/GUIDE-TRONCONS.md`](../GUIDE-TRONCONS.md)**
(notation, motifs, règles, écrire un lot, variantes, mesures et alertes, planche de
la galerie, commandes, pièges).

| Quoi | Où | Section |
|---|---|---|
| Hasard déterministe | `g2t/core/random.hpp` | ci-dessous |
| Tronçons, notation, lecture | `g2t/world/segment.hpp` | « Tronçons » |
| Monde : assemblage, sol, obstacles, pièces | `g2t/world/world.hpp` | « Le monde » |
| Décor | `g2t/world/decor.hpp` | « Le monde en jeu » |
| Validateur, fenêtres, mesures | `g2t/world/feasibility.hpp`, `tools/world-check/` | « Le validateur » |
| Baissé prolongé | `g2t/sim/flight.hpp` (`Ceiling`), `g2t/sim/simulation.hpp` (`Overhead`) | « Le baissé prolongé » |
| Flancs des rampes et marches | `g2t/sim/ground.hpp` (`Ground::flank`) | « Toits hors de portée » |
| Lots, motifs, variantes | `tools/world/` | « Production des tronçons » |
| Hauteurs des cimes | `tools/assets/cimes.mjs`, `lanes.mjs` / `sim/lanes.hpp` | B8, « Toits hors de portée » |
| Planche et vue des cimes | `tools/gallery/segments.html`, `cimes.html` | « Production des tronçons » |

### Hasard (`g2t/core/random.hpp`, T3)

`mix64(x)` et `mix64(seed, valeur)` (splitmix64) et un petit générateur `Random`
(`next()`, `below(n)`, `unit()`). Les deux anciennes copies (décor de démo, seed des
parties dans `rules`) l'utilisent : mêmes nombres qu'avant.

### Tronçons (`g2t/world/segment.hpp`, T3)

```cpp
auto library = world::SegmentLibrary::parse(json, "segments.json", flight_settings);
if (!library) log::error("{}", library.error().message); // tronçon, rangée, couloir, raison
const world::Segment& s = (*library)[index];             // id, family, variant, idea, motifs,
                                                         // difficulty, intensity, reaction,
                                                         // rows (depuis l'avion), entry, exit
```

- Le JSON (`assets/world/segments.json`, écrit par `just segments`) : `version`,
  `world` (hauteurs de `tools/assets/cimes.mjs` : coupe, toit, marches, rampe, bas des
  hélicos, de la charge), `segments` (chaque rangée : `gap` en secondes et trois
  cases dans la notation, `"##"`, `"=A"`, `"==o"`).
- Le toit et les marches viennent de `sim::Lanes` (`upper_height − ground_height`, un
  quart, la moitié, trois quarts depuis T7b) : le JSON doit dire la même chose, sinon
  erreur.
- **Entrée et sortie** (`Portal` : couloirs sur un toit, couloirs ouverts) : calculées
  par le jeu à la lecture, depuis la première et la dernière rangée (plutôt qu'écrites
  par l'outil JS : une seule vérité, le C++).
- Refusé à la lecture, avec un message lisible : lettre inconnue, case mal formée,
  `## ## ##`, rampe sans toit derrière ou suivie de moins de 1,2 s (sa pente à la
  vitesse de départ), escalier autre que `1`, `2`, `3` puis toit, objet sur une rampe ou
  une marche, château d'eau ailleurs que sur un toit, flèche de grue qui ne part pas
  d'un couloir extérieur (une ou deux cases `G` côte à côte, à une même hauteur), écart
  sous 0,35 s, plus de 16 rangées ou de 14 s.

### Le monde (`g2t/world/world.hpp`, T3)

```cpp
world::World world(library, shapes, flight_settings);      // tout doit lui survivre
world.reset(seed, start_distance);   // une partie : la suite de tronçons de cette seed
world.advance(plane_distance);       // avant chaque pas : recycle derrière, assemble devant
sim::Simulation sim(seed, flight_settings, start_distance, world.environment());
world.for_each_piece(from, to, [](const world::Piece& p) { /* modèle, variante, position,
                                                              quart de tour, étirement */ });
world.reset_script(indices, start);  // une suite fixée (tests, validateur, galerie)
rules::Game game(seed, flight, world, collision, rules_settings); // la partie tient le monde
```

- `World` **est** un `sim::Ground` (plancher 0, toit +44, rampe linéaire sur 180 m,
  marches +11, +22 et +33 ; flancs des rampes et marches à la hauteur du toit :
  `flank`, T7b) et un `sim::Obstacles` (identifiants croissants le long de z).
- Un **bloc** placé = un raccord puis un tronçon (ou un repos). Anneau de 12 blocs,
  tableaux de capacité fixe : `advance`, `gather`, `surface` n'allouent jamais.
  Positions de départ en `f64`, rangées en `f32` relatives au bloc.
- **Secondes → mètres** : `planned_distance(t)` refait exactement le calcul de
  `Flight::advance` (pas fixe, `FlightSettings::speed_at`) : sans heurt, l'avion passe
  une rangée exactement à son heure.
- **Placement des objets** : la face avant de la boîte d'un objet est sur sa rangée ;
  tours et mâts du plancher partent de la coupe (−260 m), objets d'un toit posés sur
  le toit, hélicos à +14,5 m (porteur : charge à +2 m) nez vers l'avion, grue : mât à
  10 m du bord de la grille du côté de sa flèche, position du mât lue dans ses boîtes
  de collision. Les tailles des modèles (sections de 60, 90, 120 m, marches) sont lues
  dans la table des formes : aucun nombre recopié.
- **Raccord** (B2) : sa première rangée continue les toits du tronçon précédent ; les
  toits que le suivant ne continue pas s'arrêtent 0,3 s plus loin (chute calculée avec
  la gravité de `FlightSettings`) ; une rampe monte vers chaque couloir où le suivant
  commence sur un toit, au plus tôt après la chute, le changement de couloir et un `tr`
  normal, et au moins 1,2 s avant la première rangée du tronçon ; respiration de 0,6 /
  1,0 / 1,5 s selon l'intensité (2,5 s entre deux intenses) plus jusqu'à 0,4 s seedés.
- **Choix** (B3) : `mix64(seed, rang)` ; difficulté 1–2 puis 3 après 1 km, 5 après
  3 km ; pas une des 6 dernières familles (une variante a la famille de sa base) ;
  calme au départ, après deux intenses et au moins toutes les 25 s ; préférence pour
  un changement d'intensité et de nouveaux motifs ; règles relâchées une à une si la
  bibliothèque est trop petite. Réglages : `WorldSettings`.

### Le validateur (`g2t/world/feasibility.hpp`, T4)

```cpp
world.reset(seed, 0.0);                                  // ou reset_script(...)
const f64 until = world.planned_distance(180.0);         // 3 min de jeu
world::Feasibility r = world::check(world, until, settings); // settings.collision.plane_box
if (!r.feasible) log::error("{}", r.blocked->reason);
// "\"tight-wave\": row 2: no way through at 150 m/s (lane G: helicopter, lane C: …)"
auto problem = world::replay(world, r.path, until, settings.collision); // nullopt : ok
auto one = world::check_segments(library, shapes, script, 275.0f);      // un tronçon seul
```

- **Recherche** : chaque état est un vrai `sim::Flight` avancé par `Flight::advance`
  (rien de recopié de la physique) ; tous les états avancent ensemble (même distance).
  À un pas sur trois (20 fois par seconde), un état prêt peut ne rien faire ou
  essayer l'un des 10 gestes (`Move` : un ou deux couloirs, sauter, se baisser, sauter
  ou se baisser avec un couloir) ; après un geste, plus rien pendant le `tr` du bloc où
  il est (ou celui imposé par `CheckSettings::reaction`). Avec `CheckSettings::notice`
  (T7b, pour mesurer la classe seulement), plus rien non plus pendant un `tr` après
  chaque rangée passée : le joueur ne répond à la suivante qu'après l'avoir vue.
- **Touché** = la boîte de l'avion balayée sur le pas touche une boîte d'obstacle
  **gonflée de 1 m**, élargie à toute la largeur des couloirs qu'elle gêne (la case de
  A3 : on ne passe pas « entre deux » obstacles en plein changement de couloir), ou un
  sol plus haut que le ventre + la tolérance de marche (face ou flanc d'un toit ; flanc
  d'une rampe ou d'une marche à la hauteur du toit, `Ground::flank`, T7b).
- **Fusion** des états presque pareils (même couloir, phase, à environ 1 m près), et
  au plus `max_states` (3 000) gardés par pas, choisis pour rester variés (par sorte
  d'état : couloir, étage, en l'air, baissé). Un chemin trouvé avec peu d'états reste
  une preuve (il est rejoué) ; seul un refus d'une recherche **plafonnée** (`capped`)
  est douteux.
- **Le chemin rendu** est celui qui demande le moins de manœuvres parmi ceux qui
  arrivent au bout (un saut ou un baissé de côté en compte deux), puis le moins de
  décisions : ce que ferait un joueur (T7b ; avant, le moins de décisions seulement).
- **Rejeu** : les gestes datés sont poussés dans une vraie `sim::Simulation` sur le
  monde ; tout contact autre que « posé » fait échouer.
- **Mesures** (dans `Feasibility`) : changements de couloir, sauts, baissés, temps sur
  les toits, routes encore possibles à la fin (états distingués par le couloir pris à
  chaque rangée), états au plus.
- **Fenêtres des changements de couloir forcés** (T7a) :
  `world::lane_windows(library, shapes, index, speed, collision)` rend, pour chaque
  paire de rangées où le couloir de l'avion se ferme, la fenêtre de chaque changement
  possible (`LaneWindow` : rangée, couloirs, temps, `follows` s'il suit un autre
  changement forcé), mesurée avec le vrai changement de couloir de `sim::Flight` et
  les vraies boîtes, sans marge ; `least_window` donne la classe minimale (serré, ou
  normal s'il suit un autre). Le validateur ne le voyait pas : sa recherche laisse le
  joueur anticiper et ses obstacles sont déjà élargis à toute la case ; c'est la
  précision demandée au joueur, pas la faisabilité, qui manquait.
- **`tools/world-check`** (`just world-check`) : chaque tronçon seul à 150 et 275 m/s
  avec sa classe, puis avec chaque classe de la plus large à la plus serrée (la
  **classe mesurée** = la plus large qui passe aux deux vitesses **avec un vrai
  préavis** : `CheckSettings::notice`, le joueur ne répond à une rangée qu'une fois la
  précédente passée, un temps de réaction plus tard — T7b ; sans préavis, la recherche
  le laissait se placer d'avance et tout passait en « large ») ; la **difficulté
  estimée** = 1 + deux par manœuvre par seconde du **chemin le plus simple** à 150 m/s
  (arrondi ; le moins de manœuvres, un saut à gauche en compte deux — T7b ; avant, le
  moins de décisions, d'où « baisser à droite » au lieu de « à droite ») + un par
  classe plus serrée que normal (serré 1, réflexe 2) — alerte si l'écart avec la
  difficulté déclarée dépasse 1 (*formule à confirmer par l'utilisateur ; la courbe de
  difficulté elle-même est pour C09*) ; alerte si une fenêtre de
  changement de couloir forcé est sous sa classe minimale (T7a) ; alerte aussi si la classe
  mesurée est plus serrée que la déclarée, ou si deux tronçons de familles différentes
  sont presque identiques (mêmes cases, en miroir ou non, écarts à 0,2 s près). Puis
  2 000 seeds × 180 s de jeu sur la courbe de vitesse (recherche étroite de 100 états,
  refaite large si elle ne trouve rien), en parallèle : ≈ 1 min sur 10 cœurs. Le
  rapport (`build/world/segments-report.json` : pas dans `assets/`, il n'est pas
  livré avec le jeu ; la galerie le sert sous `/world/`) donne pour chaque tronçon ses rangées, mesures,
  chemins et traces de l'avion aux deux vitesses, ses alertes et ses pièces placées
  (modèle, variante, position, quart de tour, étirement) ; pour le lot, les comptes par
  motif, intensité, classe, difficulté ; pour les seeds, les échecs et trois seeds
  dessinées sur 60 s (blocs avec leurs cases, pièces, chemin).
- **Durée des tests** : dans les tests doctest (build debug avec sanitizers, lent),
  chaque motif de A4 à 150 et 275 m/s, deux tronçons infranchissables, la classe de
  réaction, deux seeds sur 30 s et chaque tronçon de base du jeu à 275 m/s : ≈ 8 s de
  plus. Puis `just test` lance `just world-check --seeds 100` (build release : tous
  les tronçons et variantes aux deux vitesses, 100 seeds × 3 min, ≈ 4 s) ; en tout,
  `just test` passe d'environ 5 s à environ 20 s. Les
  **milliers de seeds** : `just segments` / `just world-check` (2 000 seeds, ≈ 70 s),
  à part, pour garder `just test` court.

### Production des tronçons (`tools/world/`, T5)

- `tools/world/motifs.mjs` : les quinze motifs de A4 (grille, manœuvre, classe,
  difficulté), plus **la flèche de grue** (`crane`, `.G .G ..`) qui n'avait pas de motif
  à elle.
- `tools/world/grid.mjs` : lecture d'une grille (`parseGrid`, notes après `←`),
  `mirror`, `shift` (décalage d'un couloir quand un couloir extérieur est vide à toutes
  les rangées), `signature` (deux grilles identiques).
- `tools/world/segments/lot-01.mjs` : **17 tronçons écrits** (16 en T5,
  `foothold-roofs` en T7b), chacun avec son idée,
  ses motifs, sa difficulté, son intensité, sa classe. `just segments` ajoute les
  variantes (miroir et décalage par défaut, `variants: [...]` pour choisir), ignore
  celles identiques à un tronçon déjà là (4 miroirs symétriques), écrit
  `assets/world/segments.json` (**32 tronçons** depuis T7b, 17 familles), puis lance
  `just world-check`.
- Tests JS (`cd tools/world && bun test`, dans `just test-assets`) : notation,
  variantes, nombre et diversité du lot, `segments.json` à jour avec les lots.
- **Planche** : `tools/gallery/segments.html` (`just gallery`, puis
  http://localhost:5180/segments.html). Chaque tronçon vu de dessus (cases, chemin du
  validateur à 150 m/s, plus foncé en l'air), ses mesures et alertes ; un clic l'ouvre
  en 3D avec les vrais modèles placés par le monde du jeu, l'avion qui suit le chemin
  (curseur ou « Lecture »), les boîtes de collision, le décor ; onglet « Seeds » : la
  première minute de trois seeds, assemblée par le jeu. Modifier un lot relance
  `just segments --seeds 100` et recharge la page. Le décor et le brouillard en hauteur
  sont partagés avec la vue des cimes (`tools/gallery/peaks.js`).
- **Mesures du lot 1** (2 000 seeds × 3 min, et 3 000 de plus) : tous faisables aux
  deux vitesses, aucune seed infranchissable ; aucune alerte après avoir aligné quatre
  difficultés déclarées sur la mesure (`high-or-low`, `crane-and-mast` 1 → 2,
  `zigzag-barrier` 2 → 3, `roofs-slalom` 3 → 2). T7a : `mast-corridor`, `climb-roofs`
  et `roofs-slalom` espacés (fenêtres des changements de couloir), `mast-corridor`
  passe en difficulté 2 et classe normale.
- **Constats à confirmer par l'utilisateur** :
  - ~~la classe mesurée est « large » pour tous les tronçons~~ : réglé en T7b (mesure
    avec préavis, `CheckSettings::notice` ; décision 19) ;
  - ~~un hélicoptère `H` se saute~~ : réglé en T6 (l'hélico porte un module suspendu,
    son sommet est vers +43 m, au-dessus du ventre au sommet d'un saut, 38,5 m) ;
  - ~~la formule de la difficulté estimée~~ : revue en T7b et validée (décision 19) ;
    la courbe de difficulté reste pour C09.

### Le monde en jeu (T6)

```cpp
// app/main.cpp : le jeu lit assets/world/segments.json au démarrage (FileLoader),
// puis, une fois le catalogue là :
world::World world(library, shapes.table, flight_settings);
rules::Game  game(seed, flight_settings, world, collision, rules_settings, start);
scene.render(game.simulation(), blend, world, context);   // view::SceneView

// Le décor (g2t/world/decor.hpp) : sans état, sans collision, sans allocation.
world::DecorSettings decor;                 // blocs de 60 m, colonnes, trouées…
decor.decor_variants = 6; decor.skyline_variants = 3;
world::for_each_decor_tower(world, from, to, decor, [](const world::DecorTower& t) {
    /* t.model (tower.decor ou tower.skyline), t.variant, t.position, t.turn */
});
const u8 lanes = world::standing_lanes(world, z0, z1);  // couloirs où le monde a bâti
```

- **Seed** : `--seed=42` ou `--seed=0x2a` (natif), `?seed=0x2a` (navigateur). Sans
  option, une seed au hasard (`std::random_device`), écrite au journal
  (`world: seed 0x… (play it again: --seed=0x…)`). Les parties suivantes dérivent
  leur seed de la première (`rules`), écrite aussi au journal (`rules: game 2 ready
  (seed 0x…)`) : la rejouer avec `--seed=` donne le même monde.
- **Décor** (B6) : par bloc de 60 m, sous chaque couloir où rien du monde n'est bâti
  (ni tour, ni mât du plancher, ni immeuble allongé), 70 % des fois une tour
  `tower.decor` ; de chaque côté, 7 colonnes de tours (une sur sept manque), des
  `tower.skyline` plus hautes que le vol (7 % près de la grille, 25 % plus loin). Les
  mêmes règles que la galerie (`tools/gallery/peaks.js`), mais pas les mêmes nombres
  au hasard : la galerie et le jeu ne montrent pas la même ville pour une seed.
- **Brouillard en hauteur** (`gfx::HeightFog` dans `gfx::Fog`, `shaders/lit.glsl`) :
  couleur de l'horizon, de −30 m (sous le plancher de vol) jusqu'à opaque 30 m
  au-dessus de la coupe des tours (−230 m), en douceur (`smoothstep`), puis le
  brouillard de distance par-dessus. Hauteurs relatives à l'œil, en longueurs de
  brouillard dans le shader (précision `mediump`). Réglé par biome en C16.
- **Étirement** : `gfx::Transform::stretch` étire un modèle le long de son z (les
  sections d'immeuble allongé, jusqu'à 25 %).
- **Modèles indispensables** (chargés avant le premier écran) : l'avion,
  `tower.obstacle`, `tower.roof`, `tower.ramp`, `tower.decor` ; les autres arrivent
  en arrière-plan (leur silhouette en attendant).
- **Hélicoptère `H`** : il porte un module technique suspendu (24 × 12 × 9 m, bas
  rayé jaune et noir) de +14,5 à +27,7 m, l'hélico au-dessus jusqu'à +43 m : on passe
  dessous en se baissant, on ne le saute plus (test `world: a lone helicopter is ducked
  under, never jumped over`).
- Retirés : `demo_scenery` (`DemoGround`, `DemoObstacles`, décor et rampe de test),
  `Lanes::obstacle_spacing`, `Command::SwitchFloor` (et la touche F), l'étage de test
  de `sim::Flight` (`floor`, `set_floor`, `kUpperFloor`) ; les anciens modèles
  `building.low/mid/tall`, `obstacle.crane/antenna/balloon`, `scenery.tree`,
  `scenery.water-tower` et leurs familles (`scenery.sign` reste : modèle de test de
  l'import). La vue couloirs de la galerie montre maintenant les obstacles des cimes.

### Le baissé prolongé (`g2t/sim/flight.hpp`, `simulation.hpp`, T7a)

```cpp
// Ce qui est au-dessus de l'avion baissé : le monde répond (sim::Overhead).
const sim::Overhead overhead(environment, collision, time);
flight.advance(kStep, settings, *environment.ground, 1.0f, overhead); // kNoCeiling par défaut
```

- **Règle** : à la fin de la tenue du baissé (0,12 + 0,36 s), si un obstacle est
  **au-dessus** de l'avion, il reste baissé (`Hop::DuckHold`, `duck_left` à 0) et
  regarde de nouveau au pas suivant ; il remonte (0,14 s) dès que plus rien n'est
  au-dessus. « Au-dessus » : une boîte d'obstacle dans la **colonne** de l'avion (sa
  largeur, à sa position du moment), de son arrière jusqu'à la distance que sa
  remontée parcourt devant son nez (`vitesse × duck_up_time`, 21 m à 150 m/s, 38,5 m à
  275 m/s), dont le **bas est au-dessus du ventre** de l'avion baissé et le haut
  au-dessus de son dos : l'hélico `H` et la flèche de grue `G`, pas un mât, une tour
  ni la charge `h` (qu'on saute). Prolongement automatique seulement : aucune touche.
- **Sans obstacle au-dessus** : le baissé dure exactement 0,62 s, comme avant (test :
  même vol pas à pas qu'un `Flight` seul).
- **Changement de couloir pendant le prolongement** : la colonne suit l'avion ; il
  reste baissé tant que sa boîte est encore sous l'obstacle, puis remonte dès qu'il en
  est sorti de côté, sans contact. Sauter pendant le prolongement reste possible
  (saut aussitôt, décision 18 de C05) : sous l'obstacle, c'est un heurt, comme avant.
- **Même règle partout** : `sim::Simulation::step` et la recherche du validateur
  (`world::check`) passent le même `sim::Overhead` à `Flight::advance` ; le rejeu est
  la vraie simulation. Aucune allocation (tableau fixe d'obstacles proches).
- **Effet mesuré** (test `world: a duck a little early under a helicopter or a jib`) :
  on pouvait se baisser de 0,19 à 0,00 s avant que le nez arrive sous l'hélico à
  150 m/s (0,36 à 0,02 s à 275 m/s ; grue : 0,24 et 0,39 s) ; maintenant de **0,62 s**
  avant (toutes vitesses). Plus tôt encore, l'avion est déjà remonté : c'est voulu.
- **Animation** : la vue suit `flight.y` et sa vitesse ; la tenue prolongée garde la
  même hauteur, la remontée part de là : aucun saut visuel.

### Toits hors de portée, appui, flancs des rampes (T7b)

- **Hauteurs** (`lanes.mjs` / `sim/lanes.hpp`, `cimes.mjs`) : `upper_height` 54 → **62 m**,
  donc toit **+36 → +44 m** ; marches `[12, 24]` → **`[11, 22, 33]`** (nouvelle marche
  `3`, `Surface::TopStep`, `Heights::top_step`, troisième variante de `tower.step`) ;
  rampe toujours de 180 m (pente 11° → 14°, rangée suivante toujours à 1,2 s au moins).
  Les objets restent placés par rapport à leur surface : rien ne change pour eux.
- **Un saut depuis le plancher n'atteint pas un toit** : ventre à 38,5 m au sommet,
  toit à 44 m (de côté, il faudrait 43 m). **L'appui** : posé sur un mât (+20 m), le
  ventre monte à 47 m ; sur un château d'eau (+22 m), à 49 m.
- **`sim::Ground::flank(lane, z)`** (par défaut : la surface) : la hauteur des flancs
  d'un couloir. `World` rend la hauteur du toit pour une rampe et pour les marches.
  Dans les collisions (et la recherche du validateur, même règle), un couloir voisin
  dont la surface dépasse celle du couloir de l'avion (au même z) de plus de la
  tolérance de marche est un **mur jusqu'à son flanc** : heurt de côté (C06, l'avion
  revient dans son couloir, pas de crash). D'une rampe voisine à la même hauteur, ou
  d'un toit plus haut, on passe. Les rampes ont des parapets de 2,5 m (balisage).
- **Tests** : `world: no jump from the floor reaches a roof, from the front or the
  side` (120 essais par vitesse, aucun sur le toit), `world: from a mast, a jump
  reaches the roof that starts behind it` (de face et de côté, 150 et 275 m/s),
  `world: a ramp is climbed from its foot only, its sides are walls`.

**Points de la conception tranchés par les tests (T3)** :
- **Marche de 12 m de face** (question 3) : l'avion monte l'escalier `1`, `2`, toit
  sans aucun contact, à 150 comme à 275 m/s (le ventre est à 12,45 m, la tolérance de
  marche de C06 fait le reste) : on garde des marches de 12 m. *T7b : avec le toit à
  +44 m, trois marches de 11 m (`1`, `2`, `3`), toujours sans contact.*
- **Se poser sur un mât qui sort du brouillard** (question 2) : sa boîte part du
  plancher ; retomber dessus est un « posé » (`landed`, face du dessus), pas un heurt.
  Sur 60 instants de saut essayés devant une barrière de mâts, 15 passent au-dessus
  et 20 se posent dessus.

## Tâches

- [x] T1 — **Conception du gameplay et du générateur** (note dans cette fiche,
  section « Conception », sans code de jeu) :
  - **gameplay** : familles d'obstacles du monde des cimes avec leur esquive et leur
    modèle ; une douzaine d'**enchaînements** dessinés sur la grille (couloirs ×
    hauteurs, en texte), chacun avec la manœuvre attendue et le temps de réaction ;
    **règles d'un bon niveau** (toujours une sortie, temps de réaction minimal selon la
    vitesse, variété, alternance tension et répit, pas de piège invisible) ; ce qui est
    demandé à C08, C09 et C11 ;
  - **technique** : format des tronçons, raccords, assemblage seedé, validateur
    (comment il prouve qu'un chemin existe), recyclage, API de `world`, décor, tests
    prévus ; **transitions** (décision 16) ; **méthode de production des tronçons**
    par Claude (décision 15 : motifs, lots, mesures, planche dans la galerie) ;
    **direction des modèles** (décision 14 : silhouettes, hauteurs, palette, liste des
    modèles à faire) ; questions à trancher, avec une recommandation.
  *(critère : chaque point ci-dessus est traité ; les enchaînements se lisent sans
  connaître le code)*
- [x] ⏸ **Pause : validation de la conception par l'utilisateur.**
- [x] T2 — **Modèles du monde des cimes** (décision 14) : très hauts gratte-ciel,
  tours de toit et de décor, palette du monde, avec l'atelier C22 ; boîtes de
  collision réglées. *(critère : `just assets` et `just test` passent ; la galerie
  montre chaque modèle avec l'avion et la grille)*
- [x] ⏸ **Pause : l'utilisateur valide le style des modèles dans la galerie.**
- [x] T3 — **Module `world`** : format et lecture des tronçons, entrées et sorties,
  assemblage seedé avec transitions, fenêtre glissante recyclée, `Ground` et
  `Obstacles` du monde pour la simulation. *(critère : tests sans rendu : même seed =
  même monde, zéro allocation par pas, raccords respectés, toits et obstacles bien
  rendus à la simulation, loin de l'origine)*
- [x] T4 — **Validateur de faisabilité et mesures** (variété, difficulté, temps de
  réaction), tests sur des milliers de seeds à la vitesse de départ et maximale.
  *(critère : un tronçon infranchissable écrit exprès est refusé ; aucune seed testée
  n'est infranchissable)*
- [x] T5 — **Production des tronçons** (décision 15) : motifs, un premier lot d'une
  trentaine de tronçons, variantes automatiques, **planche du lot dans la galerie**
  (vue couloirs : un tronçon ou une seed, obstacles et boîtes). *(critère : le lot
  passe le validateur ; `just gallery` montre chaque tronçon)*
- [x] ⏸ **Pause : l'utilisateur regarde les tronçons dans la galerie.**
- [x] T6 — **Le monde des cimes en jeu** : altitude de vol, tours de décor en dessous
  et sur les côtés, monde généré à la place de la démo (retirée), retrait de
  `SwitchFloor`, option `--seed`. *(critère : `just dev` et `just web` (WebGPU et
  WebGL2) ; une partie complète dans le monde généré)*
- [x] ⏸ **Pause : validation par l'utilisateur** : intérêt des enchaînements,
  transitions, équité, rythme, impression de hauteur et de vitesse (ordinateur et
  téléphone).
- [x] T7 — **Réglages et lots de tronçons supplémentaires** suivant les retours.
  Demandes déjà notées (utilisateur, 2026-12-08), en deux lots avec une pause entre
  les deux (découpage validé par l'utilisateur le 2026-12-08) :
  - [x] T7a — **lot 1** :
    - retours de la pause de T6 : **espacer un peu les enchaînements
      gauche-droite-gauche entre mâts/antennes**, trop durs à cause de la boîte de
      l'avion (allonger l'écart des motifs concernés, ou la classe de réaction minimale
      d'un changement de couloir après un autre) ;
    - **rester baissé tant qu'un obstacle est au-dessus** : le baissé ne se termine pas
      sous un obstacle, l'avion remonte dès qu'il en est sorti (se baisser un peu tôt ne
      doit pas faire perdre) ; prolongement automatique seulement ; le validateur suit
      la même règle ;
    - **identifiants des tronçons en anglais** (`porte-porteur` → `gate-carrier`…) ;
      les motifs de la note gardent leur nom français, avec la traduction une fois ;
      règle ajoutée dans `AGENT.md` : identifiants des données en anglais.
  - [x] ⏸ **Pause : l'utilisateur rejoue.**
  - [x] T7b — **lot 2** :
    - **toits et rampes hors de portée d'un saut depuis l'altitude de base**, ni de
      côté ni de face : toits plus hauts que le sommet du saut (ventre à +38,5 m) avec
      marge, flancs de rampe = murs (on n'y entre que par l'avant), marches et rampe
      adaptées ; un saut depuis un obstacle où l'on est posé (mât, château d'eau)
      atteint toujours les toits (« appui », comme dans le genre) ; le validateur le
      vérifie ;
    - choix provisoires à revoir avec de vraies mesures de jeu : hauteur des hélicos,
      formule de difficulté (et « chemin le plus simple » non minimal), mesure du temps
      de réaction (préavis visible).
  - [x] ⏸ **Pause : l'utilisateur rejoue.**
  *(critère : l'utilisateur valide)*
- [x] T8 — **Documentation** : « Interfaces », `AGENT.md` (§1, §3, §4 graphe des
  modules avec `world`, §5, §9), roadmap (C08, C09, C11, C16 : ce que C07 leur laisse) ;
  la méthode de production des tronçons écrite pour être réutilisée (comme
  `docs/GUIDE-MODELES.md`) : [`docs/GUIDE-TRONCONS.md`](../GUIDE-TRONCONS.md).

## Critères de fin

- Tu voles au-dessus d'une ville de tours, sans rue, avec du vide et des tours qui
  défilent en dessous.
- Les obstacles arrivent en enchaînements variés et intéressants ; tu ne tombes jamais
  sur un passage impossible ou trop serré pour réagir.
- Les tours ont un style propre au monde des cimes, qui te plaît.
- Le passage d'un tronçon à l'autre est fluide : pas de coupure ni d'enchaînement
  absurde.
- Tu te poses sur des toits et tu en redescends ; changer d'étage ne se fait plus d'un
  tap.
- Deux parties avec des seeds différentes sont différentes ; `--seed` rejoue le même
  monde.
- `just test` passe, dont le validateur sur des milliers de seeds.

*Relus en T8 (2026-12-08)*, en attente de la validation finale de l'utilisateur :
1. ville de tours sans rue, vide et tours en dessous : **atteint** (T6, validé à la
   pause, ordinateur et téléphone) ;
2. enchaînements variés, jamais impossibles ni trop serrés : **atteint** (32 tronçons,
   0 alerte, 2 000 seeds sans blocage ; fenêtres et préavis mesurés ; lots 1 et 2 de T7
   validés en jeu) ;
3. style des tours : **atteint** (pause de T2) ;
4. raccords fluides : **atteint** (pause de T6) ;
5. toits, plus de tap « changer d'étage » : **atteint** (`SwitchFloor` retiré en T6 ;
   T7b : rampe, escalier, appui) ;
6. seeds différentes, `--seed` rejoue : **atteint** (tests « même seed = même monde »,
   option `--seed` / `?seed=`) ;
7. `just test` passe avec le validateur : **atteint**, avec une nuance : `just test`
   vérifie 100 seeds (pour rester court) ; les milliers (2 000) passent par
   `just segments` / `just world-check`.

## Risques et questions ouvertes

- **Peu de types d'obstacles avant C08** : avec tours, antennes, grues et hélicos, les
  enchaînements risquent de se ressembler. La note de T1 dit jusqu'où on peut aller et
  ce qui attend C08.
- **Lisibilité de la hauteur** : il faut voir d'un coup d'œil si un toit est à hauteur
  de vol ou plus haut. Sans le travail de lumière (C16), on compte sur les silhouettes
  et les couleurs ; à juger à la pause.
- **Performances** : beaucoup de tours de décor visibles ; rester dans le budget mobile
  (instancing de C01, culling). Mesure sur téléphone à la pause.
- **Espacement définitif** : C07 fixe un rythme de base ; la courbe selon la distance
  est pour C09.
- **Ouvert, laissé aux chantiers suivants** (roadmap) : la courbe de difficulté, les
  classes et la formule à régler en jeu (C09) ; un deuxième étage de toits et plus
  d'obstacles « à passer dessous » (C08) ; la place des pièces (C11) ; le brouillard en
  hauteur par biome, le biome « ville » et le chargement par biome (C16).

## Journal

- 2026-12-07 — Fiche rédigée (Brouillon). Décisions 1 à 3 déjà acceptées par
  l'utilisateur (monde des cimes, pas de chute dans le vide, conception d'abord) ; il
  demande aussi la fin du tap « changer d'étage » (décision 12). En attente de
  validation.
- 2026-12-07 — Retours de l'utilisateur sur le brouillon : revoir les modèles après la
  conception (très hauts gratte-ciel, style plutôt gris : décision 14, T2 et pause) ;
  beaucoup de tronçons, produits par Claude avec une méthode outillée, inspirée des
  principes du genre (décision 15, T5) ; transitions entre tronçons (décision 16) ;
  nouveaux types d'obstacles en C08 confirmé (décision 13). Tâches renumérotées
  (T1 à T8).
- 2026-12-07 — Précision de l'utilisateur : tours sans base, cachée par un brouillard
  en hauteur (décision 14). Idée pour plus tard, hors C07 : une **courbure du monde**
  pour le lointain (ROADMAP §7).
- 2026-12-07 — Fiche validée par l'utilisateur (Planifié). Réalisation plus tard, à
  sa demande.
- 2026-12-07 — Chantier **En cours**. T1 faite : note « Conception » (familles
  d'obstacles et notation en grille, quinze motifs avec leur temps de réaction, règles
  d'un bon niveau, demandes à C08, C09, C11 ; format des tronçons, raccords,
  assemblage seedé, validateur en deux étages — recherche sur une grille puis rejeu
  dans la vraie simulation —, module `world` et son API, décor, production en lots,
  direction des modèles, tests). En attente : validation de la conception et réponses
  aux 13 questions à trancher (pause ⏸ avant T2).
- 2026-12-07 — Conception **validée** par l'utilisateur, avec trois retours
  (décision 17) : hélicoptères à la place des ballons (mêmes rôles : `H` à passer
  dessous, `h` porteur à sauter), grues de chantier hautes, immeubles allongés avec
  une rampe à l'avant comme forme principale du toit ; questions 1 à 13 tranchées
  selon les recommandations. Note révisée (A1, A2, A3, motifs 5 à 9, 11, 14, A6, B1,
  B8). Suite : T2 (modèles).
- 2026-12-07 — T2 faite : modèles du monde des cimes avec l'atelier C22. Hauteurs de
  référence dans `tools/assets/cimes.mjs` (coupe à −260 m, toit +36 m tiré de
  `lanes.mjs`, marches, rampe de 180 m, hauteurs des objets). Cinq familles :
  `cimes-tower` (tours-obstacles, décor, tours de ligne d'horizon), `cimes-long`
  (sections, rampe et marches des immeubles allongés : dessus clair balisé d'ambre),
  `cimes-mast` (mât sur une tour basse ou sur un toit, réutilise `obstacle-antenna`),
  `cimes-crane` (grue de chantier haute, boîtes calculées : `collision()`, `mastX()`),
  `helicopter` (seul ou porteur d'un panneau de façade). Douze modèles, 29 variantes,
  8 couleurs `cimes.*` dans la palette, plafonds de taille relevés (immeubles jusqu'à
  560 m de haut et 200 m de long, obstacles jusqu'à 160 m de large). Galerie : les
  cartes des modèles qui montent du brouillard montrent la grille au plancher de vol
  et l'avion qui y vole ; nouvelle **vue des cimes** (`/cimes.html`) : un parcours
  écrit dans la notation des tronçons, posé comme le fera le monde (sections bout à
  bout, objets sur la surface de leur case, décor sous la grille et sur les côtés,
  brouillard en hauteur), à 150 ou 275 m/s, l'avion déplaçable le long du parcours
  (`?z=` dans l'adresse). Anciens modèles gardés pour la démo jusqu'à T6. En attente :
  validation du style dans la galerie (pause ⏸).
- 2026-12-07 — Retour de l'utilisateur sur T2 : le monde, le décor et les gratte-ciel
  lui plaisent, les grues vont ; les **obstacles paraissent trop petits** (des petits
  objets plutôt que des obstacles de jeu). Révision : obstacles à l'échelle du monde,
  trapus et épais, de la largeur d'un couloir ou presque, couleurs franches. Tour
  télécom (`cimes-mast`, réécrite : pieds épais, paraboles de 7 m, cabine) de 13,5 m de
  large (treillis de 3,4 m) à 22–24 m au pied ; château d'eau (`cimes-tank`, nouvelle
  famille) de 8,7 à 22,7 m de large ; hélicoptère de 9,9 × 14,1 m à 31 × 35 m (cabine
  11 m, rotor 31 m) ; panneau de l'hélico porteur de 10 à 30 m de large ; flèche de grue
  plus épaisse (2,4 → 3,5 m). Les hauteurs qui comptent pour les esquives ne changent
  pas (dessous des hélicos et de la flèche à +14,5 m, haut du château d'eau +22 m) ; la
  boîte des tours télécom s'arrête à la cabine, +20 m (la pointe fine n'y est pas) ; le
  haut de l'hélico porteur passe de +20 à +27 m (le saut de 27 m le franchit encore :
  ventre à +38,5 m au sommet). Les boîtes de collision sont calculées par les familles
  (`collision()`, aide `recentredBoxes` de `modeling/mesh.mjs`). Profondeurs à sauter
  ≤ 24 m. En attente : validation du style dans la galerie (pause ⏸).
- **2026-12-07 — Tours télécom réparées, style validé.** Retour de l'utilisateur :
  « les modèles d'antenne sont un peu cassés ». En cause : les barres en X inclinées
  (section carrée qui tourne avec la pente : des lames tordues qui se croisent), les
  pieds faits de la même façon, des paraboles retournées et détachées du treillis, un
  anneau qui traversait les barres. Réparation de `cimes-mast` : un fût plein et effilé
  en bandes rouges et blanches, quatre pieds droits de section carrée (boîtes
  cisaillées, plus de torsion), des anneaux horizontaux et des entretoises vers le fût
  entre les bandes, des paraboles en tambour tournées vers l'extérieur et fixées au fût
  par un support (la première face à l'avion). Même échelle, même cabine, mêmes boîtes
  de collision (haut à +20 m). L'utilisateur valide le style des modèles (pause ⏸
  cochée). Il remarque qu'il manque des obstacles à passer dessous : noté pour C08
  (A6 et `docs/ROADMAP.md`).
- 2026-12-08 — T3, T4 et T5 faites. T3 : module `game/world` (lecture des tronçons,
  assemblage seedé avec raccords, anneau de blocs sans allocation, sol et obstacles pour
  la simulation), `g2t/core/random.hpp`, `FlightSettings::speed_at` ; points tranchés :
  marches de 12 m gardées, se poser sur un mât fonctionne. T4 : validateur
  (`g2t/world/feasibility.hpp` : recherche sur le vrai `Flight`, rejeu dans
  `sim::Simulation`) et `tools/world-check` (mesures, 2 000 seeds en ≈ 70 s). T5 :
  motifs, lot 1 (16 tronçons écrits, 29 avec les variantes), `just segments`, planche
  dans la galerie. Reste : pause ⏸ (l'utilisateur regarde la planche), puis T6 (le
  monde en jeu). Pièges : une recherche plafonnée qui garde les états « prêts les
  premiers » jette ceux qui viennent d'esquiver (on garde maintenant des états variés) ;
  sans élargir les obstacles à leur couloir, la recherche passait « entre deux »
  hélicos en plein changement de couloir ; le build debug est lent pour la recherche
  (les milliers de seeds tournent en release, hors des tests doctest).
- 2026-12-08 — **Tronçons validés pour l'instant** par l'utilisateur (pause ⏸ après T5
  cochée). Il accepte provisoirement les recommandations, à revoir en T7 avec de
  vraies mesures de jeu (« on manque de mesures ») : (1) **relever l'hélicoptère seul
  `H`** pour qu'il ne se saute plus (on passe dessous en se baissant, un seul rôle) :
  fait dans T6 ; (2) formule de la difficulté estimée gardée telle quelle, réglée en
  T7 / C09 ; (3) mesure du temps de réaction (préavis visible) à revoir en T7 ;
  (4) motif « grue » et rapport du validateur dans `build/` : validés.
- 2026-12-08 — **T6 faite** : le jeu se joue dans le monde généré. Le jeu lit
  `segments.json` au démarrage, chaque partie remet le monde à zéro avec sa seed
  (`--seed`, `?seed=`, sinon au hasard et écrite au journal), la vue dessine les pièces
  du monde avec les modèles des cimes, les tours de décor (sans collision, recyclées
  sans allocation) et un brouillard en hauteur (trois backends : natif, WebGPU,
  WebGL2 compilés). Retirés : la démo, `SwitchFloor` (tap et F : en vol, Action ne
  fait plus rien), l'étage de test, les anciens modèles et leurs familles.
  **Hélicoptère `H` relevé** : un module suspendu sous lui, sommet vers +43 m (le
  ventre au sommet d'un saut : 38,5 m) ; tous les tronçons restent franchissables
  (2 000 seeds × 3 min, aucune bloquée) ; deux difficultés déclarées suivent la mesure
  (`slalom-helicos` 2 → 3, `double-vague` 3 → 4). Mesures sur Mac (natif, Metal,
  2560 × 1440) : 60 images/s, 15 à 23 appels de dessin, environ 300 objets dessinés
  (80 écartés par le culling), 100 à 120 k triangles.
  *À confirmer par l'utilisateur* : l'allure du nouvel hélico `H` (module technique
  suspendu) ; le réglage du brouillard en hauteur et la densité du décor ; les quatre
  modèles du monde rendus indispensables (chargement un peu plus long). Reste : pause ⏸
  (ordinateur et téléphone), puis T7. **Pièges** : l'agent n'a pas pu faire de capture
  d'écran de la fenêtre native (pas d'autorisation) : le rendu n'a été vérifié que par
  le journal (idée en ROADMAP §7) ; dans le validateur, le « chemin le plus simple »
  n'est pas toujours minimal (la porte : 2 décisions pour 0), ce qui gonfle la
  difficulté estimée — à revoir en T7 avec la formule ; une erreur de 0,1 mm sur une
  tour à 1,4 km est la précision du `f32` lui-même, pas un défaut du rendu relatif (le
  test en tient compte).
- 2026-12-08 — Pause de T6 : l'utilisateur a joué sur ordinateur et téléphone, « le
  jeu va bien ». Seul retour : les enchaînements gauche-droite-gauche entre mâts sont
  un peu durs à cause de la boîte de l'avion, à espacer un peu (ajouté à T7). Les deux
  choix de T6 (quatre modèles indispensables, décor différent galerie/jeu) acceptés par
  défaut. Lag au swipe sur iPhone noté en ROADMAP §7 (pour plus tard).
- 2026-12-08 — **T7a faite** (lot 1 de T7, découpage validé par l'utilisateur : T7a,
  pause, T7b, pause). (1) **Identifiants en anglais** : tronçons (`porte-porteur` →
  `gate-carrier`…), motifs (`porte` → `gate`…, nom français gardé dans A4 avec
  l'identifiant une fois), variantes (`.mirror`, `.shift-left`, `.shift-right`),
  intensités (`calm`, `steady`, `intense`) et classes (`wide`, `normal`, `tight`,
  `reflex`), dans les lots, `segments.json`, la lecture C++, les outils, les tests ;
  règle ajoutée dans `AGENT.md` §5. (2) **Changements de couloir espacés** : la
  « fenêtre » d'un changement de couloir forcé (de l'arrière de l'avion passé
  l'obstacle d'avant au nez sur le suivant) perd la longueur de l'avion (43 m) et la
  profondeur de l'obstacle (22 m pour un mât) : à 150 m/s, `mast-corridor` (mâts en
  quinconce à 0,9 s) ne laissait que **0,50 s** (0,68 s à 275 m/s) pour revenir au
  centre juste après en être parti ; `climb-roofs` 0,62 s, `roofs-slalom` 0,63 s.
  Nouvelle règle (A5, règle 2) : fenêtre ≥ 0,5 s, et ≥ 0,7 s juste après un autre
  changement forcé. Rangées concernées passées à 1,15 s (`mast-corridor`) et 1,1 s
  (les deux autres) : **0,75 / 0,93 s**, 0,72 / 0,90 s, 0,73 / 0,90 s à 150 / 275 m/s.
  Mesure dans le jeu (`world::lane_windows`), alerte de `world-check`, ligne
  « fenêtre » sur la planche de la galerie. Le validateur ne pouvait pas le voir (sa
  recherche laisse anticiper, ses obstacles sont élargis à la case) : c'est une mesure
  de précision, pas de faisabilité. (3) **Baissé prolongé** : à la fin de la tenue,
  l'avion reste baissé tant qu'un obstacle est au-dessus (`sim::Ceiling`,
  `sim::Overhead`), dans la simulation et la recherche du validateur ; se baisser sous
  un hélico passait de 0,19 s à 0 s avant le nez à 150 m/s, maintenant de 0,62 s à 0 s
  (grue : 0,24 → 0,62 s). 2 000 seeds × 3 min : aucune bloquée.
  *À confirmer par l'utilisateur* : les seuils de fenêtre (0,5 s, 0,7 s après un autre
  changement) ; `mast-corridor` en difficulté 2, classe normale (la mesure l'estime
  à 1) ; un baissé lancé plus de 0,62 s trop tôt fait toujours remonter avant
  l'obstacle (le prolongement ne commence qu'à la fin de la tenue) ; les intensités et
  classes traduites aussi (valeurs des données, pas seulement les identifiants).
  Reste : pause ⏸ (l'utilisateur rejoue), puis T7b. **Pièges** : `lane_windows` mesure
  seulement les changements d'un couloir fermé vers un couloir ouvert sur la même
  surface (pas les sauts de côté vers un toit) ; elle ne regarde que les deux rangées
  concernées ; le baissé prolongé ne compte pas les obstacles « fantômes »
  (`--invincible`) à part : l'avion reste baissé dessous, sans effet de jeu.
- 2026-12-08 — Pause après T7a : l'utilisateur a rejoué et valide le lot 1 (« ça
  devrait aller ») et les trois points à confirmer (décision 18). Suite : T7b.
- 2026-12-08 — **T7b faite** (lot 2). **Hauteurs** : toit +36 → **+44 m**
  (`upper_height` 54 → 62), marches +12, +24 → **+11, +22, +33 m** (nouvelle marche `3`,
  modèle `tower-step-c`), rampe toujours de 180 m (pente 11° → 14°, parapets de 2,5 m),
  chute d'un toit 0,58 → 0,64 s. Un saut depuis le plancher plafonne le ventre à
  38,5 m : aucun toit atteint, de face ni de côté ; posé sur un mât (+20 m) ou un
  château d'eau (+22 m), le saut monte à 47 ou 49 m : l'**appui** atteint le toit.
  **Flancs** : `sim::Ground::flank`, les rampes et marches sont des murs pour un avion
  venu d'une surface plus basse : heurt de côté (C06), pas de crash ; d'une rampe
  voisine à la même hauteur, on passe. Tronçons : `high-step` devient une route d'appui
  (mât en G, puis le toit G qui commence 0,6 s plus loin) ; nouveau `foothold-roofs`
  (mât en C, toits G et C qui commencent derrière, route basse à droite) ; les
  escaliers prennent la marche `3`. Validateur : 32 tronçons (17 écrits) à 150 et
  275 m/s, 0 bloqué, 0 alerte ; 2 000 seeds × 180 s, 0 bloquée. **Choix provisoires
  revus** : chemin le plus simple = le moins de manœuvres (la porte : 1 changement de
  couloir, plus « baisser à droite ») ; classe mesurée **avec préavis**
  (`CheckSettings::notice` : on ne répond à une rangée qu'une fois la précédente
  passée, un temps de réaction plus tard) : elle n'est plus « large » partout (la
  porte, les slaloms, les toits : normal) ; difficulté estimée = 1 + 2 × manœuvres/s +
  classes au-delà de normal. Effet : estimations à ±1 des déclarées partout (porte 2
  pour 1, slalom d'hélicos 4 pour 3, climb-roofs et mast-corridor 1 pour 2). La courbe
  de difficulté (quels tronçons à quelle distance) reste pour C09. La hauteur des
  hélicos ne change pas (cohérente avec le toit à +44 m : on passe dessous en baissé,
  on ne les saute pas). *À confirmer par l'utilisateur* : toit à +44 m et marches de
  11 m ; les flancs de rampe en murs ; la formule de difficulté ; le préavis.
  Reste : pause ⏸ (l'utilisateur rejoue).
- 2026-12-08 — Pause après T7b : l'utilisateur valide le lot 2 et les quatre points à
  confirmer (décision 19). Suite : T8.
- 2026-12-08 — **T8 faite** (documentation) : « Interfaces » complétée (tableau des
  points d'entrée, flancs, préavis, chemin le plus simple, chiffres du lot à jour) ;
  décisions et questions marquées (décision 19 remplace le saut de côté sur un toit) ;
  critères de fin relus, tous atteints (nuance : `just test` vérifie 100 seeds, les
  2 000 passent par `just segments`) ; `AGENT.md` (§1, §3, §5, §9) ; roadmap (C07
  livré, C08, C09, C11, C16) ; nouveau guide [`docs/GUIDE-TRONCONS.md`](../GUIDE-TRONCONS.md).
  Ouvert pour C08 : un deuxième étage à +72 m serait à portée d'un saut depuis un toit
  à +44 m (question 11). Le chantier attend la validation finale de l'utilisateur.
- 2026-12-08 — Chantier validé par l'utilisateur après T8 : **Terminé**. Point laissé à
  C08 : hauteur d'un deuxième étage (vers +88 m pour garder la règle de T7b).
- 2026-12-26 — L’utilisateur signale des crashes en prenant de face une rampe
  ou un escalier. Reproduction à 500 m/s dans le couloir central, avec
  l'ordre de se baisser 0,25 s avant la montée. La simulation signalait
  un choc frontal sur la pente, sur la première marche et au passage
  de la dernière marche au toit. À 200 m/s, un changement de couloir
  0,15 s avant le pied de la rampe ou de l'escalier provoquait le même
  contact, sans se baisser. Depuis `1e596e0`, la simulation et le validateur
  distinguent les montées franchissables des murs. Les cinq cas atteignent
  le toit sans heurt. Les essais de prise par le côté déclenchent toujours
  un heurt latéral. Tests ciblés et compilations native et WebGL2 réussis.
