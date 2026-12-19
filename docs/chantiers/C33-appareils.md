# C33 — Nouveaux appareils

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J5 | C15, C22 |

## Objectif

Dans le hangar, on ne choisit plus seulement une livrée : on choisit d'abord son
**appareil**. À côté de l'avion de ligne actuel, trois nouveaux engins volants, tous
inventés, dont au moins un qui n'est pas un avion. Chacun a son allure, ses livrées
et quelque chose de vivant (hélice ou rotor qui tourne). On les achète avec ses
pièces, on vole avec, et **le jeu reste juste** : tous ont exactement la même boîte
de collision et la même conduite, seul le look change.

## Périmètre

**Dans le périmètre :**
- **3 nouveaux appareils** (liste proposée en T1, choisie par l'utilisateur), faits
  dans l'atelier C22 (modèles générés par script, comme l'avion actuel) ;
- **3 livrées par appareil** (une offerte avec l'appareil, deux à acheter) ;
- **parties qui tournent** (hélice, rotor) dans la vue ;
- les **effets attachés à l'appareil** (traînées au bout des ailes, explosion…) placés
  au bon endroit pour chacun ;
- la **rangée d'appareils** dans le hangar (prévue par la maquette de C15),
  l'achat d'un appareil, la sauvegarde de ce qui est possédé et porté ;
- les prix des appareils, calibrés comme ceux des livrées (C15).

**Hors périmètre** (et chantier qui s'en charge) :
- des appareils qui changent la conduite ou la difficulté (refusé : décision 2) ;
- d'autres livrées pour l'avion de ligne (C15 en a 8) ;
- de nouveaux décors (C24), missions (C31).

## Décisions de conception

1. **Liste choisie par l'utilisateur sur une planche** (comme les livrées de C15).
   Candidats proposés, ma recommandation en gras :
   - **biplan à hélice**, rétro, ailes doubles ;
   - **hélicoptère** (rotor), « pas un avion » ;
   - **aile volante futuriste**, sans queue, lumineuse ;
   - hydravion à flotteurs ; petit jet d'affaires ; planeur ; mini-dirigeable.
   *Trois silhouettes très différentes rendent le choix intéressant.*
   **Retenus le 2026-12-19, sans planche** (l'utilisateur fait T1 à T4 d'une traite
   et demandera des retouches) : **biplan, hélicoptère, aile volante**. T1 esquisse
   quand même les autres candidats sur la planche, pour garder la porte ouverte.
2. **Même boîte de collision et même conduite pour tous** : seul le modèle change.
   *Un appareil payé ne doit jamais rendre le jeu plus facile ; les records restent
   comparables.* Chaque modèle doit tenir dans la boîte de l'avion actuel (un test
   le vérifie) et en remplir l'essentiel, pour que le joueur ne soit pas surpris par
   une collision « dans le vide ».
3. **Jugés en contexte de jeu** : la planche montre chaque appareil sur la grille des
   couloirs, dans le décor des cimes, à côté de l'avion actuel et du jet de chasse
   (qui doit rester lisible derrière). *Un modèle seul sur fond gris trompe.*
4. **Une `.glb` par appareil et par livrée**, générée par script (comme C15), chargée à
   la demande. *Le moteur n'a rien de nouveau à apprendre pour les couleurs.*
5. **Parties qui tournent : un modèle séparé** (hélice, rotor) posé et tourné par la
   vue à chaque image. *Aucune animation de squelette à ajouter au moteur ; même
   méthode pour tout ce qui tourne.*
6. **Points d'attache par appareil, dans le catalogue** : bout des ailes (traînées),
   centre de l'explosion, position du rotor ou de l'hélice. *Aujourd'hui le bout des
   ailes est écrit en dur pour l'avion de ligne.* Un appareil sans ailes (hélicoptère)
   tire ses traînées depuis les bouts de pales ou n'en a pas : décidé sur la planche.
7. **Prix** : un appareil s'achète une fois (avec sa livrée de base), puis ses livrées
   comme aujourd'hui (paliers 400 / 1 200 / 3 500). Prix des appareils proposés en T1
   à partir de la même mesure que C15 ; ordre de grandeur : 2 000 à 6 000 pièces.
   Les prix proposés s'appliquent sans attendre, **à confirmer par l'utilisateur**.
8. **Sauvegarde** : appareils possédés, appareil porté, livrée portée par appareil.
   Une sauvegarde existante est reprise telle quelle (l'avion de ligne et ses livrées
   restent possédés et portés).

9. **Petits choix de T1-T2** (**à confirmer par l'utilisateur**) : appareils à
   l'échelle de l'avion de ligne (≈ 44 m), pour remplir la même boîte ; l'hélicoptère
   tire ses traînées des nacelles de ses petites ailes (décision 6 : ni les bouts de
   pales, qui tournent, ni rien) ; l'aile volante n'a aucune pièce qui tourne (ses
   « lumières » sont des couleurs vives peintes, jamais le cyan des flèches
   d'esquive) ; livrées de chaque appareil : offerte, commune (400), rare (3 500) ; les
   pièces qui tournent existent dans chaque livrée (couleurs de la livrée) ; le
   catalogue des appareils est un fichier à part, `assets/crafts.json`, `catalog.json`
   et `liveries.json` restant au même format (voir « Interfaces », T2).
10. **Petits choix de T3-T4** (**à confirmer par l'utilisateur**) :
    - chaque appareil a aussi ses **tuyères** de postcombustion (`nozzles` dans
      `crafts.json`, deux points ou aucun), comme ses traînées : la flamme de C25 ne
      sort plus du ventre de l'avion de ligne sous un biplan ;
    - hangar : **haut / bas** changent d'appareil, gauche / droite de livrée ;
    - un appareil pas encore acheté montre ses livrées verrouillées ; le gros bouton
      propose **l'appareil** à son prix (« Acheter ? » nomme l'appareil), quelle que
      soit la carte regardée ; acheté, il est porté dans sa première livrée ;
    - choisir un appareil possédé le fait porter aussitôt (dans la livrée qu'il
      portait), comme toucher une livrée possédée ;
    - chaque visite du hangar s'ouvre sur l'appareil porté ;
    - les pièces tournent au temps réel au titre et au hangar, au temps du jeu en vol
      (arrêtées par la pause) ;
    - `--craft=` / `?craft=` fait voler un appareil sans l'acheter ni rien écrire ;
      la partie compte normalement (même boîte, même conduite, décision 2).
11. **Retouches de T5 (hangar sur mobile)** (**à confirmer par l'utilisateur**) :
    - la rangée de pilules est remplacée par un **carrousel** : nom de l'appareil en
      grand en haut de sa place, puce « cadenas + prix » à côté tant qu'il n'est pas
      acheté, un point par appareil (le sien plein), une flèche ronde bleue (56 pt)
      de chaque côté de l'appareil, estompée au bout (pas de retour au début) ;
      glisser le doigt de côté sur l'appareil (≥ 40 pt) passe au suivant ;
    - au clavier, **gauche / droite restent les livrées** (comme en C15) et
      **haut / bas les appareils** ;
    - « Hangar » devient petit, dans la barre du haut (à gauche en portrait, à côté
      du solde en paysage) ;
    - la caméra cadre chaque appareil **entier** dans la place libre, entre les
      flèches : distance réglée sur sa sphère englobante (45 à 115 m, l'objectif
      s'élargit au-delà, 80° au plus), avec un même facteur pour tous ; l'avion de
      ligne paraît donc un peu plus petit qu'avant en portrait ;
    - appareil pas acheté : ses cartes sont verrouillées (cadenas ; « Avec
      l'appareil » sur la première) ; le bouton montre le nom de l'appareil
      au-dessus du prix, avec « Acheter l'appareil » au-dessus (ou « Il manque N ») ;
    - les trois livrées d'un appareil sont toutes montrées, fixes (réduites au
      besoin) ; les 8 de l'avion de ligne défilent comme avant ;
    - paysage : la colonne de gauche regroupe le nom de la livrée, les cartes et le
      bouton ; l'appareil, son nom, son prix et ses flèches sont à droite ;
    - `--coins=N` (`?coins=N`) fixe le solde au lancement ; c'est une option qui
      fausse la partie : sauvegarde en mémoire, ou dans le dossier d'essai de
      `--save-dir=` (où les achats se gardent), jamais la vraie.

## Proposition de T1

Planche : `just gallery`, puis la page **Appareils** (`/appareils.html`). Chaque appareil
y vole au milieu de la grille des couloirs, au-dessus des cimes, l'avion de ligne dans
le couloir de gauche et les deux jets de chasse à leur place de C10 (24 m sur le côté,
15 m derrière, 6 m au-dessus) ; cadre rouge : la boîte de collision de l'avion de
ligne, la même pour tous ; points magenta : départ des traînées ; orange : centre de
l'explosion ; vert : axe d'une pièce qui tourne. Vues : jeu, derrière, trois quarts,
côté, dessus ; « Tous côte à côte » montre les 8 (avion de ligne, 3 retenus,
4 esquisses). Construits dans la page depuis `tools/assets/crafts.mjs`.

### Les appareils

| Appareil | Idée | Remplit (derrière, dessus, côté) | Triangles (avec pièces) |
|---|---|---|---|
| Avion de ligne (référence) | l'avion d'aujourd'hui | 46 %, 45 %, 83 % | 5 626 |
| **Biplan** | rétro, deux ailes haubanées, cockpit ouvert et pilote, capot rond, grosses roues, hélice bipale en bois | 47 %, 48 %, 56 % | 1 047 |
| **Hélicoptère** | une « libellule » : cabine-bulle vitrée à l'avant, poutre fine et fenestron (hélice carénée), petites ailes à nacelles, rotor tripale à bouts peints ; couleurs froides seulement | 44 %, 39 %, 58 % | 974 |
| **Aile volante** | chevron sans queue, corps central fondu, verrière fumée, deux réacteurs enfouis, winglets, bandes lumineuses | 53 %, 69 %, 58 % | 710 |
| Hydravion (esquisse) | aile haute, deux moteurs, deux gros flotteurs | 43 %, 67 %, 64 % | 310 |
| Jet d'affaires (esquisse) | fin, ailes en flèche, réacteurs à l'arrière, empennage en T | 46 %, 43 %, 61 % | 378 |
| Planeur (esquisse) | grandes ailes fines, une roue ; nacelles ajoutées pour remplir la boîte | 48 %, 42 %, 64 % | 298 |
| Mini-dirigeable (esquisse) | ballon allongé, nacelle et deux hélices dessous, quatre empennages | 53 %, 64 %, 74 % | 378 |

Tous à l'échelle de l'avion de ligne (≈ 44 m d'envergure, ≈ 44 m de long) : un biplan
de 9 m serait un point sur l'écran et laisserait la boîte presque vide.

**Critère chiffré** (`tools/assets/craft-fit.mjs`, testé par
`tools/assets/tests/crafts.test.mjs`) :
- **tient** : la boîte englobante du modèle, pièces tournantes balayées sur un tour
  complet, reste dans celle de l'avion de ligne (46,4 × 15,5 × 48 m) : aucun appareil
  ne déborde plus loin que l'avion que le joueur connaît ;
- **remplit l'essentiel** : la silhouette couvre au moins **40 %** de la face de la
  boîte de collision vue de derrière (la vue de la caméra, les chocs de face), **35 %**
  vue de dessus, **50 %** vue de côté (cases de 25 cm). L'avion de ligne lui-même en
  couvre 46 %, 45 % et 83 % (la boîte est indulgente : sans les bouts d'aile) : les
  seuils sont à environ 85 % des siens de derrière et de dessus ; de côté, son long
  tube est impossible à égaler pour un hélicoptère ou une aile volante.

### Prix proposés (**à confirmer par l'utilisateur**)

Même mesure que C15 T1 (fiche C15, « Mesure du gain ») : une **partie typique**
rapporte **≈ 140 pièces** (une minute de vol, la moitié des pièces prises ; mesure plutôt
basse : aimant et score ×2 de C25 non comptés). Pas de nouvelle mesure : rien n'a
changé depuis dans la pose des pièces.

| Appareil | Prix | Parties typiques | Ses deux livrées à acheter | Appareil complet |
|---|---|---|---|---|
| Avion de ligne | offert | — | 7 livrées (C15) | 10 600 (≈ 75 parties) |
| Biplan | **2 000** | ≈ 14 | Commune 400, Rare 3 500 | 5 900 (≈ 42) |
| Hélicoptère | **3 000** | ≈ 21 | Commune 400, Rare 3 500 | 6 900 (≈ 49) |
| Aile volante | **4 500** | ≈ 32 | Commune 400, Rare 3 500 | 8 400 (≈ 60) |

Logique : le premier appareil vient après une dizaine de parties (entre la commune et
la rare de l'avion de ligne), le plus cher après une trentaine ; ordre de la boutique
du moins au plus surprenant. Livrées : une commune bon marché pour changer tout de
suite de couleur, une rare pour l'envie (fuselage doré ou noir, comme Obsidia et
Dorane). Tout le hangar : 10 600 + 21 200 = 31 800 pièces (≈ 230 parties typiques).

## Interfaces

Tenue à jour au fil des tâches.

### Appareils et planche (T1)

- `tools/assets/crafts.mjs` : `CRAFTS` (ordre du hangar, l'avion de ligne d'abord :
  `{ id, name, price, idea, family, parts, liveries }`, chaque livrée
  `{ id, name, tier, idea, colors: { body, main, accent } }` en `#RRGGBB`),
  `SKETCHES` (les autres candidats, galerie seulement), `PLANE_BOX` (la boîte de
  collision de l'avion de ligne, reprise par `models.mjs`), `AIRLINER_BOUNDS`,
  `CENTRE` ; `craftMeshes(appareil, livrée)` et `sketchMesh(esquisse)` : les maillages
  en coordonnées finales (base centrée à l'origine, comme les `.glb`).
- Familles `tools/assets/families/craft-biplane.mjs`, `craft-helicopter.mjs`,
  `craft-flying-wing.mjs` (réglage `piece` : `body` ou une pièce qui tourne ; couleurs
  `body`, `main`, `accent` ; `rig()` : les points d'attache en coordonnées de
  construction), `craft-sketch.mjs` (réglage `kind`), pièces communes
  `craft-shapes.mjs`. `linearColor` accepte une couleur de livrée `#RRGGBB` à la place
  d'un rôle de la palette (les livrées seulement).
- `tools/assets/craft-fit.mjs` : `fill(triangles, boîte)` → `{ rear, top, side }`,
  `FIT` (les seuils), `swept` (une pièce balayée autour de son axe), `holds`.
- Planche `tools/gallery/appareils.html` / `.js` : `?craft=<id>&livery=<id>`,
  `?mode=all`, `#rear` / `#quarter` / `#side` / `#top` ; flèches gauche/droite :
  appareil, haut/bas : livrée. `meshObject(mesh)` (`render.js`) : un `Mesh` de
  l'atelier dans une page.

### Modèles et catalogue des appareils (T2) — contrat pour T3 et T4

**Appareils** (ordre du hangar) et **livrées** (ordre de la boutique ; la première est
offerte avec l'appareil ; paliers et prix de `TIERS`, ceux de C15) :

| Appareil (`id`) | Nom | Prix | Livrées (`id` : nom, palier, prix) | Pièces qui tournent |
|---|---|---|---|---|
| `airliner` | Avion de ligne | 0 | les 8 de `liveries.json` (C15), inchangées | aucune |
| `biplane` | Biplan | 2 000 | `coquelicot` : Coquelicot, offerte, 0 · `mimosa` : Mimosa, commune, 400 · `vermeil` : Vermeil, rare, 3 500 | `propeller` |
| `helicopter` | Hélicoptère | 3 000 | `azur` : Azur, offerte, 0 · `menthe` : Menthe, commune, 400 · `nocturne` : Nocturne, rare, 3 500 | `rotor`, `fan` |
| `flying-wing` | Aile volante | 4 500 | `aurore` : Aurore, offerte, 0 · `lagune` : Lagune, commune, 400 · `eclipse` : Éclipse, rare, 3 500 | aucune (ses lumières sont peintes) |

Les identifiants de livrée sont **uniques entre tous les appareils** (testé) : l'ensemble
`liveries` du profil (C15 T4) peut les garder tous ; une livrée appartient à l'appareil
dont la liste (`crafts.json`) la contient.

**Modèles** (catégorie `plane`, **à la demande** : `on_demand`, aucun n'est chargé au
démarrage ; aucune boîte de collision : la simulation garde celle de `plane.airliner`
pour tous) :

- `plane.<appareil>.<livrée>` : l'appareil dans une livrée, sans ses pièces qui tournent
  (ex. `plane.biplane.mimosa`, fichier `models/plane-biplane-mimosa.glb`) ;
- `plane.<appareil>.<livrée>.<pièce>` : une pièce qui tourne, dans les couleurs de la
  livrée (ex. `plane.helicopter.azur.rotor`) ;
- l'avion de ligne garde les siens (`plane.airliner`, `plane.airliner.<livrée>`).
- Triangles (appareil + pièces) : biplan ≈ 1 050, hélicoptère ≈ 970, aile volante 710
  (avion de ligne 5 626 ; plafond conseillé 8 000) ; ≈ 13 Ko par modèle, ≈ 190 Ko pour
  les 21 fichiers.

**Catalogue des appareils** : `assets/crafts.json`, écrit par `just assets` depuis
`tools/assets/crafts.mjs` (`craftCatalog()`), à lire comme `liveries.json` (champ
inconnu refusé, version vérifiée). `catalog.json` et `liveries.json` **ne changent pas
de format** (rétrocompatibles : le jeu actuel les lit tels quels) ; `crafts.json`
contient tout ce qu'il faut au hangar, l'avion de ligne compris, et peut remplacer
`liveries.json` côté jeu (T4 décide ; ses livrées y sont recopiées à l'identique, plus
`parts`).

```json
{ "version": 1, "crafts": [
  { "id": "helicopter", "name": "Hélicoptère", "price": 3000,
    "centre": [0, 7.747, 0],
    "trails": [[9.3, 4.253, 5.175], [-9.3, 4.253, 5.175]],
    "explosion": [0, 5.753, 8.575],
    "parts": [
      { "name": "rotor", "at": [0, 12.553, 6.075], "pivot": [-4.029, 0.4, 0], "axis": [0, 1, 0], "speed": 9 },
      { "name": "fan", "at": [0, 6.953, -19.825], "pivot": [0, 2.3, 0], "axis": [1, 0, 0], "speed": -30 } ],
    "liveries": [
      { "id": "azur", "name": "Azur", "tier": "free", "tier_name": "Offerte", "price": 0,
        "model": "plane.helicopter.azur",
        "colors": { "main": "#F4F6F8", "accent": "#FFC21A", "body": "#2B7BD6" },
        "parts": ["plane.helicopter.azur.rotor", "plane.helicopter.azur.fan"] } ] } ] }
```

(chiffres exacts : le fichier ; ils changent si un modèle est retouché.)

- **Repère** : tous les points sont en **coordonnées du modèle** de l'appareil, comme
  `bounds` et `collision` dans `catalog.json` : mètres, base centrée à l'origine
  (x et z centrés, roues ou patins à y = 0), nez vers +z, y vers le haut, **+x à gauche**
  (vu de derrière).
- `centre` : le point du modèle que le jeu met au centre du vol (la position de la
  simulation, où la boîte de collision est centrée). **Le même pour tous** :
  `[0, 7.747, 0]`, le centre de la boîte englobante de l'avion de ligne ; aujourd'hui
  la vue pose le modèle à `centre − bounds.center.y` : pour un autre appareil, poser
  `position − rotation × centre` (sinon un appareil moins haut serait dessiné plus bas
  que sa boîte, et ses roues ne seraient plus sur la piste).
- `trails` : `[gauche (+x), droite (−x)]`, les deux points d'où partent les traînées ;
  `[]` : pas de traînées. Avion de ligne : `[±22.5, 6.147, −6]`, soit exactement le
  `tip{22.5, -1.6, -6.0}` de `wing_trails.hpp` exprimé depuis le centre (testé contre
  l'en-tête). Biplan : bouts de l'aile du haut ; hélicoptère : bouts des nacelles de ses
  petites ailes (rien depuis les pales qui tournent, décision 6) ; aile volante : pieds
  des winglets. Les étincelles d'un choc latéral (`follow_bumps`) peuvent partir des
  mêmes points.
- `explosion` : le centre de l'explosion d'un crash (aujourd'hui le centre du vol :
  l'avion de ligne garde `centre`).
- `parts` : les pièces qui tournent, dans l'ordre ; pour chacune `name`, `at` (où passe
  son axe, sur l'appareil), `pivot` (le même point dans les coordonnées du **modèle de
  la pièce** : comme tout modèle, la pièce est recentrée, base à y = 0, son axe n'est donc
  pas à l'origine), `axis` (vecteur unitaire, dans les coordonnées de l'appareil),
  `speed` (radians par seconde, **règle de la main droite** autour de `axis` : positif =
  sens inverse des aiguilles d'une montre vu depuis la pointe de l'axe). Dessin :
  `modèle_appareil × translation(at) × rotation(axis, speed × t) × translation(−pivot)`.
  Sens retenus : hélice du biplan `+16` autour de +z (horaire vue du pilote, de
  derrière, ≈ 2,5 tours/s) ; rotor `+9` autour de +y (antihoraire vu de dessus,
  ≈ 1,4 tour/s) ; fenestron `−30` autour de +x (≈ 4,8 tours/s). Vitesses choisies pour se
  voir tourner à 60 images/s sans effet stroboscopique marqué ; T3 peut les régler.
  Pièce encore en chargement : dessiner l'appareil sans elle.
- `liveries[i].parts[k]` : le modèle de `parts[k]` dans cette livrée (même forme pour
  toutes, couleurs de la livrée ; `pivot` identique, testé).
- **Modèles** : `.glb` d'un appareil sans ses pièces ; si une livrée n'est pas encore
  chargée, garder la précédente comme pour les livrées de C15.

**Outils** : `craftCatalog()`, `craftRig(appareil)`, `craftModels()` (les entrées de
`models.mjs`), `craftModel` / `partModel` (les identifiants) dans `crafts.mjs` ; champ
`part: true` d'une entrée de `models.mjs` (une pièce qui tourne : garde-fous
`PART_LIMITS` de `model-list.mjs`, plus minces que ceux d'un avion). Tests :
`tools/assets/tests/crafts.test.mjs` (tient et remplit, livrées et prix, modèles au
catalogue, pivots, points de l'avion de ligne contre `wing_trails.hpp`, `crafts.json`
écrit = liste).

**Pour T3** : `SceneView::kMaxMeshes` = 256 ; le catalogue compte maintenant 79 variantes
(chacune a sa silhouette) : il reste de la place, mais à surveiller si toutes les
livrées sont chargées à la fois.

### Appareil dans le jeu (T3)

- `view::CraftLook` (`game/view/include/g2t/view/craft_look.hpp`) : ce que la vue
  dessine d'un appareil, en mémoire fixe — modèle, `centre`, traînées, explosion,
  tuyères, pièces (`CraftPart` : modèle, `at`, `pivot`, `axis`, `speed`) ;
  `kAirlinerLook` (l'avion de ligne, défaut de la vue : les anciens `tip` de
  `wing_trails.hpp` et `nozzle` de `PowerUpLook`, supprimés) ; `part_pose(part, t)`
  (rotation et décalage d'une pièce au temps `t`, angle ramené dans [0, 2π)).
- `FrameContext::plane_craft` / `parked_craft` remplacent `plane_model` /
  `parked_model`. La vue garde l'appareil dessiné tant que le nouveau n'est pas sur le
  GPU (pièces comprises : une pièce absente n'est pas dessinée), pose le corps à
  `position + rotation × (−centre)`, les traînées, étincelles de choc, flammes et
  explosion à `position + rotation × (point − centre)` (`SceneView::craft_point`).
- `progress::CraftCatalog` (`game/progress/include/g2t/progress/crafts.hpp`) : lecture
  stricte de `crafts.json` (champ inconnu refusé, version, premier appareil et
  première livrée offerts, 0 ou 2 points, au plus 4 pièces, axe unitaire, nombre de
  modèles de pièces, livrée en double ou d'un autre appareil) ; `find`, `index_of`,
  `standard()`, `craft_of(livrée)` sans allocation. `Livery::parts` : les modèles des
  pièces dans la livrée. Les lecteurs communs de `liveries.json` et `crafts.json` sont
  dans `game/progress/src/catalog_reader.hpp` (privé).
- `app::look_of(craft, livery)` : le `CraftLook` d'une livrée d'un appareil.
- Options : `--craft=<id>` et `--livery=<id>` (natif), `?craft=` / `?livery=` (web) ;
  `--livery=` seul trouve son appareil. Rien n'est acheté ni écrit.
- Décision 2 tenue : la simulation garde la boîte de `plane.airliner`
  (`collision_shapes(catalog, plane.airliner)`), `crafts_tests.cpp` vérifie que chaque
  `centre` est celui de l'avion de ligne et que chaque modèle tient dans sa boîte
  englobante ; `just world-check` donne les mêmes chiffres qu'avant (1 948 829 pièces
  en 140 230 courses, 0 bloquée).

### Progression et hangar (T4)

- Profil (`progress/shop.hpp`), sans changer de format : ensemble `crafts` (appareils
  achetés), dernier `craft` (l'appareil porté), dernier `livery` (livrée de l'avion de
  ligne, la clé de C15) et `livery.<id>` (celle de chaque autre appareil). Une
  sauvegarde d'avant (sans ces clés) vole l'avion de ligne dans sa livrée, rien ne se
  perd (testé sur `tests/data/save/profile.v1.json` et sur une sauvegarde de C15).
  Les livrées des appareils vont dans le même ensemble `liveries` (ids uniques).
- Fonctions : `owns(profil, appareil)`, `owns(profil, appareil, livrée)`,
  `flown(profil, catalogue)` (l'appareil porté, l'avion de ligne si inconnu ou pas
  possédé), `worn(profil, appareil)`, `fly(…)` (appareil et livrée possédés),
  `buy(profil, appareil, …)` (`Bought`, `Owned`, `TooPoor`, comme pour une livrée).
- Hangar (`view::ShopScreen`) : `ShopFrame::crafts` (nom, prix, possédé) et `craft`
  (l'appareil montré) ; `ShopInput::craft` (l'appareil choisi). Depuis T5, un
  carrousel : `ShopLayout::craft`, `chip`, `dots`, `previous`, `next`, `room` (la
  place de l'appareil), `fixed` (cartes toutes montrées) ; `ShopScreen::plane_room()`
  (cette place en part d'écran) → `FrameContext::plane_room` → `view::HangarFrame`
  et `hangar_orbit` (cadrage sur la sphère du modèle, `HangarCameraSettings::
  frame_*`). Charte : `MENU_STYLE.shop.crafts` et `barTitle` (remplacent `devices`
  et `wideTitle`) ; maquette `drawShop`, `drawCrafts`, `drawArrows`.
- Essai : `--coins=N` / `?coins=N` (`progress::set_balance`).
- `app::GameShop` lit `crafts.json` (plus `liveries.json`) ; `choose(i)` montre un
  appareil (et le fait porter s'il est possédé), `buy(carte)` achète l'appareil s'il
  ne l'est pas, sinon la livrée ; `update` demande les modèles du porté et du regardé
  (corps et pièces).

## Tâches

- [x] T1 — Proposition : 5 ou 6 appareils esquissés (formes simples, une livrée
  chacun) sur une planche de la galerie, en contexte de jeu (grille, décor, avion
  actuel, jet de chasse), avec leur boîte de collision visible ; prix proposés.
  *(critère : la planche s'ouvre avec `just gallery` ; chaque esquisse tient dans la
  boîte, test à l'appui)*
- [x] T2 — Modèles finals des 3 appareils, 3 livrées chacun, dans le catalogue ;
  parties qui tournent en modèles séparés ; points d'attache. *(critère : tests de
  l'atelier ; planche à jour ; budget de triangles tenu)*
- [x] T3 — Dans le jeu : l'appareil porté vole, ses parties tournent, les effets
  partent des bons points, le jet de chasse et le titre fonctionnent avec lui
  (option `--craft=<id>` pour l'essayer sans l'acheter). *(critère : captures en vol
  de chaque appareil avec `--screenshot`)*
- [x] T4 — Progression et hangar : rangée d'appareils, achat d'un appareil, livrées
  de l'appareil choisi, sauvegarde (reprise d'une ancienne sauvegarde testée).
  *(critère : tests de la progression ; captures du hangar)*
- ⏸ Pause : validation par l'utilisateur (il achète et vole avec chaque appareil,
  `just dev` ou `just web`) ; retouches éventuelles en T5
- [x] T5 — Retouches demandées à la pause, relecture, mode d'emploi pour ajouter un
  appareil plus tard (`docs/GUIDE-MODELES.md`). *(critère : `just check render`)*

## Critères de fin

- Dans le hangar, je choisis un appareil, je l'achète, je choisis sa livrée, et je
  vole avec.
- Chaque appareil a l'air vivant (hélice, rotor) et ses effets partent au bon endroit.
- Je ne me fais jamais toucher « dans le vide » ; un appareil ne rend pas le jeu plus
  facile.
- Ma sauvegarde d'avant est intacte.

## Risques et questions ouvertes

- **Forme et boîte** : une silhouette très différente (hélicoptère, dirigeable) peut
  remplir mal la boîte de l'avion ; d'où les boîtes visibles sur la planche.
- **Lisibilité** : un appareil petit ou sombre peut se perdre dans le décor ou devant
  le jet de chasse ; jugé en contexte (décision 3).
- **Hélicoptère joueur et hélicoptère obstacle** : les cimes ont déjà un hélicoptère
  obstacle (`families/helicopter.mjs`) ; un hélicoptère joueur doit s'en distinguer
  nettement (forme, couleurs), ou on en choisit un autre.
- **Poids** : 9 modèles de plus (+ parties) à ≈ 50 Ko, chargés à la demande ; sans
  effet sur le démarrage.
- **Coût de publication** : rien de particulier (mêmes workflows).

## Journal

- 2026-12-19 — Fiche écrite (brouillon) par le chef de projet.
- 2026-12-19 — Fiche validée (statut Planifié). L'utilisateur valide les décisions
  2 à 4 et demande **T1 à T4 sans pause** (« au pire je demanderai des retouches ») :
  appareils recommandés retenus d'office (biplan, hélicoptère, aile volante), prix
  proposés appliqués et à confirmer, une seule pause avant T5. Deux sous-agents :
  modèles (T1-T2), puis jeu et hangar (T3-T4).
- 2026-12-19 — T1 et T2 faits (sous-agent modèles). **Fait** : planche
  `/appareils.html` (les appareils en contexte de jeu : grille, cimes, avion de ligne à
  gauche, jets de chasse derrière, boîte commune, points d'attache, remplissage),
  familles `craft-biplane`, `craft-helicopter`, `craft-flying-wing`, `craft-sketch`
  (hydravion, jet d'affaires, planeur, mini-dirigeable), mesure `craft-fit.mjs` et son
  critère (tient dans l'avion de ligne, remplit ≥ 40 / 35 / 50 % de la boîte),
  prix proposés (2 000, 3 000, 4 500) ; 3 appareils × 3 livrées et leurs pièces qui
  tournent au catalogue (21 modèles à la demande), `assets/crafts.json` (points
  d'attache, liste des livrées et de leurs modèles) ; tests
  `tools/assets/tests/crafts.test.mjs`. **Reste** : T3 (le jeu : poser l'appareil par
  `centre`, tourner les pièces, traînées et explosion depuis le catalogue,
  `--craft=<id>`), T4 (hangar, achat, sauvegarde). **Pièges** : tout modèle est
  recentré (base à y = 0, x et z centrés, exigé par `pipeline_tests.cpp`) : une pièce
  qui tourne n'a donc pas son axe à l'origine, d'où `pivot` ; le jeu refuse un champ
  inconnu dans `catalog.json` et `liveries.json` : rien n'y a été ajouté, tout va dans
  `crafts.json` ; un modèle fait de couleurs de livrée passe par `linearColor("#RRGGBB")`.
  Choix à confirmer : décision 9 et les prix.
- 2026-12-19 — T3 et T4 faits (sous-agent jeu et hangar). **Fait** : lecture stricte
  de `crafts.json` (`progress::CraftCatalog`), l'appareil porté vole à la place de
  l'avion de ligne (posé par `centre`), ses pièces tournent (`view::part_pose`),
  traînées, étincelles, flammes de postcombustion (nouveau champ `nozzles`) et
  explosion partent de ses points ; titre, hangar, crash et jets de chasse marchent
  avec chacun ; options `--craft=` / `--livery=` (`?craft=` / `?livery=`). Profil :
  appareils achetés, appareil porté, livrée par appareil ; ancienne sauvegarde
  reprise telle quelle (testé). Hangar : rangée d'appareils sous le titre, appareil
  montré sur le quai, achat en deux temps (prix, « Acheter ? », confirmer, « Il
  manque N »), puis ses livrées. Maquette de la galerie à jour (vrais appareils, plus
  d'étiquette « C33 »). Vu en captures : chaque appareil en vol, le hangar (rangée,
  biplan verrouillé, « Acheter ? », biplan acheté et Mimosa regardée, paysage avec
  l'hélicoptère) — avec un bricolage local non gardé pour ouvrir le hangar.
  `just world-check` inchangé. **Reste** : la pause (l'utilisateur achète et vole avec
  chaque appareil), puis T5. **Pièges** : `view` ne voit pas `progress` : l'app
  traduit un `Craft` en `CraftLook` (`app::look_of`) ; en entrant au hangar, la carte
  regardée de l'écran est encore celle de la visite d'avant pendant une image
  (`GameShop` l'ignore une image) ; la clé de livrée de l'avion de ligne reste
  `livery` (C15), sinon les anciennes sauvegardes perdraient leur livrée. Aucune
  option de débogage ne donne des pièces. Choix à confirmer : décision 10.
- 2026-12-19 — T5 commencée (retouches de la pause : « améliore l'UI de la boutique
  sur mobile »), **non cochée** : à valider par l'utilisateur. **Fait** :
  - la rangée de pilules, trop petite, est remplacée par un carrousel autour de
    l'appareil (nom, puce cadenas + prix, points, flèches, glisser) ;
  - « Hangar » est petit dans la barre du haut ;
  - chaque appareil est cadré entier et centré dans sa place (caméra réglée sur sa
    sphère englobante) ;
  - un appareil pas acheté a ses livrées verrouillées et le bouton le nomme ;
  - les trois livrées d'un appareil sont toutes visibles ;
  - en paysage, nom de la livrée, cartes et bouton sont regroupés à gauche ;
  - tout tient dans la zone sûre sur petit portrait et petit paysage ;
  - maquette de la galerie à jour (carrousel, `&craft=2`, `&devices=0`) ;
  - option d'essai `--coins=N` (`?coins=N`).

  Captures avant et après (`build/captures/c33-t5/before|after`, portrait, petit
  portrait, paysage, petit paysage : rangée, appareil non acheté avec une livrée
  verrouillée regardée, « Acheter ? », appareil acheté), prises avec un bricolage
  local non gardé qui ouvre le hangar. **Reste** : l'avis de l'utilisateur, puis la
  relecture et le mode d'emploi (`docs/GUIDE-MODELES.md`). **Pièges** : la sphère
  englobante surestime beaucoup la largeur vue de l'avion de ligne (ailes en
  flèche) et moins celle du biplan, d'où un facteur commun prudent (0,8) ; un
  écran Mac en veille ne donne plus d'images à la fenêtre (captures bloquées) :
  `caffeinate -u` le réveille. Choix à confirmer : décision 11.
- 2026-12-19 — **Terminé** (validé par l'utilisateur, « ok good validé » ; version
  0.28.0). Hangar repensé pour mobile (carrousel d'appareils) validé ; décisions 9 à
  11 et prix (2 000, 3 000, 4 500) confirmés par cette validation. Le chef de projet a
  ajouté « Ajouter un appareil au hangar » dans `docs/GUIDE-MODELES.md` (§5). `just
  smoke` non lancé (le jeu a été joué par l'utilisateur). Petits défauts vus sur les
  captures, laissés pour plus tard : l'avion de ligne un peu petit en portrait, la
  fenêtre « Acheter ? » qui recouvre le nom de l'appareil en paysage.
