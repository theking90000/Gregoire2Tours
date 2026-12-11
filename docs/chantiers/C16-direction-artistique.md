# C16 — Direction artistique et biomes (premier biome : les cimes)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J2 (les cimes) ; J5 (autres biomes, plus tard) | C01 (rendu, `Lighting`, `Sky`, `Fog`), C02 (catalogue), C07 (monde, brouillard en hauteur), C08 (obstacles), C19 (captures, `--perf`), C22 (atelier) |

## Objectif

Donner au monde des cimes **une vraie ambiance** : aujourd'hui, le jeu est
jouable mais « gris de prototype » (ciel en dégradé simple, lumière de base, pas
d'ombre). Quand ce chantier est fini, dans `just dev` et `just web` :

- on vole **au-dessus d'une ville de gratte-ciel qui a une heure, une lumière et une
  couleur** : un ciel avec un soleil et des nuages, une brume en contrebas qui cache
  la rue, un horizon qui donne de la profondeur ;
- **les objets ont du relief** : ombres simples (l'avion et les obstacles sur les
  toits), un contour lumineux qui détache l'avion et les obstacles du fond ;
- **les obstacles restent ce qu'on lit en premier** : l'habillage ne doit jamais les
  rendre moins visibles (leçon de C08) ;
- toute l'ambiance tient dans **un fichier de données par biome**, pour que le
  deuxième biome (J5) se fasse en écrivant un fichier et des modèles, sans retoucher
  le moteur ;
- le jeu reste **fluide sur téléphone**.

## Périmètre

**Dans le périmètre :**
- **un fichier d'ambiance par biome** (`assets/world/biomes/cimes.json`) : lumière,
  ciel, brouillards, palette, réglages des ombres ; lu par le jeu, vérifié à la
  lecture ;
- le **ciel** : dégradé réglé, soleil, nuages ; une **mer de brume** en contrebas
  (le monde des cimes n'a pas de rue) ;
- la **lumière complète** prévue par C01 : ombres du soleil, contour (rim),
  exposition et courbe de tons ;
- la **palette des cimes** : retouche des couleurs des tours, du décor et, si
  besoin, des obstacles, avec l'atelier (C22) et ses variantes ;
- le **décor lointain** (horizon) : silhouettes de gratte-ciel au loin, et la
  **courbure du monde** si l'utilisateur la retient (§7 de la roadmap, choix 4) ;
- la **couleur de fond de la page web** prise sur le ciel du biome (§7) ;
- le **biome dans le catalogue** : chaque modèle dit à quel(s) biome(s) il appartient
  (préparation du chargement par biome).

**Hors périmètre** (et chantier qui s'en charge) :
- les autres biomes et les tronçons de transition entre biomes (C16, plus tard, J5) ;
- le **chargement sélectif par biome** (ne télécharger que les modèles du biome) :
  sans deuxième biome, il ne gagne rien ; on pose l'étiquette, le tri viendra avec le
  deuxième biome (choix 5) ;
- les **textures** affichées sur les modèles (choix 6) ;
- les effets de vitesse, particules, secousses (C18), l'interface (C12/C13), le son
  (C17) ;
- les obstacles propres à d'autres biomes (avions en sens inverse, oiseaux… : J5).

## Décisions de conception

Validées par l'utilisateur le 2026-12-11, avec les recommandations. Les choix numérotés sont présentés avec une
recommandation.

1. **On commence par choisir une ambiance, en images.** Avant d'écrire le moindre
   effet, l'agent propose **trois ambiances** des cimes (par exemple : matin clair et
   frais ; fin d'après-midi dorée ; ciel couvert et brume bleutée), en ne changeant
   que les données (lumière, ciel, brouillards) avec le rendu actuel, et en
   **captures prises en jeu** (l'avion sur ses couloirs, avec obstacles et décor),
   pas des modèles isolés. L'utilisateur choisit (ou mélange) à la pause 1.
   *Recommandation : fin d'après-midi dorée (contraste chaud/froid qui détache
   naturellement les obstacles du ciel).*
2. **Toute l'ambiance est en données** (`assets/world/biomes/cimes.json`), comme
   `segments.json` et `difficulty.json` : un seul fichier par biome, vérifié à la
   lecture (erreur lisible), et des valeurs par défaut qui reproduisent d'abord
   l'image actuelle (même principe que C09 décision 8). C01 l'a préparé : `Lighting`,
   `Sky` et `Fog` sont déjà de simples données.
3. **Ombres : une vraie ombre du soleil, avec une issue de secours.** Une passe de
   profondeur vue du soleil (prévue dans la conception de C01), limitée à une zone
   autour de l'avion (là où le joueur regarde), avec une qualité réglable. Si le
   téléphone n'est plus fluide, on garde une **ombre simple sous l'avion et les
   obstacles** (une tache sombre), beaucoup moins chère. *Recommandation : essayer la
   vraie ombre, mesurer sur téléphone (`?perf=1`) avant de la garder.*
4. **Courbure du monde** (idée notée pendant C07) : le monde lointain s'incurve vers le
   bas, façon Subway Surfers, ce qui donne du relief à l'horizon et cache la fin du
   monde dessiné. Elle ne touche que l'affichage (pas la simulation, pas les
   collisions). *Recommandation : l'essayer comme réglage du fichier d'ambiance (0 =
   éteinte), et la juger à la pause 2.*
5. **Chargement par biome : l'étiquette maintenant, le tri plus tard.** Le catalogue
   dit à quel biome appartient chaque modèle (`"biomes": ["cimes"]` ou `"*"`), mais
   on continue de tout charger tant qu'il n'y a qu'un biome. *Recommandation :
   d'accord (rien à gagner aujourd'hui, et rien à refaire demain).*
6. **Pas de textures pour ce chantier.** La direction artistique reste « low-poly à
   faces plates, couleurs de sommets » (décision validée du 2026-12-06) ; les
   textures (façades, ImageGen) ne viennent que si un vrai besoin apparaît à la
   pause 2. *Recommandation : d'accord ; on les ajoute dans un chantier à part si
   l'image le demande.*
7. ~~**Nuages : en modèles low-poly, pas en images.**~~ **Remplacée le 2026-12-11 :
   pas de nuages** (choix de l'utilisateur, ils s'affichaient mal ; voir le journal).
   Texte d'origine : **Nuages : en modèles low-poly, pas en images.** Faits avec l'atelier (C22), dans
   le même style que le reste, sans texture ni transparence (moins cher sur
   téléphone). *Recommandation : d'accord.*
8. **Les obstacles d'abord.** Toute retouche de couleur ou de lumière est jugée sur la
   lisibilité des obstacles en jeu (code visuel des esquives de C08 compris) ; si
   l'ambiance les noie, c'est l'ambiance qui change.
9. **Un biome, une ou plusieurs ambiances** *(décidé par l'utilisateur à la pause 1,
   2026-12-11)*. Le **biome** est le décor (modèles, obstacles, tronçons, palette) ;
   l'**ambiance** est son éclairage (lumière, ciel, brumes). Un biome a une ou
   plusieurs ambiances, chacune avec un poids. Les cimes gardent les **trois**
   ambiances de T2 (matin, dorée, couvert ; couvert plus rare). Au début d'une partie,
   une ambiance du biome est **tirée au hasard, liée à la seed** (même seed, même
   ambiance) ; `--ambiance=` / `?ambiance=` en force une. Tout ce qui suit (ciel,
   ombres, contour, palette) doit être bon **dans les trois ambiances** : les
   captures les montrent toujours toutes.
10. **Changer de biome en cours de partie : plus tard** *(idée de l'utilisateur,
   2026-12-11)*. Une partie commencera dans un biome et passera à un autre au bout
   d'un moment, par un tronçon `kind: "transition"` (C07) et un fondu d'une ambiance
   à l'autre ; à l'entrée de chaque biome, une de ses ambiances est tirée. Rien de
   cela n'est fait en C16 (il n'y a qu'un biome) ; la structure de T2b doit le
   permettre sans être refaite (la lumière s'interpole déjà, conception C01).

**Choix faits par l'agent en T1 à T7, *validés par l'utilisateur, 2026-12-11*** (en
jouant, après les retouches de T7 : vaut pauses 2 et 3) :

- **Couleurs en sRGB hexadécimal** (`"#RRGGBB"`, ce que montre une pipette) dans les
  fichiers d'ambiance, lumières en teinte × intensité (T1).
- **Un fichier faux arrête le jeu** : toutes les clés obligatoires, l'erreur dit où, sur
  l'écran de chargement ; pas de valeur par défaut silencieuse (T1).
- **Option `--ambiance=cimes-golden`** / `?ambiance=` : le nom du fichier, sans
  dossier ni `.json` (T1, T2).
- **`data_failed_`** dans `app/main.cpp` : le drapeau d'échec des données couvre les
  tronçons et les ambiances (renommé en T1).

- **Soleil de la dorée devant à gauche**, bas (`[0.462, 0.174, 0.869]`) : sinon il est
  derrière la caméra et ne se voit jamais ; prix : contre-jour, faces vues sombres.
- **Ombres en carte 2048 par défaut** (`--shadows=` / `?shadows=` pour 1024, `blob`,
  `off`) : à mesurer sur téléphone avec `?perf=1` ; si c'est trop cher, 1024 ou
  l'ombre simple deviennent le défaut sur le web.
- ~~Courbure 120 m à 1 km~~ : en T7, **par morceaux : droit jusqu'à 500 m devant
  l'avion, puis 260 m plus bas 1 km après** (voir le journal) ; courbure latérale
  essayée puis abandonnée.
- **Obstacles épargnés par la brume** (`fog.obstacles`, nouvelle clé) plutôt que de
  changer l'ambiance (décision 8 dit « c'est l'ambiance qui change ») : la brume
  dorée reste, seuls les obstacles et l'avion la traversent mieux.
- **Nouveau rôle `obstacle.amber`** pour les obstacles jaunes des cimes, plutôt que
  de foncer `obstacle.yellow` : celui-ci aurait fait basculer le panneau de rue
  importé vers le rôle `cimes.marking`.

## Interfaces

### En bref (état final, 2026-12-11)

Pour faire un autre biome, suivre [`docs/GUIDE-BIOMES.md`](../GUIDE-BIOMES.md) ; le
détail de chaque morceau est dans les sections qui suivent.

- **Fichiers** : `assets/world/biomes/<biome>.json` (le biome : ses ambiances et leurs
  poids) et `assets/world/ambiances/<nom>.json` (une ambiance). Les cimes :
  `cimes-morning` (poids 3), `cimes-golden` (3), `cimes-overcast` (1) ;
  `cimes-original` (l'image d'avant C16) hors liste.
- **Tirage** : à chaque partie, `world::pick_ambiance(biome, seed)`, pondéré, lié à la
  seed par un sel à part (empreinte des mondes inchangée). Seeds de démonstration :
  `0x28` matin, `0x29` dorée, `0x2a` couvert.
- **Une ambiance, toutes ses clés** (toutes obligatoires sauf `description` ; couleurs
  `"#RRGGBB"` sRGB ; une erreur arrête le chargement en disant où) :

```jsonc
{
  "version": 1,
  "biome": "cimes",
  "description": "texte libre",
  "light": {
    "sunDirection": [0.462, 0.174, 0.869],          // vers le soleil, non nul
    "sun": { "color": "#FFC48A", "intensity": 1.0 }, // intensité 0 à 8
    "skyAmbient": { "color": "#9DB4F0", "intensity": 0.5 },
    "groundAmbient": { "color": "#D9A48A", "intensity": 0.28 },
    "exposure": 1.0                                  // 0,05 à 8
  },
  "sky": {
    "horizon": "#F8D9B0", "zenith": "#5A93D0", "gradient": 0.55,      // 0,05 à 8
    "sun": { "color": "#FFE2B0", "intensity": 2.0, "size": 2.8 },     // taille 0 à 90°
    "halo": { "color": "#FFB070", "intensity": 0.45, "spread": 20 }   // 1 à 90°
  },
  "fog": { "start": 450, "end": 1400, "obstacles": 0.65 },  // start < end ≤ 2000 ; 0 à 0,9
  "heightFog": { "top": -30, "aboveCut": 30, "amount": 1, "color": "#E0BC9A" },
  "shadows": { "strength": 0.75 },                          // 0 à 1
  "rim": { "color": "#FFC68A", "intensity": 0.6, "power": 2.5, "scenery": 0.25 },
  "grading": { "shoulder": 0.75 },                          // 0,3 à 1
  "curvature": { "down": 260, "start": 500 }                // 0 à 1000 ; 0 à 2000 m
}
```

  (Le vrai fichier n'a pas de commentaires : JSON strict.) Bornes de `heightFog` :
  `top` −1000 à 100, `aboveCut` 0 à 1000, `amount` 0 à 1 ; de `rim` : intensité 0 à
  8, `power` 0,5 à 16, `scenery` 0 à 1.
- **Options** (natif / web) : `--ambiance=cimes-golden` / `?ambiance=` (force une
  ambiance) ; `--shadows=2048|1024|512|4096|blob|off` / `?shadows=` (2048 par défaut) ;
  `--curve=<down>,<start>` / `?curve=` (remplace la courbure du fichier) ;
  `--seed=0x29` / `?seed=` (donc l'ambiance tirée).
- **Vérifier** : `just test` (lit chaque fichier d'ambiance et de biome), `just smoke`
  (chaque ambiance × chaque qualité d'ombre en `native-debug`, validation sokol),
  captures `--screenshot=… --after=… --invincible`.
- **Coûts mesurés** (Mac, 2560×1440, MSAA 4×, temps GPU médian ; 60 i/s partout) :
  1,95 ms avant C16 ; 2,45 après le ciel (T3) ; ombres éteintes 2,91, ombre simple
  2,95, carte 1024 3,33, carte 2048 4,28 (T4) ; tout compris, dorée en 2048 : 5,04
  (T6). Téléphone : l'utilisateur a joué, « ça tourne » (pas de chiffre relevé).

### Le biome et ses ambiances (T2b, décisions 9 et 10)

Deux sortes de fichiers, chacune dans son dossier :

- `assets/world/biomes/<biome>.json` : **le biome**, qui nomme ses ambiances et leur
  poids ;
- `assets/world/ambiances/<nom>.json` : **une ambiance** (lumière, ciel, brumes ; format
  ci-dessous), qui dit à quel biome elle appartient (`"biome": "cimes"`).

```json
{
  "version": 1,
  "biome": "cimes",
  "description": "texte libre",
  "ambiances": [
    { "name": "cimes-morning", "weight": 3 },
    { "name": "cimes-golden", "weight": 3 },
    { "name": "cimes-overcast", "weight": 1 }
  ]
}
```

Pourquoi ce rangement (plutôt qu'un dossier par biome) : le nom d'une ambiance reste
un nom de fichier unique, celui que prend `--ambiance=` (`cimes-golden`, inchangé
depuis T2) ; le biome ne fait que les référencer, et le jour où l'on changera de biome
en cours de partie (décision 10), le jeu lira le fichier du biome suivant puis ses
ambiances, sans rien d'autre à apprendre. Le dossier `biomes/` ne contient que des
biomes, `ambiances/` que des ambiances : chaque test lit tout un dossier avec le bon
lecteur.

Au **début de chaque partie** (chaque nouvelle seed, relance comprise), le jeu tire une
ambiance du biome : `world::pick_ambiance(biome, seed)`, tirage pondéré par son propre
`Random(mix64(seed, sel))`, qui ne touche aucun tirage du monde (empreinte de
`world-check` inchangée). Même seed, même ambiance. `--ambiance=<nom>` /
`?ambiance=<nom>` force une ambiance pour toutes les parties (n'importe quel fichier de
`ambiances/`, même hors de la liste du biome). La ligne `--debug` dit
`biome cimes  ambiance cimes-golden` ; le journal le dit à chaque partie.

| Seed | Ambiance tirée |
|---|---|
| `0x28` | `cimes-morning` |
| `0x29` | `cimes-golden` |
| `0x2a` | `cimes-overcast` (celle des captures de T2 avec `--seed=0x2a`) |

(Test « the seeds the documentation gives draw each ambiance of the peaks ».)

```cpp
// game/world/include/g2t/world/biome.hpp
auto biome = world::read_biome(json, "world/biomes/cimes.json"); // std::expected<Biome, Error>
const usize pick = world::pick_ambiance(*biome, game_seed);       // index dans biome->ambiances
```

L'ambiance d'origine (C07, avant C16) est gardée sous `ambiances/cimes-original.json`,
hors de la liste du biome : `--ambiance=cimes-original` pour comparer.

### Le fichier d'ambiance (T1)

Un fichier par ambiance dans `assets/world/ambiances/` (T2b ; avant : `biomes/`), choisi
par le biome (ci-dessus) ou par l'option `--ambiance=` (ci-dessous). **Écrit à la
main**, lu au démarrage (natif : disque ; web : `fetch`, comme `difficulty.json`), vérifié
à la lecture : toutes les clés sont obligatoires (sauf `description`), une clé inconnue
est une erreur, chaque erreur dit où (`ambiances/cimes-golden.json: light.sun: color:
"#FFF" is not a colour (#RRGGBB, sRGB)`), affichée sur l'écran de chargement ; le jeu ne démarre
pas sans son ambiance.

Le fichier complet (état final, ici `cimes-golden.json`) est dans « En bref »
ci-dessus ; le tableau ci-dessous dit chaque clé, dans l'ordre où elles sont venues.

| Clé | Sens | Bornes |
|---|---|---|
| **Couleurs** | toujours `"#RRGGBB"` en **sRGB** (ce que montre une pipette), décodées en linéaire à la lecture par la vue (`gfx::srgb`) | — |
| `light.sunDirection` | direction **vers** le soleil `[x, y, z]` (y en haut, vol vers +z, +x à gauche du joueur), normalisée à la lecture | non nulle |
| `light.sun`, `skyAmbient`, `groundAmbient` | une lumière = teinte (`color`) × `intensity` (peut dépasser 1) ; ambiance du ciel sur les faces tournées vers le haut, du sol vers le bas | intensité 0 à 8 |
| `light.exposure` | multiplie tout avant la conversion sRGB | 0,05 à 8 |
| `sky.horizon`, `sky.zenith`, `sky.gradient` | dégradé du ciel ; l'exposant `gradient` (plus bas : bande pâle plus fine). Le brouillard prend la couleur du ciel derrière l'objet, le brouillard en hauteur celle de l'horizon | gradient 0,05 à 8 |
| `fog.start`, `fog.end` | brouillard de distance, en mètres de la caméra ; `end` est aussi la distance de dessin du monde (plan lointain) | 0 ≤ start < end ≤ 2000 |
| `fog.obstacles` (T6, décision 8) | combien les brouillards **épargnent l'avion et les obstacles** : la brume en prend d'autant moins, le brouillard de distance vient plus tard (`fade^(1/(1−x))`) et reste entier au bout (rien n'apparaît d'un coup) ; 0 : comme le décor | 0 à 0,9 |
| `heightFog.top` | haut du brouillard en hauteur, en mètres (plancher de vol à 0) | −1000 à 100 |
| `heightFog.aboveCut` | il est total (`amount`) à tant de mètres au-dessus de la coupe des tours (`Heights::cut`) | 0 à 1000 |
| `heightFog.amount` | opacité en bas (0 : éteint, 1 : opaque) | 0 à 1 |
| `sky.sun` (T3) | `{ "color", "intensity", "size" }` : le **disque du soleil** dans le ciel, vers `light.sunDirection` ; `size` = rayon en degrés (0 : pas de disque) ; dessiné par le ciel seulement (derrière tout) | intensité 0 à 8, taille 0 à 90 |
| `sky.halo` (T3) | `{ "color", "intensity", "spread" }` : la **lueur** autour du soleil, ajoutée au ciel, à la mer de brume et donc au brouillard ; il en reste un tiers à `spread` degrés | spread 1 à 90 |
| `shadows.strength` (T4) | part de la lumière du soleil qu'une ombre retire (0 : pas d'ombre, 1 : il ne reste que l'ambiance) | 0 à 1 |
| `rim` (T5) | `{ "color", "intensity", "power", "scenery" }` : **contour** lumineux sur les faces vues de biais (`(1 − n·v)^power`), plein sur l'avion et les obstacles (catégorie `obstacle` du catalogue), `scenery` de lui sur le reste | intensité 0 à 8, power 0,5 à 16, scenery 0 à 1 |
| `grading.shoulder` (T5) | **courbe de tons** : droite jusqu'à `shoulder`, puis s'arrondit vers le blanc au lieu de couper (1 : coupure nette, l'image d'avant) ; appliquée avec l'exposition dans `encode_output`, juste avant l'unique conversion sRGB | 0,3 à 1 |
| `curvature` (T5, T7, décision 4) | `{ "down", "start" }` : **courbure du monde, vers le bas seulement**, vue seulement (ni simulation, ni collisions, ni ombres). Le monde reste **droit jusqu'à `start` mètres devant l'avion** (le long de la course : même valeur quel que soit le couloir), puis descend de `down` · (d / 1000)² mètres à d mètres au-delà (`down` : mètres plus bas 1 km après le départ ; pente nulle au départ, pas de cassure). `down` 0 : éteinte. Retenue (T7) : **260 dès 500 m**. L'option `--curve=<down>,<start>` / `?curve=` remplace la valeur du fichier | down 0 à 1000, start 0 à 2000 |
| `heightFog.color` (T3) | couleur de la **brume** (brouillard en hauteur), et de la **mer de brume** vue sous l'horizon entre les tours ; avant T3, c'était `sky.horizon` | — |

```cpp
// game/world/include/g2t/world/ambiance.hpp (données pures, couleurs sRGB 0xRRGGBB)
auto ambiance = world::read_ambiance(json, "world/ambiances/cimes-golden.json"); // std::expected<Ambiance, Error>
scene.set_ambiance(*ambiance); // view::SceneView : remplit gfx::Lighting, gfx::Sky, gfx::Fog
```

`world::Ambiance` vit dans `world` (qui lit déjà ses JSON avec `json::Reader`) et ne
connaît pas `gfx` : les couleurs y restent en code sRGB ; la vue
(`SceneView::set_ambiance`) les décode et pose le brouillard en hauteur chaque image
(relatif à l'œil). **Ajouter un réglage** (C16 T3-T6 : ombres, contour, courbure…) : un
champ dans `Ambiance`, sa clé dans `read_ambiance` (et dans `only`), sa ligne ici, et
la valeur dans chaque fichier de `assets/world/ambiances/` (le test « every ambiance file
of the game reads » les lit tous).

**Reproduire l'image d'avant** : les lumières étaient des flottants linéaires
(`0.62, 0.60, 0.56`…) ; écrites en teinte sRGB 8 bits × intensité, elles s'en écartent
de moins de 0,002 (test « cimes.json keeps the light the peaks had before C16 »), moins
d'un niveau sur 255 à l'écran. Captures avant/après : identiques à l'œil ; l'écart
moyen mesuré (0,2 à 0,3 niveau sur 255 entre les captures les plus proches) est plus
petit que l'écart entre deux captures du même build (la capture tombe à 3,02 s, pas
exactement au même instant d'une fois à l'autre).

### Le ciel (T3)

- **Arrière-plan** (`sky_color()` de `shaders/lit.glsl`, partagé par le ciel et le
  brouillard) : au-dessus de l'horizon, le dégradé ; en dessous, la **mer de brume**,
  un plan virtuel au niveau où le brouillard en hauteur devient opaque
  (`heightFog.aboveCut` au-dessus de la coupe), couleur `heightFog.color` de près,
  `sky.horizon` là où un rayon l'atteint à la fin du brouillard ; la lueur du soleil
  par-dessus. Plus de bande blanche sous l'horizon : la brume a sa couleur, et le
  brouillard des tours et la mer de brume sont la même.
- **Ligne d'horizon** avec `gradient` bas : l'exposant part d'un peu sous l'horizon
  (pente finie) ; les **bandes** du dégradé (8 bits) sont cassées par un bruit d'un
  demi-niveau par pixel dans `encode_output` (bandes visibles seulement sur les planches
  réduites, pas sur les captures).
- **Pas de nuages** (décision 7 remplacée) : la famille `cloud` de l'atelier
  (`tools/assets/families/cloud.mjs`, rôles `cloud` et `cloud.shade` de la palette) et
  son entrée `scenery.cloud` sont **mises de côté** dans `SHELVED` de
  `tools/assets/models.mjs` : ni construites, ni au catalogue, ni téléchargées. Pour les
  ramener : déplacer l'entrée dans `MODELS`, puis les semer dans la vue.
- **Soleil visible** : seulement là où `sunDirection` le met dans le champ ; la caméra
  regarde vers +z, champ vertical de 50° en paysage. D'où le soleil de `cimes-golden`
  passé **devant à gauche**, bas (contre-jour doré ; *validé par l'utilisateur,
  2026-12-11*) ;
  celui du matin reste derrière à droite (faces éclairées), le couvert n'a qu'une
  lueur diffuse.

- **Coût** (Mac, Metal, 2560×1440, MSAA ×4, temps GPU relevé par le HUD Metal,
  `MTL_HUD_ENABLED=1 MTL_HUD_LOG_ENABLED=1`, médiane sur 20 s, `cimes-golden`) :
  1,95 ms avant T3, 2,45 ms après (le ciel calcule la mer de brume, la lueur et le
  disque sur chaque pixel du fond) ; images par seconde inchangées (60, plafond de
  l'écran).

### Les ombres (T4, décision 3)

- **Carte d'ombre** : une passe de profondeur vue du soleil, avant la passe de l'image
  (`gfx::SceneRenderer::draw_shadows`, programme `shadow` de `shaders/lit.glsl`, texture
  `SG_PIXELFORMAT_DEPTH` lue par un échantillonneur de comparaison : bilinéaire, quatre
  lectures à un demi-texel) ; `shade()` multiplie le soleil par la visibilité ; les
  ombres s'effacent vers les bords de la carte (pas d'ombre qui surgit).
- **Zone** : une boîte autour de l'avion, 60 m derrière à 420 m devant, ±170 m de
  côté, de −90 à +80 m (`view::ShadowSettings`) ; tout ce qui est entre elle et le
  soleil jusqu'à 700 m porte ombre (deuxième liste de rendu, culling par le frustum du
  soleil : `view::sun_shadow`, qui déplace la boîte par texels entiers, sans
  scintillement). Ortho : `Mat4::orthographic` (core).
- **Qualité** : `--shadows=` / `?shadows=` : `2048` (par défaut), `1024`, `512`,
  `4096`, `blob` (secours : une tache ronde douce sous l'avion, calculée dans le
  shader, sans passe ; *l'avion seulement*, pas les obstacles) ou `off`.
- **Coût mesuré** (Mac, Metal, 2560×1440, MSAA ×4, temps GPU médian du HUD Metal,
  `cimes-morning`, 15 s) : sans ombre 2,9 ms ; `blob` 2,95 ms ; `1024` 3,3 ms ; `2048`
  4,3 ms. Images par seconde inchangées sur le Mac (60, plafond). **Sur téléphone :
  à mesurer par l'utilisateur** avec `?perf=1` (images par seconde, pire image), en
  comparant `?shadows=2048`, `?shadows=1024`, `?shadows=blob` et `?shadows=off`.
- Sur le web : compilé pour WebGPU et WebGL2 (texture de profondeur 32F comparée :
  filtrage permis par WebGL2 en mode comparaison) ; pas vérifié à l'écran par l'agent
  (pas de capture web).

### Contour, courbe de tons, courbure (T5)

- Une seule conversion sRGB, toujours au même endroit : `encode_output` fait
  exposition → courbe de tons (`tone`) → sRGB → bruit anti-bandes.
- Le contour est choisi **par lot** (un uniform `batch` par maillage, posé seulement
  quand il change) : `SceneView` marque les maillages de l'avion et des obstacles
  (`ModelCache::category`), `SceneRenderer::draw(…, emphasized)`.
- La courbure plie les sommets dans `lit_vs` après le calcul de la coordonnée d'ombre :
  l'ombre est faite et lue sur le monde droit. **Culling** (T7) : `gfx::Bend` et
  `gfx::bent()` (`draw_list.hpp`) font sur le CPU la même courbure que le shader ;
  `DrawList::begin(frustum, bend)` teste la sphère courbée, grossie de ce que son
  côté lointain descend de plus (un objet vu n'est jamais retiré ; test dans
  `tests/gfx/draw_list_tests.cpp`) ; la liste des ombres reste droite. Le départ est
  compté depuis l'avion : `SceneView::prepare` y ajoute chaque image l'écart
  caméra-avion le long de la course. Les dessins de debug (C19) ne sont pas
  courbés.
- Captures avec et sans : `build/ambiances/t5/avec-sans-golden.png` (même instant, la
  dorée sans contour, sans courbe de tons, sans courbure, puis avec).
- Valeurs proposées : contour blanc-bleu 0,35 au matin, orangé 0,6 à la dorée
  (contre-jour), 0,3 au couvert ; épaule 0,8 / 0,75 / 0,85 ; courbure 120 m dans les
  trois (*à juger à la pause 2*). `cimes-original` garde l'image d'avant (tout à 0
  ou 1).

### Palette et page web (T6)

- **Rôle `obstacle.amber`** (`#F5B21E`, `tools/assets/modeling/palette.mjs`) : la grue,
  les échafaudages, les passerelles et l'hélicoptère des cimes, un jaune plus profond
  que `obstacle.yellow` (`#F7C548`, gardé pour les panneaux et le panneau de rue
  importé, qui se colle au rôle le plus proche). Les modèles sont régénérés
  (`just assets`), aucun n'est supprimé ni renommé.
- **`fog.obstacles`** (ci-dessus) : 0,3 au matin, 0,65 à la dorée, 0,45 au couvert,
  0 dans `cimes-original`. Mêmes lots marqués que pour le contour (T5) : le shader
  lit `emphasis.y` dans le bloc `batch`.
- Façades, vitres et toits des cimes **inchangés** : dans les trois ambiances, le
  gris des tours laisse la couleur aux obstacles, ce que veut la décision 8 ; le toit
  roulé reste chaud et clair, bleuté en contre-jour dans la dorée (voulu : « faces
  bleutées »), ses bords ambre se lisent.
- **Page web** : `platform::set_page_color(0xRRGGBB)` pose la variable CSS `--sky`
  (fond de `html`, `body`, écran de chargement) et la balise `theme-color` ; l'app
  l'appelle au changement d'ambiance seulement, si la couleur change (log
  `page: background #…`). La couleur est le dégradé du ciel à 35 % de hauteur
  (`SceneView::page_color`, `gfx::sky_gradient`), la teinte du haut de l'écran
  (que Safari prolonge dans ses barres). Rien en natif.
- Captures : `build/ambiances/t6/` ; un obstacle jaune (portique et flèches) en contre-jour dans la brume dorée, avant / après :
  `build/ambiances/t6/obstacle-jaune-doree-avant-apres.png`.

### L'option `--ambiance=` (T1, T2)

`--ambiance=cimes-golden` (natif) ou `?ambiance=cimes-golden` (web) : lit
`assets/world/ambiances/cimes-golden.json` pour toutes les parties, au lieu de l'ambiance
tirée (T2b). Le nom : minuscules,
chiffres, `-` et `.`, jamais un chemin (sinon l'option est ignorée, avec un
avertissement). Un fichier absent ou faux : message sur l'écran de chargement.

### Les trois ambiances proposées (T2, pause 1)

À côté de `cimes.json` (l'image d'origine), en données seulement, avec le rendu actuel :

| Fichier | Ambiance | Réglages marquants |
|---|---|---|
| `cimes-morning.json` | matin clair et frais | soleil pâle `#FFF1D6` ×1,0, bas sur la droite ; ciel bleu franc (`#3F86E0` en haut) ; brouillard lointain (650 → 1700 m) |
| `cimes-golden.json` | fin d'après-midi dorée (recommandée) | soleil orangé `#FFC48A` ×1,0, bas, derrière l'avion à gauche ; ombres bleutées (ambiance ciel `#9DB4F0`) ; horizon pêche `#F8D9B0`, haut bleu |
| `cimes-overcast.json` | ciel couvert, brume bleutée | soleil faible (×0,3) au zénith, ambiance forte ; ciel gris-bleu presque uni ; brouillard proche (250 → 1100 m), brume plus haute (−10 m) |

Captures (non versionnées) : `build/ambiances/<current|morning|golden|overcast>/<start|middle|end>.png`
et les planches `build/ambiances/planche-<start|middle|end>.png`, prises par
`build/native-release/app/g2t --seed=0x2a --invincible --start-time=<0|150|400> --after=<6|4|6>
--ambiance=<nom> --screenshot=…` (moments choisis parce qu'ils montrent grue, mât, toit,
porte de tours et charge d'hélico, et parce que la capture y tombe sur la même image d'une
fois à l'autre).

### L'étiquette de biome du catalogue (T1, décision 5)

Chaque entrée de `tools/assets/models.mjs` dit `biomes: ["cimes"]` (ou `["*"]` : tous
les biomes ; l'avion, et le panneau importé de C22) ; **obligatoire** dans la liste
(`model-list.mjs` refuse une entrée sans), écrite dans `assets/catalog.json`
(`"biomes": ["cimes"]`), lue par le jeu dans `assets::Entry::biomes` (facultative à la
lecture, `["*"]` par défaut). Le chargement ne s'en sert pas encore : tout est chargé.

## Tâches

- [x] T1 — **Le fichier d'ambiance** : `assets/world/biomes/cimes.json` (lumière,
  ciel, brouillards), lecture vérifiée, branché dans le jeu ; valeurs qui reproduisent
  l'image actuelle ; étiquette de biome dans le catalogue (décision 5).
  *(critère : même image qu'avant, capture à l'appui ; une erreur dans le fichier
  donne un message clair)*
- [x] T2 — **Trois ambiances proposées** (décision 1), en données seulement, avec
  pour chacune trois captures en jeu (début, milieu, fin de partie, avec obstacles et
  décor) et une sur téléphone si possible. *(critère : trois fichiers d'ambiance
  et leurs captures, lançables par une option)*
- ⏸ Pause 1 : validation par l'utilisateur. Il choisit l'ambiance (ou un mélange), et
  dit ce qui lui manque le plus (ciel, relief, couleurs).
  **Fait le 2026-12-11** : les trois ambiances sont gardées (décision 9).
- [x] T2b — **Le biome et ses ambiances** (décisions 9 et 10) : un biome décrit ses
  ambiances et leurs poids, tirage lié à la seed au début de la partie, ligne de
  debug qui dit le biome et l'ambiance ; brume du ciel couvert repoussée pour que les
  obstacles se lisent aussi tôt que dans les autres. *(critère : trois seeds donnent
  les trois ambiances ; même seed, même ambiance ; tests)*
- [x] T3 — **Le ciel** : soleil, ~~nuages low-poly (atelier)~~ (retirés le 2026-12-11,
  décision 7), mer de brume en contrebas, silhouettes d'horizon réglées. *(critère : captures en jeu ; fluidité inchangée au
  journal `--perf`)*
- [x] T4 — **Ombres** (décision 3) : ombre du soleil autour de l'avion, qualité
  réglable ; mesure sur téléphone ; ombre simple de secours si besoin.
  *(critère : ombres visibles en jeu ; images par seconde notées avant/après)*
- [x] T5 — **Contour, exposition et courbe de tons** (C01, conception §7) ; courbure du
  monde en réglage (décision 4). *(critère : captures avec et sans ; une seule
  conversion sRGB, comme le veut C01)*
- [x] T6 — **Palette des cimes** : couleurs des tours et du décor (atelier, variantes),
  obstacles retouchés seulement s'ils se lisent mal (décision 8) ; couleur de fond de
  la page web prise sur le ciel. *(critère : galerie et captures en jeu)*
- ⏸ Pause 2 : validation par l'utilisateur, en jouant (`just dev`, `just web` sur
  téléphone avec `?perf=1`) : ambiance, lisibilité des obstacles, fluidité, courbure
  gardée ou non, textures nécessaires ou non.
- ✅ Pause 2 **validée le 2026-12-11** (retour : la courbure, traitée en T7).
- [x] T7 — **Réglages après les retours** de la pause 2 (données surtout).
  *(critère : points soulevés traités, ou notés avec la raison)* — la courbure, par
  morceaux (seul retour).
- ⏸ Pause 3 : validation finale par l'utilisateur. ✅ **Validée le 2026-12-11** (en
  jouant, ordinateur et téléphone : « ça tourne »).
- [x] T8 — **Documentation** : « Interfaces », un court guide « faire un biome »
  (`docs/GUIDE-BIOMES.md` : fichier d'ambiance, modèles, étiquettes, que changer pour
  quel effet), `AGENT.md`, roadmap. *(critère : un agent peut préparer un deuxième
  biome en suivant le guide seul)*

## Critères de fin

- Le monde des cimes a une ambiance que l'utilisateur a choisie : ciel, lumière,
  brume, relief.
- Les obstacles se lisent au moins aussi bien qu'avant, de jour comme au loin.
- Le jeu reste fluide sur téléphone (mesuré).
- Toute l'ambiance tient dans un fichier ; le guide permet de préparer un autre biome.

## Risques et questions ouvertes

- **Les ombres sur téléphone** : la passe en plus peut coûter cher ; d'où la mesure et
  l'ombre simple de secours (décision 3).
- **Le web en WebGL2** : chaque effet doit marcher dans les deux rendus web
  (WebGPU et WebGL2) ; à vérifier à chaque tâche.
- **L'ambiance qui noie les obstacles** : décision 8, jugé aux pauses.
- **Les couleurs 8 bits linéaires** (C01, conception, risque 6) : peu de nuances dans
  les sombres ; si l'ambiance choisie est sombre, passer les couleurs en sRGB décodé.
- **Changer les couleurs des modèles** les régénère : les modèles ne sont **jamais
  supprimés** sans l'accord de l'utilisateur.

## Journal

- 2026-12-11 — Fiche écrite par le chef de projet (statut `Brouillon`), après la
  clôture de C09 et l'ajout des versions (`CHANGELOG.md`). Point de départ : ciel en
  dégradé, lumière de base de C01 (`Lighting`, `Sky`, `Fog`, brouillard en hauteur de
  C07), silhouettes au loin, aucune ombre ni texture.
- 2026-12-11 — Fiche **validée par l'utilisateur** (statut `Planifié`), avec toutes
  les recommandations (ambiance choisie en images à la pause 1, vraies ombres si le
  téléphone suit, courbure en réglage, étiquette de biome sans tri, pas de textures,
  nuages low-poly, obstacles d'abord).
- 2026-12-11 — Chantier **commencé** (statut `En cours`) : T1 (fichier d'ambiance) et
  T2 (trois ambiances en captures), jusqu'à la pause 1.
- 2026-12-11 — **T1 et T2 faites** (agent), arrêt à la pause 1.
  - **Fait** : `assets/world/biomes/cimes.json` (lumière, ciel, brouillards ; couleurs
    sRGB `#RRGGBB`, lumières en teinte × intensité), lu et vérifié par
    `world::read_ambiance`, posé par `SceneView::set_ambiance` (plus rien en dur dans
    `scene_view.cpp`) ; option `--ambiance=` / `?ambiance=` ; étiquette `biomes` dans
    `models.mjs` et le catalogue (`assets::Entry::biomes`) ; trois ambiances
    (`cimes-morning`, `cimes-golden`, `cimes-overcast`) et leurs captures (voir
    « Interfaces »).
  - **Image d'avant** : identique à l'œil ; les lumières, autrefois des flottants
    linéaires, passent par un code sRGB 8 bits (écart < 0,002, moins d'un niveau sur
    255).
  - **Lisibilité** : les obstacles (grue jaune, mât rouge et blanc, charge orange,
    porte de tours sombres) restent ce qu'on lit en premier dans les trois ; la grue
    jaune ressort un peu moins sur la brume pêche de l'ambiance dorée, la brume du
    couvert éteint les couleurs au loin (les obstacles proches restent nets). Aucune
    couleur écrasée : dans la plus sombre (dorée, faces à l'ombre), vitres et façades
    restent séparées d'une vingtaine de niveaux.
  - **Pièges** :
    - capture lancée depuis un autre dossier que la racine du dépôt : le jeu ne trouve
      pas ses assets et attend sans fin (le chemin des assets est relatif) ;
    - la capture ne tombe pas toujours sur la même image (`--after` atteint à une
      image près, et la caméra suit sur ressort avec le temps réel) : près d'une tour,
      la caméra peut être dedans une fois sur deux ; choisir des moments stables
      (vérifié sur quatre lancers) ;
    - la ligne d'horizon du ciel se voit quand l'horizon et le zénith sont très
      différents avec un `gradient` bas (< 0,5) : garder 0,55 ou plus en attendant le
      ciel de T3 ; la bande blanche du brouillard en hauteur sous l'horizon se voit
      aussi dans l'ambiance d'origine (pour T3, mer de brume).
  - **Reste** : pause 1 (choix de l'ambiance par l'utilisateur), puis T3 à T8. Pas de
    capture sur téléphone (le web n'a pas `--screenshot`) : à regarder avec
    `?ambiance=` à la pause.
- 2026-12-11 — **Pause 1** : l'utilisateur garde les **trois ambiances** comme
  variantes des cimes, tirées à chaque partie (décision 9), et précise la hiérarchie
  biome → ambiances, avec plus tard des changements de biome en cours de partie
  (décision 10). Ajout de T2b. Suite lancée : T2b à T6, arrêt à la pause 2 (nouveau
  sous-agent : passage au code du rendu).
- 2026-12-11 — **Nuages retirés** (choix de l'utilisateur, décision 7 remplacée), avant
  le commit de T3. Ce qui n'allait pas à l'affichage, pour les suivants :
  - vus de profil à hauteur de vol, des amas bas et plats (18 m de haut pour 50 m de
    large) lisaient comme des **soucoupes** ; plus hauts, ils restaient de petits
    objets isolés, sans rapport d'échelle avec les tours de 300 m ;
  - semés au hasard à côté des couloirs, ils tombaient souvent **coupés par le bord de
    l'écran** ou collés à une tour, et la plupart étaient cachés par la forêt de tours ;
  - placés sous le plancher « partout », un grand nuage (base à −60 m, échelle 3,5)
    **montait au ras de l'avion**, au milieu des obstacles : il faut borner le haut du
    nuage (base + hauteur × échelle), pas sa base ;
  - éclairés comme les tours (faces plates, ambiance et soleil), ils ne prenaient pas
    la lumière d'un nuage (pas de diffusion) : blancs crayeux au matin, gris sales au
    couvert.
  Le modèle reste dans l'atelier, mis de côté (`SHELVED` de `tools/assets/models.mjs`) ;
  la vue ne sème plus rien, les fichiers d'ambiance n'ont pas de clé `clouds`.
- 2026-12-11 — **T2b à T6 faites** (agent), arrêt à la **pause 2**.
  - **Fait** : biome et ambiances tirées par seed (T2b) ; ciel avec soleil, lueur et
    mer de brume, horizon corrigé, bruit anti-bandes (T3) ; ombres du soleil autour
    de l'avion, carte 512 à 4096 ou ombre simple (T4) ; contour, courbe de tons,
    courbure (T5) ; obstacles épargnés par la brume, rôle `obstacle.amber`, fond de la
    page web pris sur le ciel (T6). Commits a8a5864, 22d6c78, 5000540, 6eb31fd et
    celui de T6.
  - **Coût GPU** (Mac, 2560×1440, MSAA 4×, médiane) : 1,95 ms avant T3 ; 2,45 après
    T3 ; 2,91 ombres éteintes, 2,95 ombre simple, 3,33 carte 1024, 4,28 carte 2048
    (matin) ; 4,99 dorée après T5, 5,04 après T6 (contour et brume épargnée : < 0,1
    ms). 60 i/s partout. **Téléphone non mesuré** : à faire à la pause avec
    `?perf=1`.
  - **Reste** : pause 2 (jouer les trois ambiances), T7, T8. Le web n'a été que
    **compilé** (WebGPU et WebGL2), pas lancé dans un navigateur par l'agent : à
    vérifier en jouant (ombres, fond de page).
  - **Pièges** :
    - les nuages (voir plus haut) ;
    - changer un rôle de la palette touche aussi les modèles **importés** (ils se
      collent au rôle le plus proche, `nearestRole`) : les tests de l'atelier
      (`bun test` dans `tools/assets`) l'attrapent ;
    - en contre-jour, un obstacle jaune montre sa face à l'ombre (jaune × ciel bleu :
      gris-olive), que la brume pêche avale : la couleur seule n'y suffit pas ;
    - les planches réduites montrent des bandes qui n'existent pas en pleine taille :
      écrire les PNG en couleurs vraies (`-define png:color-type=2`) ;
    - mesurer le GPU sur Mac : `MTL_HUD_ENABLED=1 MTL_HUD_LOG_ENABLED=1`, lignes
      `metal-HUD:` sur la sortie standard.
- 2026-12-11 — **Correction de T4 après la pause** : `just dev` plantait au lancement
  (`VALIDATE_APIP_COLORATTACHMENTS_COUNT` dans la passe d'ombre). Cause : le pipeline
  « profondeur seule » mettait `color_count = 0`, mais pour sokol 0 veut dire « par
  défaut », donc 1 ; c'est `colors[0].pixel_format = SG_PIXELFORMAT_NONE` qui dit
  « pas de couleur ». **Piège** : la validation de sokol ne tourne qu'en
  `native-debug` ; les captures et mesures, faites en `native-release`, ne l'ont pas
  vu, et en release Metal acceptait le pipeline. Ajout de `just smoke` (chaque
  ambiance × chaque `--shadows=` en `native-debug`, échoue sur toute erreur `[sg]`),
  à lancer avant chaque commit d'un chantier de rendu (`AGENT.md` §10).
- 2026-12-11 — **T7, première retouche : la courbure** (retours de l'utilisateur à la
  pause 2, en jouant ; T7 reste ouverte).
  - **Retours, dans l'ordre** : « que ça parte sur la gauche » ; puis « point de
    fuite vers la droite et vers le bas, prononcé » ; puis « pas de virage, seulement
    la plongée, plus marquée » ; puis, à 80 m vers le bas et 300 vers la droite dès
    800 m : « un peu trop, plus léger, légèrement à droite tout au fond » ; puis
    « trop à droite, pas assez vers le bas, la **distorsion** est trop perturbante ».
    Décision : **courbure verticale seule, par morceaux** (droit près de l'avion).
  - **Abandonné : la courbure latérale.** Déplacer chaque sommet de k·z² de côté
    n'est pas un virage mais un **cisaillement** : les fuyantes droites (bords des
    toits, rampes) deviennent des paraboles et les tours lointaines glissent en bloc,
    ce que l'œil lit comme une image tordue. Le code (clé `right`, `rightFrom`) est
    dans un `git stash` (« C16 T7 essais de courbure… »), non repris.
  - **Fait** : clé `curvature: { "down", "start" }`, départ compté depuis l'avion le
    long de la course (stable aux changements de couloir) ; culling courbé ; option
    `--curve=<down>,<start>` / `?curve=`. Retenu : **260 dès 500 m** dans les trois
    ambiances (`cimes-original` : 0).
  - **Lisibilité** : la plongée fait descendre les obstacles lointains du couloir de
    l'avion **derrière l'avion** (vu à `down` 400 : le mât disparaît). Calcul pour un
    mât (haut à 20 m du plancher ; l'avion roule à 18 m ; caméra 75 m derrière, 34 m
    au-dessus du plancher en paysage, 69 m en portrait) : distance où son haut passe
    au-dessus de l'avion et du plancher courbé, en secondes à 275 m/s.

    | Courbure | Paysage | Portrait | Chute à 1,4 km de la caméra |
    |---|---|---|---|
    | 120 dès la caméra (avant T7) | 3,15 s | 3,95 s | 235 m |
    | 125 dès 150 m | 3,24 s | 3,98 s | 173 m |
    | 155 dès 300 m | 3,20 s | 3,80 s | 163 m |
    | **260 dès 500 m** (retenue) | **3,20 s** | 3,53 s | 177 m |
    | 300 dès 300 m | 2,49 s | 2,87 s | 315 m |
    | 500 dès 500 m | 2,75 s | 2,93 s | 340 m |

    Avec au moins 3,2 s (l'avant-T7), aucun départ ne donne une plongée lointaine
    plus forte qu'avant : ce qui la limite, c'est la zone de 600 à 900 m, où les
    obstacles doivent encore passer au-dessus de l'avion. Partir loin garde le près
    droit pour le même temps de lecture. Planche (dorée, milieu puis début de partie ;
    colonnes : avant T7, 125 dès 150, 155 dès 300, 260 dès 500) :
    `build/ambiances/t7-courbe-morceaux/doree-actuelle-150-300-500.png`.
  - **Pièges** : une plongée forte paraît « plus de vitesse » sur une capture, mais
    cache les obstacles en jeu ; au-delà de ~3,2 s il faut refaire le calcul
    (`down` plus fort = obstacles cachés derrière l'avion). Un binaire construit avec
    un autre format de fichier d'ambiance attend sans fin au chargement (erreur à
    l'écran de chargement, pas de sortie) : toujours reconstruire avant une capture.
- 2026-12-11 — **Courbure validée par l'utilisateur** : valeur par défaut gardée
  (`down` 260, `start` 500 : droit sur 500 m devant l'avion, puis plongée), sans
  virage latéral. Restent de la pause 2 : ambiance, lisibilité, fluidité sur
  téléphone.
- 2026-12-11 — **Pauses 2 et 3 validées par l'utilisateur** (il a joué sur ordinateur
  et téléphone : « ça tourne »), courbure par défaut comprise (260 dès 500 m) ; toutes
  les décisions « à confirmer » sont validées (voir « Décisions »). **T7 faite** (la
  courbure, seul retour).
- 2026-12-11 — **T8 faite** (agent) : « Interfaces » relue, avec un « En bref (état
  final) » en tête (fichier d'ambiance complet et bornes, biome et tirage, options,
  `just smoke`, coûts) et les exemples remis à jour (chemins `ambiances/`) ; nouveau
  guide [`docs/GUIDE-BIOMES.md`](../GUIDE-BIOMES.md) (faire un biome, ce qui est encore
  en dur pour les cimes, palette et rôles, captures et planches, « que changer pour
  quel effet », essais abandonnés) ; `AGENT.md` y renvoie ; `docs/ROADMAP.md` §4 :
  « Ce que C16 laisse aux suivants ». Reste ouvert : le `git stash` de la courbure
  latérale (à jeter ou garder : à l'utilisateur), la clôture du chantier (chef de
  projet).
- 2026-12-11 — T8 vérifiée par le chef de projet. **Chantier terminé** (partie J2,
  les cimes), validé par l'utilisateur après avoir joué sur ordinateur et téléphone.
  Version **0.13.0**. Les autres biomes (J5) feront l'objet d'une nouvelle fiche.
  Restent : stash de courbure latérale (à jeter ou garder, décision de
  l'utilisateur), coût des ombres sur téléphone non chiffré.
