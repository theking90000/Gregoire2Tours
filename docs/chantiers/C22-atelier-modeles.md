# C22 — Atelier de modèles 3D

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 (atelier et premiers modèles), servira en J2 et J5 | C02 |

## Objectif

Donner au projet un **atelier** pour créer, modifier et ajouter des modèles 3D tout au
long du jeu, pas seulement pour les premiers. Un nouveau modèle se décrit dans un petit
fichier lisible (« un bloc de 10 étages, deux retraits, une antenne ») ; ses variantes
sont des réglages ; une seule commande produit tout ce dont le jeu a besoin ; une
**galerie** dans le navigateur montre tous les modèles pour les juger et les valider.

Quand le chantier est fini :
- `just gallery` ouvre une page qui montre tous les modèles, qui tournent, avec leurs
  variantes, leurs triangles, leur poids et leur taille à côté de l'avion ; elle se met
  à jour quand on modifie un modèle ;
- les premiers immeubles et obstacles **inventés** existent et ont été validés dans
  la galerie ;
- ajouter un modèle se fait en suivant un court guide (un fichier, une ligne dans la
  liste, `just assets`) ;
- plus aucun asset tiré du World Trade Center dans le dépôt.

On ne voit toujours pas les modèles dans le jeu : c'est C01.

## Périmètre

