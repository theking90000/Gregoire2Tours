# Guide : faire un biome, régler une ambiance

Ce guide explique comment **ajouter un décor** ou **retoucher son ambiance**.
Les fiches [C16](chantiers/C16-direction-artistique.md) et
[C24](chantiers/C24-socle-decors.md) détaillent les choix de rendu et de parcours.

Mots utilisés :

- le **biome** est le **décor** : modèles, obstacles, tronçons, palette (les cimes :
  une ville de gratte-ciel coupés dans la brume) ;
- une **ambiance** est son **éclairage** : soleil, ciel, brumes, ombres, contour,
  courbure. Un biome a une ou plusieurs ambiances, chacune avec un poids ; au début
  de chaque partie, une ambiance du biome est tirée, liée à la seed.

## 1. En bref

| Je veux… | Je fais… | Je vérifie avec… |
|---|---|---|
| Une nouvelle ambiance pour un biome | copier un fichier de `assets/world/ambiances/`, le régler, l'ajouter au biome (§3) | `just dev --ambiance=<nom>`, captures (§6) |
| Changer la lumière, le ciel, la brume… | la clé du fichier d'ambiance (§7) | `just dev --ambiance=<nom>`, planches (§6) |
| Un nouveau biome | §2 à §6, dans l’ordre | `just check world web`, essais en vol et planches |
| Un modèle pour un biome | l'atelier et l'étiquette `biomes` (§4) | `just gallery`, en jeu |
| Une couleur d'obstacle ou de décor | un rôle de la palette (§5) | `just assets`, `bun test` dans `tools/assets`, en jeu |

Règle d'or (décision 8 de C16) : **les obstacles d'abord**. Toute retouche se juge en
jeu, sur la lisibilité des obstacles, dans **toutes** les ambiances du biome.

## 2. Ce qu'il faut pour un nouveau biome

Un biome, c'est :

1. un **fichier de biome** `assets/world/biomes/<biome>.json` (§3) ;
2. une ou plusieurs **ambiances** `assets/world/ambiances/<biome>-<nom>.json` (§3, §7) ;
3. des **modèles** étiquetés `biomes: ["<biome>"]` dans l'atelier (§4) ;
4. des **tronçons** étiquetés `biomes: ["<biome>"]` (voir
   [`GUIDE-TRONCONS.md`](GUIDE-TRONCONS.md)) ;
5. les **couleurs** dans la palette de l'atelier (§5).

### Repartir du port

- Partir de [la configuration du port](../assets/world/biomes/port.json).
  Pendant le choix des lumières, emprunter `segments`, `models` et la piste
  d’un décor complet. Ensuite, garder seulement ses grilles le temps de régler
  les modèles. Pour chaque rôle de `pieces`, vérifier les variantes et les
  points d’ancrage, y compris les silhouettes des obstacles ouverts (§4).
- Avant d’ajouter des modèles, rejouer le [test du cache](../tests/view/model_cache_tests.cpp)
  avec les paires de décors concernées. Compter un maillage par variante
  du catalogue entier (silhouette ou modèle), un maillage temporaire pour
  un remplacement et les effets de la scène. Le test inclut le hangar et
  toutes les livrées.
  Chaque maillage demande deux tampons, en plus des cinq tampons annexes.
  Vérifier `sim::kMaxShapes`, `SceneView::kMaxMeshes` et `gfx::Device::kBufferPoolSize`.
  Régénérer deux fois avec `just assets` et vérifier les chargements en vol.
  Avec les sept décors de cette branche, le test de charge donne une
  borne de 292 maillages sur 304 et 589 tampons sur 616. La simulation
  utilise 172 formes de collision sur 192 et 214 boîtes sur 512.
  Partager les pièces communes en leur donnant les deux étiquettes,
  comme les [kiosques et les portiques](../tools/assets/cities.mjs).
