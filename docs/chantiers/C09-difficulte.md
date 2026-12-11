# C09 — Difficulté

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J2 | C07 (monde, tronçons, validateur), C08 (obstacles `P`, `s`, `S`), C19 (outils de debug) |

## Objectif

Donner à une partie une **vraie progression** : facile, aérée et lisible au départ,
puis de plus en plus dense et exigeante, avec des moments pour souffler, jusqu'à un
plafond difficile mais juste. Quand le chantier est fini, dans `just dev` et `just web` :

- la première minute **apprend le jeu** : peu d'obstacles, chaque nouveau type
  d'obstacle est d'abord **présenté seul**, avec de la place, avant d'être mélangé ;
- ensuite le jeu **se resserre** : tronçons plus durs, enchaînements plus rapprochés,
  respirations plus courtes (jamais supprimées) ;
- un débutant tient environ une minute, un bon joueur trois à cinq minutes ; après
  environ six minutes, la difficulté reste à son plafond ;
- une partie n'est **jamais injuste** : pas d'enchaînement qui « paraît impossible »,
  même au plafond (leçon de C08) ;
- tous les réglages sont **dans un fichier de données** lisible, avec un rapport qui
  montre la courbe obtenue sur des centaines de parties.

## Périmètre

**Dans le périmètre :**
- la **courbe de vitesse** (aujourd'hui 150 → 275 m/s en deux minutes) ;
- les **paliers** : quelles difficultés de tronçon, quels types d'obstacles et quelles
  intensités sont permis à quel moment de la partie ;
- la **présentation des nouveaux types** (première apparition seule et aérée) ;
- le **tempo** : un facteur qui écarte les rangées au début et les rapproche ensuite,
  sans jamais passer sous la classe de réaction d'un tronçon ;
- les **respirations** (longueur, fréquence) selon la progression ;
- un **fichier de réglages** (`assets/world/difficulty.json`) lu par le jeu et le
  validateur, et un **rapport de progression** sur des centaines de seeds ;
- des **outils de réglage** : une ligne de debug (palier, tempo, tronçon en cours) et
  une option pour partir à un moment donné de la partie (`--start-time=`) ;
- les **tronçons qui manquent** pour remplir la courbe (aujourd'hui 68 tronçons :
  5 en difficulté 1, 42 en 2, 20 en 3, 1 en 4, aucun en 5) ;
- la mesure des images par seconde sur téléphone, laissée par C08.

**Hors périmètre** (et chantier qui s'en charge) :
- nouveaux types d'obstacles, obstacles mobiles, deuxième étage (C08, plus tard) ;
- le jet de chasse qui punit les heurts (C10), pièces et power-ups (C11) ;
- l'affichage du score et de la distance dans un vrai HUD (C12) ;
- missions et progression entre les parties (C14) ;
- retoucher le saut, le baissé ou la règle de l'appui (gardée telle quelle, choix de
  l'utilisateur du 2026-12-11) : seulement à signaler si la vitesse la rend injouable.

## Décisions de conception

Validées par l'utilisateur le 2026-12-11.

1. **La progression se compte en temps de vol, pas en distance.** Les paliers de C07
   étaient en km (difficulté 3 après 1 km, 5 après 3 km), mais à 150–275 m/s, 1 km
   ne dure que 4 à 7 secondes : on atteignait le maximum en vingt secondes. En
   secondes, les réglages se lisent comme le joueur les vit (« après une minute… »),
   et la vitesse en dépend déjà. Le score reste la distance.
2. **La vitesse de la courbe v1 plafonne à 275 m/s**, atteinte en deux minutes comme
   aujourd'hui : le saut, l'appui et tous les tronçons ont été réglés et joués à ces
   vitesses. La difficulté de la suite vient surtout des **écarts qui se resserrent**
   (tempo, décision 3), pas d'une vitesse plus haute *(choix de l'utilisateur,
   2026-12-11)*. La vitesse maximale reste un réglage du fichier : si 275 m/s paraît
   lent à la pause 1, on la monte un peu (la nouvelle valeur passe d'abord par le
   validateur, car plus vite, le saut couvre plus de mètres).
3. **Les écarts restent en secondes** (C07) : un tronçon garde le même temps de
   réaction quelle que soit la vitesse. Le **tempo** les multiplie : par exemple
   × 1,15 au départ (plus aéré), × 1,0 vers deux minutes, × 0,9 au plafond. Il
   s'applique aussi à **l'espacement entre deux tronçons** (entre deux séquences),
   pas seulement aux rangées d'un tronçon *(demandé par l'utilisateur le
   2026-12-11)*. Il ne
   descend **jamais** sous la classe de réaction d'un tronçon : le validateur vérifie
   chaque tronçon au tempo le plus serré auquel il peut sortir.
4. **Des paliers simples, en données** : une petite liste de moments (0 s, 30 s,
   1 min, 2 min, 4 min, 6 min, par exemple) qui disent la difficulté de tronçon
   permise (minimum et maximum), les types d'obstacles débloqués, la part de
   tronçons intenses et la longueur des respirations. Entre deux paliers, les valeurs
   évoluent **en ligne droite** (linéaire par morceaux) : pas de marche brusque, et
   chaque morceau se règle à part.
5. **Chaque nouveau type est présenté avant d'être mélangé** (dans la suite de la
   règle « des obstacles intuitifs ») : la première fois qu'un type apparaît dans une
   partie, c'est dans un **tronçon de présentation** (seul, sur un couloir ou deux,
   classe large). Les types d'un tronçon se déduisent de sa grille, sans étiquette à
   écrire à la main. **Ce n'est pas un tutoriel à refaire** *(remarque de
   l'utilisateur, 2026-12-11 : un joueur qui joue beaucoup ne veut pas le revoir
   cent fois)* : une présentation n'est qu'un tronçon simple parmi les autres,
   tirée au hasard parmi plusieurs, dans le début facile de la partie, qui doit
   rester **court** (les types arrivent vite, pas un par minute). Sauter les
   présentations pour un joueur qui les a déjà vues demande de se souvenir de ses
   parties : c'est pour C14 (sauvegarde) ; C09 laisse un réglage pour les éteindre.
6. **Les respirations ne disparaissent jamais.** Une respiration, c'est un tronçon
   calme : peu d'obstacles, simples, au niveau de la rue, pour relâcher la tension
   (plus tard, on y mettra des pièces, C11). Elles raccourcissent avec la
   progression, mais un tronçon calme revient toujours au bout d'un temps borné
   (aujourd'hui 25 s au plus).
7. **Ce qui fait juste, c'est le jeu joué** (leçon de C08 T4) : le validateur et le
   rapport servent de garde-fous et de mesures ; les réglages se décident aux pauses,
   en jouant. On préfère un plafond un peu facile à un plafond injuste.
8. **Un fichier de réglages, une seule source** : `assets/world/difficulty.json`, lu
   par le jeu et par `world-check`, vérifié à la lecture (erreurs lisibles), comme
   `segments.json`. Les valeurs par défaut de la première version reproduisent le
   comportement actuel (même seed, même monde) avant tout nouveau réglage.
9. **Des tronçons écrits pour la courbe : à décider à la pause 1.** L'utilisateur
   n'est pas sûr d'en vouloir tout de suite (2026-12-11). T3 utilise d'abord les
   tronçons existants pour les présentations ; à la pause 1, le rapport montre si le
   plafond tourne en rond, et l'utilisateur décide de T6 (écrire des tronçons de
   difficulté 4 et 5, ou plafonner plus bas).

Choix faits pendant les tâches (T3), **validés par l'utilisateur, 2026-12-11** :

- *(T3)* **Ce qui fait une présentation** : un tronçon dont **un seul type** n'a pas
  encore été rencontré dans la partie, **pas intense** et de **difficulté 2 au plus**
  (réglable : `mostDifficult`). La décision 5 parlait aussi d'« un couloir ou deux,
  classe large » : ce n'est pas vérifié, car presque aucun tronçon existant ne le
  remplit (les présentations viendraient alors de T6) ; le critère se resserre
  facilement si les parties montrent des présentations trop chargées.
