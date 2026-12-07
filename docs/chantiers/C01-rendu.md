# C01 — Rendu 3D et scène

| Statut | Jalon(s) | Dépend de |
|---|---|---|
| Terminé | J1 | C02, C04, C21, C22 (livrés) |

## Objectif

Faire apparaître **le monde en 3D dans le jeu** : les modèles de l'atelier (C22),
éclairés, avec un brouillard qui fond l'horizon dans le ciel, vus par une caméra
placée derrière l'avion, en natif comme dans le navigateur (WebGPU et WebGL2), sur
ordinateur et sur téléphone.

Quand le chantier est fini :
- `just dev` et `just web` ouvrent une **scène de démonstration** : l'avion vole au
  milieu de la grille 3 couloirs × 3 altitudes (dimensions validées en C22), des
  immeubles, obstacles et éléments de décor défilent devant lui et sur les côtés, et
  les flèches ou les swipes le déplacent de case en case, en douceur ;
- les couleurs, la lumière et les échelles ressemblent à la galerie (`just gallery`) ;
- l'image reste fluide sur téléphone avec des centaines d'objets à l'écran ;
- le labo d'animation (carrés 2D) a disparu.

La scène de démonstration est **provisoire** : le vrai pilotage arrive avec C05, les
règles avec C06, le monde généré avec C07. C01 livre le **moteur de rendu** et une
scène pour le montrer et le juger.

## Périmètre

**Dans le périmètre :**
- envoi des maillages au GPU (sommets, indices) à partir des `assets::Mesh` chargés
  par `assets::Library`, au fur et à mesure qu'ils arrivent ;
- un **shader « faces plates éclairées »** : couleur de sommet, soleil (lumière
  directionnelle), ambiance ciel/sol, brouillard de distance, correction gamma ;
  fonctionne sur tous les backends (natif, WebGPU, WebGL2) ;
- **instancing** : un seul appel de dessin par modèle, quel que soit le nombre de
  copies ;
- caméra perspective ; cadrage qui s'adapte au portrait, au paysage et à la zone sûre
  (C21) ;
- **liste de rendu** reconstruite à chaque frame à partir de l'état de la simulation
  interpolé (`StateBlend`, C04), sans allocation ;
- un modèle pas encore chargé est remplacé par sa silhouette, puis le vrai modèle
  prend sa place à son arrivée ;
- un **ciel provisoire** (dégradé simple) et un sol uni ;
- précision sur les longues distances (voir décision 7) ;
- la scène de démonstration, et la suppression du labo d'animation
  (`sim::AnimationLab`, `view::AnimationLabView`, `quads.glsl`) ;
- les dimensions de la grille passées en C++ (`sim`), à l'identique de
  `tools/assets/lanes.mjs` ;
- un comptage simple (appels de dessin, objets, triangles) écrit dans le journal du
  jeu, pour suivre la performance.