- Tester le titre, le hangar et le décollage dès la première dalle.
  Au port, la mer est continue grâce au décalage de piste de 100 m
  et aux mêmes joints entre les rangées de départ et de vol. Tester
  l’approche et la sortie des obstacles en paysage et en portrait.
  Les traverses hautes, les grues et les hélicoptères suivent les mêmes
  règles de visibilité que les autres obstacles après le passage de l’avion.
  Vérifier aussi le choc de face et la voie voisine.
  Depuis le titre, ouvrir le hangar, laisser la caméra tourner puis revenir
  au titre. Dans [la campagne](../assets/world/biomes/campagne.json),
  une ferme masquait l’avion depuis le hangar. Vérifier toutes les
  variantes des rangées de départ autour de la dalle de
  [`HangarSettings`](../game/world/include/g2t/world/runway.hpp).
- Enlever l’emprunt de grilles avant les essais de progression.
  Partager une grille en ajoutant son étiquette dans le lot existant.
  Tester le départ, les deux sens de transition et le défi du jour.
  Garder la graine et les commandes de chaque vol. Terminer par
  `just check world web` et une partie sans invincibilité.

### Brancher le décor

Dans `assets/world/biomes.json`, garder au moins un nom dans `biomes`.
Utiliser chaque nom une seule fois, sans chemin ni extension.

```json
{
  "biomes": ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
  "tests": ["essai"]
}
```

- Inscrire le nouveau nom dans `tests` pendant la mise au point. Seul
  `--biome=<nom>` ajoute ce décor d’essai au parcours et force son départ.
- Une fois le décor validé, déplacer son nom de `tests` vers `biomes`. La
  partie normale et le défi du jour choisissent leur suite de décors à partir
  de la seed. Le nombre de décors et l’ordre de la liste participent au
  résultat. Pour cette liste de sept décors, les premières graines sont
  1 pour la côte, 2 pour le canyon, 3 pour les cimes, 4 pour la campagne,
  9 pour Mons, 12 pour Bruxelles et 15 pour le port.
  Après un ajout, fixer `--biome=` pour rejouer un départ précis
  et revérifier séparément le tirage libre et les défis.
- Dans les lots de `tools/world/segments/`, renseigner `biomes: ["<nom>"]`
  pour les tronçons propres au décor. `["*"]` les rend communs. Sans étiquette,
  le générateur écrit `["cimes"]`. Régénérer avec `just segments`.
- Conserver les hauteurs communes de `world::Heights` et
  `tools/assets/cimes.mjs` pour les planchers, les toits, les marches et les
  rampes. Les raccords et les collisions en dépendent.

### Vérifier le passage en vol

`just dev --biome=essai --biome-every=5 --seed=41 --invincible --save=memory`
permet d’observer plusieurs passages. Sur le web, utiliser
`?biome=essai&biome-every=5&seed=41&invincible`. Remplacer `essai` par le
nom à vérifier. Laisser `--ambiance=` de côté pendant cet essai, car cette
option fixe l’éclairage pour tout le parcours.

Avec au moins deux décors actifs, le monde attend la prochaine jonction après
l’intervalle visé (90 s par défaut, de 5 à 3 600 s pour les essais). Il intercale
un tronçon calme d’environ 3 s. Le fondu suit la distance de l’avion et s’arrête
en pause. Le monde génère ce passage sans grille à écrire. Vérifier les raccords,
les silhouettes, les sons et les obstacles avant, pendant et après le passage.
Faire aussi un essai sans invincibilité, par exemple
`just dev --biome=essai --biome-every=20 --seed=41 --save=memory`.

Pour voir [Mons et Bruxelles](MONS-BRUXELLES.md) se succéder, lancer
`just dev --seed=28 --biome-every=10 --invincible --save=memory`.
La graine 12 donne l’ordre inverse. Pour voir le défi du jour à Mons
depuis le port, lancer `just dev --seed=15 --day=2026-12-29 --save=memory`,
ouvrir « Missions » puis « Jouer le défi ». Le 26 décembre 2026 donne
Bruxelles. Limiter `--moves` à 16 gestes par partie.

## 3. Le biome et ses ambiances

### Le fichier de biome

`assets/world/biomes/<biome>.json` :