- *(T3)* **La tour et le mât sont « connus »** (`known`) : ce sont les obstacles de
  base, sans tronçon simple où ils seraient seuls (`mast-corridor` est intense), et
  ils ne demandent qu'un écart. Ils ne sont pas présentés.
- *(T3)* **Un type qu'aucun palier ne débloque est là dès le départ** : la courbe
  n'écrit que ce qui arrive plus tard.

Choix faits pendant T7, **validés par l'utilisateur, 2026-12-11** (pause 2) :

- *(T7, première partie)* **Le premier écart d'un tronçon ne descend jamais sous sa
  classe déclarée** (l'essai qui le faisait produisait des alertes) ; la courbe est
  gardée telle quelle.

- *(T7)* **Le blanc d'un raccord réutilise `breathScale` et `spacing`** plutôt
  qu'une nouvelle clé : la respiration est déjà le blanc entre deux tronçons, et
  `spacing` règle déjà le rapprochement ; il rapproche maintenant aussi le premier
  écart du tronçon suivant (une seule clé pour « à quel point les tronçons se
  suivent »).
- *(T7)* **Un plancher propre à neuf tronçons (`lead`)**, mesuré par le
  validateur, plutôt qu'une marge pour tous : 0,1 s de plus que la classe pour
  ceux dont la première rangée demande un geste immédiat.
- *(T7)* **Deux manoeuvres forcées de suite au raccord gardent l'écart écrit**
  (tempo seul) : leçon de C08, l'écart à la classe y serait possible mais pas
  forcément jouable à l'oeil.
- *(T7)* **Après un toit, la première rangée avec un couloir libre arrive dès
  l'atterrissage** (on y répond pendant la chute) ; avec un saut ou un baissé
  obligatoire, un temps de réaction après l'atterrissage.
- *(T7)* **Plateau à 1,0 s au lieu de 0,8 s** : la visée demanderait de passer
  sous les classes déclarées (surtout la classe large des tronçons calmes).

## Interfaces

### En bref (état final, T8)

Le guide de réglage, « que changer pour quel effet » :
[`docs/GUIDE-DIFFICULTE.md`](../GUIDE-DIFFICULTE.md). Écrire des tronçons :
[`docs/GUIDE-TRONCONS.md`](../GUIDE-TRONCONS.md).

**Le fichier de réglages** : `assets/world/difficulty.json`, écrit à la main, lu par
le jeu (`app/main.cpp`) et par `world-check` (`--difficulty`), vérifié à la lecture
(`world::read_difficulty`, `g2t/world/difficulty.hpp`) : bornes, paliers dans
l'ordre, clé inconnue refusée, message qui dit où.

| Clé | Sens | Bornes (valeur actuelle) |
|---|---|---|
| `speed.start`, `speed.top` | vitesse de départ et plafond (m/s) | 50–1 000 (150, 275) |
| `speed.rampTime`, `speed.ease` | temps pour atteindre le plafond (s), courbe (`anim::parse_ease`) | ≥ 0 (120, `sine-out`) |
| `leadIn` | départ calme, rien à esquiver (s) | 0–30 (2,5) |
| `junction` | de la dernière rangée d'un tronçon au début du raccord (s), × tempo × `spacing` ; le toit continue jusque-là | 0,1–5 (0,25) |
| `breath.calm/steady/intense` | respiration (blanc) selon le plus intense des deux tronçons (s) | 0–30 (0,6 / 1,0 / 1,5) |
| `breath.afterIntense`, `breath.jitter` | entre deux intenses ; plus jusqu'à `jitter` au hasard (s) | 0–30, 0–10 (2,5, 0,4) |
| `recent` | jamais une des N dernières familles | 0–8 (6) |
| `presentations` | `enabled`, `known` (types jamais présentés), `mostDifficult` (difficulté maximale d'une présentation) | 1–5 (`true`, tour et mât, 2) |
| `tiers` | les paliers, ci-dessous | le premier à 0 s, dans l'ordre |

Clés d'un **palier** (en ligne droite entre deux paliers ; deux paliers au même
moment font une marche) :

| Clé | Sens | Bornes (défaut) |
|---|---|---|
| `at` | moment, en secondes de vol | ≥ 0, croissant |
| `difficulty` | `[la plus facile, la plus dure]` ; une décimale est une chance | 1–5 |
| `intense` | chance qu'un tronçon intense soit permis | 0–1 |
| `calmEvery` | un tronçon calme au moins toutes les N s (borne vraie : le tronçon doit finir avant) | 5–120 |
| `tempo` | multiplie chaque écart (jamais sous la classe du tronçon) | 0,7–1,5 (1) |
| `breathScale` | multiplie la respiration : le blanc de chaque raccord | 0–2 (1) |
| `spacing` | multiplie le début du raccord **et** le premier écart du tronçon suivant (jamais sous sa classe ni son `lead`, pas entre deux manœuvres forcées) | 0–1,5 (1) |
| `unlock` | types débloqués à ce palier (sinon là dès le départ) | noms de `world::name(ObstacleType)` |

La courbe actuelle :

| Moment | Difficulté | Intenses | Calme toutes les | Tempo | `breathScale` | `spacing` | Débloque |
|---|---|---|---|---|---|---|---|
| 0 s | 1–2 | 0 | 20 s | 1,15 | 1,5 | 1 | (tout ce que rien ne débloque) |
| 12 s | 1–2 | 0 | 20 s | 1,12 | 1,45 | 1 | toit, hélico |
| 25 s | 1–2,5 | 0,2 | 22 s | 1,10 | 1,45 | 1 | échafaudages bas et haut |
| 40 s | 1–3 | 0,4 | 22 s | 1,07 | 1,45 | 1 | château d'eau, escaliers |
| 2 min | 1–3,5 | 0,7 | 25 s | 1,0 | 0,7 | 1 | — |
| 4 min | 1,3–4,5 | 0,9 | 28 s | 0,95 | 0,25 | 0,6 | — |
| 6 min | 1,5–5 | 1 | 32 s | 0,9 | 0,05 | 0,1 | — (plateau) |

**Côté tronçons** (lots, `segments.json`) : la difficulté (1–5), l'intensité, la
classe de réaction et les types (lus dans la grille) servent au choix ; `lead`
(facultatif, de 0,35 s au premier écart) est le premier écart le plus court qu'il
garde au plateau (`Segment::lead`, T7) ; un tronçon ne finit jamais sur une rangée
vide.

| Outil | Commande | Effet |
|---|---|---|
| Partir plus tard | `just dev --start-time=300` (web `?start_time=300`) | la partie démarre à 300 s de vol, vitesse et paliers compris |
| Ligne de debug | `--debug` (web `?debug=1`) | temps de vol, vitesse, palier, tempo, tronçon en cours, `+type` s'il présente un type |
| Un tronçon en boucle | `--segment=mast-maze` | avec ses raccords, au moment de `--start-time` |
| Rapport complet | `just world-check` (≈ 3 min) | tronçons (au tempo le plus serré et le plus lâche), 10 816 paires aux raccords les plus serrés, 2 000 seeds × 3 min, progression minute par minute sur 8 min, empreinte |
| Seeds au plateau | `just world-check --start-time 300` | les seeds partent à 300 s |
| Essai rapide | `just world-check --pairs 0 --seconds 1` (≈ 2 s) | alertes des tronçons et progression, sans paires ni seeds |
| Un autre fichier | `--difficulty chemin` | essayer une courbe sans toucher celle du jeu |

Empreinte des mondes finale : **`0x5bf266c8e16de1e5`** (2 000 seeds × 8 min). Au
plateau : 14,8 tronçons par minute, écart moyen entre deux tronçons 1,00 s
(min. 0,57), 15,3 rangées pleine largeur par minute ; première minute : 9,5
tronçons, écart 3,19 s ; aucun type avant son palier, chacun d'abord présenté.

### Mesurer (T1)

- **`--start-time=180`** (natif, de 0 à 3 600 s) ou **`?start_time=180`** (web,
  `web/src/main.ts` le passe à `main()`) : chaque partie commence à 180 s de vol.
  `rules::Game(seed, flight, world, collision, rules, start_distance, start_time)` le
  passe à `world::World::reset(seed, start_distance, start_time)` et à
  `sim::Simulation(..., collision, start_time)`, puis à
  `sim::Flight::start(settings, distance, ground, flying_time)` : `Flight::flying_time`
  part de là (donc la vitesse, `FlightSettings::speed_at`), et le monde planifie ses
  rangées et choisit ses paliers à partir de ce moment. `World::start_time()` le
  rend ; les temps des blocs (`Block::time`, `first_row_time`, `last_row_time`) restent
  comptés depuis la remise à zéro. Le départ calme (`lead_in`) est gardé. Test :
  `difficulty: a game started 180 s in flies at that speed, in that tier`.
- **Ligne de debug** (avec `--debug` / `?debug=1`, sous l'aide des touches) :
  `t 184.0 s  275 m/s  tier 2  d<=5`, puis `skybridge-trial d2` (le tronçon sous
  l'avion et sa difficulté, ou `lead-in` / `rest`). Le palier et la difficulté
  permise sont ceux **du bloc sous l'avion**, tels qu'ils ont servi à le choisir
  (`Block::tier`, `Block::hardest`) ; le tempo y est depuis T4.
- **Types d'obstacles d'un tronçon** (`g2t/world/segment.hpp`) : `ObstacleType`
  (`tower`, `mast`, `water-tank`, `helicopter`, `loaded-helicopter`, `crane`,
  `skybridge`, `low-scaffold`, `high-scaffold`, `roof` — toits et rampes —, `stairs`),
  ensembles `ObstacleTypes` (un bit par type, `type_bit`), `types_of(cell)` /
  `types_of(rows)`, et `Segment::types`, calculé à la lecture (`check_rows`) : rien à
  écrire dans les lots. `name(ObstacleType)` pour les rapports.
- **Rapport de progression** (`tools/world-check/progression.hpp`,
  `measure_progression`, `print_progression`, `write_progression`) : après les seeds,
  les **mêmes seeds** (`--seeds`, 2 000 par défaut) assemblées sur
  `--progress-seconds` (480 s par défaut) avec les réglages du jeu, sans recherche de
  chemin (≈ 1 s). Par minute, en moyenne par partie : vitesse au début de la minute,
  difficulté permise (moyenne), tronçons, part de chaque difficulté et intensité,
  respiration (de la dernière rangée d'un tronçon à la première du suivant : moyenne
  et plus courte), rangées sans couloir libre (« manœuvre obligatoire sur toute la
  largeur »), familles distinctes et la plus répétée ; puis le nombre de tronçons de
  chaque type par minute ; la première apparition de chaque type (moyenne, plus tôt,
  plus tard, part des parties, part dans une présentation — T3) ; le plus long moment
  sans tronçon calme ; au plateau (les deux dernières minutes), les familles les plus
  fréquentes par minute. Dans le JSON : `progression` (`minutes`, `firstAppearance`,
  `calmGap`, `plateau.perMinute`).
- **Empreinte des mondes** : chaque bloc de chaque seed (tronçon, positions des
  rangées, cases, pièces placées) haché bit à bit ; affichée en tête du rapport
  (`worlds fingerprint 0x…`) et dans `progression.fingerprint`. Même empreinte = mêmes
  mondes : c'est la preuve de T2. Avant C09 (2 000 seeds × 480 s) :
  **`0x41c1f10fa805e73d`**.
- `tools/world-check/parallel.hpp` : `tools::in_parallel(count, threads, work)`.

**La courbe actuelle (avant tout réglage)**, 2 000 seeds × 8 min : la difficulté 5
est permise dès ≈ 20 s (3 km) ; ensuite rien ne bouge d'une minute à l'autre :
≈ 10,4 tronçons par minute, 10 % de difficulté 1, 60 % de 2, 28 % de 3, 2 % de 4 ;
29 % calmes, 61 % moyens, 10 % intenses ; respiration 2,6 s en moyenne (1,75 s au
plus court) ; 8 rangées sans couloir libre par minute ; 10 familles distinctes par
minute, la plus répétée 1,25 fois. Tous les types apparaissent dans la première
minute (en moyenne entre 9 et 27 s ; château d'eau 53 s, escalier 89 s), jamais
présentés seuls. Le plus long moment sans tronçon calme : 33 s en moyenne, 36,5 s au
pire (le réglage dit 25 s, compté avant le tronçon suivant). Au plateau : 36 familles,
la plus fréquente (`crane-and-mast`) 0,55 fois par minute.

### Le fichier de réglages (T2)

`assets/world/difficulty.json`, **écrit à la main** (rien ne le génère), lu par le jeu
(`app/main.cpp`, avec `segments.json` : la difficulté d'abord, car les tronçons sont
vérifiés avec sa vitesse de départ) et par `world-check` (`--difficulty chemin`).

```json
{
  "version": 1,
  "speed": { "start": 150, "top": 275, "rampTime": 120, "ease": "sine-out" },
  "leadIn": 2.5,
  "junction": 0.25,
  "breath": { "calm": 0.6, "steady": 1.0, "intense": 1.5, "afterIntense": 2.5, "jitter": 0.4 },
  "recent": 6,
  "tiers": [
    { "at": 0, "difficulty": [1, 2], "intense": 1, "calmEvery": 25 },
    { "at": 60, "difficulty": [1.5, 3], "intense": 0.5, "calmEvery": 22 }
  ]
}
```

| Clé | Sens | Va dans |
|---|---|---|
| `speed` | vitesse de départ, plafond (m/s), temps pour l'atteindre (s), courbe (`linear`, `sine-out`, `quad-out`… : `anim::name(Ease)`) | `FlightSettings::start_speed`, `top_speed`, `speed_ramp_time`, `speed_ease` |
| `leadIn` | départ calme, rien à esquiver (s) | `WorldSettings::lead_in` |
| `junction` | de la dernière rangée d'un tronçon à la première du raccord (s) | `junction_start` |
| `breath` | respiration entre deux tronçons selon le plus intense des deux, entre deux intenses, plus jusqu'à `jitter` au hasard (s) | `breath`, `breath_after_intense`, `breath_jitter` |
| `recent` | jamais une des N dernières familles (0 à 8) | `recent` |
| `tiers` | les paliers (ci-dessous) | `tiers` |

Un **palier** (`world::Tier`) : `at` (secondes de vol ; le premier à 0, dans l'ordre),
`difficulty` (`[la plus facile, la plus dure]`, de 1 à 5), `intense` (chance qu'un
tronçon intense soit permis, de 0 à 1), `calmEvery` (un tronçon calme au moins
toutes les N secondes, décision 6). **Entre deux paliers, chaque valeur va en ligne
droite** (`world::progress_at(tiers, temps)` → `Progress`) ; **deux paliers au même
moment font une marche** (trois, c'est une erreur). Une difficulté **non entière est
une chance** : `[1.5, 3.4]` permet la difficulté 4 dans 40 % des choix et écarte la
difficulté 1 dans la moitié ; le monde tire ces chances par bloc (son propre tirage,
qui ne change pas les autres), puis garde la difficulté tirée dans `Block::hardest`.
`intense` est tiré de la même façon. Ces règles se relâchent comme avant quand rien ne
convient (d'abord la répétition des familles, puis le calme et l'intensité, puis la
difficulté).

- Lecture : `world::read_difficulty(json, source, flight, world)` remplace les valeurs
  du fichier dans `flight` et `world` ; tout est vérifié (bornes, paliers dans l'ordre,
  premier à 0, **clé inconnue refusée** pour qu'une faute de frappe ne passe pas en
  silence) ; à la moindre erreur rien ne change et le message dit où :
  `difficulty.json: tiers[2]: at: 30 s comes before the tier above (60 s): tiers go in
  order`. Dans le jeu, une erreur s'affiche sur l'écran de chargement, comme pour
  `segments.json`.
- `WorldSettings` par défaut = la courbe de C07 (`world::kC07Tiers`) : les tests en
  dépendent ; le jeu et `world-check` lisent le fichier.
- **Mêmes mondes qu'avant** : la première version du fichier reprend C07 en secondes —
  1 km et 3 km de la courbe de vitesse tombent à 6,44001153 s et 18,2002144 s, deux
  marches ; empreinte des mondes inchangée (`0x41c1f10fa805e73d`, 2 000 seeds × 480 s ;
  test `difficulty: C07's curve in seconds is its curve in metres`).
- `json::Reader` (`game/world/src/json_reader.hpp`, privé au module) : la lecture de
  `segments.json`, partagée ; `only(objet, où, {clés})` refuse les clés inconnues.
- `anim::name(Ease)` / `anim::parse_ease("sine-out")` : les courbes par leur nom dans
  un fichier de données.

### Types débloqués et présentations (T3)

- **Les types d'un tronçon** se lisent dans sa grille (`Segment::types`, un bit par
  `world::ObstacleType` : `type_bit`, `name` → `"loaded-helicopter"`…), rien à écrire à
  la main.
- **Déblocage** : un palier peut porter `"unlock": ["crane", "stairs"]` ; ces types ne
  sortent qu'à partir de ce palier (`Tier::unlocks`, `Progress::unlocked`) ; **un
  type qu'aucun palier ne débloque est là dès le départ**. C'est une règle dure : elle
  ne se relâche jamais (un tronçon qui contient un type pas encore débloqué n'est
  jamais tiré). Un type débloqué deux fois, ou un nom inconnu, est une erreur.
- **Présentations** (`"presentations": { "enabled": true, "known": ["tower", "mast"],
  "mostDifficult": 2 }`, `WorldSettings::presentations`) : la première fois qu'un type
  débloqué (hors `known`) sort dans une partie, c'est dans une **présentation** — un
  tronçon où c'est le seul type pas encore rencontré, pas intense, de difficulté
  `mostDifficult` au plus — tirée au hasard parmi toutes celles qui conviennent (avec
  les mêmes poids que les autres choix ; les répétitions puis le calme se relâchent
  s'il le faut). Si aucun tronçon ne peut présenter un type à ce moment, il est
  rencontré sans présentation ; le rapport le dit. `enabled: false` les éteint (C14
  pourra les éteindre pour un joueur qui les a vues). `Block::presents` = le type
  présenté.
- **Le rapport** : colonne `shown` (présentations par minute) ; pour chaque type, le
  moment de son déblocage, de sa première apparition, et la part des parties où il
  apparaît d'abord dans une présentation ; la ligne `met without a presentation` liste
  les types qui en manquent (ce qu'il faudrait écrire en T6). Avec les tronçons
  actuels, **chaque type a une présentation possible** : avec tout débloqué au départ,
  les neuf types arrivent tous en présentation pendant la première minute (20 seeds,
  essai).
- À la fin de T3, le fichier du jeu gardait `enabled: false` et tout débloqué au
  départ : mêmes mondes qu'avant (empreinte `0x41c1f10fa805e73d`) ; la courbe v1 (T5)
  les règle.
- Le rapport dit aussi **quel tronçon présente quel type** (`presented by`, et
  `presenters` dans le JSON).
- **Partir plus tard** (`--start-time=`) : la partie fait comme si le joueur avait déjà
  rencontré les types débloqués avant ce moment (pas de présentations au plateau) ;
  seuls ceux débloqués après sont présentés.

### Tempo et respirations (T4)

- Un palier peut porter `"tempo": 0.9` (de 0,7 à 1,5, 1 par défaut) et
  `"breathScale": 0.7` (de 0,3 à 2, 1 par défaut), en ligne droite entre deux paliers
  comme le reste (`Tier::tempo`, `Tier::breath_scale`, `Progress`).
- **Le tempo multiplie** chaque écart des rangées d'un tronçon, le début du raccord
  (`junction`) et la respiration entre deux tronçons ; **un écart ne descend jamais
  sous le temps de réaction du tronçon** (`max(écart × tempo, min(écart, classe))` :
  un écart déjà plus court, écrit ainsi, reste tel quel). Le tempo d'un bloc est
  celui du moment où il commence (`Block::tempo`, sur la ligne de debug et dans le
  rapport, colonne `tempo`).
- **La respiration** est multipliée par `breathScale × tempo` ; les temps physiques
  du raccord (chute d'un toit, changement de couloir, rampe) ne bougent pas : elle
  raccourcit, elle ne disparaît pas (décision 6).
- **Le validateur** (`world-check`, `CheckSettings::tempo`, `lane_windows(…, tempo)`)
  vérifie chaque tronçon **au tempo le plus serré qu'il peut rencontrer à chaque
  vitesse** : à 150 m/s, le plus serré pendant la montée en vitesse (`rampTime`) ; à
  275 m/s, le plus serré de toute la courbe — une fenêtre de changement de couloir est
  plus courte à basse vitesse et à tempo serré, donc ces deux cas bornent tous les
  autres. Puis **au tempo le plus lâche**, aux deux vitesses (des écarts plus longs
  peuvent casser un chemin, un saut de toit à toit). La dernière ligne les donne :
  `68 segments at 150 and 275 m/s (tempo 1.00 and 0.90, and 1.15)`.
- `--start-time S` fait partir les seeds de la vérification à S s de vol (le plateau :
  `just world-check --start-time 360 --seconds 120`).
- Essai (rampe 1,15 → 1,0 à 2 min → 0,85 à 6 min) : à 0,85, des fenêtres de changement
  de couloir passent sous la classe normale (`climb-roofs`, `roofs-slalom`,
  `mast-corridor`, 0,55–0,58 s à 150 m/s) ; **0,9 au plateau passe sans alerte** à
  275 m/s.
- À la fin de T4, le fichier du jeu n'avait pas de tempo (1 partout) : mêmes mondes
  qu'avant.

### La courbe v1 (T5)

*Historique : la courbe a été retouchée en T7 (respirations, `spacing`) ; l'état
final est dans « En bref ».* Proposée pour la pause 1, **à juger en jouant** (décision 7). Dans
`assets/world/difficulty.json` :

| Moment | Difficulté | Intenses | Calme au moins toutes les | Tempo | Respirations | Débloque |
|---|---|---|---|---|---|---|
| 0 s | 1–2 | 0 | 20 s | 1,15 | × 1,2 | tour, mât (connus), hélico chargé, grue, passerelle |
| 12 s | 1–2 | 0 | 20 s | 1,12 | × 1,15 | toit, hélico |
| 25 s | 1–2,5 | 0,2 | 22 s | 1,10 | × 1,1 | échafaudages bas et haut |
| 40 s | 1–3 | 0,4 | 22 s | 1,07 | × 1,05 | château d'eau, escaliers |
| 2 min | 1–3,5 | 0,7 | 25 s | 1,0 | × 1 | — |
| 4 min | 1,3–4,5 | 0,9 | 25 s | 0,95 | × 0,85 | — |
| 6 min | 1,5–5 | 1 | 25 s | 0,9 | × 0,75 | — (plateau) |

Vitesse inchangée : 150 → 275 m/s en 2 min (`sine-out`), plafond 275 (décision 2).
Présentations allumées, tour et mât connus. Les trois premiers types sont ceux qui ont
une présentation calme (`gate-carrier`, `crane-and-mast`, `skybridge-trial`) : la
partie ne commence pas toujours par le même tronçon.

Ce que montre le rapport (2 000 seeds × 8 min, `just world-check`) :

| Minute | Vitesse | Tempo | Tronçons/min | d1/d2/d3/d4 % | Intenses | Respiration moy. (min.) | Rangées pleine largeur/min |
|---|---|---|---|---|---|---|---|
| 0 | 150 | 1,10 | 9,5 | 21/78/2/0 | 0 % | 2,80 s (2,01) | 4,9 |
| 1 | 238 | 1,03 | 10,2 | 10/61/29/0 | 6 % | 2,66 s (1,78) | 7,3 |
| 2 | 275 | 0,99 | 10,6 | 9/61/28/1 | 8 % | 2,51 s (1,68) | 8,0 |
| 4 | 275 | 0,94 | 11,5 | 7/62/29/2 | 10 % | 2,25 s (1,53) | 9,2 |
| 6–7 | 275 | 0,90 | 12,1 | 6/62/30/2 | 11 % | 2,10 s (1,44) | 9,9 |

- **Montée régulière, plateau à 6 min** : plus de tronçons par minute, des respirations
  plus courtes (jamais supprimées), deux fois plus de rangées sur toute la largeur.
- **Présentations** : les neuf types arrivent dans la première minute, chacun d'abord
  dans une présentation (100 % des parties), tirée parmi plusieurs tronçons, sauf
  **les escaliers (`stairs-roofs` seul)** ; le toit, le bas échafaudage et la grue
  ont surtout un ou deux présentateurs (`climb-dive`, `scaffold-gate`,
  `crane-and-mast`). Aucun type n'apparaît avant son palier (règle dure).
- **Plateau** : 36 familles ; la plus fréquente, `crane-and-mast`, revient 0,71 fois
  par minute (environ toutes les 85 s) ; 11,5 familles différentes pour 12,1 tronçons
  par minute. **La bibliothèque plafonne la difficulté** : presque aucun tronçon de
  difficulté 4 (2 %) et aucun de difficulté 5, même quand le palier les permet — c'est
  la question de T6.
- **Plus long sans tronçon calme** : 32 s en moyenne, 36 s au pire (comme avant C09) :
  `calmEvery` compte depuis la fin du dernier calme jusqu'au début du choix, pas
  jusqu'au tronçon calme suivant.
- Validateur : 0 alerte (tempo 1,0 à 150 m/s, 0,9 à 275 m/s, 1,15 aux deux) ; 2 000
  seeds × 3 min sans blocage depuis 0 s et depuis 5 min (`--start-time 300`).
- Empreinte des mondes de la courbe v1 : `0x64e1930c17ab6a01`.

### Séquences rapprochées (T7, première partie, après la pause 1)

*Historique : les valeurs de `spacing` et `breathScale` ci-dessous ont été
remplacées en T7, deuxième partie (et `spacing` y rapproche aussi le premier
écart).*

Retour de l'utilisateur : la fin de partie est trop facile, les séquences doivent être
beaucoup plus rapprochées. Changé :

- **`spacing`** (nouveau, par palier, de 0,3 à 1,5, 1 par défaut) multiplie le début du
  raccord (`junction`) ; `breathScale` peut maintenant descendre jusqu'à 0. Le **premier
  écart d'un tronçon n'est pas touché** (au tempo seulement) : c'est le temps de
  réaction à sa première rangée. Essayé : le raccourcir jusqu'à la classe du tronçon
  gagnait encore 0,25 s au plateau (1,09 s au lieu de 1,36 s), mais 12 tronçons
  demandaient alors une classe plus serrée que déclarée (alertes) — refusé (validé
  par l'utilisateur) ; repris en T7, deuxième partie, avec un plancher propre à
  chaque tronçon (`lead`).
- **Le calme vraiment borné** : un tronçon non calme n'est plus choisi s'il finirait
  après `calmEvery` secondes depuis le dernier calme (sa durée comptée), au lieu de
  regarder seulement le moment du choix. Au plateau, `calmEvery` passe à 32 s.
- **Courbe** : à 2 min `breathScale` 0,5 et `spacing` 0,6 ; à 4 min 0,2 et 0,4,
  `calmEvery` 28 ; à 6 min 0,1 et 0,3, `calmEvery` 32. Tempo inchangé (0,9 au
  plateau), vitesse inchangée (275 m/s), début (0 à 1 min) inchangé.
- **Validateur** : chaque paire de tronçons (68 × 68, dans les deux ordres) est
  vérifiée aux deux vitesses, au rythme le plus serré de chacune (tempo, respirations,
  `spacing`, sans le hasard des respirations) : un chemin doit exister, rejoué dans la
  simulation (`world-check`, ligne `pairs at the tightest junctions`, ≈ 40 s). Avec un
  vrai préavis, une vingtaine de raccords (`breather-ramp` puis un tronçon serré,
  `climb-dive` puis `foothold-roofs`) passent sous leur classe ; c'était déjà le cas,
  pour 12 d'entre eux, avec la courbe v1 au tempo 0,9 (aucun avec C07) : la vérification
  des paires est donc la faisabilité, comme celle des seeds.

| Au plateau (6–7 min, 2 000 seeds) | Avant | Après |
|---|---|---|
| Écart moyen entre deux tronçons (dernière rangée → première du suivant) | 2,10 s (min 1,44) | 1,36 s (min 0,93) |
| Tronçons par minute | 12,1 | 14,3 |
| Rangées sur toute la largeur par minute | 9,9 | 11,7 |
| Plus long sans tronçon calme (moyenne, pire) | 32,0 s, 36,3 s | 31,3 s, 34,8 s |

L'objectif de 0,5 à 0,8 s n'est pas atteint : il reste le premier écart du tronçon
suivant (0,8 à 1,3 s au tempo 0,9), plus les temps physiques du raccord (chute d'un
toit, changement de couloir, rampe). 0 alerte, 0 paire et 0 seed bloquées (depuis 0 s
et depuis 5 min).

### Raccords serrés (T7, deuxième partie, après T6)

Retour de l'utilisateur après T6 : trop de « blanc » entre les séquences en fin de
partie. Changé :

- **Plus de rangée vide en fin de tronçon** : 10 tronçons écrits (22 avec leurs
  variantes : `breather-ramp`, `stairs-over-the-site`, `under-high-or-low`,
  `under-three-times`, `roofs-or-carriers`, `ramp-trial`, `twin-ramps-mast`,
  `water-tank-roofs`, `stairs-side`, `twin-stairs`) finissaient sur `.. .. ..`,
  1,4 à 1,5 s de blanc que la courbe ne réduisait pas. Retirée dans les lots (aucun
  tronçon supprimé) ; `just segments` refuse désormais une dernière rangée vide
  (guide §4, règle 9). Son rôle — sauf `under-three-times`, sans toit, où elle ne
  servait à rien — était la **fin du toit** : redescendre, rien dans la zone de
  chute. Le raccord le garantissait déjà : il prolonge le toit (`junction` ×
  tempo × `spacing`, plus `roof_end`), le termine, et place le tronçon suivant
  après la chute (voir ci-dessous).
- **Le blanc de chaque raccord vient de la courbe** : c'est la respiration
  (`breath` × `breathScale` × tempo) plus le début du raccord (`junction` × tempo ×
  `spacing`), deux réglages existants, un seul blanc par raccord. Pour garder la
  première minute, `breathScale` monte au début (1,5 à 0 s, 1,45 de 12 à 40 s,
  0,7 à 2 min) ; au plateau il tombe à 0,05.
- **`spacing` rapproche aussi le premier écart du tronçon suivant**
  (`max(écart × tempo × spacing, min(écart, plancher))`), le plancher étant sa
  classe de réaction ou, plus long, son **`lead`** (nouvelle clé facultative d'un
  tronçon dans son lot et dans `segments.json`, `Segment::lead`, au plus son
  premier écart) : le premier écart le plus court qui garde sa classe mesurée avec
  préavis. Neuf familles en ont besoin (0,8 s pour une classe normale, 0,6 s pour
  `double-wave`, serrée) : `double-wave`, `scaffold-high-low`, `crossed-scaffolds`,
  `site-wave`, `towers-under-bridges`, `under-three-times`, `threaded-gates`,
  `mast-maze`, `under-holes` — trouvées en montant par pas de 0,05 s depuis la
  classe jusqu'à ce que `world-check` n'alerte plus. Aucune classe ni règle du
  validateur changée. Les autres écarts d'un tronçon ne bougent qu'avec le tempo.
- **Marge pour certaines paires** : si le tronçon d'avant finit sur une rangée
  sans couloir libre (un saut ou un baissé obligatoire) et que la première rangée
  du suivant n'en a pas non plus, son premier écart n'est pas rapproché (tempo
  seul) : deux manoeuvres forcées gardent l'écart écrit (`Portal::free`, guide §4,
  règle 2).
- **La chute d'un toit** : si la première rangée du suivant a un couloir libre
  au niveau du sol, on y répond depuis la fin du toit (une rangée passée, comme le
  préavis du validateur), pendant la chute, où l'on peut changer de couloir ; elle
  arrive au plus tôt à l'atterrissage. Sinon (saut ou baissé demandé : un saut est
  refusé en l'air, un baissé y précipite l'avion), elle vient comme avant un temps
  de réaction après l'atterrissage. Essai refusé : compter aussi les couloirs à
  baisser comme libres bloquait `foothold-roofs` puis `under-holes` à 275 m/s.
- **Courbe** : `spacing` (maintenant de 0 à 1,5) 1 jusqu'à 2 min (rien ne change
  avant), 0,6 à 4 min, 0,1 au plateau ; `breathScale` 0,25 à 4 min, 0,05 au plateau. Tempo, vitesse, paliers
  inchangés.
- `world-check --pairs 0` saute la vérification des paires (essais rapides :
  `--pairs 0 --seconds 1` donne les alertes et la progression en 2 s).

Mesures (2 000 seeds × 8 min ; « avant » mesuré depuis la dernière rangée **non
vide**, le rapport comptait la rangée vide comme fin du tronçon : 2,76 s et 1,32 s) :

| | Avant (T6) | Après |
|---|---|---|
| Écart moyen entre deux tronçons, 1ʳᵉ minute (min.) | 3,15 s (1,93) | 3,19 s (2,12) |
| Écart moyen, 2ᵉ minute (min.) | 2,58 s (1,41) | 2,60 s (1,61) |
| Écart moyen au plateau, 6–7 min (min.) | 1,56 s (0,93) | **1,00 s (0,57)** |
| Tronçons par minute, 1ʳᵉ minute / plateau | 9,6 / 13,0 | 9,5 / 14,8 |
| Rangées pleine largeur par minute, 1ʳᵉ minute / plateau | 3,5 / 13,4 | 3,5 / 15,3 |
| Plus long sans tronçon calme (moy., pire) | 30,8 s, 34,7 s | 29,9 s, 33,6 s |
| Empreinte des mondes | `0xf6f8078c3bac389a` | `0x5bf266c8e16de1e5` |

- **La visée de 0,8 s n'est pas atteinte** : au plateau, même sans aucun blanc
  (`breathScale` 0 et `spacing` 0, essai) l'écart moyen reste à 0,93 s. Ce qui
  reste : le plancher des tronçons de classe large (1,0 s, un cinquième des
  raccords au plateau : présentations et tronçons calmes), les `lead`, les
  premières rangées sans couloir libre après un toit (chute de 0,64 s plus un
  temps de réaction) et les paires de manoeuvres forcées. Descendre plus bas
  demanderait de passer sous la classe déclarée, ou de déclarer plus serrés les
  tronçons larges.
- Validateur : 104 tronçons, 0 alerte ; 10 816 paires aux raccords les plus
  serrés, 0 bloquée ; 2 000 seeds × 3 min, 0 bloquée depuis 0 s et depuis 5 min.
- **L'alerte `skybridge-trial.mirror` a disparu** sans que le tronçon change : sa
  difficulté estimée vient du chemin trouvé à 150 m/s, qui dépend du raccord au
  rythme le plus serré de la montée (`breathScale` 0,7 à 2 min au lieu de 0,5) ;
  il est maintenant estimé 3 pour 2 déclaré. Le piège (§10 du guide) reste.
  De même, sans sa rangée vide, `under-three-times` était estimé 4 pour 2 avec
  l'ancienne courbe (sa durée a baissé de 1,4 s) ; 3 avec la nouvelle.

### Tronçons pour la courbe (T6)

Deux lots ajoutés, aucun tronçon existant touché, courbe inchangée : 68 → 104 tronçons
(variantes comprises).

**Présentations** (`tools/world/segments/lot-05.mjs`, décision 5) : un seul type
nouveau, sur un couloir ou deux, classe large, calme (ou soutenu pour les toits),
difficulté 1 ou 2. Une fois le type rencontré, ce sont des tronçons calmes comme les
autres : ils servent aussi de respirations au plateau.

| Tronçon | Présente | Ce qu'il demande |
|---|---|---|
| `crane-alone` | grue | une flèche sur un couloir, puis sur deux : se baisser ou passer à côté |
| `crane-past-tower` | grue | une tour, une flèche du même côté, un mât : rester au centre ou se baisser |
| `ramp-trial` | toit | une rampe et son toit sur un couloir, pour le plaisir ; un mât en bas |
| `twin-ramps-mast` | toit | deux rampes, un mât sur le toit du centre |
| `low-scaffold-pair` | échafaudage bas | sur deux couloirs, puis sur un : sauter ou passer à côté |
| `low-scaffold-masts` | échafaudage bas | une tour, l'échafaudage à droite, un mât |
| `high-scaffold-pair` | échafaudage haut | sur un couloir, puis sur deux : se baisser ou passer à côté |
| `water-tank-roofs` | château d'eau | deux rampes, un château d'eau sur le toit du centre |
| `stairs-side` | escaliers | un escalier sur le côté (le toit est déjà connu), un mât en bas |
| `twin-stairs` | escaliers | deux escaliers de part et d'autre d'un mât |

Présentateurs par type (familles qui présentent au moins 5 % des fois, `presented by`
du rapport, 2 000 seeds) : grue 4 (`crane-and-mast` 38 %, `crane-alone` 29 %,
`crane-past-tower` 26 %, avant : `crane-and-mast` 79 %), toit 6, hélico 5, hélico chargé
4, passerelle 4, échafaudage bas 5 (`low-scaffold-pair` 35 %, `low-scaffold-masts` 31 %),
échafaudage haut 4, château d'eau 4, **escaliers 3** (`stairs-side` 62 %,
`stairs-roofs` 20 %, `twin-stairs` 17 % ; avant : `stairs-roofs` seul). Chaque type
est présenté dans 100 % des parties.

**Lot du plafond** (`tools/world/segments/lot-06.mjs`, décision 9) : dense, pas serré.
Une manœuvre forcée à chaque rangée, lue d'un coup d'œil (un trou dans un mur de tours,
et ce qui s'y trouve), avec les écarts généreux du lot 4 (1,5 s ou plus entre un saut
et un baissé, 1,3 s entre deux sauts ou deux baissés, 1,15 s entre deux changements de
couloir forcés) ; classe mesurée normale partout (aucune `tight` ni `reflex`). Chacun
finit sur une rangée qui ne demande qu'un couloir ; les d5 ont un premier écart long
(1,15 à 1,3 s), pour ne pas enchaîner un saut et un baissé trop vite au raccord.

| Tronçon | Diff. (estimée) | Intensité | Ce qu'il demande |
|---|---|---|---|
| `mast-maze` | 5 (4) | intense | un mur de tours, un mât dans chaque trou : couloir + saut, cinq fois à 1,3 s |
| `under-holes` | 5 (4) | intense | même rythme, de quoi se baisser dans chaque trou : grue, hélico, échafaudage haut, hélico, passerelle |
| `threaded-gates` | 5 (4) | intense | trous alternés : sauter le mât, se baisser sous l'hélico, sauter la charge, se baisser (1,5–1,6 s) |
| `site-holes` | 4 (3) | intense | la porte, puis le chantier dans les trous : sauter l'échafaudage bas, le mât, se baisser sous l'échafaudage haut |
| `scaffold-slalom` | 4 (3) | soutenu | slalom de tours coupé de deux murs : sauter l'échafaudage bas, puis se baisser sous le haut |
| `bridge-slalom` | 4 (3) | soutenu | la porte, à droite, se baisser sous la passerelle, à gauche, sauter les mâts, au centre |
| `helicopter-switchbacks` | 4 (3) | soutenu | à droite, se baisser sous les hélicos, au centre, à gauche, sauter les charges |

Tous avec leur miroir. Essayés puis retirés : un tronçon de toits d4 (rampe et chute
sans manœuvre : estimé 2), deux couloirs libres à chaque rangée (le chemin le plus
simple reste au centre : estimé 2), et une vague après un zigzag (classe mesurée
`tight`). La règle est notée au guide (§10, « une difficulté 4 ou 5 se mesure en
densité »).

| Au plateau (6–7 min, 2 000 seeds) | Avant T6 | Après T6 |
|---|---|---|
| d1/d2/d3/d4/d5 % | 5/62/30/2/0 | 11/53/21/9/7 |
| Tronçons par minute | 14,3 | 13,0 (les d4/d5 durent 7 à 8 s) |
| Rangées sur toute la largeur par minute | 11,7 | 13,4 |
| Écart moyen entre deux tronçons (min.) | 1,36 s (0,93) | 1,32 s (0,93) |
| Familles au plateau | 36 | 53 |
| Famille la plus revue | `crane-and-mast` 0,78 / min | `crane-and-mast` 0,49 / min (`mast-maze`, le d5 le plus revu, 0,32) |
| Plus long sans tronçon calme (moy., pire) | 31,3 s, 34,8 s | 30,8 s, 34,7 s |

- Validateur : 104 tronçons, aucune nouvelle alerte ; 10 816 paires aux raccords les
  plus serrés, 0 bloquée ; 2 000 seeds × 3 min, 0 bloquée depuis 0 s et depuis 5 min
  (`--start-time 300`).
- **Alerte déjà là avant T6** : `skybridge-trial.mirror: estimated difficulty 4 far from
  declared 2` (le chemin du validateur ajoute un saut et un baissé de côté inutiles,
  piège §10 du guide). Elle était dans le rapport de départ de T6 ; le tronçon n'est pas
  touché (accord de l'utilisateur requis).
- Empreinte des mondes : `0x101d42441f121c22` (avant T6, courbe de T7 première partie)
  → **`0xf6f8078c3bac389a`**.
- À jouer : `just dev --segment=mast-maze` (et `under-holes`, `threaded-gates`,
  `site-holes`, `scaffold-slalom`, `bridge-slalom`, `helicopter-switchbacks`) pour chaque
  tronçon en boucle ; `just dev --start-time=300 --debug` pour les voir mêlés (un d4/d5
  toutes les 25 à 30 s en moyenne, nom sur la ligne de debug) ; les seeds 1, 2 et 3 font
  passer les nouvelles présentations dans la première minute (seed 1 : `crane-alone`,
  `high-scaffold-pair`, `low-scaffold-pair`, `stairs-side`, `water-tank-roofs` ; seed 3 :
  `crane-past-tower`, `twin-ramps-mast`, `low-scaffold-masts`).

## Tâches

- [x] T1 — **Mesurer avant de régler** : rapport de progression dans `world-check`
  (sur N seeds, minute par minute : difficultés, types, intensités, respirations,
  manœuvres obligatoires sur toute la largeur) ; ligne de debug à l'écran (temps de
  vol, palier, tempo, tronçon en cours et sa difficulté) ; option `--start-time=`
  (et `?start_time=` sur le web) qui démarre la partie à ce moment, vitesse et paliers
  compris. Aucun changement de jeu. *(critère : le rapport décrit la courbe actuelle ;
  `just dev --start-time=180` part à 3 min de vol)*
- [x] T2 — **Le fichier de réglages** : `assets/world/difficulty.json` (vitesse,
  paliers en secondes, respirations), lecture vérifiée, branché dans le jeu et le
  validateur ; valeurs qui reproduisent exactement le jeu actuel. *(critère : mêmes
  seeds, mêmes mondes qu'avant ; une erreur dans le fichier donne un message clair)*
- [x] T3 — **Paliers, types débloqués et présentations** (décisions 4 et 5) :
  types d'un tronçon déduits de sa grille, déblocage par palier, tronçon de
  présentation à la première apparition, réglage qui éteint les présentations. *(critère : dans le rapport, aucun type
  avant son palier ; chaque type apparaît d'abord dans une présentation)*
- [x] T4 — **Tempo et respirations** (décisions 3 et 6), avec la vérification du
  validateur au tempo le plus serré. *(critère : `just segments` sans alerte ; aucun
  tronçon ne sort sous sa classe)*
- [x] T5 — **Courbe v1** : premières valeurs proposées (vitesse, paliers, tempo,
  respirations), rapport à l'appui. *(critère : le rapport montre une montée régulière
  et un plafond vers 6 min)*
- ⏸ Pause 1 : validation par l'utilisateur. Il joue trois parties complètes (seeds
  données), puis le milieu et la fin avec `--start-time=` ; il mesure les images par
  seconde sur son téléphone (`just web`, `?perf=1`). Il essaie aussi la variante plus
  vitesse (décision 2) : trop lente ou bien ? Il dit ce qui est trop facile, trop dur
  ou injuste, si le début facile est trop long à revivre, et décide de T6
  (décision 9).
- [x] T6 — *(décidé par l'utilisateur après la pause 1)* **Tronçons pour la
  courbe** (décision 9) : présentations manquantes, et un
  lot de difficulté 4 et 5, joués en simulation et à la main. *(critère : au plafond,
  le rapport ne montre pas le même tronçon plus d'une fois par minute en moyenne ;
  `just segments` sans alerte)*
- [x] T7 — **Réglage après les retours** de la pause 1 (valeurs seulement, dans le
  fichier). *(critère : les points soulevés par l'utilisateur sont traités, ou notés
  avec la raison)*
- ⏸ Pause 2 : validation par l'utilisateur (nouvelles parties avec la courbe
  réglée).
- [x] T8 — **Documentation** : « Interfaces », `GUIDE-TRONCONS.md` (difficulté,
  présentations, tempo), un court guide de réglage (que changer pour quel effet),
  `AGENT.md`, roadmap. *(critère : un agent peut retoucher la courbe en suivant le
  guide seul)*

## Critères de fin

- La première minute s'apprend sans lire de règle : chaque obstacle arrive d'abord
  seul et se comprend.
- On sent la partie se resserrer, et on souffle de temps en temps, même tard.
- Aucune mort ne paraît injuste, même au plafond.
- Les réglages tiennent dans un fichier, et le rapport montre la courbe sur des
  centaines de parties.
- `just segments` : aucune alerte, aucune seed bloquée ; le jeu reste fluide sur
  téléphone.

## Risques et questions ouvertes

- **Le plafond tourne en rond** : avec un seul tronçon de difficulté 4 aujourd'hui,
  le haut de la courbe manque de contenu ; T6 doit en écrire assez (sinon, plafonner
  plus bas).
- **Un tempo serré qui reste « faisable » sur le papier** mais pas à l'œil : d'où les
  pauses de jeu et la règle des écarts généreux ; au besoin, un tempo plancher plus
  haut.
- **Changer les valeurs change les mondes** : une seed ne redonnera plus le même
  monde qu'avant C09. Acceptable (rien n'est encore sauvegardé, C14), à noter.
- **L'appui à grande vitesse** : déjà très précis ; si le tempo le rend injouable, le
  signaler plutôt que de changer la règle sans l'utilisateur.

## Journal

- 2026-12-11 — Fiche écrite par le chef de projet (statut `Brouillon`), après la
  clôture de C08. Constats de départ : paliers de C07 en distance, atteints en vingt
  secondes ; 68 tronçons dont un seul de difficulté 4 ; mesure sur téléphone laissée
  par C08.
- 2026-12-11 — Retours de l'utilisateur sur la fiche : choix gardés, avec quatre
  précisions. Vitesse plus rapide à essayer à la pause 1 (décision 2), tempo appliqué
  aussi entre les tronçons (décision 3), paliers linéaires par morceaux (décision 4),
  nouveaux tronçons décidés à la pause 1 (décision 9). Statut toujours `Brouillon`.
- 2026-12-11 — Deuxièmes retours : pas de variante beaucoup plus rapide, la
  difficulté vient des écarts (décision 2) ; les présentations ne doivent pas devenir
  un tutoriel à refaire à chaque partie (décision 5 : début court, présentations
  variées, réglage pour les éteindre, mémoire entre parties en C14).
- 2026-12-11 — Fiche **validée par l'utilisateur** (statut `Planifié`), avec les
  précisions ci-dessus. Sous-agent lancé pour T1 à T5.
- 2026-12-11 — Statut `En cours` : début de T1 (sous-agent, T1 à T5, arrêt à la
  pause 1).
- 2026-12-11 — **T1 à T5 faits** (sous-agent), arrêt à la pause 1. Fait : rapport de
  progression et ligne de debug (T1) ; `assets/world/difficulty.json` qui reproduisait
  d'abord C07 à l'identique (empreinte `0x41c1f10fa805e73d` sur 2 000 seeds × 8 min,
  T2) ; types débloqués par palier et présentations (T3) ; tempo et respirations par
  palier, validateur au tempo le plus serré de chaque vitesse et au plus lâche,
  `--start-time` pour les seeds (T4) ; courbe v1 (T5) : 0 alerte, 0 seed bloquée
  depuis 0 s et depuis 5 min. Reste : la pause 1 (trois parties, seeds 1, 3 et 4 :
  elles commencent par les trois présentations possibles), puis T6 à décider, T7, T8.
  Pièges : (1) `World::choose` lisait le rang du bloc avant qu'il soit écrit, ce qui
  changeait les mondes dès T1 — l'empreinte des mondes l'a montré tout de suite ;
  (2) le tempo appliqué à 150 m/s au plus serré de la courbe (0,9) fait passer des
  fenêtres de changement de couloir sous la classe normale, alors que ce tempo n'arrive
  qu'à 275 m/s : d'où une vérification par vitesse ; (3) environnement Linux : le test
  `file loader: a directory cannot be read` échoue sous Linux (dette notée au §7 de
  la ROADMAP), `read_metal.mm` ne peut pas passer `clang-tidy` hors macOS, et seul
  clang-format 22 donne un formatage propre.
- 2026-12-11 — **Pause 1, retours de l'utilisateur** : « la fin de partie me semble
  beaucoup trop facile ; il manque toujours un espacement beaucoup plus rapproché des
  séquences ». Plan accepté : rapprocher fortement les séquences (première partie de
  T7, case laissée ouverte), T6 ensuite par un autre agent, vitesse gardée à 275 m/s
  (rejugée après l'essai). Fait : réglage `spacing`, respirations jusqu'à 0, calme
  vraiment borné, vérification de toutes les paires de tronçons ; au plateau, écart
  entre tronçons 2,10 → 1,36 s, 12,1 → 14,3 tronçons par minute. L'objectif de
  0,5–0,8 s demanderait de raccourcir le premier écart des tronçons sous leur temps
  de réaction (à décider par l'utilisateur).
- 2026-12-11 — L'utilisateur a **rejoué la fin** après le resserrement des séquences
  (T7, première partie) et demande **T6** : nouveau sous-agent (changement de nature
  du travail : écriture de tronçons). La case T7 reste ouverte (reprise après T6) ; le
  raccourcissement du premier écart d'un tronçon reste à décider.
- 2026-12-11 — **T6 fait** (sous-agent) : deux lots ajoutés, aucun tronçon existant
  touché, courbe inchangée. `lot-05.mjs` : dix présentations (grue, toit, échafaudages,
  château d'eau, escaliers), chaque type a au moins trois présentateurs. `lot-06.mjs` :
  trois tronçons de difficulté 5 et quatre de difficulté 4, denses plutôt que serrés
  (classe mesurée normale, écarts du lot 4). Au plateau : d4/d5 2/0 % → 9/7 %, famille
  la plus revue 0,78 → 0,49 fois par minute, 36 → 53 familles ; 0 paire et 0 seed
  bloquées (depuis 0 s et depuis 5 min) ; empreinte `0xf6f8078c3bac389a`. Reste : les
  faire jouer (surtout `mast-maze` et `under-holes`, cinq gestes de suite à 1,3 s, soit
  1,17 s au tempo du plateau), puis T7. Pièges : (1) l'alerte
  `skybridge-trial.mirror` (difficulté estimée 4 pour 2) était déjà dans le rapport au
  début de T6, alors que T7 (première partie) notait 0 alerte : non traitée (tronçon
  existant) ; (2) la difficulté estimée est une densité de manœuvres : à écarts
  généreux, un d5 n'existe que si chaque rangée demande un couloir **et** un saut ou un
  baissé (règle ajoutée au §10 du guide) ; (3) les d4/d5 durent 7 à 8 s : moins de
  tronçons par minute (14,3 → 13,0), mais plus de rangées pleine largeur (11,7 → 13,4).
- 2026-12-11 — T6 vérifiée par le chef de projet (`just test` passe, aucun tronçon
  retiré). Retour de l'utilisateur : les enchaînements restent parfois trop éloignés,
  trop de « blanc » entre les séquences. Accord de l'utilisateur pour **T7, deuxième
  partie** : retirer la rangée vide finale des 22 tronçons qui en ont une (le blanc
  passe dans l'assembleur, réglable dans la courbe, large au début, presque nul au
  plateau) et raccourcir le premier écart d'un tronçon au plateau jusqu'à sa classe de
  réaction, jamais en dessous (les raccords qui ne tiennent pas sont corrigés, pas
  acceptés). Visée : ≈ 0,8 s entre deux tronçons au plateau (1,36 s aujourd'hui).
  Alerte `skybridge-trial.mirror` (difficulté estimée 4, déclarée 2), déjà là avant
  T6 : laissée en l'état, à rejuger en jouant.
- 2026-12-11 — **T7 fait (deuxième partie)** (sous-agent), arrêt à la pause 2.
  Fait : rangée vide finale retirée des 22 tronçons (règle au guide, refusée par
  `just segments`) ; blanc des raccords réglé par la courbe (`breathScale` relevé au
  début pour garder la première minute : 3,15 → 3,19 s) ; `spacing` rapproche le
  premier écart jusqu'à la classe ou au nouveau `lead` (neuf familles), sauf entre
  deux manoeuvres forcées ; après un toit, réponse pendant la chute si la première
  rangée a un couloir libre. Au plateau : écart entre tronçons 1,56 → 1,00 s
  (min. 0,57), 13,0 → 14,8 tronçons par minute ; 0 alerte, 0 paire et 0 seed
  bloquées (depuis 0 s et 5 min) ; empreinte `0x5bf266c8e16de1e5`. Reste : la pause
  2 (jouer la fin, juger les raccords serrés, surtout un saut juste après une
  chute de toit et les d5 enchaînés), les choix « à confirmer » ci-dessus, T8.
  Pièges : (1) la rangée vide gonflait la durée d'un tronçon, donc baissait sa
  difficulté estimée (`under-three-times` passait à 4 pour 2 sans elle) ; (2) le
  chemin du validateur dépend du raccord au rythme le plus serré : changer la
  courbe fait apparaître ou disparaître des alertes de difficulté estimée
  (`skybridge-trial.mirror` a disparu ainsi, sans être corrigée) ; (3) le rapport
  mesure l'écart depuis la dernière rangée, vide ou non : l'ancien chiffre du
  plateau (1,32 s) sous-estimait le blanc réel (1,56 s) ; (4) un baissé « dans la
  chute » n'est pas un couloir libre : il précipite l'avion (paire
  `foothold-roofs` puis `under-holes` bloquée à l'essai).
- 2026-12-11 — Pause 2 : l'utilisateur **valide** les cinq choix de T7 (deuxième
  partie), ceux de T3 et de T7 (première partie : premier écart jamais sous la
  classe, courbe gardée), et demande T8 puis la clôture de C09.
- 2026-12-11 — **T8 fait** (sous-agent) : « En bref » à jour en tête des
  Interfaces (réglages et bornes, courbe, `lead`, outils, empreinte finale), sections
  dépassées marquées « historique » ; `docs/GUIDE-DIFFICULTE.md` (nouveau, « que
  changer pour quel effet ») ; `GUIDE-TRONCONS.md` (difficulté, présentations,
  tempo, `lead`, paires) ; `AGENT.md` ; ROADMAP §4 (ce que C09 laisse aux suivants)
  et §7 (estimation de difficulté sensible au chemin). Reste : la clôture par le
  chef de projet. Piège : aucun.
- 2026-12-11 — T8 vérifiée par le chef de projet (`just test` passe). **Chantier
  terminé**, à la demande de l'utilisateur (« clôture C09 »). Reste pour la suite :
  mémoire des présentations vues (C14), pièces dans les respirations (C11), estimation
  de difficulté sensible au chemin du validateur (ROADMAP §7), écart de 1,0 s au
  plateau limité par la classe des tronçons (aller plus serré = écrire d'autres
  tronçons).