**Dans le périmètre :**
- une **bibliothèque de modelage** dans `tools/assets/` : formes de base (boîte,
  cylindre, prisme, extrusion d'un contour, rétrécissement en hauteur, répétition),
  palette de couleurs du jeu, faces plates et couleurs de sommets, fusion en un
  maillage ;
- des **modèles paramétrés** : un fichier par famille (immeuble bas, moyen, haut,
  grue…), des réglages, et une variante = un jeu de réglages ;
- la **liste des modèles** (créée en C02 T4), étendue : réglages, variantes,
  indispensable, collision ajustée ; `just assets` produit modèles, silhouettes et
  catalogue ;
- des **garde-fous** : plafond de triangles par catégorie, dimensions plausibles,
  même entrée = mêmes octets, erreurs lisibles ;
- la **galerie** `just gallery` (outil de développement, jamais livré avec le jeu) ;
- les **premiers modèles inventés** pour J1, et le remplacement de la tour temporaire
  (`building.tall`) puis sa suppression avec sa source ;
- un **chemin d'import** pour un modèle fait à la main (Blender ou autre), documenté ;
- un guide « ajouter ou modifier un modèle ».

**Hors périmètre** (et chantier qui s'en charge) :
- l'affichage dans le jeu, l'éclairage, le brouillard (C01) ;
- la direction artistique complète et l'habillage des biomes, textures comprises
  (C16, qui utilisera cet atelier) ;
- le catalogue complet des obstacles et leurs comportements (C08) ;
- les autres avions et livrées (C15) ;
- un éditeur de modèles interactif (non prévu ; à noter en §7 si le besoin apparaît).

## Décisions de conception

Validées par l'utilisateur le 2026-12-06, avec les précisions notées.

1. **Les modèles sont construits par programme**, comme l'avion aujourd'hui : c'est
   reproductible, facile à retoucher par un agent, et adapté au style low-poly en
   aplats. **La porte reste ouverte aux modèles extérieurs** (faits à la main ou
   récupérés un jour) : ils passent par la même liste, la même mise à l'échelle et les
   mêmes garde-fous (T6). Ne rien construire qui suppose que tout modèle vient d'un
   script.
2. **L'avion garde son script actuel** (`plane-model.mjs`), simplement branché sur la
   liste des modèles : il fonctionne, le réécrire coûterait sans rien apporter au
   joueur. La bibliothèque sert aux nouveaux modèles.
3. **La galerie est une page de développement** (Vite + three.js, dans `tools/`),
   séparée du jeu : rapide à faire, et l'utilisateur n'a besoin que d'un navigateur.
   Son rendu est proche de celui du jeu, pas identique ; afficher les modèles avec le
   vrai moteur viendra avec les outils de debug (C19) si utile.
4. **Palette pastel** : lisible, et les obstacles se détachent du décor.
5. **Low-poly, mais avec des détails** (précisé par l'utilisateur) : les modèles ne
   sont pas de simples blocs. Fenêtres en bandes de couleur par défaut, et des détails
   de forme qui donnent du caractère (corniches, balcons, édicules, réservoirs,
   climatiseurs, haubans…), dans les plafonds de triangles. Le niveau de détail se
   juge à la première pause, sur l'immeuble d'essai, et s'ajuste au besoin.
6. **Premiers modèles** :
   - `building.low` : bloc de 3 à 4 étages, toit plat avec édicule (2 variantes) ;
   - `building.mid` : bureaux d'une dizaine d'étages, bandes de fenêtres (2 variantes) ;
   - `building.tall` : tour élancée à retraits, antenne (1 à 2 variantes), remplace la
     tour temporaire ;
   - `obstacle.crane` : grue de chantier ;
   - `obstacle.antenna` : pylône radio rouge et blanc ;
   - `obstacle.balloon` : montgolfière ou dirigeable ;
   - `scenery.tree`, `scenery.water-tower` : facultatifs.
7. **Indispensables au démarrage** : l'avion, `building.low` et `building.mid`.
   **Temporaire** : plus tard, les modèles d'un biome seront demandés selon le monde
   tiré au sort (voir l'idée « Chargement selon le biome » de la roadmap §7) ; seuls
   resteront indispensables ceux dont tout départ a besoin (avion, interface).

8. **Précisions d'exécution** (validées par l'utilisateur le 2026-12-06, à la première
   pause, avec la galerie, la palette et l'immeuble d'essai) :
   - les variantes entrent dans le format v1 du catalogue sans le changer (une entrée
     par id, une variante par jeu de réglages, silhouette `<id>.<variante>`) ;
   - `building.mid` (immeuble d'essai, 2 variantes) est déjà **indispensable** : le jeu
     télécharge donc ses deux fichiers (~17 Ko) avant le premier écran ;
   - **plafonds de triangles indicatifs** (changé par l'utilisateur) : on voudra parfois
     un modèle plus lourd. Un dépassement donne un avertissement lisible dans la sortie
     de `just assets` et un chiffre orange dans la galerie, sans bloquer. Restent
     **bloquantes** : les erreurs de configuration (réglage inconnu, mauvais type,
     doublon…), qui sont des fautes et non des choix, et les **dimensions
     plausibles** par catégorie, qui attrapent les erreurs d'unité ;
   - les tests JS tournent avec `just test` (recette `just test-assets`).
9. **Variété par les variantes** (précisé par l'utilisateur le 2026-12-06, pour C16) :
   chaque biome pourra avoir plusieurs variantes d'un même immeuble ; la variété vient
   des variantes (un jeu de réglages chacune), mécanisme à garder.
10. **Premiers modèles validés** (par l'utilisateur le 2026-12-06, « j'aime vraiment
   beaucoup les assets »), avec les précisions de T4 : rôle de palette
   `foliage.dark` ; grue centrée sur sa boîte englobante (placement réglé en C07/C08) ;
   antenne carrée à 4 haubans, boîte englobante haubans compris (collision ajustée
   en C08) ; `building.low` indispensable.
11. **Vue couloirs** (demandée par l'utilisateur le 2026-12-06) : il avait du mal à voir
   comment les obstacles se placent autour de l'avion, et les dimensions de la grille
   3×3 (écart entre couloirs, entre altitudes, en mètres) n'étaient définies nulle
   part. La galerie gagne une vue qui pose l'avion sur la grille, chaque obstacle à la
   place où il devra être esquivé (tableau de C08 dans la roadmap), et du décor sur les
   côtés. Les dimensions proposées sont ajustées à l'œil par l'utilisateur ; une fois
   validées, elles sont la référence de C05 (pilotage) et C08 (obstacles).
12. **Dimensions de la grille validées** (par l'utilisateur le 2026-12-06, dans la vue
    couloirs) : 56 m entre couloirs, 18 m entre altitudes, altitude basse 14 m (centre
    de l'avion), 150 m entre obstacles. `tools/assets/lanes.mjs` est **la référence**
    pour C05 et C08. À sa demande, deux modèles ajustés pour respecter la grille : le
    **ballon** réduit à 15,9 m de haut (rayon 4,5 m) ne bloque qu'une case ; la
    **grue** (mât à 48 m, câble du crochet de 4 m) ne bloque que l'altitude haute.

## Interfaces

Guide pour l'utilisateur (voir, modifier, ajouter, importer un modèle, messages
d'erreur) : [`docs/GUIDE-MODELES.md`](../GUIDE-MODELES.md). Ce qui suit est la
référence technique.

- **Bibliothèque de modelage** (T1, `tools/assets/modeling/`, tout s'importe depuis
  `modeling/index.mjs`) : mètres, y en haut, avant vers +z, triangles dans le sens
  trigonométrique vus de l'extérieur. Les couleurs sont des **rôles de la palette**,
  jamais des codes.

  ```js
  import { box, cylinder, extrude, prism, repeat, merge } from "../modeling/index.mjs";
  const block = merge(
    box({ size: [20, 30, 15], color: "facade", top: "roof" }),     // base centrée sur `at` (origine par défaut)
    box({ size: [20, 30, 15], topScale: 0.8 }),                    // rétrécit avec la hauteur
    cylinder({ radius: 1.6, height: 3, sides: 8, at: [6, 30, 0], color: "metal" }),
    extrude([[0, 0], [10, 0], [10, 6], [4, 6], [0, 10]], { height: 12 }), // contour [x, z] vu du dessus, concave permis
    prism([[-5, 0], [5, 0], [0, 3]], { length: 12 }),              // profil [x, y] poussé le long de z (toit à deux pans)
    repeat(10, (i) => box({ size: [21, 1.6, 16], at: [0, 4 + 3.3 * i, 0], color: "glazing", top: false })),
    beam([0, 0, 0], [4, 10, 0], { width: 0.2, color: "metal" }),  // barre entre deux points : treillis, câbles, haubans
    lathe([[0, 0], [3, 2], [4, 6], [0, 9]], { sides: 12, color: (k, j) => (k % 2 ? "obstacle" : "obstacle.white") }), // profil [rayon, y] tourné autour de y ; rayures
  ).rotateY(Math.PI / 2).translate([0, 0, 5]);                     // aussi scale(k | [kx, ky, kz]), map(fn), paint(rôle)
  ```

  - `color` peint les côtés, `top` / `bottom` les faces du haut et du bas, ou les
    retirent avec `false` ; **pas de fond par défaut** (une face invisible coûte des
    triangles). Le sens de parcours d'un contour est indifférent ; un contour qui se
    croise est refusé.
  - `Mesh` (`mesh.mjs`) : une liste de triangles `{ p: [a, b, c], color }` ;
    `triangle`, `quad`, `map`, `translate`, `rotateY`, `scale` (un facteur négatif
    retourne les faces pour qu'elles restent vers l'extérieur), `paint`, `bounds()`,
    `triangleCount`. Les opérations rendent un nouveau maillage.
  - `toArrays(mesh)` : positions, **une normale par face** (faces plates), couleurs
    de sommets **linéaires** tirées de la palette, indices. Les coins partagés par des
    faces coplanaires de même couleur sont fusionnés, les autres dupliqués.
  - `modeling/glb.mjs` : `writeMesh(io, mesh, chemin, nom)` → `{ triangles, bytes }`
    (un nœud, un matériau blanc, puis réordonnancement, quantification et compression
    meshopt comme les autres modèles) ; `createIO()`, `meshDocument`, `writeGlb`,
    `triangleCount`. Même maillage, mêmes octets.
  - **Palette** (`modeling/palette.mjs`) : `PALETTE[rôle] = { hex, group, note }`
    (sRGB) ; `linearColor(rôle)` ; un rôle inconnu est une erreur qui liste les rôles
    connus. Rôles : `facade` (+ `.blue`, `.rose`, `.mint`, `.lilac`), `glazing`,
    `glazing.dark`, `trim`, `roof`, `rooftop`, `metal` (immeubles) ; `obstacle`,
    `obstacle.yellow`, `obstacle.white`, `beacon` (obstacles, vifs) ; `foliage`,
    `foliage.dark` (ajouté en T4 pour les conifères), `trunk`, `water`, `ground` (décor).
  - **Familles** (`tools/assets/families/<famille>.mjs`) : `DEFAULTS` (réglages
    commentés) et `build(params) → Mesh`, en mètres ; inscrites dans
    `families/index.mjs` (`FAMILIES`). Pièces d'immeuble partagées dans
    `families/parts.mjs` : `shaft` (mur, bandes de fenêtres, pilastres), `pilasters`,
    `roofEdge` (corniche et acrotère), `ledge` (retrait), `stairHouse`, `waterTank`,
    `airConditioners`, `mast`, `railing`.
  - Familles (T4) : `building-low`, `building-mid`, `building-tall`,
    `obstacle-crane`, `obstacle-antenna`, `obstacle-balloon`, `scenery-tree`
    (`kind: "broadleaf" | "conifer"`), `scenery-water-tower`.
  - Un modèle construit en mètres n'a pas de `size` dans la liste :
    `fitModel(io, chemin)` le recentre seulement (échelle 1).
- **Liste des modèles** (T2, `tools/assets/models.mjs`, lue par
  `tools/assets/model-list.mjs`) :

  ```js
  {
    id: "building.mid", category: "building", essential: true,
    family: "building-mid",                 // tools/assets/families/building-mid.mjs
    params: { floorHeight: 3.2 },           // réglages communs (facultatif)
    variants: [                             // une variante = un jeu de réglages
      { name: "a", params: { waterTank: true } },
      { name: "b", params: { floors: 12, setbackFloors: 3, facade: "facade.blue" },
        collision: { min: [-9, 0, -9], max: [9, 50, 9] } },  // facultatif, mètres
    ],
  }
  ```

  - Deux sortes d'entrées : `family` (construite par la bibliothèque, en mètres, sans
    `size`, fichiers nommés d'après l'id) ou `builder` + `file` (+ `size`) : un
    script qui écrit son fichier (l'avion ; la tour temporaire jusqu'à T5). Les
    modèles importés ont leur propre sorte d'entrée (`source`, T6).
  - **Variantes dans le catalogue, format v1 inchangé** : une entrée par id, une
    variante du catalogue par variante de la liste. Variante `b` de `building.mid` →
    fichier `models/building-mid-b.glb`, silhouette `building.mid.b`. Sans
    `variants`, une seule variante : silhouette = id (`plane.airliner`).
  - `collision` (entrée ou variante) : boîte en mètres dans les coordonnées finales
    du modèle, écrite telle quelle dans le catalogue ; doit rester dans le modèle.
    Aucun modèle ne s'en sert encore. **À noter** : le test
    `tests/assets/pipeline_tests.cpp` vérifie `collision == bounds` pour tout modèle ;
    le premier modèle à collision réglée devra l'assouplir (« dans `bounds` »).
  - `resolveModels(MODELS)` vérifie tout avant de construire quoi que ce soit et rend
    une variante par élément (`id`, `category`, `essential`, `variant`, `file`,
    `silhouette`, `size`, `collision`, `builder` ou `family` + `params` fusionnés).
    Refusés (bloquant) avec un message d'une ligne : champ inconnu (`colision`), id mal formé ou
    en double, catégorie, famille ou réglage inconnus (la liste des réglages connus
    est donnée), réglage du mauvais type, variante sans nom ou en double, deux
    modèles sur un même fichier, `size` ou `collision` mal formées. Exemple :
    `models.mjs: building.mid b: unknown setting "flors" (settings of building-mid: width, depth, …)`.
  - **Garde-fous** (`LIMITS`, `checkMeasures`), mesurés sur le fichier produit avant
    d'écrire le catalogue. Dimensions hors plage ou boîte de collision qui sort du
    modèle : **erreur**, rien n'est écrit. Plafond de triangles dépassé :
    **avertissement** seulement (`checkMeasures` rend la liste des avertissements,
    `just assets` les affiche `warning: …`, la galerie met le chiffre en orange) :

    | Catégorie | Triangles conseillés | Taille min (l × h × L, m) | Taille max |
    |---|---|---|---|
    | `plane` | 8000 | 5 × 2 × 5 | 80 × 30 × 80 |
    | `building` | 2500 | 4 × 3 × 4 | 80 × 400 × 80 |
    | `obstacle` | 2000 | 0,5 × 0,5 × 0,5 | 80 × 300 × 80 |
    | `scenery` | 1000 | 0,3 × 0,3 × 0,3 | 60 × 80 × 60 |

    `warning: building.mid b: 3120 triangles, over the indicative building budget of 2500` ;
    `building.mid: height 4000.0 m is not plausible for a building (expected 3 to 400 m)`.
    Une erreur levée par une famille est préfixée par le modèle et la variante.
  - Même liste, mêmes octets : vérifié en lançant `just assets` deux fois.
- **Premiers modèles** (T4) : `building.low` a/b (indispensable), `building.mid` a/b
  (indispensable), `building.tall` a/b, `obstacle.crane`,
  `obstacle.antenna`, `obstacle.balloon` a/b, `scenery.tree` broadleaf/conifer,
  `scenery.water-tower`.
  - La tour inventée a d'abord vécu sous l'id provisoire `building.tall-draft`, à
    côté de la tour temporaire ; depuis T5 elle est `building.tall` (non
    indispensable, fichiers `building-tall-a/b.glb`).
- **Remplacement de la tour** (T5) : entrée `building.tall` temporaire, `tower.glb`,
  sa source `assets-src/models/worldtradecenter/` et le constructeur `tower` de
  `optimize-models.mjs` supprimés ; `just assets` n'a plus besoin d'ImageMagick.
  `tests/data/streaming/models/box.glb` (copie de la tour) est remplacé par
  `tree.glb` (copie du conifère inventé, 58 triangles aussi). Tests C++ adaptés :
  `pipeline_tests.cpp` (deux variantes pour `building.low`, `building.mid` et
  `building.tall`, plus de hauteur cible de 150 m) et `library_tests.cpp` (triangles
  lus dans le catalogue). Crédits : la tour n'était créditée que dans le `README.md`
  (ligne retirée) ; `web/index.html` ne crédite que l'avion (CC-BY-4.0), inchangé.
  `rg -i "trade|wtc|tower"` ne trouve plus que l'historique des fiches (C02, C22) et
  le château d'eau (`scenery.water-tower`, « water tower », nom validé, sans rapport).
  - Grue et antenne sont **centrées sur leur boîte englobante** (règle commune) : le
    pied de la grue n'est donc pas à l'origine (la flèche déporte la boîte), celui de
    l'antenne si (quatre haubans symétriques). La boîte de l'antenne englobe ses
    haubans (34 × 78 × 34 m) : la boîte de collision réglée (`collision`) est à décider
    avec C08.
  - `tests/assets/library_tests.cpp` a été adapté (il supposait un seul modèle non
    indispensable dans le catalogue du jeu) : au plus deux téléchargements en
    parallèle au démarrage ; le test de streaming télécharge un modèle à la fois et
    vérifie que tous finissent prêts.
- **Vue couloirs** (T4b, `tools/gallery/lanes.html` + `lanes.js`, lien en haut de la
  galerie ; `#lanes` y renvoie) : l'avion au couloir du milieu, à la croisière ; une
  section de parcours (immeuble, grue, pylône, ballon, tour, ballon, immeuble), un
  obstacle tous les `obstacleSpacing` mètres ; la grille en lignes fines, la case de
  l'avion en bleu, les cases bloquées en rouge translucide ; décor sur les côtés
  (deux rangées, hors grille), sol. Curseurs (au doigt sur téléphone) pour les quatre
  dimensions, valeurs affichées, gardées au rechargement de la page ; boutons « Vue
  de jeu » (derrière et au-dessus, recul et grand angle en portrait), « Vue de côté »
  (décor masqué), « Valeurs proposées ».
  - **Cases bloquées calculées**, pas déclarées : une case est rouge si un triangle
    du modèle placé la touche (`Box3.intersectsTriangle`). Ce que montre la vue suit
    donc les modèles et les curseurs.
  - Placement par la vue (les modèles validés ne changent pas) : immeubles et pylône
    au centre d'un couloir, au sol ; grue au sol hors de la grille à droite, flèche
    vers l'intérieur (au-dessus du couloir de droite) ; ballon avec son enveloppe
    au centre d'une case (le ballon entier, depuis la décision 12).
  - **Dimensions proposées** (`tools/assets/lanes.mjs`, `LANES`, seul module de
    référence ; aides `laneX(lanes, i)`, `altitudeY(lanes, j)`, plages des curseurs
    `LANE_RANGES`) : écart entre couloirs **56 m** (envergure 46,4 m + ~10 m),
    écart entre altitudes **18 m** (hauteur de l'avion 15,5 m + marge), altitude
    basse **14 m** (centre de l'avion ; roues à ~6 m), distance entre obstacles
    **150 m** (~2 s à ~70 m/s). Couloirs en x = +56, 0, −56 (gauche, milieu, droite vus
    de derrière, l'avion volant vers +z) ; altitudes 14, 32, 50 m ; haut de la grille
    59 m. Ainsi les immeubles moyens (44 à 55 m) bloquent tout leur couloir.
    **Validées le 2026-12-06** (décision 12) : référence de C05 et C08 (rien en C++
    pour l'instant).
  - Le panneau liste les cases bloquées par chaque obstacle (couloir/altitude). Aux
    valeurs validées : immeubles, pylône et tour bloquent leur couloir entier, la
    grue seulement droite/haute, chaque ballon une seule case.
- **Import d'un modèle fait à la main** (T6, `tools/assets/import-model.mjs`) : une
  entrée de la liste avec `source` (un `.glb` ou `.gltf` sous `assets-src/models/`,
  par exemple exporté de Blender), `size` facultatif, `turn` facultatif (0, 90, 180
  ou 270° autour de y pour tourner l'avant vers +z) ; fichier nommé d'après l'id.

  ```js
  { id: "scenery.sign", category: "scenery", source: "assets-src/models/street-sign/street-sign.gltf",
    turn: 180, size: { height: 3.2 } }
  ```

  - Tous les triangles de la scène, transformations des nœuds appliquées (un nœud
    miroir garde ses faces vers l'extérieur) ; points et lignes écartés, textures
    ignorées (couleur de base du matériau), avec un avertissement.
  - **Couleurs ramenées à la palette** : chaque triangle prend la couleur moyenne de
    ses sommets × celle de son matériau, puis le rôle de palette le plus proche
    (`nearestRole`, distance en sRGB). `just assets` affiche la correspondance
    (`#f2c24a → obstacle.yellow`). Pour une couleur exacte, utiliser les codes du
    nuancier de la galerie dans l'outil de modélisation.
  - Ensuite comme un modèle construit : faces plates, couleurs de sommets,
    optimisation (`writeMesh`), échelle commune, garde-fous, catalogue, galerie
    (« importé de … » sur la carte). Lecture Draco possible (`draco3d`).
  - `documentToMesh(doc, { turn })` → `{ mesh, warnings, roles }` ;
    `importModel(io, source, out, { turn, name })`.
  - Essayé sur `assets-src/models/street-sign/street-sign.gltf` : un panneau inventé
    écrit à la main (glTF en centimètres, nœud racine à l'échelle 0,01, deux
    maillages, quatre matériaux, panneau tourné de 45°, face vers −z) → 
    `scenery.sign`, 36 triangles, 0,9 × 3,2 × 0,4 m.
- **Galerie** (T3, `tools/gallery/`, `just gallery`) : Vite 8 + three.js 0.187, ses
  propres dépendances (`tools/gallery/package.json`), jamais construite ni livrée
  (pas de `vite build`, rien dans `dist/`).
  - `http://localhost:5180/`, et l'adresse réseau affichée par Vite et en haut de la
    page (`--host`) pour un téléphone du même réseau.
  - Lit `assets/catalog.json` et les `.glb` (servis sans cache sous `/assets/`), et
    dans le navigateur la liste (`models.mjs` via `resolveModels`), `LIMITS` et la
    palette. Une carte par variante : le modèle qui tourne, l'avion de ligne posé à
    côté (sauf sur sa propre carte), sol et grille de 10 m ; triangles / plafond
    indicatif de la catégorie (en orange si dépassé), poids du fichier, dimensions, indispensable,
    réglages. Toucher une carte l'agrandit (rotation à la souris ou au doigt) ;
    `#building.mid.b` dans l'URL ouvre directement ce modèle.
  - Rendu : `MeshLambertMaterial`, faces plates, couleurs de sommets, une lumière
    directionnelle et une ambiante, intensités telles qu'une face éclairée de face
    montre la couleur de la palette. Décodage meshopt (`MeshoptDecoder` de three).
  - Rechargement : le serveur surveille `tools/assets/**.mjs` (sauf tests et
    `node_modules`) et relance `bun tools/assets/optimize-models.mjs` (une génération à
    la fois), puis la page se recharge en gardant le défilement et le modèle agrandi.
    Un `just assets` lancé à la main recharge aussi la page (surveillance de
    `catalog.json`). Une génération en échec (réglage inconnu, taille impossible…)
    s'affiche en rouge en haut de la page avec son message, les anciens modèles
    restent.
  - Nuancier de la palette en bas de page (rôle, code, usage).
  - Tests : `just test-assets` (`bun test` dans `tools/assets/tests/`), lancé aussi
    par `just test`.

## Tâches

- [x] T1 — **Bibliothèque de modelage** : formes de base, palette, faces plates,
  fusion ; un modèle d'exemple. *(critère : tests `bun test` sur les formes et le
  déterminisme ; le modèle d'exemple passe `load_glb` côté C++)*
- [x] T2 — **Liste des modèles et garde-fous** : réglages, variantes, plafonds,
  dimensions ; l'avion et la tour temporaire y passent. *(critère : un modèle mal
  réglé est refusé avec un message clair, un modèle trop lourd est signalé ; mêmes
  octets à chaque génération)*
- [x] T3 — **Galerie** `just gallery` : tous les modèles et variantes, rotation,
  chiffres, échelle, rechargement automatique. *(critère : la page s'ouvre sur
  ordinateur et sur téléphone, sur le réseau local)*
- [x] ⏸ **Pause : validation par l'utilisateur** de la galerie, de la palette et d'un
  premier immeuble d'essai. *(validé le 2026-12-06)*
- [x] T4 — **Premiers modèles** (liste du choix 6). *(critère : validés un par un par
  l'utilisateur dans la galerie)* — faits le 2026-12-06, en attente de validation.
- [x] ⏸ **Pause : validation des modèles par l'utilisateur** avant de supprimer la tour.
  *(validé le 2026-12-06)*
- [x] T4b — **Vue couloirs** dans la galerie (décision 11) : grille 3 couloirs × 3
  altitudes autour de l'avion, dimensions proposées et réglables en direct, chaque
  obstacle posé selon son esquive, décor sur les côtés ; dimensions retenues écrites
  dans un seul module partagé et dans la fiche. *(critère : l'utilisateur voit où
  chaque obstacle bloque la grille et valide les dimensions)*
- [x] ⏸ **Pause : validation par l'utilisateur** de la vue couloirs et des dimensions
  de la grille. *(validé le 2026-12-06)*
- [x] T5 — **Remplacement de la tour** : `building.tall` pointe sur le modèle inventé,
  `tower.glb` et `assets-src/models/worldtradecenter/` supprimés, ainsi que sa copie
  de test `tests/data/streaming/models/box.glb` (remplacée par un modèle inventé),
  crédits vérifiés.
  *(critère : `rg -i "trade|wtc|tower"` ne trouve plus que des mentions historiques
  dans la documentation)*
- [x] T6 — **Import d'un modèle fait à la main** : chemin documenté, essayé sur un petit
  fichier. *(critère : le modèle importé apparaît dans la galerie et dans le catalogue)*
- [x] T7 — **Documentation** : guide « ajouter ou modifier un modèle » (`docs/`),
  `AGENT.md` §7 et « Réutiliser avant d'écrire », « Interfaces ».

## Critères de fin

- La galerie montre tous les modèles ; l'utilisateur les a validés.
- Ajouter un modèle en suivant le guide prend quelques minutes.
- `just assets` produit modèles, silhouettes et catalogue à l'identique.
- Plus aucun asset tiré du World Trade Center dans le dépôt (sources comprises).
- `just test` passe.

## Risques et questions ouvertes

- **Rendu de la galerie différent du jeu** : couleurs et lumière peuvent varier un peu
  par rapport à C01 ; on ajustera la palette après C01 si besoin.
- **Variété** : des modèles paramétrés peuvent sembler répétitifs ; la variété
  viendra aussi du placement et des couleurs (C07, C16).
- **Historique git** : supprimer la tour ne l'efface pas de l'historique ; à décider
  avec l'utilisateur avant toute publication du dépôt.

## Journal

- 2026-12-06 — Fiche rédigée à la demande de l'utilisateur (la création de modèles
  sort de C02). En attente de validation ; commence après la fin de C02.
- 2026-12-06 — Fiche validée par l'utilisateur (statut Planifié), avec trois
  précisions : modèles low-poly mais détaillés (choix 5), porte ouverte aux modèles
  extérieurs (choix 1), indispensables temporaires (choix 7). À lancer dans une
  nouvelle conversation.
- 2026-12-06 — T1 à T3 faits. **T1** : bibliothèque `tools/assets/modeling/` (formes,
  `Mesh`, faces plates, palette pastel par rôles, écriture `.glb`), première famille
  `families/building-mid.mjs`. **T2** : liste étendue (famille + variantes ou script +
  fichier), vérifiée avant toute construction, garde-fous de triangles et de
  dimensions par catégorie, messages d'une ligne ; `building.mid` a deux variantes
  (a : sable, réservoir d'eau ; b : rose, 3 étages en retrait, mât). **T3** : galerie
  `just gallery`. Mêmes octets à chaque `just assets` (vérifié deux fois). Reste :
  **pause de validation** (galerie, palette, immeuble d'essai), puis T4 à T7. Pièges :
  three.js laisse la couleur de fond d'une scène comme couleur d'effacement (la
  galerie la remet à transparent à chaque image) ; un modèle construit en mètres ne
  passe pas `size` (sinon il serait remis à l'échelle) ; le test C++ du pipeline exige
  `collision == bounds`, à assouplir au premier modèle à collision réglée ; la tour
  temporaire s'affiche en gris uni dans la galerie (texture non rendue), sans
  importance puisqu'elle part en T5. Le rendu téléphone n'a été vérifié qu'en
  navigateur simulé : à confirmer sur un vrai téléphone.
- 2026-12-06 — Première pause : l'utilisateur valide la galerie, la palette,
  l'immeuble d'essai (niveau de détail « vraiment ok », les deux variantes) et les
  précisions 8 ; les plafonds de triangles deviennent indicatifs (avertissement, plus
  de refus), les dimensions restent bloquantes ; ajout de la décision 9 (variété par
  les variantes, pour C16). Suite : T4.
- 2026-12-06 — T4 fait, en attente de validation (pause avant T5). Huit familles,
  pièces d'immeuble partagées (`families/parts.mjs`, building.mid refactoré à
  l'octet près), nouvelles formes `beam` et `lathe`, rôle de palette `foliage.dark`.
  La tour inventée est sous l'id provisoire `building.tall-draft` ; la tour
  temporaire est intacte. Pièges : le volume signé ne vérifie pas l'orientation d'un
  maillage ouvert (dessous de toit, bandes sans fond) ; les tests C++ de
  `assets::Library` lisaient le vrai catalogue et supposaient un seul modèle de fond.
  Reste : validation des modèles un par un, puis T5 à T7.
- 2026-12-06 — Modèles de T4 et précisions validés par l'utilisateur (décision 10).
  À sa demande, ajout de T4b « vue couloirs » (décision 11) avant T5 : les dimensions
  de la grille n'étaient fixées nulle part.
- 2026-12-06 — T4b fait : vue couloirs (`/lanes.html`), dimensions proposées dans
  `tools/assets/lanes.mjs` (56 / 18 / 14 / 150 m). Les rendus de la galerie sont
  regroupés dans `tools/gallery/render.js`. Constats : un ballon (28 m) est plus haut
  qu'une case (18 m) ; seule son enveloppe est centrée sur la case, la nacelle peut
  toucher la case du dessous selon les réglages. Le crochet de la grue pend de ~14 m
  sous la flèche. Reste : pause de validation de la vue et des dimensions, puis T5.
- 2026-12-06 — Vue couloirs et dimensions validées (décision 12). Ballon réduit à
  15,9 m, grue à mât de 48 m et crochet à 4 m : vérifié dans la vue (liste des cases
  bloquées) aux valeurs validées. Suite : T5 à T7.
- 2026-12-06 — T5, T6 et T7 faits. **T5** : la tour inventée devient
  `building.tall` ; tour temporaire, source `worldtradecenter/`, constructeur `tower`
  et copie de test supprimés (`tests/data/streaming/models/tree.glb` la remplace) ;
  ImageMagick n'est plus nécessaire ; tests C++ de pipeline et de bibliothèque
  adaptés ; crédit de la tour retiré du README (`web/index.html` ne la créditait
  pas). **T6** : import d'un modèle fait à la main (`source`, `turn`, couleurs
  ramenées à la palette), essayé sur un panneau inventé écrit à la main
  (`scenery.sign`). **T7** : guide `docs/GUIDE-MODELES.md` (son exemple de kiosque a
  été essayé de bout en bout, puis retiré), AGENT.md §7 et « Réutiliser avant
  d'écrire », « Interfaces ». Pièges : une galerie ouverte régénère les modèles
  pendant qu'on lance les tests (un test peut alors lire un fichier à moitié écrit :
  relancer) ; le critère `rg -i "trade|wtc|tower"` trouve aussi le château d'eau
  (`scenery.water-tower`), sans rapport. Reste : validation finale du chantier par
  l'utilisateur (statut toujours « En cours »).
- 2026-12-06 — **Chantier terminé**, validé par l'utilisateur : galerie, vue couloirs,
  import et guide (guide lu, pas encore essayé). Il précise que les modèles actuels
  sont un peu « faibles » : ils seront améliorés et complétés selon les besoins (C08,
  C16), avec cet atelier (voir roadmap §7).