**Hors périmètre** (et chantier qui s'en charge) :
- le pilotage de l'avion (roulis, tangage, vitesse croissante), la caméra qui suit
  avec retard et ses effets (C05) ;
- les collisions et les règles (C06) ;
- la génération du monde par tronçons, le décor procédural, le recyclage (C07) ;
- les vrais ciels, nuages, ombres, palettes par biome, textures (C16) ;
- les effets (traînées, secousses, particules) (C18) ;
- l'interface et le HUD (C12) ;
- les réglages en direct et l'affichage des statistiques à l'écran (C19) ;
- les profils de qualité (résolution, distance d'affichage) et la mesure fine sur
  téléphone (C20) ;
- plusieurs niveaux de détail par modèle (roadmap §7).

## Décisions de conception

Validées par l'utilisateur le 2026-12-06 (toutes), avec les précisions 11 et 12.

1. **Lumière simple et douce** : un soleil un peu de biais, plus une ambiance qui
   vient du ciel (dessus clair) et du sol (dessous plus sombre). C'est peu coûteux et
   suffisant pour faire ressortir les faces plates du style low-poly ; c'est aussi
   proche de la galerie.
2. **Brouillard qui fond l'horizon dans le ciel** : les objets lointains prennent
   peu à peu la couleur du ciel. Cela cache l'apparition des objets au loin, donne de
   la profondeur, et limite ce qu'il faut dessiner (bon pour le téléphone).
3. **Ciel provisoire en dégradé** (bleu pâle à l'horizon, plus soutenu en haut) : de
   quoi juger la scène ; les vrais ciels viennent avec C16.
4. **Pas d'ombres pour l'instant** : elles coûtent cher sur téléphone ; « ombres
   simples » est prévu en C16.
5. **Anticrénelage 4×** (bords lisses) activé partout : sans lui, les arêtes des
   modèles low-poly scintillent. Réglable plus tard par profil de qualité (C20).
6. **Le moteur de rendu (`gfx`) ne connaît pas le jeu** : il dessine des maillages,
   des copies, une caméra et une lumière. C'est `view` qui traduit l'état du jeu en
   liste de choses à dessiner. Cela respecte les règles de dépendance d'`AGENT.md` et
   garde `gfx` réutilisable (interface C12, effets C18).
7. **Longues distances** : l'avion vole des dizaines de kilomètres ; loin de
   l'origine, les nombres à virgule (`f32`) perdent en précision et l'image tremble.
   C01 dessine **par rapport à la caméra** (tout est placé relativement à elle avant
   l'envoi au GPU) et le prouve avec un test à 100 km. Le recentrage du monde côté
   simulation se fait avec la génération par tronçons (C07), qui recycle déjà les
   tronçons.
8. **Une seule source pour la grille** : les dimensions validées en C22 restent dans
   `tools/assets/lanes.mjs` ; C01 les recopie dans un en-tête C++ de `sim`, et un test
   vérifie que les deux sont identiques. C05 et C08 s'en serviront.
9. **Scène de démonstration provisoire** : obstacles et décor posés selon un motif
   simple qui se répète (pas de génération, c'est C07), avec les dimensions de la
   grille, pour voir les échelles comme dans la vue couloirs, mais en jeu et en
   mouvement. Elle remplace le labo et sera remplacée à son tour par C05 et C07.
10. **Le labo d'animation disparaît** : ses carrés 2D ne servent plus ; les outils
    qu'il montrait (`anim`, `input`) restent, avec leurs tests.

11. **Lumière : une base propre ici, la lumière soignée en C16** (demandé par
    l'utilisateur, qui ne veut pas d'une lumière bâclée). C01 ne fait qu'un éclairage
    simple, mais sur des fondations justes : calculs en espace linéaire, sortie sRGB
    correcte, paramètres de lumière regroupés en données (soleil, ambiance, brouillard)
    et passés au shader d'un bloc, pensés pour s'étendre sans tout refaire (ombres,
    lumière par biome, lumière de contour, réglage de l'exposition). La lumière
    complète et réglée est une partie explicite de C16, qui habille les biomes : la
    lumière y dépend de chaque biome.
12. **Standards de qualité d'un moteur de jeu** (demandé par l'utilisateur : « ça
    devient sérieux »). Voir la section « Exigences de qualité » ci-dessous ; elles
    s'ajoutent à `AGENT.md` §7.

13. **Rapport de pixels plafonné à 2 sur le web** dès C01 (validé le 2026-12-06, note
    de conception §10) : un seul réglage nommé, facile à passer à ×3 ; le réglage par
    profil de qualité reste à C20.
14. **Conversion sRGB dans le shader sur les trois backends** (validé le 2026-12-06) :
    swapchain jamais sRGB (`srgb = false` explicite, vérifié par une assertion), même
    image partout.
15. **`Vec3d`, `Sphere` et `Frustum` dans `core`, la scène de démonstration dans `sim`**
    (validé le 2026-12-06).
16. **Départ réglable provisoire** (validé le 2026-12-07) : `--start-km` en natif,
    `?start_km` dans le navigateur, borné de 0 à 100 000 km ; disparaît ou évolue avec
    `DemoFlight` (C05/C07).

## Exigences de qualité

Le rendu est la base de tout ce qui suit : il doit suivre les pratiques reconnues des
moteurs de jeu, pas seulement « marcher ».

- **Conception avant le code** : T0 produit une courte note de conception
  (architecture, flux d'une frame, formats des données GPU, budgets), relue par le
  chef de projet avant T1.
- **Couleurs justes** : couleurs de sommets et palette en linéaire, lumière calculée
  en linéaire, conversion sRGB une seule fois en sortie (pas de double gamma), quel
  que soit le backend.
- **Profondeur** : plans proche et lointain choisis pour la précision (pas de
  scintillement entre faces proches), faces arrière éliminées (culling).
- **Pas de travail inutile** : objets hors du champ de la caméra non envoyés
  (frustum culling, testé), regroupement par modèle et par pipeline, données de
  frame envoyées en un bloc par frame, aucun changement d'état superflu.
- **Mémoire maîtrisée** : aucune allocation pendant une frame ; tampons GPU de
  capacité fixe, dimensionnés au chargement, avec un dépassement signalé clairement
  (assertion ou journal), jamais silencieux ; ressources GPU détenues en RAII
  (`gfx::Resource`).
- **Robustesse** : redimensionnement de la fenêtre, rotation du téléphone, onglet
  caché puis revenu, rapport de pixels de l'écran ; aucune erreur ni avertissement
  de la validation WebGPU dans la console du navigateur.
- **Mesurable** : appels de dessin, objets, triangles et temps de frame comptés ;
  budget visé : quelques dizaines d'appels de dessin, 60 images/s sur un téléphone
  récent.
- **Testé sans GPU** tout ce qui peut l'être : matrices, culling, regroupement, liste
  de rendu, cache des modèles.
- **Lisible** : `gfx` générique et documenté, sans rien du jeu ; un shader commenté
  (ce que fait chaque terme de lumière).

## Interfaces

Conception détaillée : [C01-conception.md](C01-conception.md).

### `core` (T1)

- `Vec3d` (`g2t/core/math/vec3d.hpp`) : position du monde en `f64`. `relative_to(point,
  camera)` donne l'écart en `f32` (soustraction en double) : **tout ce qui va au GPU
  passe par là**, la caméra du GPU est toujours à l'origine.
- `Sphere`, `bounding_sphere(Box)` ; `Frustum::from(view_projection, ClipDepth)`,
  `intersects(frustum, sphere)` (conservatif).
- `Mat4::perspective(…, ClipDepth, Vec2 lens_shift = {})` : décalage optique en
  coordonnées normalisées (cadrage dans la zone sûre).

### `platform` (T1)

- `WindowConfig::sample_count` (4 par défaut), `WindowConfig::max_pixel_ratio`
  (2 par défaut, web seulement, décision 13). La swapchain n'est jamais sRGB.

### `gfx` (T1)

```cpp
gfx::Device device;                          // clip_depth(), begin_frame(couleur linéaire)
gfx::MeshStore meshes(256);
const gfx::MeshId id = meshes.add({.vertices = …, .indices = …, .bounds = box, .label = "plane"});
gfx::DrawList list(4096, 256);               // capacités fixes
gfx::SceneRenderer renderer(device, list.max_instances());

gfx::FrameParams frame{.camera = {.forward = …, .aspect = a, .z_far = fog.end}, .fog = fog};
list.begin(Frustum::from(frame.camera.view_projection(device.clip_depth()), device.clip_depth()));
list.add(id, meshes.info(id).sphere, {.position = relative_to(world, camera), .rotation = q});
list.finish();
device.begin_frame(frame.sky.horizon);
renderer.draw(frame, list, meshes);          // copies envoyées en un bloc, un appel par maillage, puis le ciel
device.end_frame();
```

- Couleurs : `gfx::Color` linéaire ; `gfx::srgb(0xRRGGBB)` pour une couleur choisie à
  l'œil ; la conversion sRGB n'a lieu qu'en fin de shader (`encode_output`).
- `Lighting` (soleil, ambiance ciel/sol, exposition), `Sky` (horizon, zénith,
  dégradé), `Fog` (début, fin = plan lointain) : données simples, un bloc de shader.
- `DrawList::stats()` (soumis, coupés, refusés, dessinés, lots) et
  `SceneRenderer::counters()` (appels de dessin, copies, triangles).

### `view` (T2)

```cpp
gfx::MeshStore      meshes(256);
view::StoreUploader uploader(meshes);
view::ModelCache    models(uploader);
models.update(library);                      // chaque frame : silhouettes au démarrage, puis ≤ 2 modèles par frame
const view::ModelRef ref = models.find(asset_id("building.mid"), variant); // {mesh, bounds, is_silhouette}
list.add(ref.mesh, ref.bounds, transform);   // kNoMesh (id inconnu) : ignoré

view::RenderStatsLog stats;                  // toutes les 5 s au journal
stats.record(list.stats(), renderer.counters(), frame_time, now);
```

- La liste de rendu elle-même est `gfx::DrawList` (sans allocation, regroupée par
  maillage, voir T1). `ModelCache` envoie à travers une interface (`MeshUploader`) :
  testé sans GPU avec un envoyeur factice.

### `sim` (T3)

- `g2t/sim/lanes.hpp` : `sim::kLanes` (`lane_spacing` 56, `altitude_spacing` 18,
  `low_altitude` 14, `obstacle_spacing` 150), `lane_x(0..2)` (0 = gauche vu de derrière,
  +x), `altitude_y(0..2)`. Copie de `tools/assets/lanes.mjs`, vérifiée par
  `tools/assets/tests/lanes.test.mjs` (`just test`). Pour C05 et C08.
- **Provisoire** (`g2t/sim/demo_flight.hpp`, remplacé par C05/C07) :
  `State::flight` (`sim::DemoFlight` : `distance` en `f64` le long de +z à 70 m/s,
  `lane`, `altitude`, déplacés d'une case par ordre) ; `for_each_demo_object(de, à,
  visite)` : motif répétitif du décor par blocs de 30 m (`DemoKind`, position `Vec3d`,
  lacet). `AnimationLab` et `GridDemo` sont supprimés.

### `view` (T3)

```cpp
view::SceneView scene{device};               // possède MeshStore, ModelCache, DrawList, SceneRenderer
scene.update(library);                       // avant la passe
device.begin_frame(scene.clear_color());
scene.render(simulation, anim::StateBlend{clock.alpha()},
             {.aspect = a, .safe = platform::safe_rect(), .frame_time = dt, .now = now});
device.end_frame();
```

- `view::chase_camera(avion, aspect, zone_sûre, fin_du_brouillard)` → `{eye (Vec3d),
  gfx::Camera}` : derrière et au-dessus de l'avion (comme la vue couloirs de la
  galerie), suit la moitié de ses déplacements, champ vertical 50° (paysage) à 64°
  (portrait), recule tant que les trois couloirs ne tiennent pas dans la largeur de la
  zone sûre, centre optique au centre de la zone sûre. Provisoire, C05 la remplacera.
- La coque web accepte `?webgl2` dans l'URL pour forcer le build WebGL2.

### Longues distances (T4)

- **Preuve** : `tests/view/long_distance_tests.cpp` suit la chaîne du jeu (simulation →
  `StateBlend` → `chase_camera` → `relative_to`) à 0, 10, 100 et 1 000 km. Erreur des
  positions envoyées au GPU (avion et tout le décor visible) : ≤ 0,02 mm à toutes les
  distances ; d'une frame à l'autre (75 Hz contre 60 Hz de simulation) le décor avance
  d'exactement `70 m/s × dt` à 0,05 mm près, l'avion reste immobile devant la caméra.
  Le test vérifie aussi qu'un rendu en coordonnées du monde `f32` se verrait (≈ 6 mm
  d'erreur et 4 mm de saut à 100 km, 6 cm à 1 000 km) : il attraperait une régression.
- **Voir la scène loin de l'origine** (provisoire, comme `DemoFlight`) :
  `sim::Simulation(seed, DemoFlight start = {})` fait partir le vol où l'on veut.
  Option de lancement du jeu `--start-km=<km>` (0 à 100 000, lue par `app/main.cpp`,
  refusée avec un avertissement au journal sinon) : `just dev --start-km=100`,
  `just run native-release --start-km=100` ; dans le navigateur `?start_km=100`
  (`web/src/main.ts` la passe à `main()` par `arguments` d'Emscripten), cumulable avec
  `?webgl2`.
- Conventions d'axes (`g2t/core/math.hpp`) : le monde et les modèles regardent vers
  **+Z** (l'avion vole vers +Z, sa gauche est +X). `kForward` (−Z) et `kRight` (+X)
  restent les axes d'une **vue** (style OpenGL), ceux de `look_at` et
  `Quat::from_euler` ; l'avant de l'avion dans le monde est donc `-kForward`.

## Tâches

- [x] T0 — **Note de conception** (`docs/chantiers/C01-rendu.md`, section à ajouter,
  ou fichier à part) : modules et API, flux d'une frame, formats des sommets et des
  copies, blocs de paramètres du shader, culling, budgets, comment s'étendra la
  lumière (décision 11). *(critère : relue et acceptée par le chef de projet, écarts
  signalés à l'utilisateur)*
  → [`C01-conception.md`](C01-conception.md), acceptée le 2026-12-06.
- [x] T1 — **Dessin 3D de base** (`gfx`) : maillage envoyé au GPU, shader faces plates
  éclairées (soleil, ambiance, brouillard, gamma), dessin instancié, caméra
  perspective, tampon de profondeur et anticrénelage. *(critère : le shader compile
  pour natif, WebGPU et WebGL2 ; tests sans GPU des matrices de caméra et du
  rangement des copies)*
- [x] T2 — **Modèles et liste de rendu** (`view`) : cache GPU des modèles de la
  `Library` (silhouette puis vrai modèle), liste de rendu sans allocation, regroupée
  par modèle ; comptage appels de dessin, objets, triangles. *(critère : tests sans GPU
  du remplacement silhouette → modèle et du regroupement)*
- [x] T3 — **Scène de démonstration** : grille en C++ (`sim/lanes.hpp`, test de
  cohérence avec `lanes.mjs`), avion au centre, obstacles et décor qui défilent, sol,
  ciel en dégradé, caméra derrière l'avion adaptée au portrait et à la zone sûre,
  déplacement de case en case par les ordres existants, lissé avec `anim`. Le labo
  d'animation est supprimé. *(critère : `just dev`, `just web` (WebGPU et WebGL2)
  montrent la scène ; `just test` passe)*
- [x] ⏸ **Pause : validation par l'utilisateur** de la scène : lumière, brouillard,
  couleurs (comparées à la galerie), caméra, fluidité, sur ordinateur et téléphone.
- [x] T4 — **Ajustements et longues distances** : retours de l'utilisateur, rendu
  relatif à la caméra, scène de test à 100 km sans tremblement, mesure de la
  fluidité sur téléphone (images par seconde notées au journal). *(critère : pas de
  tremblement visible à 100 km ; quelques dizaines d'appels de dessin par frame au
  plus)*
  → Test à 100 et 1 000 km, scène visible par `--start-km` / `?start_km`, 17 appels de
  dessin à 100 km comme à l'origine. iPhone (Safari, WebGL2) : 59–60 images/s, 15 à 17
  appels de dessin, ~360 objets, ~120 k triangles.
- [x] T5 — **Documentation** : « Interfaces », `AGENT.md` (§1 état du dépôt, §5
  « Réutiliser avant d'écrire », §7 shaders), roadmap.

## Critères de fin

- La scène 3D s'affiche en natif et dans le navigateur (WebGPU et WebGL2), sur
  ordinateur et téléphone, fluide.
- Les modèles de l'atelier y apparaissent avec leurs couleurs, à la bonne échelle,
  sur la grille validée.
- L'avion change de case en douceur avec les flèches et les swipes.
- Le labo d'animation n'existe plus ; `just test` passe.

## Risques et questions ouvertes

- **Couleurs différentes de la galerie** : three.js et notre shader ne calculent pas
  la lumière tout à fait pareil ; on ajuste à la pause, et la palette au besoin.
- **WebGL2 et anticrénelage** : selon le navigateur, l'anticrénelage peut coûter cher
  sur certains téléphones ; à mesurer en T4, sinon désactivable (C20).
- **Scène de démonstration trop « finie »** : elle peut donner l'impression d'un jeu ;
  c'est voulu pour juger le rendu, mais son motif répétitif ne préjuge pas de C07.

## Journal

- 2026-12-06 — Fiche rédigée (Brouillon), en attente de validation par l'utilisateur.
- 2026-12-06 — Fiche validée par l'utilisateur (Planifié), tous les choix acceptés.
  Ajouts à sa demande : lumière sur des bases propres et soignée en C16 (décision 11),
  standards de qualité de moteur de jeu (décision 12, « Exigences de qualité »,
  tâche T0). À lancer dans une nouvelle conversation.
- 2026-12-06 — Chantier lancé (En cours) : T0, note de conception, en rédaction.
- 2026-12-06 — T0 : note de conception rédigée ([C01-conception.md](C01-conception.md)),
  en attente de relecture par le chef de projet avant T1. Vérifié dans sokol : pas de
  swapchain sRGB sur WebGL2 (conversion faite dans le shader partout), profondeur
  24 bits sur WebGL2 (pas de reversed-Z), écritures transientes interdites après le
  premier `bind` de la frame. Points à confirmer par l'utilisateur : note, §10.
- 2026-12-06 — T0 accepté par le chef de projet et l'utilisateur. Validés : rapport de
  pixels plafonné à 2 sur le web (décision 13), sRGB dans le shader partout (14),
  `Vec3d`/`Sphere`/`Frustum` dans `core` et démo dans `sim` (15). Suite : T1–T3.
- 2026-12-06 — **T1, T2, T3 faits** (11 commits). La scène de démonstration tourne en
  natif (Metal), WebGPU et WebGL2 : l'avion vole sur la grille, change de case en douceur
  (flèches, swipes) en s'inclinant, entre deux rues d'immeubles, d'arbres et d'obstacles
  qui défilent, sol (herbe et bande claire sous la grille), ciel en dégradé, brouillard
  qui fond l'horizon. Aucune erreur de validation WebGPU dans la console (Chrome).
  Relevé au journal (1280×720) : 60 images/s, 17 appels de dessin, ~415 objets dessinés
  (83 coupés), ~137 k triangles ; en portrait 390×844 : 17 appels, ~350 objets, ~118 k
  triangles. Le labo d'animation est supprimé (`anim`, `input` et leurs tests restent).
  **Reste** : la pause de validation, puis T4 (100 km, mesures téléphone) et T5.
  **Choix à confirmer par l'utilisateur** (pris en codant, à juger à la pause) :
  lumière et ciel repris de la galerie (ambiance ≈ 0,45, soleil 0,6 venant de
  l'avant-gauche, horizon `#DDE8F0`, zénith `#8DB4DE`) ; brouillard 450 → 1 400 m
  (la note disait ~1 200 m ; la galerie fait 700 → 1 600) ; caméra reprise de la vue
  couloirs de la galerie (120 m derrière, 30 m au-dessus) ; sol herbe `foliage` et bande
  `ground` sous la grille ; l'avion traverse les obstacles (pas de collisions avant
  C06) ; `GridDemo` remplacé par `DemoFlight` (mêmes règles de déplacement et de pause).
  **Pièges** : (1) `g2t/core/math.hpp` dit que l'avion vole vers −Z (`kForward`), alors
  que les modèles et `lanes.mjs` volent vers +Z : le jeu suit +Z (modèles, grille), à
  harmoniser (commentaire de `core`, sans effet sur le code) ; (2) en Wasm,
  `difference_type` est `long` 32 bits : `begin() + u32` casse `-Wsign-conversion`
  seulement sur le web (compiler les deux presets web) ; (3) `G2T_ASSERT` disparaît en
  release : une fonction qui ne sert qu'à l'assertion doit être `[[maybe_unused]]` ;
  (4) sokol : un tampon transient ne s'écrit plus après son premier `bind` de la frame,
  et ne se lie pas s'il n'a pas été écrit ; (5) les captures d'écran natives sont
  refusées dans cet environnement : la scène a été vérifiée par Chrome sans interface
  (CDP) sur le serveur Vite, en WebGL2 (`?webgl2`) et WebGPU, paysage et portrait.
- 2026-12-06 — **Pause validée par l'utilisateur** : rendu jugé « vraiment déjà très
  bien », vérifié en natif, sur navigateur Windows et sur iPhone ; performances
  navigateur bonnes. Réglages de lumière, brouillard, caméra et sol acceptés en
  l'état. Remarques pour plus tard (roadmap §7) : couloirs trop larges, angles de
  caméra à revoir. Simple arrêt de session (quota) : **T4 puis T5 reprennent à la
  prochaine session**, avec un nouveau sous-agent si l'ancien n'est plus disponible. À faire aussi en T4 : corriger le commentaire de
  `kForward` dans `g2t/core/math.hpp` (dit −Z, le jeu vole vers +Z).
- 2026-12-07 — **T4 et T5 faits** (3 commits). **Longues distances** : test
  `tests/view/long_distance_tests.cpp` sur la chaîne simulation → interpolation →
  caméra de poursuite → positions pour le GPU, à 0, 10, 100 et 1 000 km : erreur
  ≤ 0,02 mm (avion et tout le décor jusqu'au brouillard), saut d'une frame à l'autre ≤ 0,05 mm,
  identiques à toutes les distances (en `f32` du monde : 6 mm et 4 mm à 100 km, 6 cm à
  1 000 km). Scène visible loin de l'origine : `just dev --start-km=100`,
  `?start_km=100` dans le navigateur ; vérifiée en natif (journal), WebGPU et WebGL2
  (Chrome sans interface, CDP, captures successives) à 100 et 1 000 km : avion
  immobile au pixel près d'une capture à l'autre, décor correct, aucune erreur ni
  avertissement de validation. Relevé (1280×720) : **17 appels de dessin** à 100 km
  comme à l'origine, ~440 objets, ~145 k triangles, 60 images/s. Le motif du décor
  (blocs de 30 m) est en `f64`/`i64` : correct loin de l'origine (testé).
  Commentaire de `kForward` corrigé : le monde regarde vers +Z, `kForward` (−Z) est
  l'axe d'une vue (`look_at`, `from_euler`) ; valeur inchangée (la changer inverserait
  `from_euler` et ses tests sans rien apporter au rendu). T5 : `AGENT.md` §1, §5
  (`Device`/`Resource`, `chase_camera`, `Vec3d` comme passage obligé vers le GPU), §7
  (shaders du monde : sRGB en sortie, bloc `lighting`, positions relatives), §8–9
  (options de lancement).
  **Mesure téléphone : à faire par l'utilisateur** : le relevé `render:` (images/s,
  temps de frame, appels de dessin, objets, triangles) s'écrit toutes les 5 s dans la
  console ; sur iPhone, Safari du Mac → menu Développement → l'iPhone → la page
  (« Inspecteur web » activé dans Réglages → Safari → Avancé), onglet Console.
  **Reste** : la mesure téléphone, puis la validation de fin de chantier par
  l'utilisateur. **Choix à confirmer par l'utilisateur** : départ réglable par option de
  lancement (`--start-km`, `?start_km`) passée à `main()` plutôt qu'une variable
  d'environnement ; borne 0–100 000 km. **Pièges** : Chrome sans interface se met à
  jour et se ferme en cours de session (relancer avec `--disable-component-update`) ;
  `clang-tidy` refuse l'arithmétique de pointeurs et `string_view::data()` pour
  `std::from_chars` (passer par `std::to_address`).
- 2026-12-07 — **Chantier terminé, validé par l'utilisateur.** Scène à 100 km vérifiée
  par l'utilisateur dans le navigateur. Mesure sur iPhone (Safari, build WebGL2,
  relevés `render:` sur 25 s) : 59–60 images/s, frame moyenne 16,2–17,0 ms (pics à
  44–50 ms), 15 à 17 appels de dessin, 353–360 objets dessinés (~147 coupés),
  117–122 k triangles. Départ réglable validé comme provisoire (décision 16).
  Pics de frame et choix WebGL2 sur iPhone notés en roadmap §7 pour C20.
