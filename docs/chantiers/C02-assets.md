# C02 — Assets et catalogue multi-modèles (base)

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 (base), J2 et J5 pour la suite | — |

## Objectif

Donner au jeu ses **modèles 3D**, de façon organisée. Le jeu demande « l'avion de
ligne » ou « un immeuble de taille moyenne » par un **identifiant**, sans connaître les
fichiers. Au démarrage, seuls les modèles **indispensables** sont chargés, avec une
**vraie progression** sur l'écran de chargement du navigateur. Les autres arrivent
**en arrière-plan** pendant la partie. En attendant, le jeu dispose pour chacun d'une
**silhouette** très simple, chargée d'emblée, qu'il peut afficher de façon « floue »
puis remplacer par le vrai modèle. Les modèles sont prêts à être affichés par le
rendu 3D (C01).

Quand le chantier est fini :
- l'écran de chargement montre une progression réelle, et le jeu démarre dès que les
  modèles indispensables sont là ;
- les autres modèles arrivent en arrière-plan, et la console le montre ;
- la console liste le catalogue chargé (modèles, triangles, dimensions) ;
- `just assets` régénère les modèles, les silhouettes et le catalogue à l'identique.

On ne les voit pas encore dans le jeu : c'est C01.

## Périmètre

**Dans le périmètre :**
- le nouveau module `engine/assets` : lecture des fichiers glTF (`.glb`), décodage de la
  compression meshopt et de la quantification, maillages prêts pour le GPU, boîtes
  englobantes ;
- le chargement asynchrone des fichiers (disque en natif, `fetch` sur le web), avec
  progression ;
- le **chargement en deux temps** : liste des indispensables au démarrage, le reste en
  arrière-plan (streaming) avec priorités, et une silhouette disponible tout de suite
  pour chaque modèle ;
- le **catalogue** décrit en données : identifiant, fichier, catégorie, dimensions de
  collision, variantes ;
- le pipeline `tools/assets/`, étendu pour produire le catalogue et le fichier des
  silhouettes à partir des modèles **existants** : l'avion et, **temporairement**, la
  tour (voir Décisions) ;
- la progression affichée par l'écran de chargement de la coque web.

**Hors périmètre** (et chantier qui s'en charge) :
- l'atelier de modèles (bibliothèque de modelage, galerie, garde-fous), les premiers
  immeubles et obstacles inventés et le remplacement de la tour (C22) ;
- l'envoi au GPU et l'affichage des modèles, dont l'aspect « flou » des silhouettes et
  le fondu vers le vrai modèle (C01, effets plus poussés en C18) ;
- le choix de ce qu'il faut précharger selon les segments à venir (C07, qui utilisera
  les priorités de ce chantier) ;
- le déchargement des modèles inutilisés pour économiser la mémoire (C20, si les
  mesures le justifient) ;
- le catalogue complet des obstacles et leurs comportements (C08) ;
- les autres avions et les livrées (C15) ;
- les textures, les ciels et l'habillage des biomes (C16) ;
- les sons (C17) ;
- le rechargement à chaud des modèles pendant le jeu (C19, si utile).

## Décisions de conception

- **Plus de modèles tirés de bâtiments ou d'événements réels.** La tour actuelle
  (`tower.glb`) est reconstruite à partir d'un modèle du World Trade Center, avec sa
  texture de façade. Dans un jeu où un avion de ligne heurte des immeubles, cela
  renvoie directement au 11 septembre. Elle sera donc supprimée, avec sa source dans
  `assets-src/`, et remplacée par des immeubles génériques générés par script.
  **Révisé le 2026-12-06 à la demande de l'utilisateur** : la création de modèles
  passe dans un chantier dédié (C22). D'ici là, la tour reste **temporairement**, sous
  l'identifiant neutre `building.tall`, non indispensable, et marquée comme temporaire
  dans les outils. C22 remplace son fichier sans changer l'identifiant, puis supprime la
  tour et sa source. C02 ne crée aucun nouveau modèle. L'avion reste un avion de ligne générique avec une livrée inventée.
  On ne le présente pas comme un modèle précis.
- **Le catalogue est un fichier JSON produit par les outils** (`assets/catalog.json`),
  à côté des `.glb`. Une seule source de vérité : le script qui génère un modèle écrit
  aussi son entrée, avec ses dimensions mesurées. Le jeu le lit au démarrage et le
  valide, avec des erreurs claires.
- **Identifiants lisibles** (`"plane.airliner"`, `"building.mid"`), transformés en un
  `AssetId` compact. Le jeu compare des entiers, jamais des chaînes ni des chemins.