```json
{
  "version": 1,
  "biome": "cimes",
  "description": "texte libre",
  "runway": "runway.cimes",
  "music": "music.race",
  "ambiances": [
    { "name": "cimes-morning", "weight": 3 },
    { "name": "cimes-golden", "weight": 3 },
    { "name": "cimes-overcast", "weight": 1 }
  ]
}
```

- `name` : un fichier de `assets/world/ambiances/` (sans `.json`), qui doit dire
  `"biome": "<biome>"` ;
- `weight` : poids du tirage, > 0 (jusqu'à 1000) ; ici le couvert sort une partie sur
  sept ;
- pas de doublon ; une erreur arrête le chargement et dit où.

Le champ `biome` doit correspondre au nom du fichier. Pour les autres
champs facultatifs, voir aussi [le décor d’essai](../assets/world/biomes/essai.json).

| Champ | Défaut | Effet |
|---|---|---|
| `segments` | nom du décor | Étiquette des tronçons à tirer. `essai` reprend les grilles `cimes`. |
| `models` | nom du décor | Étiquette des modèles à charger, indépendante de `segments`. |
| `opening` | aucun | Identifiant du premier tronçon après le décollage, appartenant au décor ou à son jeu de tronçons. Le mode `--segment=` et les scripts restent prioritaires. |
| `runway` | `runway.cimes` | Identifiant de la piste de départ dans le catalogue. Conserver les dimensions et le point d’attente communs. |
| `runwayLift` | 0 | Surélévation de la piste et du hangar en mètres, de 0 à 100. |
| `pieces` | Modèles des cimes | Modèles des obstacles et des surfaces par rôle (§4). |
| `layers` et `departure` | Tours des cimes | Rangées de décor en vol et autour de la piste (§4). |
| `crossing` | Aucun | Éléments latéraux à placer une fois près de chaque joint, à l’entrée comme à la sortie (§4). |
| `edge` | Aucun | Rangée de soutènement à la limite des cimes (§4). |
| `waterLevel` | Aucun | Niveau de l’eau sous les voies, de −10 à 0 m, pour les décors à dalles. Active le sillage au ras de la surface. |
| `rotors` | Aucun | Pièces tournantes visuelles sans collision sur les mâts et les tours (§4). |
| `music` | `music.race` | Identifiant de la musique de course dans le catalogue sonore. Les décors actuels partagent la même piste. |

Le tirage : `world::pick_ambiance(biome, seed)`, avec son propre sel, ne change aucun
autre tirage du monde (l'empreinte de `just world-check` reste la même). Pour trouver
une seed qui tire chaque ambiance (pratique pour les captures et pour l'utilisateur),
s'inspirer du test « the seeds the documentation gives draw each ambiance of the
peaks » (`tests/world/biome_tests.cpp`) ; pour les cimes : `0x28` matin, `0x29`
dorée, `0x2a` couvert.

### Une ambiance

Partir d'un fichier existant (`cimes-golden.json` est le plus complet à lire), le
copier sous `<biome>-<nom>.json`, changer `"biome"` et `"description"`, puis régler
(§7). Toutes les clés sont **obligatoires** (sauf `description`), bornées, et une clé
inconnue est une erreur : c'est voulu, un fichier faux ne passe pas en silence.
Format complet et bornes : fiche C16, « Interfaces », « En bref ».

Essayer : `just dev --ambiance=<biome>-<nom>` (natif), `?ambiance=<biome>-<nom>` (web).
L'option prend n'importe quel fichier du dossier, même hors de la liste d'un biome.
`cimes-original` garde l'image d'avant C16, pour comparer.

**Ajouter un réglage** à toutes les ambiances (une nouvelle clé) : un champ dans
`world::Ambiance`, sa lecture dans `read_ambiance` (et la liste `only`), sa ligne dans
la fiche C16, la valeur dans **chaque** fichier de `assets/world/ambiances/` (le test
« every ambiance file of the game reads » les lit tous), puis la vue
(`SceneView::set_ambiance`) et le shader (`shaders/lit.glsl`).

## 4. Les modèles d'un biome

Méthode complète : [`GUIDE-MODELES.md`](GUIDE-MODELES.md). Pour un biome :

- chaque entrée de `tools/assets/models.mjs` dit `biomes: ["<biome>"]`, ou `["*"]`
  pour tous les biomes (l'avion) ; obligatoire, écrit dans `assets/catalog.json` ;
- la **variété** passe par les **variantes** (jeux de réglages d'une même famille) ;
- une famille par fichier dans `tools/assets/families/` ; un modèle mis de côté (pas
  construit, pas téléchargé, gardé pour plus tard) va dans `SHELVED` de `models.mjs`
  (exemple : les nuages de C16) ;
- **ne jamais supprimer un modèle** sans l'accord de l'utilisateur ;
- les obstacles se reconnaissent par leur catégorie `obstacle` : le contour lumineux
  et la brume épargnée (§7) s'y appliquent d'eux-mêmes.

Le jeu prépare les modèles du prochain décor dès que son passage figure
dans le parcours visible, puis libère les modèles CPU et GPU devenus inutiles.
Les silhouettes restent en mémoire CPU. Sur le GPU, la silhouette reprend
la place du modèle quitté après un envoi réussi. Après le démarrage, ces
remplacements et les modèles qui arrivent partagent une limite de deux
envois par image, avec priorité aux arrivées. Les éléments à la demande, comme les
appareils du hangar, suivent leur propre cycle. La banque sonore prépare la
musique suivante et libère celle du décor quitté. Une piste partagée continue
sans redémarrer.

### Les modèles de la grille

Le champ facultatif `pieces` affecte un modèle à un rôle de la grille. Par
exemple, `"pieces": { "mast": "port.stack" }` remplace le mât au sol par une
pile de conteneurs. Les rôles omis conservent leurs modèles par défaut.
La liste des rôles et les modèles correspondants se trouvent dans
[`biome.hpp`](../game/world/include/g2t/world/biome.hpp).
Le [port](../assets/world/biomes/port.json) donne un exemple complet.

Le modèle doit être disponible pour l’étiquette `models` ou pour tous les
décors (`*`). Conserver la catégorie, le nombre et l’ordre des variantes du
modèle d’origine. Pour les ponts, la variante 0 couvre une voie, la 1 en
couvre deux et la 2 en couvre trois. Le jeu et `world-check` vérifient la
catégorie et le nombre au démarrage. Ils utilisent les boîtes du modèle
choisi pour placer l’objet et détecter les chocs. Pour une nouvelle lettre
dans la grille, suivre le [guide des tronçons](GUIDE-TRONCONS.md).

### Poser le décor le long du vol

Sans `layers` ni `departure`, le monde génère les tours des cimes.
Pour composer un autre paysage, renseigner les deux listes. Chacune
accepte de 1 à 16 rangées de modèles sans collision, de catégorie
`scenery`. Une rangée de mer du port se décrit ainsi.

```json
{ "model": "port.sea", "x": 330, "y": -11, "spacing": 120, "phase": 60 }
```

Le départ du vol sert d’origine. Les mètres comptent vers l’avant dans
`layers` et vers l’arrière dans `departure`. Avec ces valeurs, la première
dalle est centrée à 60 m, puis une autre à 180 m et ainsi de suite.
La première rangée de `layers` fixe la grille de la rive de chaque décor.
Y mettre le sol, avec
`phase` égal à la moitié de `spacing` pour commencer au bord d’une dalle.
Pour le raccord droit, le moteur choisit le joint de la plus grande
dalle le plus proche du milieu du passage. Employer des pas dont le plus
grand est un multiple entier du plus petit, tous calés sur le départ.
Ainsi une dalle de 240 m en campagne rejoint deux dalles de 120 m au
port dans les deux sens. Garder le plus grand pas sous la longueur
du passage calme à vitesse minimale.

Vérifier aussi les joints sur les modèles compressés. Deux bords qui
coïncident dans l’atelier peuvent laisser des pointillés après la
quantification. Dans [le canyon](../assets/world/biomes/canyon.json),
la base en pente des parois recouvre le sable sur un mètre. Elle reste
à l’extérieur des trois voies.

| Champ | Valeurs | Effet |
|---|---|---|
| `model` | Identifiant du catalogue, au plus 64 caractères | Modèle répété |
| `x` | −2 000 à 2 000 m | Écart à l’axe, positif à gauche en vol |
| `y` | −500 à 500 m | Hauteur de la base par rapport au sol en vol ou à la piste avant le départ |
| `spacing` | 60 à 2 000 m | Distance entre deux centres successifs |
| `phase` | 0 à 2 000 m | Distance du premier centre au départ du vol |
| `turn` | Entier de 0 à 3, 0 par défaut | Quarts de tour autour de l’axe vertical |
| `variant` | Entier de 0 à 31, variante existante | Sans ce champ, tirage parmi les variantes disponibles |
| `chance` | Plus de 0 et jusqu’à 1, 1 par défaut | Probabilité de poser chaque copie |
| `setback` | 0 à 240 m, 0 par défaut | Si positif, écarter les copies dont le centre tombe à cette distance du joint ou plus près. Réservé aux rangées de `layers` après la première. |

Le tirage dépend de la graine, du rang dans la liste et du numéro de la
copie. Il reste stable quand la caméra avance. Vérifier le départ pendant
le mouvement de caméra, en particulier le niveau de l’eau et le passage
du bord de quai. Avec `runwayLift`, la piste et le hangar remontent
ensemble de 0 à 100 m. Au port, la valeur 100 aligne le tablier sur le
quai et les dalles d’eau se rejoignent à −10 m.

Pour fermer la tranche d’un sol vu depuis les tours, ajouter `edge` au
décor à dalles. La digue du port utilise une rangée transversale.

```json
{ "model": "port.seawall", "x": -199, "y": -228, "spacing": 494, "count": 4 }
```

Le modèle `scenery` à variante unique regarde vers −z à l’entrée et fait
demi-tour à la sortie. Placer de 1 à 8 exemplaires espacés de 60 à 500 m,
avec tous les centres entre −2 000 et 2 000 m en x. La base en y doit
rester entre −500 et 0 m, le sommet au niveau du sol ou dessous. Vérifier
les deux sens de passage. Cette bordure ne sert qu’entre tours et dalles.

### Composer une entrée et une sortie

La même composition se lit dans les deux sens. La première rangée de
`layers` conserve le sol jusqu’à la rive. Pour ouvrir les côtés, réserver
la place avec `setback`, puis placer de 1 à 16 copies dans `crossing`.
Par exemple, deux ressauts du [canyon](../assets/world/biomes/canyon.json)
laissent une ouverture de plus en plus large vers la rive.

```json
"crossing": [
  { "model": "canyon.wall", "x": 253, "y": -25, "z": 162, "variant": 0, "scale": 0.66 },
  { "model": "canyon.wall", "x": 279, "y": -19, "z": 45,  "variant": 3, "scale": 0.35 }
]
```

`z` mesure la distance **à l’intérieur du décor**, de 0 à 240 m à partir
de la rive. Seul le signe du décalage longitudinal change à la sortie.
`x`, `y` et `turn` ont le même sens que dans `layers`. La variante vaut
0 par défaut. L’échelle uniforme `scale` va de 0,1 à 1 et vaut 1 par défaut.
Choisir un modèle `scenery` du même chargement, sans rotor. Après rotation
et mise à l’échelle, sa boîte doit rester entièrement hors des trois voies
(au-delà de 69 m de part ou d’autre de l’axe). Vérifier aussi sa profondeur,
notamment entre une dalle de 120 m et une de 240 m.

À l’annonce du décor suivant, `App::prepare_crossing` donne la priorité
au sol de la première rangée et, depuis les cimes, à la bordure `edge`.
Les variantes de `crossing` suivent dans la même file de téléchargement.
Garder peu de variantes différentes pour laisser la suite du décor arriver
à temps sur une connexion lente.

### Accorder le décor au virage

Dans un bloc dégagé, `view::CrossingPath` relie deux pistes distinctes.
Le premier virage dépend du décor quitté, le profil d’approche de celui
rejoint. Le tracé est échantillonné entre 6,5 et 84 % du bloc. Sa tangente
définit le repère de vol. Les deux pistes conservent chacune leur orientation
dans le paysage. La simulation et le changement de voie suivent toujours la
distance de course. `view::CrossingFlight` accompagne la pente et rend le
cadrage normal avant le prochain obstacle.

Dans [scene_banks.cpp](../game/view/src/scene_banks.cpp), les rives se
calent sur les bords de dalle les plus proches de 15 % du bloc au départ
et de 72 % à l’arrivée. Le sol de la baie, de la vallée ou du quartier bas
passe sous les deux rives. Vérifier l’intérieur des virages depuis les
trois voies. La normale de la rive oriente l’écume sur les sols proches
de l’eau. Les cimes étagent les tours latérales sur 200 m.

[scene_crossing.cpp](../game/view/src/scene_crossing.cpp) associe le
mouvement des rives à leur première rangée, ou aux tours en l’absence de
rangées. Un changement de modèle de sol demande de revoir cette association.
[scene_interlude.cpp](../game/view/src/scene_interlude.cpp) choisit la scène
intermédiaire selon les deux identifiants de tronçons. Ses assemblages
emploient les maillages résidents. L’animation suit la distance parcourue,
y compris en pause et en postcombustion. Voir la
[répartition des scènes](chantiers/C51-transitions-mondes.md#traversées-de-la-v5).

Observer l’approche dès 1 km. À 260 m d’altitude en paysage, le sol sort
du champ bien avant le survol. Contrôler aussi le dégagement des ailes
et la première esquive en portrait, en changeant de voie dans le virage.
Les graines 521, 136 et 28 montrent la grotte, la grue et le viaduc.
Pour tester les deux sens entre canyon et côte avec une descente du jetpack,
utiliser les graines 7 et 66 avec
`--start-time=180 --biome-every=32 --bonus=afterburner`.

### Animer des pales

Le champ facultatif `rotors` reçoit de 1 à 16 attaches. Exemple tiré du
[décor de campagne](../assets/world/biomes/campagne.json).

```json
{
  "parent": "farm.turbine", "variant": 0, "model": "farm.rotor", "speed": 0.96,
  "at": { "x": 0, "y": 111, "z": -11 }, "pivot": { "x": 0, "y": 24, "z": 0 }
}
```

Désigner une variante du modèle de tour ou d’une rangée de décor.
Une seule attache par couple `parent` et `variant`. Le modèle des pales
est un décor à variante unique du même chargement. Le pivot dans les
pales coïncide avec le point `at` du support, en mètres de −500 à 500
sur chaque axe, une fois les modèles recentrés. La rotation se fait
autour de +z local à `speed` radians par seconde (de −10 à 10, sauf 0).
La position du mât décale la rotation. Le titre et le décollage utilisent
l’horloge des hélices. La pause arrête le mouvement.

Les pales n’ont pas de collision. Vérifier tout le disque balayé, y compris
les quarts de tour du support, avec un super-saut depuis un appui sur le
toit et sous le ventre de l’avion en postcombustion.

## 5. La palette

`tools/assets/modeling/palette.mjs` : les modèles nomment un **rôle** (`facade`,
`obstacle`, `cimes.ride`…), jamais une couleur ; changer un rôle recolore tout ce qui
l'utilise après `just assets`.

- Décor en teintes douces, **obstacles saturés** : ce qu'il faut éviter se voit avant
  le reste.
- Pour un biome, préfixer ses rôles (`cimes.concrete`, `cimes.slate`…).
- **Changer un rôle existant touche aussi les modèles importés** (ils se collent au
  rôle le plus proche, `nearestRole`) : en C16, foncer `obstacle.yellow` aurait fait
  passer le panneau de rue importé vers `cimes.marking`. Préférer un **nouveau rôle**
  (`obstacle.amber`, C16 T6). `bun test` dans `tools/assets` attrape ce cas.
- Les sommets sont en linéaire, la palette en sRGB : rien à convertir à la main.

## 6. Juger : captures et planches

- Capture sur Metal (sur Linux, capturer la fenêtre du jeu) : `./build/native-release/app/g2t --seed=0x29 --invincible --start-time=150
  --after=4 --screenshot=build/shot.png` (lancer **depuis la racine du dépôt** ; sinon
  le jeu ne trouve pas ses assets et attend sans fin). Ajouter `--ambiance=<nom>`.
- **Toujours reconstruire** avant une capture : un binaire qui attend un autre format
  de fichier d'ambiance attend aussi sans fin au chargement.
- Planches : les ambiances côte à côte, à trois moments (début `--start-time=0
  --after=6`, milieu `150` / `4`, fin `400` / `6`), même seed, avec `magick montage …
  -define png:color-type=2` (en couleurs vraies : sinon la réduction fait des bandes
  qui n'existent pas en pleine taille). Les ranger dans `build/ambiances/<étape>/`.
- **Juger autour de l'avion, sur la grille, avec le décor**, et regarder les
  obstacles proches ET lointains. Le moment exact d'une capture varie d'un lancement
  à l'autre (temps réel, caméra sur ressort) : choisir des moments stables.
- Sur Metal, **`just smoke`** avant de committer un changement de rendu : chaque ambiance ×
  chaque qualité d'ombre, quelques secondes en `native-debug` (validation sokol
  active) ; une capture en `native-release` ne voit pas les erreurs de pipeline.
- Coût GPU (Mac) : lancer avec `MTL_HUD_ENABLED=1 MTL_HUD_LOG_ENABLED=1` et lire les
  lignes `metal-HUD:` ; sur téléphone : `?perf=1`.

## 7. Que changer pour quel effet

Toutes les clés sont dans le fichier d'ambiance. « Sens » : dans quel sens tourner la
valeur.

| Symptôme | Clé | Sens | Bornes | Vérifier |
|---|---|---|---|---|
| Image trop sombre ou trop claire partout | `light.exposure` | ↑ plus clair | 0,05 à 8 | captures des trois moments |
| Les blancs brûlent (ciel, avion) | `grading.shoulder` | ↓ arrondit plus tôt vers le blanc | 0,3 à 1 (1 : coupure nette) | ciel près du soleil, avion |
| Faces au soleil trop fades / trop dures | `light.sun.intensity`, `light.sun.color` | ↑ plus de contraste | 0 à 8 | façades au soleil et à l'ombre |
| Faces à l'ombre bouchées | `light.skyAmbient`, `light.groundAmbient` | ↑ plus clair | 0 à 8 | faces vues en contre-jour |
| Le soleil n'est jamais visible | `light.sunDirection` | le mettre **devant** la caméra (z > 0), bas (y petit) | non nul | le disque dans le ciel ; prix : contre-jour |
| Disque du soleil trop gros, trop vif | `sky.sun.size`, `sky.sun.intensity` | ↓ | taille 0 à 90° (0 : pas de disque) | le ciel |
| Lueur autour du soleil trop large / absente | `sky.halo.spread`, `sky.halo.intensity` | ↓ plus serrée | spread 1 à 90° | ciel et brouillard côté soleil |
| Ligne visible à l'horizon du ciel | `sky.gradient` | ↑ (garder ≥ 0,5) | 0,05 à 8 | horizon, captures pleine taille |
| Le loin apparaît trop tôt / trop tard | `fog.start`, `fog.end` | ↑ voir plus loin (`end` = distance de dessin, coût) | start < end ≤ 2000 | obstacles lointains, coût GPU |
| Les obstacles se noient dans la brume | `fog.obstacles` | ↑ la brume les épargne | 0 à 0,9 | obstacles à 300–800 m, contre-jour |
| Bas des tours trop visible / trop caché | `heightFog.top`, `heightFog.aboveCut`, `heightFog.amount` | ↑ `amount` plus opaque | −1000 à 100 ; 0 à 1000 ; 0 à 1 | entre les tours, sous l'horizon |
| Bande claire sous l'horizon, mer de brume mal teintée | `heightFog.color` | proche du bas du ciel | sRGB | horizon, entre les tours |
| Ombres trop dures ou trop légères | `shadows.strength` | ↓ plus légères | 0 à 1 | avion sur un toit, tours ; `--shadows=` |
| Obstacles et avion collés au fond | `rim.intensity`, `rim.power` | ↑ intensité ; ↑ power = liseré plus fin | 0 à 8 ; 0,5 à 16 | silhouettes en contre-jour |
| Le décor scintille / brille trop sur les bords | `rim.scenery` | ↓ | 0 à 1 | façades vues de biais |
| Le monde ne « plonge » pas assez / trop au loin | `curvature.down`, `curvature.start` | ↑ `down` plonge plus ; ↑ `start` garde le près droit plus loin | 0 à 1000 ; 0 à 2000 m | **temps pour voir venir un obstacle** (ci-dessous) |
| Couleur d'un obstacle perdue dans une ambiance | un rôle de la palette (§5), pas l'ambiance | nouveau rôle plus profond | — | l'obstacle dans chaque ambiance |
| Effets (explosion, bouffées, vent, étincelles) ternes ou criards dans une ambiance | rien dans l'ambiance : leurs couleurs et lueurs sont dans la vue (`ExplosionLook`, `ActionLook`, `WindLinesSettings`, fiche C18) ; ils prennent la lumière et le liseré, sans ombre | — | — | `--crash-at=3`, `--moves=left@2,up@3` |
| Le fond de la page web jure avec le jeu | rien : il suit le ciel de l'ambiance (`platform::set_page_color`) | — | — | `just web` |

**La courbure et les obstacles** : plonger fait descendre les obstacles lointains du
couloir de l'avion **derrière l'avion lui-même**. Garder au moins **3,2 s** pour voir
venir un mât à 275 m/s (en paysage, le cas le plus dur) ; la fiche C16 (journal de
T7) donne le calcul et un tableau. Retenu pour les cimes : 260 dès 500 m. Réglage en
direct sans toucher au fichier : `just dev --curve=<down>,<start>` / `?curve=`.

## 8. Essayé et abandonné (ne pas refaire sans raison neuve)

- **Nuages en modèles low-poly** (C16 T3) : de profil, des amas plats lisaient comme
  des soucoupes ; plus hauts, de petits objets sans échelle face aux tours ; semés au
  hasard, souvent coupés par le bord de l'écran ou cachés par les tours ; éclairés
  comme les tours, ils n'avaient pas la lumière d'un nuage. Retirés à la demande de
  l'utilisateur ; le modèle est dans `SHELVED`, les `.glb` dans
  `build/shelved-models/`.
- **Courbure latérale** (virage à gauche, puis à droite, puis « tout au fond »,
  C16 T7) : décaler chaque sommet de côté de k·z² n'est pas un virage mais un
  **cisaillement** : les fuyantes droites deviennent des paraboles, les tours lointaines
  glissent en bloc ; l'utilisateur l'a trouvée « trop perturbante ». Le code est dans
  un `git stash` (« C16 T7 essais de courbure… »).
- **Plongée forte** (`down` 300 à 400 dès la caméra) : belle sur une capture fixe,
  mais les obstacles lointains disparaissent derrière l'avion (1 s de lecture ou
  moins).
- **Textures** : aucune en C16 (décision 6) ; elles ne viendront que si un vrai
  besoin apparaît, dans un chantier à part.

## 9. Avant de committer

- `just check world web` pour les parcours, les deux compilations web et les
  contrôles communs. Vérifier les lignes de `world-check` pour chaque départ,
  y compris les décors de test.
- Pour le rendu, ajouter `just smoke` sur Metal. Sur téléphone, observer
  plusieurs passages avec `?perf=1` et mesurer la mémoire après la montée en
  charge. Tester aussi avec des modèles propres à chaque décor et le son actif.
- un changement de modèles : `just assets`, `bun test` dans `tools/assets`, et
  **aucun modèle supprimé** ;
- les planches regardées, les obstacles lisibles dans **chaque** ambiance ;
- la fiche du chantier : « Interfaces » et journal.