- **Chargement en deux temps** (demandé par l'utilisateur) :
  - le catalogue marque chaque modèle **indispensable** ou non. Les indispensables
    (l'avion, l'interface, le premier décor) sont chargés avant le premier écran ;
  - les autres sont chargés **en arrière-plan**, par ordre de priorité. Le jeu peut
    demander ou remonter un modèle (« il me faut l'immeuble haut bientôt »). Le nombre
    de téléchargements simultanés est limité ;
  - chaque modèle a un **état** lisible : absent, en cours, prêt ou en échec. Un échec
    garde la silhouette et l'écrit dans le journal, sans planter.

  Le jeu démarre vite sur mobile, et le monde (C07) pourra grandir sans allonger le
  chargement.
- **Une silhouette par modèle, chargée d'emblée.** Le pipeline génère pour chaque
  modèle une version ultra-simplifiée (sa boîte englobante, ou une forme à quelques
  dizaines de triangles, avec sa couleur moyenne). Toutes les silhouettes tiennent
  dans **un seul petit fichier** chargé avec les indispensables. Le jeu peut ainsi
  toujours afficher quelque chose. Le rendu « flou » (transparence, tramage) et le
  fondu vers le vrai modèle sont décidés dans C01.
- **La simulation ne dépend jamais du chargement.** Les dimensions de collision sont
  dans le catalogue, chargé au démarrage. Un obstacle encore en silhouette se heurte
  donc exactement comme le vrai, et une partie reste déterministe (seed + ordres) quel
  que soit le réseau.
- **L'accès aux fichiers passe par `platform`** (lecture disque en natif, `fetch` du
  navigateur sur le web, avec progression). Le code propre au web reste dans
  `engine/platform/src/web/` (règle de `AGENT.md` §4). Le graphe devient
  `assets → core, platform`.
- **`assets` produit des maillages en mémoire (CPU), pas des ressources GPU.** Le format
  des sommets suit le style « faces plates, couleurs de sommets » : position, normale,
  couleur. L'envoi au GPU appartient à C01, et `assets` reste testable sans fenêtre.
- **Bibliothèques : cgltf** pour lire le glTF **et meshoptimizer** pour décoder la
  compression, ajoutées par CPM à des commits figés, comme les autres. Le JSON du
  catalogue est lu avec le lecteur JSON déjà embarqué dans cgltf (jsmn) s'il suffit,
  sinon avec une petite bibliothèque dédiée (choix noté ici).
- **JSON du catalogue : yyjson** (MIT, C, un seul `.c`, lecture seule ; ajouté par CPM
  comme les autres) — **validé par l'utilisateur le 2026-12-06**. Le jsmn de cgltf n'est pas
  utilisable proprement : ses fonctions sont `static`, privées à l'implémentation de
  cgltf, et il ne fait que découper le texte en jetons (ni nombres, ni échappements, ni
  arbre). yyjson donne un arbre typé et la position d'une erreur de syntaxe, d'où des
  messages « fichier, ligne, colonne ».
- **AABB dans `core`** : la boîte englobante est un type générique `Box`
  (`g2t/core/math/box.hpp`), que les collisions (C05) réutiliseront.
- **Format du catalogue** (validé par l'utilisateur le 2026-12-06) : les variantes
  sont une liste de modèles interchangeables sous un même identifiant ; la boîte de
  collision se règle par variante ; `triangles` est obligatoire ; la silhouette est
  désignée par son nom dans le fichier unique des silhouettes. Détail dans
  « Interfaces ».
- **Racine native des assets** (validé par l'utilisateur le 2026-12-06) : le chemin
  absolu de `assets/` du dépôt, figé à la compilation. Un jeu natif distribuable devra
  la revoir (noté en §7 de la roadmap, « Paquet natif distribuable »).
- **Modèles texturés tolérés, textures ignorées** (validé par l'utilisateur le
  2026-12-06) : `load_glb` accepte `EXT_texture_webp` et ne garde que la forme ; la
  silhouette d'un modèle texturé est gris neutre. Utile tant que la tour temporaire
  existe. L'affichage des textures (« image si présente, sinon couleur unie ») est
  reporté à C16 / C01.
- **Échelle commune** (validé par l'utilisateur le 2026-12-06, tâche T4b) : 1 unité =
  1 mètre ; origine au centre de la base du modèle (x et z centrés, bas à y = 0) ;
  l'avant du modèle (nez de l'avion) vers +z, y vers le haut. La liste des modèles
  donne la taille voulue (une dimension) ; le pipeline met chaque modèle à l'échelle
  et le recentre. Tous les modèles, y compris ceux de C22, passent par cette étape, et
  le catalogue est donc en mètres.

## Interfaces

Complète à la fin de T7 (2026-12-06).

- `g2t/platform/file.hpp` (T1) : lecture de fichiers sans bloquer la frame, par
  interrogation (pas de callback dans le code du jeu).

  ```cpp
  platform::FileLoader loader;                    // racine : default_asset_root()
  auto request = loader.request("models/plane.glb"); // std::optional<FileRequest>
  // à chaque frame :
  loader.update();                                // natif : lit le disque ; web : rien
  if (loader.status(*request) != platform::FileStatus::Pending) {
      auto bytes = loader.take(*request);         // std::expected<FileData, FileError>
      if (!bytes) log::error("{}", bytes.error().message()); // « …/missing.glb: not found (HTTP 404) »
  }
  loader.progress(*request);                      // FileProgress{loaded, total}, fraction()
  loader.cancel(*request);                        // oublie la demande, interrompt le fetch
  ```

  - Racine par défaut (`platform::default_asset_root()`) : `<dépôt>/assets/` en natif
    (chemin absolu figé à la compilation), `/greg/assets/` sur le web
    (`G2T_WEB_BASE` dans `engine/platform/CMakeLists.txt`, à garder égal au `base`
    de `web/vite.config.ts`). Un `FileLoader("autre/racine")` lit ailleurs (tests).
  - Au plus `FileLoader::kMaxRequests` (64) demandes non reprises. Une demande reprise
    (`take`) ou annulée est invalide : la réutiliser déclenche une assertion.
  - Natif : lecture disque dans `update()`, donc le résultat arrive au plus tôt à la
    frame suivante, comme sur le web. Web : `emscripten_fetch` (`-sFETCH=1`, lié par
    `platform`), callbacks entre deux frames, code dans
    `engine/platform/src/web/file_fetch.cpp`.
  - Erreurs : `FileErrorKind::NotFound` (fichier absent, HTTP 404/410), `ReadFailed`
    (dossier, droits, HTTP 403), `Network` (hors ligne, erreur serveur) ;
    `FileError::message()` donne une ligne lisible avec le chemin ou l'URL essayé.
  - Diagnostic : la sonde provisoire `kLogFiles` de T1 a été remplacée en T5 par le
    chargement au démarrage (`assets::Library`), qui journalise chaque fichier lu.
- `g2t/assets/gltf.hpp`, `mesh.hpp`, `error.hpp` (T2) : un `.glb` → un maillage CPU.

  ```cpp
  std::expected<assets::Mesh, assets::Error> mesh = assets::load_glb(bytes, "models/plane.glb");
  if (!mesh) log::error("{}", mesh.error().message); // « models/plane.glb: no NORMAL attribute (mesh "x", primitive 0) »
  mesh->vertices;         // std::vector<Vertex{Vec3 position; Vec3 normal; Rgba8 color;}>, 28 octets
  mesh->indices;          // std::vector<u32>, triangles dans le sens trigonométrique
  mesh->bounds;           // Box (g2t/core/math/box.hpp)
  mesh->triangle_count();
  ```

  - Toute la scène par défaut est fusionnée en **un seul maillage**, transformations
    des nœuds appliquées (indispensable : la quantification de gltf-transform range
    l'échelle et la position dans le nœud). Un nœud miroir garde des triangles
    tournés vers l'extérieur.
  - Extensions acceptées : `EXT_meshopt_compression` (décodée par meshoptimizer, filtres
    compris) et `KHR_mesh_quantization` ; toute autre extension *requise* est refusée.
  - Chaque primitive : triangles, `POSITION` et `NORMAL` obligatoires ; `COLOR_0`
    facultatif (sinon couleur de base du matériau, ou blanc). Couleurs telles que
    stockées (linéaires selon glTF), en 8 bits. Textures et UV ignorées.
  - Tout le fichier doit être dans le `.glb` (pas de tampon externe). Un fichier qui ne
    commence pas par `glTF` est refusé d'emblée (« not a binary glTF (.glb) ») : c'est
    ce qu'on obtiendrait d'un serveur qui renvoie sa page HTML pour un fichier absent.
  - Aucune ressource GPU : `assets` reste testable sans fenêtre. Allocation au
    chargement (vecteurs du maillage), jamais pendant une frame.
- `g2t/core/asset_id.hpp` (déplacé de `assets` vers `core` en C06), `catalog.hpp` (T3) : le catalogue et ses identifiants.

  ```cpp
  constexpr AssetId kAirliner = asset_id("plane.airliner"); // calculé à la compilation
  auto catalog = assets::Catalog::parse(json_text, "catalog.json");          // std::expected<Catalog, Error>
  if (!catalog) log::error("{}", catalog.error().message);
  const assets::Entry* plane = catalog->find(kAirliner);                    // nullptr si absent ; n'alloue pas
  plane->category;        // Category::Plane / Building / Obstacle / Scenery ; name(category) → "plane"
  plane->essential;       // chargé avant le premier écran
  for (const assets::Model& model : plane->variants) {
      model.file;         // "models/plane.glb", relatif à la racine des assets
      model.silhouette;   // nom de sa silhouette dans catalog->silhouettes()
      model.bounds;       // Box mesurée par les outils
      model.collision;    // std::vector<Box> : [bounds], sauf si le catalogue les règle (C06)
      model.triangles;
  }
  catalog->entries();     // std::span<const Entry>, dans l'ordre du fichier
  ```

  - **`AssetId`** : hachage FNV-1a 32 bits du nom (`u32`, comparaisons entières,
    `constexpr`). 0 veut dire « aucun ». Deux noms de même hachage sont refusés au
    chargement (« rename one of them ») : la collision ne peut pas passer inaperçue.
  - **Format de `catalog.json`** (version 2 depuis C06, écrit par `tools/assets` en T4) :

    ```json
    {
      "version": 2,
      "silhouettes": "models/silhouettes.glb",
      "assets": [
        {
          "id": "building.mid",
          "category": "building",
          "essential": true,
          "variants": [
            {
              "file": "models/building-mid-a.glb",
              "silhouette": "building.mid.a",
              "bounds": { "min": [-10, 0, -10], "max": [10, 40, 10] },
              "collision": [{ "min": [-9, 0, -9], "max": [9, 38, 9] }],
              "triangles": 120
            }
          ]
        }
      ]
    }
    ```

    | Champ | Règle |
    |---|---|
    | `version` | obligatoire, `2` (C06 ; `1` avait une seule boîte de collision) |
    | `silhouettes` | obligatoire : le fichier unique des silhouettes |
    | `assets` | tableau non vide d'entrées |
    | `id` | obligatoire, unique ; minuscules et chiffres séparés par `.` `-` `_` |
    | `category` | obligatoire : `plane`, `building`, `obstacle` ou `scenery` |
    | `essential` | facultatif, `false` par défaut |
    | `on_demand` | facultatif (C15), `false` par défaut : jamais téléchargé de lui-même, seulement quand le jeu le demande (`Library::request`) ; jamais avec `essential` |
    | `biomes` | facultatif (C16) : biomes du modèle, `["cimes"]`, ou `["*"]` pour tous (défaut) ; pas encore utilisé au chargement (`Entry::biomes`) ; `tools/assets` l'écrit toujours |
    | `variants` | tableau non vide de modèles interchangeables (une seule variante pour l'avion) |
    | `file` | obligatoire : chemin relatif `.glb`, avec `/`, sans `..` ni chemin absolu |
    | `silhouette` | obligatoire : nom de la silhouette dans le fichier des silhouettes |
    | `bounds` | obligatoire : boîte mesurée, `min` ≤ `max` |
    | `collision` | facultatif : liste de 1 à 8 boîtes de collision réglées à la main (C06) ; sinon `[bounds]` |
    | `triangles` | obligatoire : entier ≥ 1, pour le journal avant même le chargement |

    Tout champ inconnu est une erreur (une faute de frappe comme `colision` ne passe
    pas en silence). Chemins de fichiers relatifs à la racine des assets
    (`platform::default_asset_root()`).
  - **Erreurs** : une ligne, fichier puis entrée puis champ :
    `catalog.json: assets[1] "building.tall": category: unknown category "skyscraper" (expected plane, building, obstacle or scenery)` ;
    syntaxe : `catalog.json:3:14: invalid JSON (unexpected character)`.
  - Lecture avec yyjson ; catalogues de test dans `tests/data/catalog/`.
- `load_glb_parts` (T4, `g2t/assets/gltf.hpp`) : comme `load_glb`, mais un
  `NamedMesh{name, mesh}` par nœud racine de la scène (avec ses enfants), dans l'ordre
  du fichier. Chaque nœud racine doit avoir un nom et des triangles. Sert au fichier
  des silhouettes. `EXT_texture_webp` est désormais accepté (les textures sont
  ignorées) : la tour temporaire se charge.
- **Pipeline** (T4) :
  - `tools/assets/models.mjs` : la liste des modèles (`id`, `category`, `essential`,
    `builder` = fonction de `optimize-models.mjs` qui écrit le fichier, `file`, `size`
    = une dimension cible en mètres : `{ length: 48 }`, `{ height: 150 }`,
    `{ width: … }`). C22 l'étendra (paramètres, variantes, budgets).
  - `tools/assets/scale.mjs`, `fitModel(io, path, size)` (T4b) : met un fichier à
    l'échelle commune (mètres, base centrée à l'origine, avant vers +z). Ne touche que
    les transformations des nœuds racine : géométrie, quantification et compression
    restent celles du constructeur. Appelée pour chaque modèle de la liste après sa
    construction, et par `just plane`. Pas de rotation : le constructeur doit déjà
    tourner l'avant vers +z (c'est le cas de l'avion, nez à +z dans les coordonnées de
    sa source). Résultat : avion 46,4 × 15,5 × 48,0 m, tour temporaire
    22,9 × 150,0 × 22,9 m.
  - `tools/assets/catalog.mjs` : après les modèles, relit chaque fichier produit comme
    le jeu (transformations des nœuds, quantification) et écrit
    `assets/models/silhouettes.glb` et `assets/catalog.json` (une variante par
    identifiant pour l'instant). Boîtes arrondies **vers l'extérieur** au millième.
  - **Silhouettes** : une boîte (12 triangles) aux dimensions `bounds` du modèle, dans
    les coordonnées du modèle, de sa **couleur moyenne** (couleurs de sommets pondérées
    par l'aire des triangles ; sans couleurs de sommets, couleur de base du matériau ;
    matériau texturé : gris neutre 0,5, la texture n'est pas moyennée). Chaque boîte est
    un **nœud racine nommé** comme le champ `silhouette` du catalogue (aujourd'hui
    l'identifiant : `plane.airliner`, `building.tall`) ; le jeu la retrouve par
    `load_glb_parts` et son nom. Quantifiées et compressées comme les modèles.
  - `tests/assets/pipeline_tests.cpp` : le catalogue produit passe `Catalog::parse`,
    chaque silhouette nommée existe (boîte aux bonnes dimensions), chaque modèle a les
    triangles et la boîte annoncés.
- `g2t/assets/library.hpp` (T5) : chargement au démarrage.

  ```cpp
  platform::FileLoader files;
  assets::Library      library{files};        // demande catalog.json tout de suite
  // à chaque frame :
  files.update();
  library.update(now);
  library.startup_state();                    // Loading, Ready ou Failed
  library.startup_progress();                 // [0, 1] : 5 % catalogue, puis octets (ou nombre de fichiers tant que les tailles sont inconnues)
  library.error().message;                    // si Failed : « cannot read an essential file: /greg/assets/models/plane.glb: not found (HTTP 404) »
  library.model(kAirliner);                   // const Mesh*, nul tant qu'il n'est pas prêt
  library.silhouette(kAirliner);              // const Mesh*, dès que le démarrage est prêt
  library.state(id, variant);                 // Absent, Loading, Ready, Failed
  library.log_catalog();                      // une ligne par modèle : triangles, taille en mètres, état
  ```

  - Ordre : le catalogue, puis en parallèle les silhouettes et chaque variante des
    entrées `essential`. Les autres restent `Absent` (T6). Le premier échec arrête le
    démarrage et est journalisé.
  - Journal : une ligne par fichier lu (taille, pourcentage), puis
    `assets: startup ready in 0.02 s: 3 files, 53.3 KB`.
- **Streaming** (T6, `g2t/assets/library.hpp`) : dès que le démarrage est prêt, tous
  les modèles non indispensables partent dans une file, à la priorité de fond (0).

  ```cpp
  assets::Library library{files, "catalog.json", /*max_downloads=*/2};
  library.request(asset_id("building.tall"), 10); // plus tôt : priorité plus haute (possible dès le catalogue lu)
  library.request(id, -5);                         // plus tard, tant qu'il attend dans la file
  library.state(id);                               // Absent, Loading (en file ou en cours), Ready, Failed
  library.model(id);                               // nul tant qu'il n'est pas Ready : afficher silhouette(id)
  library.downloads_in_flight(); library.queued_count();
  ```

  - Priorité plus haute d'abord, à égalité premier demandé premier servi ; au plus
    `max_downloads` téléchargements simultanés (2 par défaut). Un modèle en cours, prêt
    ou en échec n'est plus touché par `request`.
  - Échec (fichier absent, `.glb` invalide) : `Failed`, la silhouette reste,
    `[warn] assets: <id> failed, silhouette kept: …` ; jamais réessayé, la partie
    continue.
  - Journal : `assets: streaming N models in the background, 2 at a time`, puis
    `assets: building.tall streamed: models/tower.glb (6.1 KB, 58 triangles), 0.57 s after startup`.
  - Mémoire : la file (`assets::StreamQueue`, `g2t/assets/stream_queue.hpp`, logique
    pure) est allouée une fois à la lecture du catalogue ; une frame sans arrivée
    n'alloue rien (testé). Un modèle alloue à son arrivée (octets, maillage).
- **Réseau simulé en natif** (T6, `g2t/platform/file.hpp`) :
  `FileLoader::simulate_network({.latency = 0.4, .bytes_per_second = 40 * 1024})`, ou par
  l'environnement : `G2T_NETWORK_LATENCY_MS=800 G2T_NETWORK_KBPS=20 just dev`
  (`platform::simulated_network_from_environment()`, appliqué par `app/main.cpp`).
  Chaque fichier attend la latence (une erreur aussi), puis arrive au débit donné avec
  sa progression. Sans effet sur le web : utiliser le bridage des outils du navigateur.
- `g2t/platform/loading_screen.hpp` (T5) : `platform::LoadingScreen` (un par jeu),
  `show_progress(f)`, `hide()`, `show_error(message)`. Seul un changement (au pour cent
  près) passe au JS, et plus rien une fois l'écran fermé. Natif : sans effet. Web :
  événements `g2t:loading`, `g2t:ready`, `g2t:error` sur `window` (voir `AGENT.md` §8).
- `app/main.cpp` : `Game` possède `FileLoader`, `Library` et `LoadingScreen` ; le labo
  ne s'affiche qu'une fois le démarrage prêt (fond seul avant). La sonde `kLogFiles`
  est supprimée.

## Tâches

- [x] T1 — **Lecture de fichiers asynchrone** dans `platform` : demande d'un fichier,
  progression, résultat ou erreur ; disque en natif, `fetch` sur le web (chemins
  relatifs à la base `/greg/`). *(critère : tests natifs ; un fichier lu et journalisé
  en natif et sur le web, une erreur claire pour un fichier absent)*
- [x] T2 — **Module `assets` et lecture glTF** : cgltf et meshoptimizer ajoutés,
  `.glb` → maillage CPU (positions, normales, couleurs, indices), boîte englobante,
  compression et quantification décodées. *(critère : tests sur `plane.glb` et sur un
  petit fichier de test ; aucune fuite sous ASan)*
- [x] T3 — **Catalogue** : format JSON, `AssetId`, catégories, indispensable ou non,
  silhouette associée, dimensions de collision (boîte mesurée par défaut, ajustable),
  variantes ; validation au chargement.
  *(critère : tests, dont un catalogue invalide refusé avec un message lisible)*
- [x] ⏸ **Pause : feu vert de l'utilisateur avant T4** (périmètre de T4 révisé le
  2026-12-06).
- [x] T4 — **Catalogue et silhouettes produits par le pipeline** : une petite liste des
  modèles dans `tools/assets/` (identifiant, catégorie, indispensable, modèle produit),
  que C22 étendra. `just assets` produit, en plus des modèles actuels, le fichier
  unique des silhouettes (une boîte de la couleur moyenne du modèle) et
  `assets/catalog.json`, avec les boîtes et triangles mesurés. Contenu :
  `plane.airliner` (indispensable) et `building.tall` = la tour actuelle, **temporaire**
  (non indispensable, pour exercer le streaming). Aucun nouveau modèle.
  *(critère : même entrée, mêmes octets ; le catalogue produit passe la validation de
  `Catalog::parse` dans un test ; tailles et triangles journalisés)*
- [x] T4b — **Échelle commune** : étape du pipeline qui met chaque modèle à la taille
  donnée dans la liste (une dimension cible : longueur, hauteur…) et le recentre selon
  la règle des Décisions. Avion : environ 48 m de long ; tour temporaire : environ
  150 m de haut. *(critère : catalogue en mètres, boîtes centrées en x et z et posées
  sur y = 0, vérifiées par le test du pipeline ; mêmes octets à chaque génération)*
- [x] T5 — **Chargement au démarrage** : le catalogue, les silhouettes et les modèles
  indispensables sont chargés avant le premier écran. La progression est envoyée à
  l'écran de chargement du navigateur (pont web) et journalisée en natif. Un message
  clair s'affiche si un fichier indispensable manque. *(critère : barre de progression
  réelle sur téléphone ; démarrage natif sans erreur)*
- [x] T6 — **Streaming en arrière-plan** : file de chargement par priorité, demande et
  changement de priorité par identifiant, états des modèles, téléchargements
  simultanés limités, échec sans plantage. Une latence simulée en natif permet de
  vérifier le comportement sans réseau lent. *(critère : tests de la file (ordre,
  priorités, échecs) ; dans la console, les modèles non indispensables arrivent après
  le démarrage, sur ordinateur et sur téléphone)*
- [x] T7 — **Documentation** : « Interfaces », `AGENT.md` (§1 état du dépôt, §4
  graphe, §5 « Réutiliser avant d'écrire », §7 assets), crédits CC-BY mis à jour si une
  source disparaît.

## Critères de fin

- L'écran de chargement montre une progression réelle, sur ordinateur et sur
  téléphone, et le jeu démarre sans attendre les modèles non indispensables.
- Les autres modèles arrivent ensuite en arrière-plan ; chaque modèle a sa silhouette
  disponible dès le départ.
- La console liste les modèles chargés, avec leurs triangles et leurs dimensions.
- Le catalogue et les silhouettes sont produits par `just assets`. La tour y figure
  encore, marquée temporaire : son remplacement et sa suppression sont un critère de
  fin de C22.
- `just test` passe.

## Risques et questions ouvertes

- **Taille du téléchargement sur mobile** : à mesurer en T5 (cible : quelques dizaines
  de Ko pour les indispensables).
- **Streaming encore peu sollicité en J1** : avec peu de modèles, tout arrivera presque
  aussitôt. La latence simulée (T6) sert à vérifier que ça tient quand le monde
  grandira.
- **Historique git** : supprimer la tour du dépôt (C22) ne l'efface pas de l'historique.
  Le réécrire n'est pas prévu ; à décider avec l'utilisateur avant toute publication
  du dépôt.
- **Crédits** : l'avion actuel est dérivé d'un modèle Sketchfab sous CC-BY (crédité dans
  la coque web). Si l'avion devient entièrement généré, l'attribution pourra être
  revue.

## Journal

- 2026-12-06 — Fiche rédigée, en attente de validation.
- 2026-12-06 — Choix 1, 2, 4 et 5 validés par l'utilisateur. Choix 3 remplacé à sa
  demande : indispensables au démarrage, le reste en streaming, avec une silhouette
  par modèle chargée d'emblée.
- 2026-12-06 — Fiche validée, lancement de T1–T3.
- 2026-12-06 — T1 à T3 faits. `platform::FileLoader` (disque en natif, `emscripten_fetch`
  sur le web), module `assets` (`load_glb` avec cgltf + meshoptimizer, `Box` dans
  `core`), catalogue JSON (`Catalog`, `AssetId`, yyjson). Tests natifs, LeakSanitizer
  désormais actif dans `just test` (macOS le laisse éteint par défaut). Reste : pause ⏸
  (liste et style des premiers modèles), puis T4–T7. À confirmer : yyjson (Décisions).
  Pièges :
  - la quantification de gltf-transform met l'échelle et la position du modèle dans le
    **nœud** : sans appliquer les transformations des nœuds, l'avion tient dans un cube
    de ±1 ;
  - le web n'a pu être vérifié qu'à la compilation : Vite ne sert pas encore `assets/`
    sous `/greg/assets/` (T5). D'ici là, `kLogFiles` dans `app/main.cpp` montre sur le
    web un échec propre (HTTP 404)… ou, si le serveur renvoie sa page HTML pour un
    fichier absent, un « succès » de quelques Ko : `load_glb` le refuse alors
    (« not a binary glTF »), à garder en tête en T5 ;
  - cgltf 1.15 ne connaît pas le filtre `COLOR` de meshopt (KHR_meshopt_compression) :
    si les outils l'emploient un jour, il faudra une version plus récente ;
  - `-Wmissing-designated-field-initializers` et clang-tidy
    (`readability-redundant-member-init`) se contredisent sur un membre initialisé à
    vide : `{}` plus un `NOLINT` (voir `tests/assets/catalog_tests.cpp`).
- 2026-12-06 — Périmètre révisé avec l'utilisateur : la création de modèles devient un
  chantier dédié, C22 (atelier de modèles, brouillon). T4 ne produit plus que le
  catalogue et les silhouettes des modèles existants ; la tour reste temporairement
  (`building.tall`) jusqu'à C22. C02 est terminé avant C22. T4 attend le feu vert de
  l'utilisateur. Toujours à confirmer : yyjson, format du catalogue (variantes,
  collision par variante, `triangles` obligatoire, silhouette désignée par son nom),
  racine native des assets (noté en §7 de la roadmap, paquet natif).
- 2026-12-06 — Décisions validées par l'utilisateur : yyjson, format du catalogue,
  racine native des assets. Feu vert pour T4 (périmètre révisé).
- 2026-12-06 — T4 fait. `tools/assets/models.mjs` (liste des modèles) et
  `tools/assets/catalog.mjs` : `just assets` produit en plus `models/silhouettes.glb`
  (2 boîtes, 24 triangles, 3,3 Ko) et `catalog.json` (0,8 Ko) ; deux passes donnent
  les mêmes octets, `plane.glb` et `tower.glb` inchangés. Catalogue : `plane.airliner`
  (indispensable, 5626 triangles) et `building.tall` (tour temporaire, 58 triangles,
  non indispensable). `load_glb_parts` ajouté, `EXT_texture_webp` accepté. Reste :
  T5–T7. Pièges : la tour exige `EXT_texture_webp`, que `load_glb` refusait ; les
  silhouettes sont quantifiées ensemble, donc à environ une unité près sur la tour
  (41 422 unités de haut dans ses unités d'origine).
- 2026-12-06 — Validés par l'utilisateur : modèles texturés tolérés (textures
  ignorées), silhouette gris neutre pour un modèle texturé. Ajout de T4b (échelle
  commune en mètres) avant T5. Textures affichées : notées pour C16.
- 2026-12-06 — T4b fait : `tools/assets/scale.mjs` met chaque modèle à l'échelle commune
  (taille cible dans `models.mjs`), catalogue et silhouettes en mètres, test du pipeline
  sur les boîtes centrées et posées sur y = 0, mêmes octets d'une passe à l'autre.
  L'avion avait déjà le nez vers +z : pas de rotation. Rien dans `game/` ne dépendait
  des anciennes coordonnées ; seul le test de `plane.glb` a changé. `just plane`
  applique aussi l'échelle commune.
- 2026-12-06 — T5 fait. `assets::Library` (catalogue, puis silhouettes et modèles
  indispensables), `platform::LoadingScreen` et ses événements web, barre de progression
  dans la coque, greffon Vite qui sert `assets/` sous `/greg/assets/` (vrai 404) et le
  copie dans `dist/`. Vérifié dans Chrome sans écran (protocole de débogage) : en dev,
  les trois fichiers arrivent, l'écran se retire ; `plane.glb` retiré, l'écran affiche
  « Impossible de charger le jeu. » et le message 404. Indispensables : 53,3 Ko
  (catalogue 0,8, silhouettes 3,1, avion 49,4), dans la cible. Reste : T6, T7, et le
  test de la barre sur téléphone par l'utilisateur. Pièges et constats :
  - le `.wasm` de release passe d'environ 440 à 675 Ko (cgltf, meshoptimizer, yyjson) :
    bien plus lourd que les assets indispensables, et la barre ne le couvre pas ;
  - sur un réseau local, les 53 Ko arrivent presque d'un coup : la barre peut sauter de
    5 % à 100 % ; la latence simulée de T6 la rendra visible en natif ;
  - `@types/node` ajouté à `web/` pour le greffon de `vite.config.ts` (vérifié par
    `tsc`) ;
  - `EM_JS_DEPS(…, "$UTF8ToString")` est nécessaire pour qu'un `EM_JS` lise une chaîne C.
- 2026-12-06 — T5 vérifié par l'utilisateur : chargement correct sur téléphone et sur
  ordinateur avec une connexion bridée (« 3G »), le labo s'affiche ensuite. Hausse du
  `.wasm` acceptée pour l'instant (notée en §7 de la roadmap pour C20).
- 2026-12-06 — T6 fait. `assets::StreamQueue` (priorités, ordre d'arrivée, limite de
  téléchargements), streaming dans `Library` (`request`, états, échec sans plantage,
  silhouette gardée), réseau simulé natif (`SimulatedNetwork`, variables
  `G2T_NETWORK_LATENCY_MS` / `G2T_NETWORK_KBPS`). Tests : file (ordre, priorités,
  changement de priorité, limite, pas d'allocation), streaming sur un catalogue de test
  (`tests/data/streaming/` : priorités, deux échecs), frames sans allocation, réseau
  simulé. Vérifié : en natif avec `G2T_NETWORK_LATENCY_MS=400 G2T_NETWORK_KBPS=40`,
  `building.tall` arrive 0,57 s après le démarrage ; sur le web (Chrome sans écran),
  la ligne `building.tall streamed` suit `startup ready`. Piège : `tests/data/streaming/`
  contient des copies de `tower.glb` et `silhouettes.glb` ; seuls les noms des
  silhouettes comptent, rien à régénérer quand les vrais changent.
- 2026-12-06 — T7 fait : « Interfaces » complète (fichiers, assets, catalogue,
  pipeline, chargement, streaming, réseau simulé), `AGENT.md` (§1 modules, §4 graphe
  `assets → core, platform`, §5 tableau, §7 assets : échelle commune, `Library`, tour
  temporaire, §8 coque), `README.md`. Crédits CC-BY inchangés : la source de l'avion
  (`assets-src/models/boeing767`) et la tour sont toujours là ; la source de la tour
  n'a pas de licence documentée (déjà signalé dans `README.md`), elle disparaîtra avec
  C22. Toutes les tâches sont faites ; le chantier reste « En cours » jusqu'à la
  validation de l'utilisateur. **À vérifier par l'utilisateur pour clore C02** :
  1. `just dev` : la console liste le catalogue (identifiant, triangles, mètres), puis
     `building.tall streamed` après `startup ready` ;
  2. `G2T_NETWORK_LATENCY_MS=800 G2T_NETWORK_KBPS=20 just dev` : le démarrage prend
     quelques secondes (pourcentages par fichier), puis la tour arrive nettement après ;
  3. `just web` sur téléphone, réseau bridé : barre de progression réelle, puis dans la
     console distante `building.tall streamed` après `startup ready` ;
  4. `just assets` deux fois : `git status` ne montre aucun changement ; ouvrir
     `assets/models/plane.glb`, `tower.glb` et `silhouettes.glb` dans une visionneuse
     glTF (mètres, base à l'origine, avion de 48 m nez vers +z) ;
  5. relire les décisions et le format du catalogue dans cette fiche, puis passer C02 à
     « Terminé » (fiche et §4 de la roadmap).
- 2026-12-06 — Validé par l'utilisateur : latence simulée en natif (la tour arrive
  1,13 s après le démarrage) et chargement en ligne vérifiés. Chantier terminé. Suite :
  C22 (atelier de modèles), qui remplace la tour temporaire.
