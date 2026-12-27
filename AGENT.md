# AGENT.md — Grégoire2Tours

Ce fichier décrit les conventions et la logique du dépôt. Tout agent (ou humain) qui
reprend le travail doit le lire en entier avant de toucher au code, et le tenir à jour
quand une convention change.

**Avant de travailler**, vérifier le rôle du chat, le worktree et la branche (§11).
Le chat principal suit [la roadmap](docs/ROADMAP.md) sur `main`. Chaque chat de
chantier suit sa fiche dans `docs/chantiers/` sur la branche attribuée.

**Avant d'écrire un utilitaire** (maths, animation…) : il existe sûrement déjà, voir
§5 « Réutiliser avant d'écrire » et chercher avec `rg`.

---

## 1. Le projet

- **Infinite runner 3D** : un avion vole dans un monde généré à l'infini.
  Les mécaniques, les décors et la génération du monde sont amenés à beaucoup évoluer.
- **Cibles** : navigateur (desktop **et** mobile) via WebAssembly, et build natif
  (macOS d'abord, puis Windows/Linux, mobile natif éventuellement).
- **Exigence principale** : du C++ **joli, élégant, lisible par un humain**, digne d'un
  jeu vidéo, et **performant sur mobile**. En cas de doute, choisir la solution la plus
  simple et la plus lisible qui respecte le budget de performance.

### État du dépôt

Le jeu a d'abord été un prototype TypeScript/Three.js, **supprimé** : le moteur C++
décrit ici repart de zéro (ne rien en reprendre, l'historique git suffit).

**Échafaudage en place** — build natif + web, tests, coque web, entrées unifiées, et le
**rendu 3D** (C01) sur tous les backends (natif Metal, WebGPU, WebGL2), dessiné
**relativement à la caméra** (précis loin de l'origine, testé à 100 et 1 000 km), le
**pilotage** de l'avion comme un coureur (C05 : 3 couloirs, saut, baissé, sol porteur,
choc contre la paroi, vitesse croissante, caméra qui suit), de **vraies parties** (C06 :
collisions par boîtes balayées, crash de face avec délai de grâce, heurts de côté, se
poser sur un obstacle bas, score, relance), et le **monde généré** (C07 : le monde des
cimes, des tronçons écrits à la main assemblés selon une seed, validés, avec leurs
tours de décor et le brouillard en hauteur ; toits atteints par rampe, escalier ou
appui ; option `--seed`), et les **outils de debug** (C19 : compteur de performance,
départ sur un tronçon, pause / ralenti / image par image, dessins des collisions,
couloirs et tronçons, capture d'écran PNG pour les agents ; tout éteint sans option,
voir §9), et un **catalogue d'obstacles** élargi (C08, en attente de la validation
finale : obstacles qui montrent leur esquive par une flèche en relief, passerelle `P`
et ses variantes, échafaudages bas `s` et haut `S` venus du bord de la grille, lots de
tronçons 2 à 4, 68 tronçons avec les variantes). La scène de démonstration de C01 n'existe plus :

| Module | Contenu actuel |
|---|---|
| `core` | types (`u32`, `f32`, `Seconds`…), `G2T_ASSERT`, `log::info/warning/error` (sans allocation), `FixedStepClock` / `kStep`, `FixedQueue<T, N>`, `AssetId`, maths (`g2t/core/math.hpp` : `Vec2/3/4`, `Vec3d`, `Quat`, `Mat4`, `Box` et ses aides, test balayé `sweep`, `Sphere`, `Frustum`, `lerp`, angles…) |
| `anim` | easing (`Ease`, `CubicBezier`), `damp` / `smooth_damp`, `Spring<T>`, `Tween<T>`, `Timeline` (pistes à capacité fixe), `Curve` (Hermite), `StateBlend` (interpolation sim → rendu), particules sans état (`burst_spark`, `BurstSettings`, `BurstRing`, C11, C18) ; voir la fiche [C04](docs/chantiers/C04-animation.md) |
| `input` | événements bruts (`input::Event` : touches, pointeurs souris/tactile, molette, focus ; `EventQueue`), `GestureRecognizer` (swipes pendant le mouvement, taps) ; voir la fiche [C03](docs/chantiers/C03-entrees.md) |
| `platform` | `platform::run(WindowConfig, Application&)` sur sokol_app, `aspect_ratio()`, `framebuffer_size()`, `pixel_scale()`, `quit()` ; traduit les événements sokol_app en `input::Event` horodatés, livrés à `Application::frame` ; zone sûre (`safe_area()`, `safe_rect()`, simulée en natif par `G2T_SAFE_AREA`) ; lecture de fichiers asynchrone (`FileLoader`, disque ou `fetch`) ; écran de chargement du navigateur (`LoadingScreen`) ; pont web `src/web/bridge.cpp` (visibilité de l'onglet, zone sûre, progression du chargement, mesures de la page pour C19 : `watch_page`, `read_page` ; couleur du fond de la page, C16 : `set_page_color`) ; voir la fiche [C21](docs/chantiers/C21-bord-a-bord.md) |
| `assets` | lecture des `.glb` en maillage CPU (`load_glb` → `assets::Mesh` : sommets position/normale/couleur, indices, boîte englobante ; meshopt et quantification décodés, cgltf + meshoptimizer) ; catalogue JSON validé (`Catalog`, `AssetId`, yyjson) ; chargement au démarrage du catalogue, des silhouettes et des modèles indispensables, puis des autres en arrière-plan par priorité (`Library`, `StreamQueue`) ; voir la fiche [C02](docs/chantiers/C02-assets.md) |
| `gfx` | `gfx::Device` (contexte sokol_gfx, MSAA 4×, profondeur, swapchain jamais sRGB), `gfx::Resource` (RAII sur les ids sokol), couleurs linéaires (`gfx::Color`, `srgb()`), maillages GPU (`MeshStore`), copies relatives à la caméra (`Transform`, `Instance`), `Camera`, liste de rendu (`DrawList` : culling, regroupement), `SceneRenderer` (shader `lit.glsl` : soleil, ambiance ciel/sol, brouillard, ciel en dégradé, sRGB en sortie) ; voir la fiche [C01](docs/chantiers/C01-rendu.md). Outils de debug (C19) : texte à l'écran `DebugText` (`sokol_debugtext`), lignes 3D `LineList` / `LineRenderer` (shader `lines.glsl`), `project` (point → écran), image hors écran relue `RenderTarget` (Metal, `read_metal.mm`) et PNG `write_png` (stb_image_write) ; voir la fiche [C19](docs/chantiers/C19-debug.md) |
| `ui` | boîte à outils de l'interface (C12), générique : police SDF lue depuis son atlas (`Font`, `FontLoader`, `decode_font_image`), mise en page du texte (crénage, chiffres à chasse fixe, mesure, coupure des lignes, UTF-8), lot de quads de l'image (`Batch` : texte avec contour et ombre, boîtes arrondies, étoile, pièce) dessiné en un appel (`Renderer`, shader `ui.glsl`) ; mise en page sur la zone sûre à l'échelle du petit côté (`Screen`, `anchored`, `below`), boutons touchables distincts des swipes (`Buttons`) ; voir la fiche [C12](docs/chantiers/C12-interface-hud.md) |
| `sim` | `sim::Simulation` squelette : états précédent/courant pour l'interpolation, ordres horodatés (`push`) appliqués au pas fixe, pause ; ordres de jeu `sim::Command` (dont `Resume`, C12), table touches/gestes `sim::Controls` (en pause, toute touche ou tout geste reprend), `CommandClock` ; grille de vol `sim/lanes.hpp` ; vol de l'avion `sim::Flight` réglé par `sim::FlightSettings` (C05 : couloirs, saut en parabole, baissé, choc contre la paroi, vitesse croissante, sol porteur `sim::Ground` (`ground.hpp`) fourni par le monde ; départ réglable `Simulation(seed, settings, start_distance, ground)`, option `--start-km`) ; collisions (C06 : `ShapeTable`, obstacles fournis par le monde `Obstacles`, test balayé et face touchée, contacts `State::contacts`, avion retenu contre une face, rebond de côté, posé sur le dessus d'un obstacle bas `Flight::perch`, renvoyé par un obstacle flottant, flancs de toit, de rampe et de marche (`Ground::flank`, C07) ; baissé prolongé sous un obstacle (`Overhead`, C07) ; `Environment` ; rythme réglé à l'essai de C06 : 150 → 275 m/s, saut de 27 m en 0,84 s) |
| `view` | `view::SceneView` (l'avion à la position de la simulation, incliné par `PlaneAttitude`, secoué par ses heurts, explosant au crash, vivant en vol, avec lignes de vent, traînées et retours d'action (C18), suivi par la caméra « runner » `RunnerCamera` adaptée au portrait et à la zone sûre ; le monde généré : ses pièces et ses tours de décor, ciel, brouillard en hauteur), `ModelCache` (silhouette puis modèle), `RenderStatsLog` (statistiques au journal et relevés en direct `live()`), pont catalogue → collisions `collision_shapes` ; le HUD (C12) : score, multiplicateur, pièces, bouton pause et pause simple `Hud`, charte `kUiStyle` ; outils de debug (C19) : compteur et lignes d'aide `DebugOverlay`, dessins de debug `DebugScene` (collisions, couloirs, tronçons) |
| `world` | le monde généré (C07) : tronçons écrits à la main dans la notation de la fiche C07 (`SegmentLibrary::parse` lit `assets/world/segments.json`, `Segment`, `Row`, `Cell`, entrée et sortie `Portal`), assemblés de façon seedée avec des raccords (`World::reset`, `reset_script`, `advance` : anneau de blocs recyclés, sans allocation), sol porteur et obstacles pour la simulation (`World` est un `sim::Ground` et un `sim::Obstacles`, `environment()`), pièces à dessiner (`for_each_piece`), tours de décor (`for_each_decor_tower`), validateur de faisabilité et mesures (`check`, `replay`, `check_segments`, `lane_windows`) ; obstacles de C08 (passerelle, échafaudages : `Thing::Skybridge`, `LowScaffold`, `HighScaffold`, placés par `add_skybridge` / `add_scaffold`) ; voir les fiches [C07](docs/chantiers/C07-monde.md), [C08](docs/chantiers/C08-obstacles.md) et le guide [`docs/GUIDE-TRONCONS.md`](docs/GUIDE-TRONCONS.md) |
| `rules` | règles de partie (C06) : `rules::Game` possède la simulation, phases prêt / en vol / crash / fin, heurts et ralentissement (deux heurts rapprochés terminent la partie, heurts à moins de 0,6 s fusionnés), délai de grâce d'un contact de face, posé sur un dessus sans pénalité, score (distance × points par mètre × multiplicateur), relance, option invincible, `blend_alpha` (dessiner la simulation figée après la partie) ; voir la fiche [C06](docs/chantiers/C06-collisions.md) |
| `app` | `app/main.cpp` : assemble les modules et fait tourner la boucle (pas fixe, interpolation) ; options de lancement (§9 : `--seed`, `--start-km`, `--invincible`, et les outils de debug de C19 : `--perf`, `--debug`, `--segment=`, `--draw=`, `--screenshot=`, `--after=`) ; touches de debug (`TimeControl`, dessins) ; capture d'écran puis fermeture |

Reste à créer, selon §3–4 : `audio`. Un module se crée en ajoutant son dossier et son `add_subdirectory()` dans le
`CMakeLists.txt` racine (voir §4).

---

## 2. Stack technique

| Rôle | Choix |
|---|---|
| Langage | **C++23** (Clang), compilé en natif et en Wasm via **Emscripten** (emsdk, version figée dans `.emsdk-version`) ; pour Android par le **NDK** (C35, sur GitHub seulement) |
| Fenêtre / entrées / boucle | `sokol_app` |
| Rendu | `sokol_gfx` — backend **WebGPU** (prioritaire) et **WebGL2** (secours) sur le web ; Metal / D3D11 / GL en natif ; **OpenGL ES 3** sur Android (C35, mêmes shaders `glsl300es` que WebGL2) |
| Shaders | GLSL annoté, écrit **une seule fois**, cross-compilé par **`sokol-shdc`** (WGSL, GLSL ES, MSL, HLSL) |
| Modèles 3D | glTF binaire (`.glb`), chargé par **cgltf**, géométrie compressée **meshopt** |
| Audio | `sokol_audio` / miniaudio |
| Debug UI | texte à l'écran par `sokol_debugtext`, options de lancement et touches (pas d'ImGui, voir C19) ; captures d'écran en PNG par **stb_image_write** |
| Tests | doctest |
| Build | **CMake + Ninja**, `CMakePresets.json`, dépendances via **CPM.cmake** à des commits figés |
| Lanceur de tâches | **just** (`justfile`) |
| Coque web | **Vite + TypeScript** dans `web/`, indépendante du jeu |
| Appli Android | `android/` (C35) : `NativeActivity` de sokol_app autour de `libg2t.so`, Gradle ; construite **uniquement par GitHub Actions** (voir ci-dessous) |
| Outils assets | scripts **bun** + gltf-transform dans `tools/assets/` |

---

## 3. Arborescence

```
CMakeLists.txt            racine : standard, options, add_subdirectory()
CMakePresets.json         native-debug · native-release · web-webgpu · web-webgl2 · android-arm64 (GitHub seulement)
justfile                  toutes les commandes du quotidien (`just --list`)
.clang-format .clang-tidy .clangd .editorconfig
.emsdk-version            version d'Emscripten figée

cmake/                    CPM.cmake, Dependencies.cmake (sokol, doctest…),
                          Warnings.cmake (g2t_set_warnings), Modules.cmake (g2t_add_module),
                          Emscripten.cmake (g2t_configure_web_executable),
                          Shaders.cmake (g2t_add_shaders)

engine/                   moteur générique — ne connaît RIEN du jeu (ni avion, ni tours)
  core/                   types, assert, log, handles, pools, arènes, maths, temps
  input/                  entrées unifiées : événements bruts, gestes (logique pure)
  platform/               boucle sokol_app, capture des entrées clavier/souris/tactile,
                          fichiers, stockage sur l'appareil (C30), pont web (src/web/bridge.cpp),
                          côté Android (src/android/ : assets de l'APK, zone sûre, C35)
  gfx/                    device, pipelines, meshes, instancing, caméra, passes
  ui/                     interface générique (C12) : texte SDF, formes, lot de l'image
  assets/                 chargement glTF, cache de ressources
  audio/                  son (C17) : mélangeur (voies, bus, horloge musicale, rampes) sur
                          le fil du périphérique (C20 T6), décodage OGG, catalogue des sons
  save/                   sauvegarde (C30) : documents JSON versionnés (réglages, profil),
                          somme de contrôle, secours, migrations, champs fusionnables

game/                     le jeu
  sim/                    logique pure : ordres du joueur, entités, mouvement, collisions — AUCUN rendu
  world/                  le monde : tronçons écrits à la main, assemblés de façon seedée (C07)
  rules/                  règles de partie : phases (prêt/en vol/crash/fin), heurts, score ; menus et difficulté plus tard
  progress/               progression du joueur (C14) : clés du profil et des réglages, partie finie →
                          changements du profil (records, pièces, statistiques, types rencontrés) ;
                          boutique (C15) : catalogue des livrées, achat, livrée portée
  view/                   traduit l'état de la sim en commandes de rendu ; le HUD (C12) ;
                          les écrans des menus (C13), dont la boutique et son hangar (C15)

app/main.cpp              g2t_main() (appelée par main(), ou par sokol_main() sur Android) :
                          assemble les modules, rien d'autre
app/game_flow.*           le flux de partie (C13) : événements → écrans (`view::Flow`) → règles
app/game_sound.*          le son du jeu (C17) : événements et écrans → ordres au mélangeur
app/game_progress.*       la progression (C14) : sauvegarde ↔ parties, réglages, monde
app/game_shop.*           la boutique (C15) : livrées ↔ sauvegarde, livrée de l'avion à dessiner
                          (tout app/ sauf main.cpp forme la bibliothèque `g2t_app`, que les
                          tests lient : tests/app/)
shaders/                  *.glsl annotés sokol-shdc
assets/                   assets prêts à charger (générés, versionnés) : models/,
                          sounds/ (effets et musiques en OGG, `just sounds`, C17),
                          catalog.json, sounds.json (catalogue des sons, `just sounds`), world/segments.json (tronçons, `just segments`),
                          liveries.json (livrées de la boutique, `just assets`, C15),
                          world/difficulty.json (courbe de difficulté, écrite à la main, C09)
assets-src/               sources brutes des assets (models/, fonts/<police>/ : police + OFL.txt, C12 ;
                          audio/ : les musiques de l'utilisateur en WAV, provenance dans son README, C17)
tools/assets/             scripts bun de génération/optimisation des modèles
tools/ui/                 outils de l'interface (C12) : atlas SDF des polices (`just font-atlas`
                          → assets/fonts/), charte de l'interface (style.mjs)
tools/world/              tronçons du monde (C07) : notation, motifs, lots (segments/), `just segments`
tools/world-check/        validateur du monde en natif (C07) : tronçons et seeds, rapport pour la galerie
tools/audio/              sons et musiques (C17) : synthèse, séquenceur, liste des sons, `just sounds`
web/                      coque web Vite (voir §8)
android/                  appli Android (C35) : projet Gradle (app/build.gradle.kts), manifeste,
                          GameActivity.java (plein écran, zone sûre, focus) ; construite par
                          .github/workflows/android.yml, jamais sur l'ordinateur
tests/                    tests doctest (sim, world, core…)
docs/                     ROADMAP.md (plan), chantiers/ (une fiche par chantier),
                          GUIDE-MODELES.md, GUIDE-TRONCONS.md, GUIDE-DIFFICULTE.md,
                          GUIDE-BIOMES.md, GUIDE-INTERFACE.md
                          (guides pas à pas)
```

---

## 4. Modules et dépendances

Chaque dossier de `engine/` et `game/` est **une bibliothèque CMake statique**
(`g2t_core`, `g2t_gfx`, `g2t_sim`…, alias `g2t::core`…) avec cette structure :

```
engine/gfx/
  CMakeLists.txt                  g2t_add_module(gfx DEPS g2t::core g2t::platform sokol)
  include/g2t/gfx/renderer.hpp    API publique (seule chose visible des autres modules)
  src/renderer.cpp                implémentation (src/*.cpp, trouvés automatiquement)
  src/pipeline_cache.hpp          en-tête privé
```

`g2t_add_module(<nom> DEPS … PRIVATE_DEPS …)` (`cmake/Modules.cmake`) déclare la
bibliothèque, ses dossiers d'en-têtes et les warnings stricts. Un module qui a des
shaders ajoute `g2t_add_shaders(g2t_<nom> ${PROJECT_SOURCE_DIR}/shaders/<x>.glsl)`.

`gfx` expose pour l'instant `sokol_gfx.h` publiquement (via `gfx/resource.hpp`) : `view`
et `ui` créent shaders et pipelines avec l'API sokol tant que `gfx` n'a pas ses propres
abstractions.

Graphe de dépendances autorisé (une flèche = « peut dépendre de ») :

```
platform → core, input   gfx, audio → platform, core   ui → core, input, gfx, platform
assets   → core, platform anim → core          input → core   save → core, platform
sim      → core, anim, input             world → core, sim   rules → core, world, sim
progress → core, save, world, rules
view     → sim, world, gfx, assets, anim, input, ui
app      → tout
```

`audio` (C17) dépend en privé de sokol (sokol_audio), stb_vorbis et yyjson ; son seul
lien au navigateur passe par `platform` (`in_browser`, `watch_browser_audio`,
`hold_browser_audio`, `browser_audio_latency` ; l'AudioWorklet à l'essai de C20 T6 :
`g2t/platform/audio_worklet.hpp`). Le mélangeur de l'AudioWorklet est un second module
Wasm, `g2t-audio.wasm` (cible `g2t_audio_worklet` de `app/CMakeLists.txt` : le mélangeur,
`app/audio_worklet.cpp` et la loi de la musique `app/music_law.cpp`), chargé par
`web/src/audio-worklet.js` sur le fil audio du navigateur.
Le jeu ne l'inclut jamais : c'est l'app qui relie les événements de jeu aux sons.

`save` (C30) range ses documents dans un `platform::Storage` (stockage de l'appareil) ;
yyjson y est une dépendance **publique** : une migration modifie l'arbre de yyjson
(`g2t/save/json_document.hpp`). Seul `progress` (C14) inclut `save` côté jeu : il
décrit le contenu des documents (clés) et ce qu'une partie finie y change, sans jamais
toucher au stockage ; `sim`, `world`, `rules` et `view` ne l'incluent jamais. C'est
l'app qui lit et écrit la sauvegarde (`save::Saves`) et passe les documents à
`progress`.

`world` (C07) lit ses données JSON avec yyjson, en dépendance privée (comme `assets`) ;
`view → world` (C07, question 7) sert à dessiner les pièces du monde et son décor. La vue ne dépend pas de `rules` : l'app lui passe ce
qu'elle en montre (progression du crash, facteur de mélange `blend_alpha`).

`anim` (easing, lissage, ressorts, tweens) et `input` (événements, gestes) sont de la
logique pure, sans GPU ni plateforme : la simulation peut s'en servir, la vue et
l'interface aussi. C'est `sim` qui traduit les entrées en ordres de jeu
(`sim::Controls`), le moteur ne connaît pas ces ordres.

Règles **non négociables** :

1. **`sim/`, `world/`, `rules/`, `progress/` n'incluent jamais `gfx/`, `platform/` ni `audio/`.**
   La logique du jeu doit compiler et se tester sans GPU ni fenêtre.
2. **`engine/` ne dépend jamais de `game/`.**
3. Les dépendances passent **uniquement** par `target_link_libraries` : un module ne
   voit que les en-têtes publics (`include/g2t/<module>/`) des modules qu'il lie.
4. **Aucun code de plateforme web hors de `engine/platform/src/web/`.** Le jeu ignore
   s'il tourne dans un navigateur.

---

## 5. Conventions C++

### Réutiliser avant d'écrire

Le moteur a déjà une **boîte à outils** (maths, animation…). Avant d'écrire une
fonction utilitaire (vecteur, interpolation, easing, lissage, angle, matrice…),
**chercher si elle existe** :

```sh
rg -n "smooth_damp|slerp" engine game     # par nom
rg -n "^\s*(\[\[nodiscard\]\] )?constexpr .*lerp" engine/core   # par forme
rg --files engine | rg include            # tous les en-têtes publics
```

Ne **jamais** redéfinir un type ou une fonction équivalente (un second `Vec3`, un
`lerp` local, une constante π maison…). S'il manque quelque chose de générique, l'ajouter
au module de la boîte à outils concerné, avec ses tests, plutôt que dans le code
appelant.

| Besoin | Où regarder |
|---|---|
| Types de base (`u32`, `f32`, `Seconds`…) | `g2t/core/types.hpp` |
| Vecteurs `Vec2/3/4`, opérations, produit scalaire/vectoriel | `g2t/core/math/vec.hpp` |
| Scalaires : `lerp`, `clamp`, `saturate`, `remap`, `smoothstep`, angles (`wrap_angle`, `lerp_angle`…), π | `g2t/core/math/scalar.hpp` |
| Rotations `Quat` (`slerp`, axe-angle, Euler, `rotation_between` : d'une direction vers une autre) | `g2t/core/math/quat.hpp` |
| Matrices `Mat4` (`translation`, `rotation`, `look_at`, `perspective` avec décalage optique `lens_shift`) | `g2t/core/math/mat4.hpp` |
| Rectangle `Rect` (`size`, `center`, `contains`, `inflated`), écran entier normalisé `kUnitRect` | `g2t/core/math/rect.hpp` |
| Boîte alignée sur les axes `Box` (`size`, `center`, `half_extents`, `contains`), `kEmptyBox`, `enclose` (point ou boîte), `overlaps`, `translated`, `inflated` (somme de Minkowski), `quarter_turned` (quarts de tour autour de y) ; `min` / `max` composante par composante, `component(v, axe)`, `along_axis(axe)` | `g2t/core/math/box.hpp`, `g2t/core/math/vec.hpp` |
| Test balayé d'une boîte qui se déplace contre une boîte fixe : premier instant de contact, face touchée (normale), instants d'entrée par axe (coins), départ déjà en contact (`sweep`, `SweepHit`) | `g2t/core/math/sweep.hpp` |
| Position du monde en double précision (`Vec3d`), ramenée en `f32` relative à la caméra (`relative_to`) : rendu loin de l'origine sans tremblement (**tout ce qui va au GPU passe par là** ; preuve : `tests/view/long_distance_tests.cpp`) | `g2t/core/math/vec3d.hpp` |
| Sphère englobante (`Sphere`, `bounding_sphere(Box)`) ; frustum d'une matrice vue-projection (`Frustum::from`, `Plane`) et test de visibilité (`intersects`) | `g2t/core/math/sphere.hpp`, `g2t/core/math/frustum.hpp` |
| Tout ce qui précède d'un coup | `g2t/core/math.hpp` |
| Courbes d'accélération (`Ease`, `CubicBezier`) ; leur nom dans les fichiers de données (`name(Ease)` → `"sine-out"`, `parse_ease`, C09) | `g2t/anim/ease.hpp` |
| Suivre une cible en douceur (`damp`, `smooth_damp`, angles, quaternions) | `g2t/anim/smooth.hpp` |
| Ressort avec rebond (`Spring<T>`) | `g2t/anim/spring.hpp` |
| Animation de A vers B (`Tween<T>`) ; séquences, parallèle, délais (`Timeline`) | `g2t/anim/tween.hpp`, `g2t/anim/timeline.hpp` |
| Courbe à points clés (`Curve`) | `g2t/anim/curve.hpp` |
| Interpoler états sim précédent/courant pour le rendu (`StateBlend`) | `g2t/anim/interpolate.hpp` |
| Pas de temps fixe (`FixedStepClock`, `kStep`) | `g2t/core/fixed_step.hpp` |
| Pause, ralenti et image par image sur le temps donné à l'horloge, sans toucher au pas fixe (`TimeControl`, C19) | `g2t/core/time_control.hpp` |
| File FIFO à capacité fixe, sans allocation (`FixedQueue<T, N>`) | `g2t/core/fixed_queue.hpp` |
| File entre deux fils, un producteur et un consommateur, sans verrou ni attente ni allocation, refus quand elle est pleine, groupe tout ou rien (`SpscQueue<T, N>` : `push`, `push_all`, `pop`, `room`, C20 T6 ; testée sous ThreadSanitizer par `just test-threads`) | `g2t/core/spsc_queue.hpp` |
| Événements d'entrée bruts (`input::Event`, `Key`, `EventQueue`, caractères saisis avec `EventType::Character` et `Event::character`, molette et défilement du trackpad `EventType::Scroll`, `Event::scroll`, C13 T5) | `g2t/input/event.hpp` |
| Swipes et taps à partir du tactile ou de la souris (`GestureRecognizer`) | `g2t/input/gesture.hpp` |
| Zone sûre de l'écran (encoche, barres) : marges `safe_area()`, rectangle normalisé `safe_rect()` (à relire chaque frame, gratuit), conversion `normalized_safe_rect()` ; simulée en natif par `G2T_SAFE_AREA=iphone` / `iphone-landscape` ; sur Android, donnée par `GameActivity` (encoche et barres visibles, C35) | `g2t/platform/display.hpp` |
| Événements → ordres du jeu (`sim::Controls`, `kKeyBindings` : les déplacements seulement, Espace, Entrée, Échap et P sont aux écrans depuis C13 ; `feed(event, paused)` : en pause, toute touche, tout tap ou swipe donne `Command::Resume`, C12 ; l'app ne s'en sert plus depuis le menu pause de C13 T5) ; abandonner la partie en cours, de toute phase (`Command::Abandon`, C13 T5 : la suivante est prête), ordres horodatés (`TimedCommand`, `CommandClock`) ; la partie est-elle figée (`rules::Game::paused`) | `g2t/sim/controls.hpp`, `g2t/sim/command.hpp`, `g2t/rules/game.hpp` |
| Lire un `.glb` en maillage CPU (`load_glb`, `Mesh`, `Vertex`, `Rgba8`) ; un maillage nommé par nœud racine (`load_glb_parts`, ex. fichier des silhouettes) | `g2t/assets/gltf.hpp`, `g2t/assets/mesh.hpp` |
| Identifiant compact d'un asset (`AssetId`, `asset_id("plane.airliner")` constexpr, aussi pour `sim` et le monde), catalogue des modèles (`Catalog::parse`, `find`, `Entry`, `Model` et ses boîtes de collision, `Category`) | `g2t/core/asset_id.hpp`, `g2t/assets/catalog.hpp` |
| Charger le catalogue, les silhouettes et les modèles indispensables au démarrage, avec progression, puis les autres en arrière-plan par priorité (`request(id, priorité)`), sauf ceux « à la demande » (`Entry::on_demand`, C15 : seulement quand on les demande) ; retrouver un modèle ou sa silhouette par `AssetId`, son état (`Library`, `LoadState`) | `g2t/assets/library.hpp` |
| File de téléchargement par priorité avec limite de téléchargements simultanés, sans allocation (`StreamQueue`) | `g2t/assets/stream_queue.hpp` |
| Écran de chargement du navigateur : progression, fermeture, erreur (`LoadingScreen`, sans effet en natif) | `g2t/platform/loading_screen.hpp` |
| Le cycle de vie du jeu (C30) : actif, sans le focus, en arrière-plan, fermeture prochaine, d'un seul signal (`platform::Lifecycle`, `LifecycleChange` : `focus_lost`, `focus_gained` ; `has_focus`, `in_background`) ; les signaux bruts (fenêtre, onglet, page quittée) ramenés à un état (`LifecycleTracker`) ; l'app l'écoute par `Application::lifecycle` ; le retour d'Android pris par le jeu comme Échap (`Application::takes_back`, C35) ; couper le son en arrière-plan (`audio::Output::hold`, `platform::hold_browser_audio`) | `g2t/platform/lifecycle.hpp`, `g2t/platform/app.hpp` |
| Synchronisation du profil (C28). Entre les vols, `GameAccount::synchronize(saves, now)` retourne vrai après une fusion locale. `confirmed()` exige une identité vérifiée et une association autorisée. `ProfileSync::next` et `receive` suivent les révisions, conflits et reprises. `Saves::use_device` conserve les compteurs historiques. Les essais assistés enregistrés dans un dossier explicite restent locaux. | `app/game_account.hpp`, `app/profile_sync.hpp`, `g2t/save/saves.hpp` |
| Classement (C29, C57). Le trophée reste public. `GameAccount::record_score` garde le meilleur vol admissible par service et par compte, ou localement pour un invité. Seule une création confirmée suivie du rattachement du profil permet à `ScoreQueue::take_guest` de reprendre le vol invité. `update_leaderboard(now, visible)` envoie les résultats aux menus et relit le classement ouvert après acceptation. `read_ranking` valide les dix premiers et le rang personnel. | `app/leaderboard.hpp`, `app/game_account.hpp`, `g2t/view/account_screen.hpp` |
| Gestion du compte en ligne (C26). « Réglages » → « Compte » ouvre `view::AccountScreen` et permet de choisir ou de modifier le pseudo public. `app::GameAccount::update` traite les commandes du menu et renvoie `AccountChange` (liaison, actualisation, dissociation). `frame()` expose le compte au menu, `client()` le client signé à l’app. | `app/game_account.hpp`, `g2t/view/account_screen.hpp` |
| Client en ligne facultatif (C26). CMake `G2T_ONLINE_URL` fixe l’origine HTTPS ou locale. `platform::SignedClient(storage)` signe une requête à la fois, après `start(méthode, chemin, corps)`. `get_public(chemin)` lit sans clé ni défi, même sans stockage. `poll()` fournit `SignedReply` (statut HTTP, corps, clé publique). Clé privée séparée du profil, fichier en natif et CryptoKey non exportable dans IndexedDB sur le Web. | `g2t/platform/signed_client.hpp`, [contrat HTTP](server/README.md) |
| Garder des blocs d'octets nommés sur l'appareil (C30) : fichiers du dossier de données en natif (écriture sûre : fichier temporaire forcé sur le disque puis renommé), `localStorage` sur le web (persistance demandée), mémoire (tests, secours) ; ouvrir celui de l'appareil avec repli en mémoire (`platform::Storage` : `read`, `write`, `remove`, `location` ; `open_storage(StorageOptions)`, `make_memory_storage`, `make_disk_storage`, `is_valid_storage_name`) ; dossier de données de chaque système (`data_folder`, `default_data_folder`) | `g2t/platform/storage.hpp` |
| Lire un fichier sans bloquer (disque en natif, `fetch` sur le web, assets de l'APK sur Android, C35, données copiées dans le programme des constructions de distribution, C36), progression, erreurs lisibles (`FileLoader`, `default_asset_root()`) ; réseau lent simulé en natif (`SimulatedNetwork`, `G2T_NETWORK_LATENCY_MS`, `G2T_NETWORK_KBPS`) | `g2t/platform/file.hpp` |
| Fichiers copiés dans le programme à la compilation (C36) : `g2t_embed_files` (CMake, `cmake/EmbedFiles.cmake`) ; côté C++, la table triée (`EmbeddedFile`, `embedded_files()` : les données du jeu dans les constructions `dist-*`, vide ailleurs), recherche avec `.`/`..` résolus (`find_embedded_file`), taille (`embedded_size`) | `g2t/platform/embedded_files.hpp` |
| Contexte de rendu `gfx::Device` (MSAA, profondeur, `clip_depth()`, `begin_frame` / `end_frame`) ; ressource GPU possédée, détruite à la fin de vie (`gfx::Resource`, RAII sur les ids sokol) | `g2t/gfx/device.hpp`, `g2t/gfx/resource.hpp` |
| Couleur linéaire `gfx::Color`, depuis un code hex sRGB (`gfx::srgb(0xA3D18F)`), conversions `linear_to_srgb` / `srgb_to_linear` / `encode_srgb`, et retour au code hex `srgb_code` (C16 T6) ; couleur du dégradé du ciel à une hauteur, comme le shader (`gfx::sky_gradient`, C16 T6) | `g2t/gfx/color.hpp`, `g2t/gfx/scene_renderer.hpp` |
| Maillages sur le GPU (`gfx::MeshStore`, `MeshId`, `gfx::Vertex` = disposition d'`assets::Vertex`) ; copie placée relativement à la caméra, avec échelle et étirement le long de z (`Transform` → `Instance`, `to_instance`) ; caméra à l'origine (`gfx::Camera`, `view_projection`) | `g2t/gfx/mesh.hpp`, `g2t/gfx/instance.hpp`, `g2t/gfx/camera.hpp` |
| Liste de rendu d'une frame : culling, regroupement par maillage, sans allocation, dépassement compté (`gfx::DrawList`, `DrawBatch`, `DrawStats`) | `g2t/gfx/draw_list.hpp` |
| Ombres du soleil (C16 T4) : boîte autour de l'avion vue du soleil, déplacée par texels entiers (`view::sun_shadow`, `ShadowSettings`, `SunShadow`), qualité au démarrage (`view::ShadowQuality`, `--shadows=`) ; passe de profondeur (`gfx::SceneRenderer::draw_shadows`, `gfx::Shadow`) ; projection orthographique (`Mat4::orthographic`) | `g2t/view/sun_shadow.hpp`, `g2t/gfx/scene_renderer.hpp`, `g2t/core/math/mat4.hpp` |
| Dessiner le monde 3D : lumière (`Lighting`), ciel (`Sky` : dégradé, disque et lueur du soleil, C16 ; contour `rim`, courbe de tons `tone_shoulder` dans `Lighting`, courbure par morceaux `FrameParams::bend` / `gfx::Bend`, `gfx::bent()` dans `draw_list.hpp`, à donner aussi à `DrawList::begin` pour le culling, C16 T5, T7), brouillard de distance (`Fog`) et en hauteur (`HeightFog`, C07 ; sa couleur est celle de la mer de brume sous l'horizon, C16), un appel instancié par maillage puis le ciel (`gfx::SceneRenderer`, `FrameParams`, `RenderCounters`) ; shader `shaders/lit.glsl` | `g2t/gfx/scene_renderer.hpp` |
| Modèles de la `Library` sur le GPU (`view::ModelCache`, `find(id, variante)` → `ModelRef`, `category(id)`), envoi vers `gfx::MeshStore` sans conversion (`StoreUploader`). Un maillage par variante, remplacé seulement après un envoi réussi. Silhouette puis modèle réel, sauf pour les appareils et pièces à la demande (`gfx::kNoMesh` en attente). `view::craft_model` conserve le modèle précédent et ses points d’attache au hangar et en vol. | `g2t/view/model_cache.hpp`, `g2t/view/scene_view.hpp` |
| Vérifier le budget de la scène complète (variantes, un remplacement et `SceneView::kEffectMeshes`) face à `SceneView::kMaxMeshes` et `gfx::Device::kBufferPoolSize` avec le test de charge du catalogue | `tests/view/model_cache_tests.cpp`, `g2t/view/scene_view.hpp`, `g2t/gfx/device.hpp` |
| Enregistrer les temps de chaque image d'une partie dans un tampon fixe, sans allocation, puis son rapport : images/s, centiles, part d'images au-delà de 20 ms, pires images, travail du jeu (CPU), images en manœuvre / immobiles / avec un doigt sur l'écran ; budget de C20 (`view::PerfRecording`, `FrameSample`, `PerfReport`, `FrameTimes`, `PerfBudget`, `check_budget`) ; rapport en lignes courtes pour l'écran (`format_report` → `PerfLines`, `PerfContext`) et au journal (`log_report`) (C20 T2) | `g2t/view/perf_recording.hpp` |
| Mémoire du programme (tas du wasm et sa taille, tas JS de Chrome ; pic de mémoire résidente en natif) (`platform::read_memory`, `MemoryReading`, C20) ; temps depuis le début du chargement de la page (`platform::page_age`, C20) ; nom de l'API graphique (`gfx::Device::backend`, C20) | `g2t/platform/memory.hpp`, `g2t/platform/page.hpp`, `g2t/gfx/device.hpp` |
| Profils de qualité (C20 T3) : bas, moyen, haut (`view::Quality`, `quality_profile` → `QualityProfile` : rapport de pixels, ombres, particules ; `name`, `parse_quality`, `lower`), choix au démarrage (`choose_quality(DeviceHints)`, `platform::read_device`), baisse d'un cran quand la plupart des images de 10 s de jeu sont lentes, images touchées exclues (`QualityWatch`) ; choix du joueur dans les Réglages (C32 : `QualityChoice` Auto, High, Medium, Low, `chosen_quality`) et qui décide entre l'option de lancement, ce choix et l'appareil avec ses baisses (`QualityPolicy` : `choose`, `add`, `quality`, `forced`, `watched`) ; appliquer en cours de route, même au titre (`SceneView::set_quality`, `gfx::SceneRenderer::resize_shadows`, `Particles::set_budget`, `platform::change_max_pixel_ratio`) | `g2t/view/quality.hpp` |
| Statistiques de rendu au journal toutes les 5 s (images/s, temps de frame, appels de dessin, objets, triangles ; alerte au-delà du budget) (`view::RenderStatsLog`, `RenderSummary`) ; relevés en direct pour un compteur à l'écran (`live()`, `RenderLive` : images/s, pire image des 5 dernières secondes) | `g2t/view/render_stats.hpp` |
| Texte de debug à l'écran, police pixel, trois backends (`gfx::DebugText`, C19) ; compteur de performance et lignes d'aide dans la zone sûre (`view::DebugOverlay`, `format_perf`, `debug_text_scale`) | `g2t/gfx/debug_text.hpp`, `g2t/view/debug_overlay.hpp` |
| Lignes de couleur dans la scène 3D pour le debug (C19) : liste de lignes et de boîtes de la frame, sans allocation, dépassement compté (`gfx::LineList`, `LineVertex`) ; rendu par la primitive lignes de sokol, pâle à travers tout puis vif là où rien n'est devant (`gfx::LineRenderer`, shader `shaders/lines.glsl`) | `g2t/gfx/line_list.hpp`, `g2t/gfx/line_renderer.hpp` |
| Où un point (relatif à la caméra) apparaît à l'écran, normalisé depuis le haut à gauche (`gfx::project`) | `g2t/gfx/camera.hpp` |
| Dessins de debug (C19) : boîtes de collision de l'avion et des obstacles (mêmes formes que la simulation), couloirs et hauteur de vol au-dessus du sol, entrées des tronçons et leurs noms à l'écran (`view::DebugScene`, `DebugLayers`, `parse_debug_layers`, `debug_colors`) ; texte posé n'importe où à l'écran (`view::ScreenText`, dernier argument de `DebugOverlay::draw`) ; caméra de la dernière image (`SceneView::camera_rig`) | `g2t/view/debug_scene.hpp`, `g2t/view/debug_overlay.hpp`, `g2t/view/scene_view.hpp` |
| Image rendue hors écran comme celle de la fenêtre (même format, MSAA, profondeur), relue sur le CPU (Metal pour l'instant : `RenderTarget::can_read`) ; écriture PNG (`gfx::RenderTarget`, `Screenshot`, `write_png`, `Device::begin_frame(clear, &target)`, C19) ; fermer la fenêtre (`platform::quit`) | `g2t/gfx/render_target.hpp`, `g2t/platform/app.hpp` |
| Tap à plusieurs doigts, et appuis à plusieurs doigts tenus loin des contrôles du jeu (`input::MultiTap`) | `g2t/input/multi_tap.hpp` |
| Mesures des touchers (C19 T3) : du doigt posé au geste, attente jusqu'à l'image, paquets d'événements par image, pertes de focus (`input::TouchTiming`, `TouchReading`) ; ce que fait la page web autour (retard de livraison des touchers, défilements, visual viewport, app installée : `platform::watch_page`, `read_page`, `PageReadings`) ; fond de la page et `theme-color` (`platform::set_page_color`, C16 T6, à n'appeler que quand la couleur change) | `g2t/input/touch_timing.hpp`, `g2t/platform/page.hpp` |
| Une ligne de texte formatée sans allocation (`view::TextLine`, `text_line`) | `g2t/view/debug_overlay.hpp` |
| Le HUD (C12) : score qui défile, « ×N » qui pulse, compteur de pièces qui saute, bouton pause (ses touchers ne sont jamais des gestes), « Touchez pour reprendre » ; un lot par image, sans allocation (`view::Hud` : `feed` avant `sim::Controls`, `update(HudFrame, dt)`, `build(ui::Screen)`, `batch()`) ; positions (`HudLayout`, dont la place des power-ups `power_ups` pour C25) ; réglages hors charte (`HudTuning`) ; record dépassé en vol, une fois par partie (C37 : `HudFrame::record`, `game`, `held`, `record_since`, `cues`) | `g2t/view/hud.hpp` |
| La charte de l'interface côté jeu (`view::kUiStyle`, copie de `UI_STYLE` de `tools/ui/style.mjs`) et celle des menus (`view::kMenuStyle`, copie de `MENU_STYLE` de `tools/ui/menu-style.mjs`, C13 ; courbes en `anim::Ease` ; la boutique : `kMenuStyle.shop`, C15), vérifiées par `tools/ui/tests/style-cpp.test.mjs` ; guide pour les menus : [`docs/GUIDE-INTERFACE.md`](docs/GUIDE-INTERFACE.md) | `g2t/view/ui_style.hpp`, `g2t/view/menu_style.hpp` |
| Briques de la charte (C13) : la charte traduite en styles du lot, partagée par le HUD et les menus (`view::text_style`, `title_style` et `relief_style` (titres en dégradé et leur relief), `pill`, `panel`, `veil`, `button` et `button_sink` (bouton éclairé comme le bouton pause, `ButtonFace`, `pause_face`, `menu_face`), `outline`, `shadow`, `digits_of` ; notre pièce `coin_style` et la coupe de la barre du haut `trophy_style`, C14) ; pour un écran de menu (C13 T5) : horloge d'écran (`ScreenClock`), entrée d'un écran (`ScreenInput`), texte et titre centrés (`centred_text`, `centred_title`), texte aligné à gauche ou à droite (`left_text`, `right_text`, C31), taille d'un texte rétrécie pour tenir dans une largeur (`fitted_size`, C14 T5), bouton carré avec icône et libellé et sa rangée (`SquareButton`, `square_button`, `square_row`, `square_size`, `label_hang`) ; battement qui grossit et rapetisse (`beat`, `beat_clock`, C25 : « Touchez pour jouer », « ×N » du HUD sous le ×2) | `g2t/view/ui_bricks.hpp` |
| Enchaînement des écrans (C13) : machine à états sans rendu (`view::Flow` : `feed(FlowIntent)`, `update(dt, GameStatus)` → `FlowOrder` ; `GameScreen` titre, nouveautés, départ, vol, pause, compte à rebours, fin, missions (C31) ; touches des écrans `key(input::Key)`, intention d'un ordre des contrôles `intent(sim::Command)`, `moves()`) ; dans l'app, événements → écrans, HUD, touches des écrans, contrôles, et ordres des écrans → règles (`app::GameFlow`, `game_status` ; caméra à montrer `GameFlow::shot`, C13 T4) ; le HUD et tous les écrans, créés à l'arrivée de la police, nourris et dessinés en un lot (`app::Interface`, C13 T5 ; ce qu'il montre de la progression, record, solde et dernière partie : `app::Records`, C14) | `g2t/view/flow.hpp`, `app/game_flow.hpp`, `app/interface.hpp` |
| L'écran titre (C13 T4) : logo, ruban, « Touchez pour jouer », grille « Missions », « Nouveautés », « Hangar » et « Améliorations » (C45, `FlowIntent::Shop` et `Upgrades` ouvrent les onglets Appareils et Bonus via `Flow::shop_entry()`), arrivée et départ jeté hors de l'écran, suivant `view::Flow` ; un lot par image (`view::TitleScreen` : `feed` avant le HUD, `update(écran, précédent, TitleFrame, dt)`, `build`, `batch()` ; `TitleLayout`, `TitleTuning`) ; barre du haut : bouton rond des réglages, record après une coupe et pièces dans leurs pilules, nombres rétrécis s'ils ne tiennent pas (C14 T3 : `TitleFrame`, `TitleLayout::best`, `coins`, `number_size`, `best_text`, `coins_text`) ; pastille « ×N » qui saute au retour de la fin après une série finie (C37 : `badge_change()`, `cues()`) ; présence d'un élément d'écran qui arrive ou part (`view::presence`, `Presence`, `Slide`, dans `ui_bricks.hpp`) ; présence du HUD (`view::hud_presence`) | `g2t/view/title_screen.hpp`, `g2t/view/ui_bricks.hpp`, `g2t/view/hud.hpp` |
| Menu pause et compte à rebours 3-2-1-« Go ! » (C13 T5, `view::PauseScreen`), écran de fin : score, distance et pièces qui défilent, record sous le score (ruban « Nouveau record ! » / « Premier record ! » qui frappe quand le score s'arrête, sinon « Record : N », C14 T4 : `OverFrame::previous_best`, `new_best`, `first_game`, `view::record_note`, `RecordNote`, `OverLayout::record`) ; C37 T5 : la suite des réussites (`OverFrame::balance`, solde en haut à droite `OverLayout::balance`, `plan()`, `celebration_time()`, `cues()`, toucher hors boutons qui pose tout) (`view::OverScreen`, `OverFrame`, distance lisible `format_distance`), écran « Nouveautés » : liste repliée qui défile à la molette et au doigt (lancer, bords effacés, seules les lignes visibles dessinées ; `view::NewsScreen`), écran des réglages (C32) : curseurs à 6 crans Musique et Effets (toucher la piste, glisser, flèches du clavier sur la ligne choisie ; `SettingsInput::changed`, `trial` pour le son d'essai), sélecteur « ‹ Auto › » de Graphismes (flèches, ligne, clavier ; `SettingsValues::quality`), boutons « Crédits » et « Retour » (`view::SettingsScreen`, `SettingsValues`, `SettingRow`, `kTopLevel`, `set_values` pour les valeurs de départ), écran des crédits ouvert depuis les réglages, liste qui défile (`view::CreditsScreen`) — chacun `feed`, `update(écran, précédent, …)`, `build`, `batch()`, `layout()` ; défilement d'une liste dans un panneau, molette, doigt et lancer (`view::ListScroll`, `ScrollTuning`) | `g2t/view/pause_screen.hpp`, `g2t/view/over_screen.hpp`, `g2t/view/news_screen.hpp`, `g2t/view/settings_screen.hpp`, `g2t/view/credits_screen.hpp`, `g2t/view/list_scroll.hpp` |
| Lire `CHANGELOG.md` tel quel (C13 T5) : titres de version datés, section « À venir », listes à puces, lignes continuées (`view::Changelog::parse`, `ChangelogLine`, `ChangelogKind`) ; numéro de version du jeu depuis le dernier tag git `v0.N.P` (`G2T_VERSION`, vide sans git) | `g2t/view/changelog.hpp`, `cmake/Version.cmake` |
| Caméra de l'écran titre (C13 T4) : présentation de trois quarts avant qui oscille, glissement autour de l'avion jusqu'à la caméra de course pendant le décollage (`view::title_camera`, `presentation_orbit`, `orbit_of`, `title_glide`, `Orbit`, `TitleCameraSettings`) ; laquelle montrer (`FrameContext::shot`, `CameraShot`) ; celle de la boutique (C15) : glissement de 1,2 s en arc depuis la caméra du titre, et retour, jusqu'à l'avion garé dans le hangar, légère oscillation, appareil cadré entier dans la place que lui laisse la boutique (C33 T5 : `CameraShot::Hangar`, `hangar_orbit`, `HangarFrame`, `HangarCameraSettings`, `HangarGlide`, `glide_camera`, `FrameContext::plane_room`) ; une caméra d'orbite autour de l'avion (`orbit_camera`) ; la livrée de l'avion, gardée tant que la nouvelle n'est pas sur le GPU (`FrameContext::plane_model`) | `g2t/view/title_camera.hpp`, `g2t/view/scene_view.hpp` |
| Interface (C12) : couleur sRGB avec opacité (`ui::Rgba`, `ui::rgba(0x243F78, 0.72f)`) ; police d'un atlas SDF (`ui::Font::parse`, `glyph`, `kerning`, `digit_advance`, `ui::decode_font_image`), lue sans bloquer (`ui::FontLoader`, `poll(files)`) ; texte : UTF-8 (`ui::decode_utf8`), mise en page (`ui::layout_line`, `measure`, `wrap`, chiffres à chasse fixe `ui::Digits::Tabular`) ; lot de quads de l'image, sans allocation (`ui::Batch`, 1024 quads : `box`, `star`, `coin`, `pie` (disque qui se vide comme une horloge, C25), `text` en deux passes, dégradé vertical du texte `TextStyle::bottom` ; icônes du shader `icon` et `ui::Icon` (dont `Magnet` et `Flame`, C25) ; bloc tourné `rotated(angle, pivot, dessin)`, C13 ; `BoxStyle`, `TextStyle`, `IconStyle`…), estompé pour une transition (`ui::faded`) ; dessiné en un appel (`ui::Renderer`) ; plusieurs écrans dans le lot de l'image (`Batch::append`, C13 T4 : un seul `draw` par image) | `g2t/ui/color.hpp`, `g2t/ui/font.hpp`, `g2t/ui/font_loader.hpp`, `g2t/ui/text.hpp`, `g2t/ui/batch.hpp`, `g2t/ui/renderer.hpp` |
| Mise en page de l'interface (C12) : échelle sur le petit côté, bornée (`ui::ScaleRule`, `ui::layout_scale`), l'écran en points avec sa zone sûre (`ui::Screen::of`, `normalized`), ancrages sur la zone sûre (`ui::anchored`, `Anchor`), empilement (`ui::below`, `Align`, `aligned`) ; zones touchables qui gardent leurs contacts (un toucher sur un bouton n'est jamais un swipe ; `ui::Buttons`, `ButtonResult`, `held`) | `g2t/ui/layout.hpp`, `g2t/ui/buttons.hpp` |
| *Tests* — la police du jeu lue une fois par `ui::FontLoader` (`game_font`) | `tests/support/ui_data.hpp` |
| Atlas SDF d'une police (C12) : image et métriques générées par `just font-atlas` (format : fiche C12, « Interfaces ») ; polices et caractères (`FONTS`, `CHARSET`, `ATLAS`) | `tools/ui/font-atlas.mjs`, `tools/ui/fonts.mjs`, `assets/fonts/` |
| Charte de l'interface (C12) : couleurs, tailles, rayons, marges du HUD et des menus (`UI_STYLE`) | `tools/ui/style.mjs` |
| Maquette de l'interface dans la galerie (C12) : lot de quads en un appel (texte SDF, boîtes arrondies, étoile, pièce : `UiBatch`, `Font`), HUD ancré sur la zone sûre (`drawHud`) | `tools/gallery/ui-batch.js`, `tools/gallery/interface.js` (`/interface.html`) |
| Maquettes des menus (C13) : briques (`makeKit` : titres en dégradé, boutons carrés et rangées, pilule, panneau, voile, icônes, texte ajusté), lot de la maquette avec dégradé du texte, rotation et icônes (`UiBatch.text(…, { bottom })`, `rotated`, `icon`), arrivée et départ (`presence`), un écran par fonction (`drawTitle`, `drawPause`, `drawCountdown`, `drawOver`, `drawNews` avec `parseChangelog`, `drawCredits` (ouverts par « Crédits » des réglages, C32) ; réglages de C17 T6 refaits par C32 T1 : `drawSettings`, trois lignes (curseurs à 6 crans `drawSlider` pour Musique et Effets, sélecteur « ‹ Auto › » `drawSelector` pour Graphismes, libellés en colonne, réglages alignés), « Crédits » et « Retour » en rangée sous le panneau, mise en page à part de la charte `SETTINGS_LAYOUT` (copiée dans `view::SettingsTuning`), leur look dans `MENU_STYLE.settings` (piste, bouton, curseur, sélecteur) ; liste de crédits qui défile dans un panneau, `drawLines`) ; écrans et transitions sur une ligne de temps, avec l'avion et les caméras (`compose`, `?screen=`, `?at=`) ; barre du haut et record de fin de C14 (`drawTopBar(…, shop)`, `recordNote`, `MENU_STYLE.over.record`, cas `?record=`) ; célébrations de C37 (suite de fin planifiée `overPlan`, gonfler `swellOf`, arriver `popOf`, étincelles `drawSparks`, charte `CELEBRATION_STYLE`, `?celebrate=`) ; charte des menus (`MENU_STYLE`, à part d'`UI_STYLE`) | `tools/gallery/menus.js`, `tools/gallery/interface.js`, `tools/ui/menu-style.mjs` |
| *Outils (JS)* — les courbes d'accélération du moteur, mêmes noms (`EASES`, `ease("cubic-out", t)`) | `tools/ui/ease.mjs` |
| Célébrations (C37) : gonfler et revenir (`view::swell_of`), arriver de grand ou de petit (`pop_of`), vol en arc (`arc_point`), mélange de couleurs hex (`mix_rgb`) ; étincelles d'interface 2D dans le lot de l'écran, budget par image (`spark_burst`, `SparkBudget`) ; sons que la vue demande à l'app (`Cheer`, `Cue`, `Cues`) ; suite planifiée de la fin de partie et ses sons (`over_plan`, `OverPlan`, `OverMoments`) ; charte `kMenuStyle.celebration` | `g2t/view/celebration.hpp` |
| *Outils (JS, C37)* — les gerbes sans état du moteur vues de face (`burstSpark`, copie de `anim::burst_spark` forme `Ring`, mêmes réglages et mêmes nombres ; `burstDistance`, `burstFall`, `burstDuration`) ; `mix64` de `core/random.hpp` sur BigInt | `tools/ui/burst.mjs` |
| Son (C17) : mélangeur temps réel sans allocation ni verrou (`audio::Mixer` : voies d'effets `play`/`stop`/`set_volume`/`set_pan`/`set_pitch` par `VoiceId` générationnel, vol de voix par priorité ; bus `Bus::Music`/`Bus::Effects` (`set_bus_gain`) ; pistes musicales sur une horloge commune en trames de 44,1 kHz (`set_music_track`, `music_frame`), gains tirés de contrôles continus (`set_music_control`, `MusicLaw`) ; pause qui fige tout (`set_paused`) ; limiteur ; rééchantillonnage Hermite si la sortie n'est pas à 44,1 kHz) | `g2t/audio/mixer.hpp` |
| Valeur qui glisse vers une cible sur un nombre de trames audio, depuis sa valeur de l'instant, sans relance pour la même cible (`audio::Ramp` ; c'est l'équivalent « domaine audio » d'`anim::Tween`) | `g2t/audio/ramp.hpp` |
| Sons décodés (`audio::Clip`, 16 bits entrelacés, `kSampleRate`, `SoundId`) ; décodage OGG Vorbis par tranches avec longueur exacte vérifiée (`VorbisDecoder`, `decode_vorbis`) ; catalogue `assets/sounds.json` (`SoundCatalog`, `SoundEntry`, `coin_steps`) ; chargement en arrière-plan, effets d'abord, décodage sous budget par image, sons voulus d'abord ou sautés (`SoundBank`, `SoundBankSettings::first`, `skip`) ; sortie sokol_audio en mode rappel : le fil du périphérique (natif) ou le rappel audio de la page mélange chaque bloc (1 024 trames, en natif comme sur le web) (`audio::Output` : `open`, `connect(LiveMixer&)`, `hold`, C20 T6) | `g2t/audio/clip.hpp`, `vorbis.hpp`, `sound_catalog.hpp`, `sound_bank.hpp`, `output.hpp` |
| Le mélangeur sur son propre fil (C20 T6) : côté jeu, les appels de `Mixer` (`play` → identifiant du jeu, `is_playing` jusqu'à ce que le côté audio dise la voix finie, `set_volume`, bus, musique…) puis `send()` une fois par image, qui passe les ordres de l'image ensemble ; côté audio, `render(span)` applique les ordres arrivés et mélange ; ordres répétés non renvoyés, ordres en attente gardés entiers ; au débordement, le dernier ordre d'une même chose remplace celui qui attend, les arrêts ont des places gardées (jamais perdus), le reste est compté (`dropped`, `D` de la ligne `snd` de `--perf`) ; attente des ordres mesurée (`take_wait`, `OrderWait`) ; ordres vers un mélangeur hors du programme, l'AudioWorklet du navigateur (`use_remote`, `RemoteMixer`) (`audio::LiveMixer`) ; les ordres eux-mêmes et leur application côté audio (`audio::Order`, `MixerBack`) | `g2t/audio/live_mixer.hpp`, `g2t/audio/orders.hpp` |
| Le son du jeu (C17 T4, T5, T7) : seul endroit qui relie le jeu au mélangeur, testable sans carte son (`app::GameSound` : `attach(catalogue)`, `step(game)` après chaque pas, `update(SoundScene)` une fois par image ; `sound_scene(flow, game, appuis)` ; volumes des réglages (C32) `set_music_level` / `set_effects_level` (niveaux 0 à 5, gain de bus `level_gain` selon la table `GameSoundSettings::level_gains`), son d'essai des effets `play_trial` (quand `Interface::take_trial()`), sons des célébrations demandés par la vue (`SoundScene::cues`, C37 ; musique baissée sous `sfx.series`), valeurs de départ `GameSoundSettings::music_level` / `effects_level`, que l'interface donne avec `Interface::settings()`) ; loi de la musique interactive (`app::music_law`, pistes `kMenuTrack`…, contrôles `kRaceControl` x / `kChaseControl` j, `kRaceRamp` = une mesure, `kChaseRamp` = deux temps) ; hauteur d'une pièce dans sa file (`coin_pitch`), panoramique d'un événement (`event_pan`) ; actions du joueur dans les menus, pour le clic (`GameFlow::take_presses`) | `app/game_sound.hpp`, `app/game_flow.hpp` |
| *Outils (JS, C17)* — synthèse d'un son décrit en données (voix : forme d'onde, glissement, sauts de hauteur, vibrato, enveloppe, filtres ; `renderVoice`, `renderEffect`), boucle sans couture de voix continues (`renderSteadyLoop`), queue repliée et écho en cercle pour une boucle (`wrapTail`, `loopEcho`), filtre (`svf`), note → Hz (`noteHz`), aléa à graine (`random`), crête et fondus (`normalize`, `fadeEnds`, `PEAK` = -1 dBFS) | `tools/audio/synth.mjs` |
| *Outils (JS, C17)* — boucle composée : séquenceur à 16 pas par mesure, accords, arpèges (`renderSong`, `parseBar`, `arpeggio`, `repeat` ; les deux morceaux de T1 ne sont plus générés, retirés au commit de la décision 15, dans l'historique git : `songs.mjs`) ; WAV 16 bits (`encodeWav`, `decodeWav`) ; saut à la couture d'une boucle (`seamJump`) | `tools/audio/sequencer.mjs`, `tools/audio/wav.mjs`, `tools/audio/seam.mjs` |
| *Outils (JS, C17)* — la liste des sons du jeu : identifiant, usage, sorte, volume prévu (`SOUNDS`, `fileOf`), musiques de l'utilisateur (`source`, `frames`, `MUSIC_SOURCES` = `assets-src/audio`), horloge musicale (`BEAT_FRAMES`, `BAR_FRAMES`), montée des pièces d'une file (`COIN_STEPS`, `coinPitch`) ; un son rendu ou lu (`renderSound`, `sourceOf`) ; le catalogue du jeu `assets/sounds.json` (écrit par `just sounds`) ; leur page de la galerie (`/sons.html`, avec course + poursuite en phase ; lire et décoder un son pour une page : `loadSound`, C37) | `tools/audio/sounds.mjs`, `tools/audio/render.mjs`, `tools/gallery/sons.js`, `tools/gallery/sound-files.js` |
| Taille du framebuffer, pixels par point (`platform::framebuffer_size`, `pixel_scale`) | `g2t/platform/display.hpp` |
| Caméra « runner » (C05) : basse et proche derrière l'avion, plus haute et centrée sur l'avion en portrait, suit avec un ressort (le sol porteur entièrement, une part du saut, pas le choc contre la paroi), courte secousse au choc, avion bas à l'écran, champ de vision élargi par la vitesse, zone sûre (`portrait_amount`, `view::RunnerCamera`, cadrage pur `runner_camera` / `runner_anchor`, réglages `RunnerCameraSettings`, résultat `CameraRig` = `Vec3d` de l'œil + `gfx::Camera`) | `g2t/view/runner_camera.hpp` |
| Attitude de l'avion à l'écran : roulis, tangage, lacet sur ressorts selon sa vitesse, à-coups au choc contre la paroi ou au heurt d'un obstacle (`view::PlaneAttitude`, `PlaneAttitudeSettings`, `jolt`) ; avion vivant en vol, houles et vibration calmées pendant les manœuvres, éteint par `life.amount = 0` (`plane_life`, `PlaneLife`, `PlaneLifeSettings`, `PlaneAttitude::live`, C18) ; rotation d'un modèle tourné vers +z à partir d'angles « avion » (`flight_rotation`) | `g2t/view/plane_attitude.hpp` |
| Vol de l'avion dans la simulation (`sim::Flight` : position réelle sur la grille même en plein mouvement, `apply(Command)`, `advance(dt, settings, ground)` sur le sol porteur du monde, saut en parabole et baissé `Hop` / `AirPhase` — baissé prolongé tant que quelque chose est au-dessus, `Ceiling`, `kNoCeiling` (C07) —, vitesse, chocs contre la paroi `impact` / `edge_bumps`) ; tous ses réglages en données (`sim::FlightSettings` : durées, courbes, vitesse ; grille et hauteurs tirées de `Lanes`) | `g2t/sim/flight.hpp` |
| Collisions (C06) : boîtes des modèles (`ShapeTable`), obstacle placé (`Obstacle`, `ObstacleId`, `QuarterTurn`, `quarter_turn`, `lane_mask`), obstacles fournis par le monde (`Obstacles::gather`, `kNoObstacles`), réglages (`CollisionSettings` : boîte de l'avion, coins, marche), contacts (`Contact`, `ContactSource`, `Face`, `Contacts`) | `g2t/sim/collision.hpp` |
| Ce que le monde fournit à la simulation (`Environment` : sol, obstacles, formes) ; ralentissement (`step(dt, speed_scale)`), obstacle traversé (`release`) ; les obstacles au-dessus de l'avion baissé (`Overhead`, la règle du baissé prolongé, pour la simulation et le validateur) | `g2t/sim/simulation.hpp` |
| Boîtes de collision du catalogue pour la simulation, boîte de l'avion recentrée (`view::collision_shapes`, `CollisionShapes`) | `g2t/view/collision_shapes.hpp` |
| Particules sans état (C11, C18) : explosion d'une graine et d'un instant, en étoile ou en cône, freinée, pesante ou montante, taille et aspect (maillage) au fil de la vie, variantes, culbute (`anim::BurstSettings`, `BurstShape`, `burst_spark` → `Spark`, `burst_looks`, `burst_duration`) ; dernières explosions en mémoire fixe (`BurstRing`) | `g2t/anim/burst.hpp` |
| Lignes de vent (C18) : traits autour de l'écran qui filent le long de la visée, aucun sous un seuil de vitesse, sans état, un lot, sans ombre (`view::wind_line`, `wind_density`, `WindLinesSettings`, `WindLine` ; `SceneView::add_wind`) | `g2t/view/wind_lines.hpp` |
| Retours des actions (C18) : bouffées au saut, à la retombée, au baissé, étincelles aux heurts, qui suivent l'avion (`view::ActionLook`, `ActionBurst`, `hop_burst`, `riding`) ; traînées aux bouts d'ailes en manœuvre, mémoire fixe, retirées par `on = false` (`view::WingTrails`, `WingTrailSettings`, `trail_strength`) ; dans la scène : `SceneView::add_unshadowed` (copie sans ombre), `add_streak` (trait d'un point à un autre) | `g2t/view/action_effects.hpp`, `g2t/view/wing_trails.hpp`, `g2t/view/scene_view.hpp` |
| Particules dans la vue (C18) : budget par image, dépassement compté, un maillage par aspect, explosions à instant connu (`burst`) ou émises dans un anneau fixe (`emit`, `draw_emitted`) (`view::Particles`, `ParticleEffect`, `ParticleMeshes`) ; aucun effet ne projette d'ombre : `SceneView::add_particle` (liseré complet, liste de rendu seule, T6), `add` réservé à ce qui a une ombre | `g2t/view/particles.hpp` |
| Provoquer un crash de debug (`rules::Game::crash_now`, option `--crash-at=<s>` / `?crash_at=`, C18) ; des gestes sans joueur pour une capture (`--moves=left@2,up@4`, natif, C18) | `g2t/rules/game.hpp`, `app/main.cpp` |
| Le crash dans la vue (`FrameContext::crash`, progression 0 à 1 donnée par l'app depuis `rules`) : explosion de C18 (éclair, boule de feu, fumée, débris, étincelles ; réglages `view::ExplosionLook`), ralenti sur le temps de l'animation seul (`slowed_time`), éclair blanc de l'interface (`flash_opacity`, `SceneView::flash`, `view::flash_veil`, dernier argument d'`app::Interface::build`), secousse forte et recul de la caméra (`RunnerCamera::crash`) ; petite secousse à tout heurt compté par les règles (`FrameContext::bumps`, `forgiven`, `view::counted_only`, `RunnerCameraSettings::bump_shake`) ; tremblement de la visée par « trauma » qui décroît (`view::tremor_angles`, `RunnerCamera::trauma`, réglages `trauma_*`, `tremor_*`) ; maillages de particules faits dans la vue (`upload_spark`, `upload_ball`, `upload_shard`, privés : `game/view/src/particle_meshes.hpp`) ; modèle de l'avion `kPlaneModel` | `g2t/view/scene_view.hpp`, `g2t/view/explosion.hpp`, `g2t/view/runner_camera.hpp` |
| Taille de la fenêtre en natif, pour une capture en portrait (`--window=390x844`, C18 ; avec `G2T_SAFE_AREA=iphone`) | `app/main.cpp` |
| Les pièces dessinées (C11) : un seul lot instancié, rotation décalée d'une pièce à l'autre et flottement tirés du temps joué, pop et étincelles des dernières prises, or qui luit (`CoinLook::glow`, par maillage jusqu'à `gfx::SceneRenderer::draw`) (`CoinLook`, `kCoinModel`, `FrameContext::taken` donné par l'app depuis `rules::GameState::taken`) ; une échelle par copie (`SceneView::add`, `gfx::Transform::scale`) | `g2t/view/scene_view.hpp` |
| Les deux jets de chasse autour de l'avion (C10) : arrivée, suivi avec retard borné, manœuvres, départ, capture (`view::JetEscort`, `JetEscortSettings`, `JetPose`) ; l'avion qui se rend (`view::surrender`) ; temps depuis la fin de partie pour les animations (`FrameContext::ended`) ; étape donnée par l'app depuis `rules::Chase` (`FrameContext::escort`, `EscortFrame`, `EscortStage`) ; modèle `kChaserModel` ; ce qui gêne un jet et la place devant l'avion, d'après les boîtes de collision (`view::way_of`, `JetWay`, `view::room_ahead`) | `g2t/view/jet_escort.hpp`, `g2t/view/scene_view.hpp` |
| *Tests* — `testing::playable_biomes` résout tous les décors jouables du manifeste. `testing::harbor_start` fixe le scénario de départ au port avec les cimes et la difficulté du jeu. | `tests/support/world_data.hpp` |
| Parcourir les boîtes de collision des obstacles d'une tranche de z, tournées et placées au temps donné, relatives à une origine (vue de debug, jets) : `view::for_each_obstacle_box` | `g2t/view/obstacle_boxes.hpp` |
| *Outils (JS)* — boîtes de collision d'une variante du catalogue en fil de fer rouge, à ajouter au modèle (`collisionBoxes`) ; affichées dans la galerie et la vue couloirs | `tools/gallery/render.js` |
| L'avion posé sur le dessus d'un obstacle (`sim::Perch`, `Flight::perch`, `land_on`), renvoyé par un obstacle flottant (`Flight::bounce`) | `g2t/sim/flight.hpp` |
| Une partie et ses règles : phases (`Phase`, dont le décollage `TakingOff` de C13, `RulesSettings::takeoff_time`, la simulation attend pendant ; `Ending`), réglages (`RulesSettings`), score (`Score` : distance × `RulesSettings::points_per_metre` × multiplicateur, C12), état (`GameState`), la partie qui possède la simulation (`rules::Game` : `push`, `step`, `state`, `previous`, `simulation`, `blend_alpha` pour dessiner la simulation figée après la partie) ; poursuite des jets (C10 : `Chase`, `chase_at`, heurt de debug `Game::bump_now`) | `g2t/rules/game.hpp` |
| Ce qui vient de se passer dans la partie (C17 T3) : liste fixe d'événements du pas (`rules::Game::events()` → `rules::Events`, `Event` : couloir, saut, plongeon, pièce et son rang dans la file, heurt, crash, bonus pris / fini, bouclier cassé, postcombustion, jets qui arrivent / repartent ; vidée au pas suivant, sans allocation) ; jets présents (`rules::jets_present`) ; gestes exécutés du pas (`sim::State::moves`) | `g2t/rules/events.hpp`, `g2t/rules/game.hpp`, `g2t/sim/simulation.hpp` |
| Afficher les bonus (C25) : bonus qui tourne dans son anneau, éclatement, pièces attirées, bulle du bouclier (`view::PowerUpLook`, `SceneView::add_power_ups`, `add_shield` ; bulle d'énergie : `gfx::Bubble`, programme `bubble` de `lit.glsl`) ; jauges du HUD (`HudFrame::power_ups`, style `powerUps`) ; postcombustion : flamme aux réacteurs (`SceneView::add_afterburner`), pièces en altitude, caméra raidie (`RunnerCamera::update(…, soaring)`) ; sensation de vitesse au-delà du haut de la rampe (`RunnerCameraSettings::boost_fov`, `WindLinesSettings::boosted_count`) ; démarrer chaque partie avec des bonus (`--bonus=magnet,shield` / `?bonus=magnet,shield`) | `g2t/view/scene_view.hpp`, `game/view/src/scene_power_ups.cpp`, `game/view/src/hud.cpp`, `app/main.cpp` |
| Les bonus dans la partie (C25) : durées par niveau et effets en données (`PowerUpRules`, `RulesSettings::power_ups`), temps restants (`GameState::power_ups`, `acts`), prises (`taken_power_ups`), bouclier (`untouchable_until`, `shield_broke`) ; score cumulé mètre par mètre au multiplicateur du moment (`Score::fly_to`, `earned`) ; sauts multipliés de la simulation (`sim::JumpBoost`, `Simulation::boost_jump`) ; vol au-dessus de tout de la postcombustion (`sim::Soar`, `Simulation::soar_up`/`soar_down`, sans collision ; `Game::soar`, `landing_grace` ; vitesse ×`soar_speed` amenée en douceur par `Flight::soar_share` ; volumes de capture bornés sous l'avion pendant ce vol, `PowerUpRules::soar_reach`, par `coin_pickup(…, soar)` et `power_up_capture`) | `g2t/rules/game.hpp`, `g2t/sim/simulation.hpp` |
| Les pièces dans la partie (C11) : volume de capture et valeur (`CoinRules`, `RulesSettings::coins`), compteur séparé du score et pièces prises (`GameState::coins`, `taken`), point d'extension de l'aimant et du ×2 (C25 : `coin_pickup`, `CoinPickup`) | `g2t/rules/game.hpp` |
| Sol porteur fourni par le monde. `Ground::surface` donne la hauteur sous chaque couloir. `Ground::climbable` indique si la montée se prend de face (rampe ou escalier, dernière marche vers le toit comprise). `Ground::flank` donne la hauteur de la paroi latérale (C07 T7b). | `g2t/sim/ground.hpp` |
| Hasard déterministe : hachage `mix64(x)`, `mix64(seed, valeur)` (splitmix64), petit générateur `Random` (`next`, `below(n)`, `unit()`) ; même seed, mêmes nombres partout (monde C07, seed de chaque partie C06) | `g2t/core/random.hpp` |
| Jour du calendrier sans heure ni fuseau (C31) : `Day`, `is_valid` (mois, années bissextiles), `day_number` (20261219), jour de la semaine (`weekday`, 0 dimanche), « 2026-12-19 » sans allocation (`format_day` → `DayText`), `parse_day` ; le jour de l'appareil, heure locale ou `Date` du navigateur (`platform::today`) | `g2t/core/calendar.hpp`, `g2t/platform/calendar.hpp` |
| Vitesse prévue après un temps de jeu, sans heurt (`FlightSettings::speed_at`) : celle du vol et celle avec laquelle le monde place ses rangées ; un vol qui part plus loin dans la progression (`Flight::start(…, flying_time)`, `Simulation(…, start_time)`, `rules::Game(…, start_time)`, C09 `--start-time=`) | `g2t/sim/flight.hpp` |
| La hauteur d'un saut à un instant (`FlightSettings::jump_lift`, C11 : l'arc des pièces) ; un vol qui part dans un autre couloir (`Flight::start(…, lane)`) | `g2t/sim/flight.hpp` |
| Hélicoptères mobiles (C24) — écrire la destination dans la grille. `.<` et `.>` glissent, `.[` et `.]` dérivent plus lentement. Le couloir voisin de départ doit être libre. `Piece::approach` donne le même décalage au rendu et aux collisions de `World::gather`, à distance de vol égale. | `g2t/world/segment.hpp`, `g2t/world/world.hpp` |
| Tronçons du monde (C07) : notation (`parse_cell`, `notation`, `Cell`, `Surface`, `Thing` — dont `Skybridge`, `LowScaffold`, `HighScaffold` de C08 ; règle « depuis le bord de la grille » partagée par `G`, `P`, `s`, `S` : `check_from_side` et une entrée `FromSide` dans `segment.cpp`), lecture et vérification de `segments.json` avec erreurs lisibles (tronçon, rangée, couloir) (`SegmentLibrary`, `check_rows`, `Heights`), entrée et sortie (`Portal`), classes de temps de réaction (`Reaction`, `kReactionTimes`) ; types d'obstacles d'un tronçon lus dans sa grille (`ObstacleType`, `ObstacleTypes`, `type_bit`, `types_of`, `Segment::types`, C09) ; premier écart le plus court d'un tronçon (`Segment::lead`) et rangée d'entrée ou de sortie sans saut ni baissé obligatoire (`Portal::free`, C09 T7) ; ajouter un type d'obstacle (une lettre) : recette au §11 de [`docs/GUIDE-TRONCONS.md`](docs/GUIDE-TRONCONS.md) (C08) | `g2t/world/segment.hpp` |
| Le monde généré (C07) : assemblage seedé et raccords, fenêtre glissante sans allocation, sol et obstacles pour la simulation, pièces à dessiner, blocs placés (`World`, `WorldSettings`, `Block`, `Piece`, `models::`) ; distance prévue sans heurt (`planned_distance`) ; la même partie depuis son début (`restart`), la pièce d'un obstacle (`piece_of`) ; un seul tronçon en boucle (`WorldSettings::forced_segment`, C19, `--segment=`) ; une partie qui part plus loin dans la progression (`reset(seed, start, start_time)`, `start_time()`), temps prévus des rangées d'un bloc et palier qui l'a choisi (`Block::first_row_time`, `last_row_time`, `tier`, `hardest`, C09) | `g2t/world/world.hpp` |
| Les pièces (C11) : formes `CoinPath` (ligne, arc, ligne basse), `Coin`, `CoinRoute`, réglages `CoinSettings` (`WorldSettings::coins` : espacement, dégagement, portée sous un obstacle) ; placées avec leur bloc (`Block::placed_coins`, `coin_routes`, `dropped_coins`), parcourues par `World::for_each_coin`, retrouvées par `World::coin(CoinRef)` ; pièces prises d'une partie, en mémoire fixe (`TakenCoins` : un bitset par bloc de l'anneau, les dernières prises et leur instant) ; le test de capture balayé d'une pièce, commun aux règles et au validateur (`captures`) | `g2t/world/coins.hpp`, `g2t/world/world.hpp` |
| Sillage (C41). `BiomeScene::water_level` active les traînées à la surface. `world::water_level_at` suit le raccord des dalles, indépendamment du fondu du ciel. | `g2t/world/decor.hpp`, `g2t/world/biome.hpp` |
| Raccord des décors (C51). `DecorLayer::setback` et `BiomeScene::crossing` composent chaque rive. `view::CrossingPath` relie les pistes et place les voies, `CrossingFlight` accompagne la courbe. `SceneView::add_banks` et `add_interlude` dessinent la traversée. `gfx::SurfaceBand` oriente la teinte du rivage. `world::ground_joint` reste la référence du raccord droit. | `g2t/world/decor.hpp`, `g2t/world/biome.hpp`, `g2t/gfx/scene_renderer.hpp`, `g2t/view/crossing_path.hpp`, `g2t/view/crossing_flight.hpp`, [guide des biomes](docs/GUIDE-BIOMES.md) |
| Pales sans collision (C39). Le champ `rotors` du biome fixe le parent, le moyeu et le pivot par variante. `for_each_scene_decor` et `World::for_each_scene_piece` donnent la scène de chaque placement. `view::rotor_pose` réemploie `part_pose` et l’horloge des hélices. | `g2t/world/biome.hpp`, `g2t/view/scene_view.hpp`, `g2t/view/craft_look.hpp` |
| Le décor d’un bloc (C38) se règle dans `BiomeScene`. `view::biome_layout` vérifie les modèles du catalogue et résout le premier tronçon pour le jeu et le validateur. `WorldSettings::biomes` réunit ces réglages par décor. `PieceModels` décrit les rôles de la grille. `for_each_decor` parcourt les rangées de `DecorLayer` ou les tours sans allocation. | `g2t/world/biome.hpp`, `g2t/view/biome_layout.hpp`, `g2t/world/decor.hpp` |
| Les tours de décor du monde (C07, B6) : sous les couloirs libres et sur les côtés, sans état ni collision ni allocation, la même seed donne la même ville (`for_each_decor_tower`, `DecorSettings`, `DecorTower`, `decor_block`) ; les couloirs où le monde a quelque chose de bâti (`standing_lanes`) | `g2t/world/decor.hpp` |
| La piste de départ (C13 T3) : posée avant le départ du monde, l'avion y attend `run` mètres avant, sans tour de décor dans son dégagement (`world::Runway`, `World::runway()`, `RunwaySettings` dans `WorldSettings`, `in_clearing`) ; le hangar de la boutique sur le sommet voisin, sa porte, son pont, son dégagement (C15 : `Runway::hangar`, `world::Hangar`, `HangarSettings`, `kCimesHangar`) ; le décollage dans la vue : pose de l'avion et hauteur de la caméra de course pendant la montée (`view::takeoff_pose`, `takeoff_camera_below`, `TakeoffLook`, `RunnerCamera::update(…, height)`) | `g2t/world/runway.hpp`, `g2t/view/takeoff.hpp` |
| L'ambiance d'un biome (C16) : lumière, ciel, brouillards en données, couleurs sRGB `#RRGGBB`, lecture vérifiée de `assets/world/ambiances/<nom>.json` (`world::Ambiance`, `AmbianceLight`, `read_ambiance`) ; méthode et « que changer pour quel effet » : [`docs/GUIDE-BIOMES.md`](docs/GUIDE-BIOMES.md) ; posée sur le rendu par `view::SceneView::set_ambiance` ; biomes d'un modèle du catalogue (`assets::Entry::biomes`) ; le biome et ses ambiances pondérées (`assets/world/biomes/<biome>.json`, `world::Biome`, `read_biome`), l'ambiance d'une partie tirée de sa seed sans toucher aux tirages du monde (`pick_ambiance`), nom de fichier de données sûr (`is_data_name`) | `g2t/world/ambiance.hpp`, `g2t/world/biome.hpp`, `g2t/view/scene_view.hpp` |
| La difficulté d'une partie (C09) : paliers en secondes de vol, linéaires entre deux, une marche avec deux paliers au même moment (`Tier`, `Progress`, `progress_at`), tempo, respirations (le blanc de chaque raccord) et rapprochement des tronçons — début du raccord et premier écart du suivant — par palier (`Tier::tempo`, `Tier::breath_scale`, `Tier::spacing`, `Block::tempo`), types débloqués par palier (`Tier::unlocks`, `Progress::unlocked`) et présentations des nouveaux types (`Presentations`, `Block::presents`), lecture vérifiée de `assets/world/difficulty.json` sur `sim::FlightSettings` et `WorldSettings` (`read_difficulty`), la courbe de C07 en secondes (`kC07Tiers`) ; lecture d'un JSON du monde avec erreurs lisibles, clés inconnues refusées (`json::Reader`, privé : `game/world/src/json_reader.hpp`) | `g2t/world/difficulty.hpp` |
| Le validateur du monde (C07, B4) : recherche d'un chemin avec le temps de réaction (`check`, `CheckSettings` — `reaction` imposée, `notice` pour un vrai préavis —, `Feasibility` et le chemin le plus simple, `Blocked`, `Decision`, `Move`), rejeu dans la vraie `sim::Simulation` (`replay`, trace de l'avion), un tronçon seul à vitesse fixe (`check_segments`), à un tempo donné (`CheckSettings::tempo`, C09) avec les modèles du décor (`CheckSettings::pieces`, C38) ; fenêtres des changements de couloir forcés, avec la boîte de l'avion (`lane_windows`, avec un tempo et les modèles du décor, `LaneWindow`, `least_window`) | `g2t/world/feasibility.hpp` |
| Les bonus dans le monde (C25) : `PowerUp` et ses noms (`parse_power_up`), modèles (`power_up_model`, `kPowerUpHalo`), fréquence en données (`PowerUpSettings`, `WorldSettings::power_ups`, `powerUps` de `difficulty.json`), emplacements `*` allumés ou non (`PowerUpSpot`, `Block::power_up_spots`), les allumés (`World::for_each_power_up`, `World::power_up(PowerUpRef)`), les dernières prises (`TakenPowerUps`) ; pièces en lignes calculées par indice, sans liste (`SkyCoins`, postcombustion ; celles d'une tranche de z : `for_each_between`) ; le validateur les vole comme des pièces (`CoinCheck::power_ups`, `lit`) | `g2t/world/power_ups.hpp`, `g2t/world/world.hpp`, `g2t/world/feasibility.hpp` |
| Le validateur des pièces (C11) : chaque file volée seule dans son couloir, rien touché, toutes prises (`check_coins`, `CoinCheck`, `CoinProblem`) ; `CheckSettings::coins` (volume de capture) pour que `check_segments` les vérifie aussi | `g2t/world/feasibility.hpp` |
| *Outils (JS)* — notation des tronçons : lire une grille (`parseGrid`), variantes (`mirror`, `shift`), `signature` ; les motifs de A4 (`MOTIFS`) ; construire `segments.json` depuis les lots (`buildSegments`, `segmentsJson`) ; méthode pas à pas : [`docs/GUIDE-TRONCONS.md`](docs/GUIDE-TRONCONS.md) | `tools/world/grid.mjs`, `motifs.mjs`, `build-segments.mjs` |
| *Outils (JS)* — le monde des cimes dans la galerie : brouillard en hauteur (`heightFog`, `addHeightFog`), tours de décor (`decor`), `hash` ; planche des tronçons (`segments.html`) | `tools/gallery/peaks.js` |
| *Outils (C++)* — le validateur sur tous les tronçons (150 et 275 m/s) et des milliers de seeds, rapport `build/world/segments-report.json` (`just world-check`) ; écrire du JSON à la main (`tools::JsonWriter`, écrit avant que le writer de yyjson soit compilé, C30) ; rapport de progression minute par minute et empreinte des mondes (`tools::measure_progression`, `print_progression`, `write_progression`, C09) ; travail en parallèle (`tools::in_parallel`) | `tools/world-check/` |
| *Tests* — boîtes de collision du vrai catalogue (`game_shapes`), tronçons écrits dans la notation pour un test (`TestSegment`, `test_library`, `segments_json`), tronçons du jeu (`game_library`) | `tests/support/world_data.hpp` |
| Somme de contrôle CRC-32 d'octets ou d'un texte (`crc32`, constexpr), pour détecter un bloc abîmé (C30) | `g2t/core/checksum.hpp` |
| La sauvegarde (C30) : réglages et profil gardés sur l'appareil, lus au démarrage, écrits seulement quand ils changent (au plus une fois toutes les 3 s, tout de suite avec `flush`), secours, document abîmé mis de côté, version plus récente ou document illisible jamais réécrits (`save::Saves` : `load`, `settings`, `profile`, `change_settings`, `change_profile`, `update(now)` chaque image sans allocation, `flush`, `device`) ; afficher la sauvegarde au journal (`save::log_dump`, `--save-dump`) | `g2t/save/saves.hpp` |
| Contenu des documents (C30) : réglages clé → valeur (`save::Settings`, `SettingValue`, `flag`, `number`, `word`, `has`, `set`, `erase`), profil en champs fusionnables (`save::Profile` : `best`, `sets`, `counters`, `latest` ; `best_of`, `has`, `total`, `latest_of`), fusion de deux profils (`save::merge`) ; lecture et écriture (`write_settings`, `read_settings`, `write_profile`, `read_profile`, `Loaded`, `DocumentInfo`) | `g2t/save/documents.hpp` |
| La progression du joueur (C14) : clés du profil et des réglages (`progress::keys` : `best_score`, `best_distance`, `coins_earned`, `coins_spent`, statistiques `games`, `distance`, `coins_taken`, `crashes`, types rencontrés `met_obstacles` ; réglages de C32 `music_level`, `effects_level`, `quality`, anciens interrupteurs `music`, `effects` lus pour la migration) ; la partie qui vient de finir entre deux états des règles, crash ou abandon, comptée une fois, sans allocation (`progress::finished(previous, state)` → `FinishedGame`), la partie en cours quand le joueur quitte le jeu (`progress::left(state)`) ; ses changements du profil et le record battu ou non (`record` → `Outcome` : `previous_best`, `new_best`, `first_game`) ; ce que le profil montre (`standing` → `Standing` : record, solde de pièces, parties) ; types rencontrés pour le monde (`met_types`) ; réglages de l'appareil, volumes 0 à 5 et qualité, avec migration des interrupteurs de C17 (`player_settings`, `settings_differ`, `set_player_settings`, `PlayerSettings`, `QualityChoice`) | `g2t/progress/progress.hpp` |
| La progression dans l'app (C14 T2) : réglages lus au démarrage et écrits quand ils changent, partie finie enregistrée après chaque pas, types rencontrés donnés au monde, dernier résultat et valeurs à montrer (`app::GameProgress` : `settings`, `keep_settings`, `prepare`, `step`, `close` à la fermeture, `last`, `standing`) | `app/game_progress.hpp` |
| Tutoriel du premier vol (C42). Premier départ enregistré dans le profil (`app::GameProgress::first_departure`, `departed`), approche guidée (`world::World::start_tutorial`, `clear_tutorial`), temps de vol et indication du geste (`app::GameFlow::flight_frame`, `hint`, `view::FlightHint`). Priorité au glissement dès le départ sur Android et navigateur tactile (`platform::read_device().touch_primary`) ou dès le premier toucher. Après la traverse, C46 propose un double toucher ou double clic avec un Hoverboard gratuit via `GameFlow::carpet_supply` | `app/game_progress.hpp`, `app/game_flow.hpp`, `g2t/world/world.hpp`, `g2t/view/hud.hpp` |
| Les livrées de la boutique (C15) : catalogue lu dans `assets/liveries.json`, nom, palier, prix, modèle, couleurs des pastilles (`progress::LiveryCatalog::parse`, `Livery`, `find`, `index_of`, `standard`) ; acheter, porter, ce qui est possédé et porté, retour à Aerolis pour un identifiant inconnu (`progress::buy` → `Purchase`, `wear`, `owns`, `worn`, clés `liveries`, `livery`) | `g2t/progress/liveries.hpp`, `g2t/progress/shop.hpp` |
| *Tests* — le catalogue des livrées du jeu lu une fois (`game_liveries`), un fichier des assets en texte (`game_asset`) | `tests/support/shop_data.hpp` |
| L'écran de la boutique (C15 T5) : solde, « Hangar », nom et palier de la livrée regardée, bande de cartes (glisser, molette, flèches ; toucher = regarder, et porter si possédée), « Retour », action (prix, grisé avec « Il manque N », « Équipée »), « Acheter ? » sous un voile, « Chargement… » ; arrive vers la fin du glissement de la caméra et sort au début du retour (`view::ShopScreen` : `feed` → `ShopInput{intent, wear, buy}`, `update(écran, précédent, ShopFrame, dt)`, `build`, `looked`, `plane_room()` ; `ShopCard`, `ShopTier`, `ShopLayout`, `ShopTuning`) | `g2t/view/shop_screen.hpp` |
| La boutique dans l'app (C15 T5) : catalogue des livrées lu au démarrage, cartes tirées du profil, achat puis port écrits dans la sauvegarde, modèle de l'avion à dessiner (livrée regardée ou portée, demandée en priorité, l'ancienne gardée tant qu'elle n'est pas là ; hangar demandé aussi) (`app::GameShop` : `load`, `update`, `frame`, `wear`, `buy` ; ordres de l'écran `GameFlow::take_shop` → `ShopOrders`) ; horloge murale de la sauvegarde (`save::Saves::wall_time`) | `app/game_shop.hpp`, `app/game_flow.hpp` |
| Améliorations du Hangar (C43) — niveaux par bonus du profil (`progress::power_up_levels`), prix du passage suivant (`upgrade_price`), achat du niveau visé (`buy` avec `world::PowerUp`), `app::GameShop::levels` et `upgrade`. Au départ, `rules::Game::set_power_up_levels` applique les cinq niveaux. `PowerUpRules::duration(bonus, niveau)` donne l'aperçu et `duration(bonus)` la durée jouée. | `g2t/progress/shop.hpp`, `app/game_shop.hpp`, `g2t/rules/game.hpp` |
| Achats en début de vol (C47) — `GameFlow::offers` fournit les deux emplacements du HUD. `HudInput::offer` laisse les gestes de pilotage passer. Après chaque pas, `GameFlow::buy_offers` fait enregistrer la dépense par `GameShop::buy_for_flight` avant `rules::Game::activate`, puis les missions et le son lisent les événements. | `app/game_flow.hpp`, `app/game_shop.hpp`, `g2t/progress/shop.hpp`, `g2t/view/hud.hpp`, `g2t/rules/game.hpp` |
| Hoverboard (C46) — `GameFlow::can_deploy_carpet` indique si le vol permet un déploiement. E, un double toucher ou un double clic sur la piste envoient `sim::Command::Carpet`. `GameState::carpet` conserve le temps restant et l'instant de rupture. | `app/game_flow.hpp`, `g2t/rules/game.hpp`, `g2t/sim/command.hpp`, `g2t/view/hud.hpp` |
| Stock de Hoverboards (C46) — `progress::carpets` lit le stock du profil. `GameShop::buy_carpet` achète une unité en boutique. Au pas accepté, `GameShop::take_carpet` utilise une unité ou, à zéro, achète et utilise en une écriture au tarif `progress::kCarpetPrice`. `rules::CarpetSupply` garde la sauvegarde hors des règles. | `g2t/progress/shop.hpp`, `app/game_shop.hpp`, `g2t/rules/game.hpp` |
| Rendu du tapis (C46) — `FrameContext::carpet` transmet les temps à `CarpetMotion::update`. `CarpetRide` sépare l'orientation de l'appareil et celle du tissu. `HudLayout::carpet` réserve l'emplacement de la jauge et des secondes restantes pendant la protection uniquement. | `g2t/view/carpet.hpp`, `game/view/src/scene_carpet.cpp`, `g2t/view/scene_view.hpp`, `g2t/view/hud.hpp` |
| Onglet Bonus (C43) — `ShopFrame::bonuses` contient les cinq `ShopBonus`. `ShopInput::upgrade` transmet la confirmation (`UpgradeOrder`, bonus et niveau visé). Le symbole `view::power_up_badge` est partagé avec la jauge en vol. Maquette de la galerie dans Interface, `?screen=shop&tab=bonus&shop=rich`. | `g2t/view/shop_screen.hpp`, `g2t/view/hud.hpp`, `tools/gallery/menus.js` |
| Personnages articulés (C53, C56) — `craft_motion` suit le saut, la réception et l’esquive. `craft_pose` donne les poses du corps et des pièces, `craft_nozzles` les départs des jets sur ces poses. `runner_motion` gère le retard des pièces mobiles et les transitions entre foulée, Hoverboard et jetpack. `SceneView::ride_carpet` place les appuis dans le repère du plateau. | `g2t/view/craft_look.hpp`, `game/view/src/craft_look.cpp`, `game/view/src/scene_view.cpp`, `tools/assets/crafts.mjs` |
| Les appareils du hangar (C33) : catalogue lu dans `assets/crafts.json` (nom, prix, `centre`, traînées, explosion, tuyères, pièces qui tournent, livrées et modèles de leurs pièces ; `progress::CraftCatalog::parse`, `Craft`, `CraftPart`, `find`, `index_of`, `standard`, `craft_of`) ; appareils achetés, porté, livrée par appareil (`progress::owns(profil, appareil[, livrée])`, `flown`, `worn(profil, appareil)`, `fly`, `buy(profil, appareil, …)`, clés `crafts`, `craft`, `livery.<id>`) ; lecteurs JSON communs des catalogues (`detail::read_livery`, `read_point`…) | `g2t/progress/crafts.hpp`, `g2t/progress/shop.hpp`, `game/progress/src/catalog_reader.hpp` |
| Les missions et le défi du jour (C31) : fichier `assets/progress/missions.json` (`progress::MissionBook::parse`, `written`, `series(n)` écrite ou tirée au-delà, `challenges`, `MissionSettings`), texte d'une mission (`describe` : « Volez 1,5 km en une partie ») ; série en cours et multiplicateur recalculés du profil (`series_done`, `multiplier`, `current_missions` → `Missions`, `Task` ; clés `missions_done`, `series_done`, `challenge_days`, compteurs `mission.<série>.<id>`) ; compter une partie à partir des événements des règles, sans allocation (`MissionRun` : `begin`, `step` → missions accomplies à ce pas, `progress`, `done` ; `GameTally`, `Tally`, `Measure`, `Scope`) ; partie finie (`finished_tally`, `record_missions` → `MissionOutcome`) ; défi du jour (`day_seed`, `challenge_of` → `Challenge`, `challenge_won`, `meets`, `record_challenge`) | `g2t/progress/missions.hpp` |
| Les missions dans la vue (C31) : une mission telle que l'app la donne (`view::MissionLine`), son compte (`count_text` : « 1,8 / 3 km »), sa part (`share_of`), le jour en français (`day_text` : « Samedi 19 décembre ») ; étoile allumée ou éteinte, barre de progression, rangée d'une mission, en-tête « Série N » / « ★ ×M » (`mission_star`, `progress_bar`, `mission_row`, `MissionRowLook`, `count_width`, `missions_header`) ; l'écran Missions ouvert par le titre (`view::MissionsScreen`, `MissionsFrame`, `MissionsTuning`, `MissionsLayout` ; charte `kMenuStyle.missions`) ; dans l'app, le livre lu, l'écran nourri du profil et du jour (`app::GameMissions` : `load`, `update`, `frame`, `multiplier`) ; la partie que les écrans lancent (`GameFlow::take_launch`, `Launch`) ; en jeu (T5) : comptées après chaque pas, parties enregistrées avec le défi, monde du jour, multiplicateur donné aux règles (`GameMissions::launch`, `step`, `close`, `pause`, `over`, `fresh`) ; texte copié de taille fixe (`view::MissionText`), panneau du menu pause (`PauseMissions`), lignes de fin (`OverFrame::missions`, `OverMissions`), bandeau en vol (`view::MissionBanner`, C37 : `BannerItem`, bandeau du défi réussi) | `g2t/view/mission_bricks.hpp`, `g2t/view/missions_screen.hpp`, `g2t/view/mission_banner.hpp`, `app/game_missions.hpp`, `app/game_flow.hpp` |
| Multiplicateur de score venu d'ailleurs que les bonus (C31 : celui des missions ; ×2 du bonus par-dessus) : `rules::Score::base`, `rules::Game::set_score_base` ; monde d'une partie choisi (défi du jour) : `rules::Game::play_seed` | `g2t/rules/game.hpp` |
| Un appareil dans la vue (C33 T3) : ce qui est dessiné (modèle, `centre`, traînées, explosion, tuyères, pièces) en mémoire fixe, l'avion de ligne par défaut (`view::CraftLook`, `kAirlinerLook`) ; pose d'une pièce qui tourne au temps `t` (`view::part_pose` → `PartPose`) ; un point de l'appareil dans le monde (`SceneView::craft_point`) ; depuis le catalogue (`app::look_of(craft, livery)`) ; carrousel d'appareils du hangar, flèches, glisser, points, prix et cadenas (`ShopFrame::crafts`, `ShopInput::craft`, `ShopLayout::craft`/`chip`/`dots`/`previous`/`next`/`room`, `GameShop::choose`) ; cadrer l'appareil garé entier dans une partie de l'écran (`ShopScreen::plane_room` → `FrameContext::plane_room`, `view::HangarFrame`, `hangar_orbit`) ; régler le solde au lancement (`progress::set_balance`, option `--coins=`) | `g2t/view/craft_look.hpp`, `g2t/view/shop_screen.hpp`, `app/game_shop.hpp` |
| Types d'obstacles déjà rencontrés, jamais présentés de nouveau (C14 : `World::set_known_types`, `known_types`, lus au prochain `reset`) ; types des tronçons atteints par l'avion depuis le `reset` (`World::met_types`, `rules::GameState::met`) ; une partie transmet les siens aux suivantes (`rules::Game`) | `g2t/world/world.hpp`, `g2t/rules/game.hpp` |
| Les quatre règles de fusion (C30, décision 9) : le plus grand (`save::Highest`), la réunion (`IdSet`), un compteur par appareil (`DeviceCounter`), le plus récent (`Latest`) ; `merge` de chacun | `g2t/save/mergeable.hpp` |
| Document JSON versionné (C30) : en-tête, somme de contrôle, migrations « version N → N+1 » sur l'arbre de yyjson (`save::Format`, `Migration`, `read_document`, `new_document`, `write_document`, `ReadError`, `ReadProblem`) ; date UTC lisible (`format_utc`, `parse_utc`) | `g2t/save/json_document.hpp` |
| *Tests* — les documents exemples de `tests/data/save/` (`sample_settings`, `sample_profile`, `sample_info`, `kSampleDevice`, `kSampleTime`) ; un fichier de `tests/data/` en texte (`test_data`) | `tests/support/save_data.hpp` |
| Assertions, logs | `g2t/core/assert.hpp`, `g2t/core/log.hpp` |
| *Outils (JS)* — construire un modèle 3D par programme : formes (`box`, `cylinder`, `extrude`, `prism`, `beam`, `lathe`, `loft` (sections le long de z : fuselages, C10), `tube` (barre ronde le long d'un chemin : aimant, ressort, C25), `repeat`), `Mesh` (déplacer, tourner, fusionner), faces plates et couleurs de sommets (`toArrays`), écriture `.glb` optimisée (`writeMesh`, `writeGlb`) | `tools/assets/modeling/` |
| *Outils (JS)* — conserver les ouvertures et les flèches d’un obstacle pendant le chargement avec `silhouette(params)` (192 triangles au maximum), déclarer une grande section de décor avec `tile: true` | `tools/assets/catalog.mjs`, `tools/assets/model-list.mjs`, exemple dans `tools/assets/families/port-span.mjs` |
| *Outils (JS)* — voir tous les modèles et variantes, leurs chiffres et l'échelle (`just gallery`, Vite + three.js, outil de développement jamais livré) | `tools/gallery/` |
| *Outils (JS)* — collection de Mons et Bruxelles hors du catalogue du jeu, GLB et galerie autonome (`just belgium`) | [Modèles et références](docs/MONS-BRUXELLES.md), `tools/assets/belgium/`, `tools/gallery/belgium/` |
| Dimensions de la grille en C++ : 3 couloirs (46 m) et hauteurs de l'avion (roulage, étage haut, saut, baissé) (`sim::kLanes`, `lane_x`), copie de `lanes.mjs` vérifiée par `tools/assets/tests/lanes.test.mjs` ; `FlightSettings::lanes` en dérive | `g2t/sim/lanes.hpp` |
| *Outils (JS)* — dimensions de la grille : 3 couloirs et hauteurs de l'avion (`LANES`, `laneX`, `poses`), validées en C22 puis C05, source de `sim/lanes.hpp` ; vue `/lanes.html` de la galerie | `tools/assets/lanes.mjs` |
| *Outils (JS)* — importer un modèle fait à la main (`.glb`/`.gltf`, Blender…) au style du jeu : couleurs ramenées à la palette (`nearestRole`), faces plates (`importModel`, `documentToMesh`) ; entrée `source` de `models.mjs` | `tools/assets/import-model.mjs` |
| *Outils (JS)* — couleurs du jeu par rôle (`PALETTE`, `linearColor("facade")`) : ne jamais écrire un code couleur dans un modèle ; rôles de C08 : `dodge` (flèches d'esquive), `scaffold.net`, `scaffold.plank` | `tools/assets/modeling/palette.mjs` |
| *Outils (JS)* — le code visuel des esquives (C08) : une flèche vers le bas (se baisser) ou vers le haut (sauter) en relief sur la surface du modèle, face à l'avion, jamais coplanaire, couleur `dodge` (`dodgeArrow`, exporté par `tools/assets/modeling/index.mjs` ; exemples : familles `cimes-skybridge`, `cimes-scaffold`, `helicopter`) | `tools/assets/modeling/dodge.mjs` |
| *Outils (JS)* — hauteurs du monde des cimes (C07) : coupe des tours dans le brouillard, toit, marches, rampe, hauteurs des objets (`CIMES`, `fromFloor` ; « se baisser » `duckBottom`, « sauter » `loadBottom`, réutilisés par C08) ; familles `cimes-*` et `helicopter` (dont `cimes-skybridge` et `cimes-scaffold`, C08 : un obstacle porté depuis le bord de la grille, modèles d'exemple pour un nouveau type) ; boîtes de collision données autour d'un modèle en construction, ramenées à son échelle commune (`recentredBoxes`) ; la tour d'un pont posé sur un sommet (`shaft`, `crown`, `chamfered`, `frustum`, `beamY` de `cimes-runway.mjs`, partagés avec le hangar de C15 : `cimes-hangar.mjs`, sa porte `doorway`) | `tools/assets/cimes.mjs`, `tools/assets/families/`, `tools/assets/modeling/mesh.mjs` |
| *Outils (JS)* — vue des cimes de la galerie (`/cimes.html`) : un parcours écrit dans la notation des tronçons, posé avec les vrais modèles, l'avion, la grille, le décor et le brouillard en hauteur | `tools/gallery/cimes.js` |
| *Outils (JS)* — les livrées de l'avion pour la boutique (C15) : liste, paliers et prix (`LIVERIES`, `TIERS`, `priceOf`), chacune un argument de `buildPlaneMesh` (dérive peinte : `tail`) ; id du modèle de chacune (`liveryModel`), catalogue du jeu `assets/liveries.json` (`liveryCatalog`, écrit par `just assets`) ; l'avion d'une livrée construit dans une page de la galerie, à l'échelle commune (`liveryPlane`, `render.js`) ; planche `/livrees.html` (l'avion sur la grille au-dessus du décor des cimes) ; maquette de la boutique dans la page « Interface » (`drawShop`, `SHOP_STYLE` de `menus.js`, `?screen=shop`) ; maquette des missions (C31 T3 : `drawMissions`, `drawMissionBanner`, `drawMissionsOver`, missions du menu pause `drawPause(…, missions)`, leur charte `MENU_STYLE.missions` (`MISSIONS_STYLE` de `menus.js`, C31 T4), `?screen=missions|banner|pause`, `?missions=`, `?day=`) | `tools/assets/liveries.mjs`, `tools/gallery/render.js`, `tools/gallery/livrees.js`, `tools/gallery/menus.js` |
| *Outils (JS)* — ailes et dérives peintes (C48). `paintedHalf` construit une demi-aile profilée à partir de sections, `decoratedWing` en fait une paire. `creaseNormals` conserve les arêtes vives et lisse les raccords entre couleurs. `toArrays` et `writeMesh` acceptent un angle de lissage en degrés. | `tools/assets/families/craft-paint.mjs`, `tools/assets/modeling/mesh.mjs`, `tools/assets/modeling/glb.mjs` |
| *Outils (JS)* — pièces d’avions classiques (C48). Fuselage à filets, verrière, hublots, dérive, roues et nacelle détaillée (`fuselage`, `cockpit`, `windows`, `fin`, `tyre`, `turbofan`). | `tools/assets/families/craft-airframe.mjs` |
| *Galerie* — `galleryLooks(craft)` (C48) donne les deux exclusivités d’un appareil classique dans l’ordre proposé pour C49. Seule la galerie Appareils les ajoute à sa copie des livrées. | `tools/gallery/collections.js`, `tools/gallery/appareils.js` |
| *Outils (JS)* — les appareils du hangar (C33) : liste, livrées, prix (`CRAFTS`, `SKETCHES` : les candidats esquissés pour la galerie seulement), maillages en coordonnées finales (`craftMeshes`, `sketchMesh`, `recentreShift`), points d'attache (`craftRig`), boîte de collision commune et limites de l'avion de ligne (`PLANE_BOX`, `AIRLINER_BOUNDS`, `CENTRE`) ; familles `craft-*` (pièces communes : `craft-shapes.mjs`) ; une couleur de livrée `#RRGGBB` acceptée comme rôle par `linearColor` ; mesure de l'encombrement et du remplissage d'une boîte vue de derrière, de dessus, de côté (`fill`, `cover`, `FIT`, `swept`, `holds`) ; un `Mesh` dans une page de la galerie (`meshObject`, `render.js`) ; planche `/appareils.html` | `tools/assets/crafts.mjs`, `tools/assets/craft-fit.mjs`, `tools/assets/families/craft-*.mjs`, `tools/gallery/appareils.js` |

Les exemples d'usage sont dans la section « Interfaces » de chaque fiche de chantier
(`docs/chantiers/`). **Quand un chantier ajoute un outil réutilisable, il ajoute sa
ligne à ce tableau** (dans le même commit).

Tout mouvement visible (avion, caméra, interface) passe par `anim` : pas d'animation
« à la main » avec des formules recopiées.

### Qualité du code

- La qualité du C++ prime sur les délais et les visuels. Rendre explicites la
  propriété et la durée de vie par RAII, borner les ressources CPU et GPU,
  préserver le déterminisme et vérifier les chemins natif et web. Les différences
  entre décors se décrivent dans les données, sans branche spécifique dans le moteur.

### Langage et compilation

- C++23. `-fno-exceptions -fno-rtti`. Warnings stricts (`-Wall -Wextra -Wpedantic
  -Wconversion -Wshadow`…, voir `cmake/Warnings.cmake`), **`-Werror`** sur notre code
  (jamais sur les dépendances ni sur les en-têtes générés, inclus en `SYSTEM`).
- Builds natifs de debug avec **AddressSanitizer + UBSan**.
- Formatage : **clang-format** (le fichier `.clang-format` fait référence), analyse :
  **clang-tidy**. Le code commité est toujours formaté.

### Nommage

| Élément | Style | Exemple |
|---|---|---|
| Types, classes, structs, enums, concepts | `PascalCase` | `MeshHandle`, `ObstacleKind` |
| Fonctions, méthodes, variables, paramètres | `snake_case` | `spawn_chunk()`, `frame_index` |
| Membres privés | `snake_case_` | `obstacles_` |
| Constantes, `constexpr` | `kPascalCase` | `kStep`, `kMaxObstacles` |
| Valeurs d'enum | `PascalCase` | `ObstacleKind::Crane` |
| Macros (à éviter) | `G2T_UPPER_CASE` | `G2T_ASSERT` |
| Espaces de noms | `g2t::<module>` | `g2t::sim` |
| Fichiers | `snake_case.hpp` / `.cpp` | `pipeline_cache.hpp` |

### En-têtes

- `#pragma once`. Includes au minimum ; déclarations anticipées quand c'est possible.
- Includes de projet en chevrons avec le chemin complet : `#include <g2t/core/pool.hpp>`.
- Un en-tête public expose une API, pas des détails d'implémentation.
- Ordre des includes : en-tête associé, projet, dépendances tierces, bibliothèque standard
  (géré par clang-format).

### Style de code

- **Données d'abord** : structs simples (agrégats) par défaut. Une classe n'existe que
  si elle protège un invariant ou possède une ressource.
- **RAII** pour toute ressource (buffer GPU, fichier…) : type non copiable, déplaçable.
- **Pas de `new`/`delete` bruts**, pas de `shared_ptr` par défaut. Les objets du jeu
  sont référencés par **handles générationnels** (`Handle<T>`), pas par pointeurs.
- **Pas de singletons ni d'état global mutable** : le contexte est passé explicitement.
- Erreurs prévisibles (fichier absent, asset invalide) : **`std::expected`**.
  Invariants violés (bug) : **`G2T_ASSERT`**. Jamais d'exceptions.
- `[[nodiscard]]`, `const`, `noexcept`, `std::span`, `std::string_view` partout où c'est pertinent.
- Fonctions courtes, noms explicites ; un commentaire explique **pourquoi**, pas quoi.
- Code, identifiants et commentaires **en anglais**.
- **Identifiants des données en anglais** aussi (modèles, familles, tronçons, motifs,
  variantes, valeurs comme les intensités ou les classes de réaction…), en kebab-case,
  avec des points pour les sous-parties : `tower.obstacle`, `gate-carrier`,
  `gate-carrier.mirror`, `high-low`, `tight`. Les textes montrés à l'utilisateur
  (idées des tronçons, titres des motifs, notes des grilles) et la documentation de
  `docs/` restent en français ; une note de conception peut garder le nom français
  d'un motif, avec son identifiant indiqué une fois (« La porte (`gate`) »).

### Exemple de référence

```cpp
// game/sim/include/g2t/sim/simulation.hpp
#pragma once
#include <g2t/core/math.hpp>
#include <g2t/core/pool.hpp>
#include <g2t/sim/input.hpp>
#include <span>

namespace g2t::sim {

struct Obstacle {
    Vec3         position;
    Vec3         half_extents;
    ObstacleKind kind;
};

class Simulation {
public:
    explicit Simulation(u64 seed);

    void step(const Input& input, Seconds dt); // fixed step, deterministic

    [[nodiscard]] const Plane&              plane() const noexcept { return plane_; }
    [[nodiscard]] std::span<const Obstacle> obstacles() const noexcept;

private:
    Plane          plane_;
    Pool<Obstacle> obstacles_;
};

} // namespace g2t::sim
```

---

## 6. Boucle de jeu et performance

- **Pas de temps fixe** pour la simulation (`kStep`, 60 Hz par défaut) avec accumulateur ;
  le rendu **interpole** entre les deux derniers états (`alpha = accumulator / kStep`).
  Le temps réel par frame est plafonné pour éviter la « spirale de la mort ».
- La simulation est **déterministe** pour une seed et une séquence d'entrées données
  (permet tests, replays, debug).
- **Zéro allocation pendant une frame** : pools et arènes dimensionnés au chargement.
- **Instancing** pour tout objet répété (obstacles, décors) ; viser un **faible nombre de
  draw calls** (ordre de grandeur : quelques dizaines par frame).
- Le monde est généré **par tronçons** : un tronçon sorti de l'écran est recyclé, jamais
  détruit/réalloué.
- Mobile d'abord : résolution de rendu, ombres et particules ajustables selon un
  **profil de qualité** (`view::Quality`, C20 T3) choisi au démarrage et baissé d'un
  cran si les images restent lentes (`view::QualityWatch`, jamais sur des images avec
  un doigt sur l'écran) ; le joueur peut le fixer dans les Réglages (C32, Auto par
  défaut : le comportement ci-dessus ; un choix à la main n'est jamais baissé ;
  `view::QualityPolicy`).
- Mesurer avant d'optimiser ; toute optimisation non triviale est justifiée en commentaire.

---

## 7. Shaders et assets

- Un shader = un fichier `shaders/<nom>.glsl` annoté pour sokol-shdc, déclaré via
  `g2t_add_shaders()`. Les en-têtes générés vont dans `build/<preset>/gen/shaders/` et
  s'incluent par `#include <shaders/<nom>.glsl.h>` — **jamais versionnés**. Chaque
  en-tête contient toutes les variantes (GLSL 410, GLSL ES 300, HLSL 5, MSL, WGSL) ;
  sokol-shdc est téléchargé par CMake (commit et SHA-256 figés dans
  `cmake/Shaders.cmake`). Les uniforms sont manipulés via les structs C++ générées.
- Chaque shader doit fonctionner sur **les deux backends web** (WebGPU et WebGL2).
- **Shaders du monde** (`shaders/lit.glsl`, C01) : programme `lit` (maillages éclairés,
  instanciés), programme `sky` (dégradé plein écran, dessiné après les objets) et
  programme `bubble` (C25 : la bulle du bouclier, `gfx::Bubble` dans `FrameParams`, un
  carré face à la caméra, mélangé, dessiné après le ciel : la seule transparence du
  monde).
  - **Couleurs en linéaire** partout (couleurs de sommets, `gfx::Color`, `gfx::srgb()`
    pour un code hex choisi à l'œil) ; la **conversion sRGB** est la dernière ligne de
    chaque fragment shader (`encode_output`, avec l'exposition), sur les trois
    backends : la swapchain n'est **jamais** sRGB. Ne jamais convertir ailleurs.
  - **Lumière en un bloc** : `@block lighting` (soleil, ambiance ciel/sol, ciel,
    brouillard, exposition), rempli depuis `gfx::Lighting`, `gfx::Sky`, `gfx::Fog`.
    Un nouveau shader qui éclaire ou montre le ciel fait `@include_block lighting` ;
    étendre la lumière (ombres, biomes, C16) = ajouter un champ au bloc et à la struct
    C++, pas un nouvel uniform isolé.
  - **Positions relatives à la caméra**, caméra à l'origine (voir `Vec3d` en §5) ; le
    fragment shader peut tourner en demi-précision sur téléphone (`mediump`) : les
    distances y sont ramenées vers 1 (divisées par la fin du brouillard).
- **Lignes de debug** (`shaders/lines.glsl`, C19) : exception à la règle sRGB,
  leurs couleurs sont données en sRGB (comme le texte de debug) et écrites telles
  quelles, sans éclairage, brouillard ni `encode_output`.
- **Interface** (`shaders/ui.glsl`, C12) : même exception, couleurs sRGB (`ui::Rgba`)
  mélangées telles quelles, sortie prémultipliée (décision 12 de la fiche C12) ; un
  quad instancié par élément, la forme calculée par le shader selon sa sorte (glyphe
  SDF, boîte, étoile, pièce, icône), au besoin tourné autour d'un point (C13). Dérivées (`fwidth`) avant toute branche sur une valeur
  variable et atlas lu par `textureLod` : WGSL exige un flot uniforme pour les
  dérivées.
- **Rendu de qualité moteur de jeu** (demandé par l'utilisateur) : couleurs et lumière
  en linéaire, conversion sRGB une seule fois en sortie ; frustum culling et
  regroupement par modèle/pipeline ; aucune allocation par frame, tampons GPU de
  capacité fixe avec dépassement signalé ; ressources GPU en RAII ; aucune erreur de
  validation WebGPU ; tout ce qui ne demande pas de GPU est testé. Détail dans la
  fiche [C01](docs/chantiers/C01-rendu.md), « Exigences de qualité ».
- Assets : sources dans `assets-src/`, générés par `tools/assets/` (bun + gltf-transform),
  résultat versionné dans `assets/`. Les modèles sont low-poly, en **couleurs de sommets**
  autant que possible (peu de textures).
- **Échelle commune** : 1 unité = 1 mètre ; origine au centre de la base du modèle
  (x et z centrés, bas à y = 0) ; l'avant (nez de l'avion) vers +z, y vers le haut.
  `tools/assets/scale.mjs` y amène chaque modèle d'après la taille voulue.
- La liste des modèles du jeu est `tools/assets/models.mjs` (identifiant, catégorie,
  indispensable, famille et réglages par variante, ou script qui produit le fichier
  et taille en mètres ; voir la fiche C22, « Interfaces »). Les nouveaux modèles se
  construisent par programme avec la bibliothèque `tools/assets/modeling/` (formes,
  palette par rôles, faces plates), une famille par fichier dans
  `tools/assets/families/` ; un modèle fait à la main s'importe par une entrée
  `source`. **Guide pas à pas : [`docs/GUIDE-MODELES.md`](docs/GUIDE-MODELES.md)**
  (voir, modifier, ajouter, importer un modèle). `just assets` vérifie la liste, construit chaque variante,
  la refuse si ses dimensions ne sont pas plausibles pour sa catégorie et avertit si
  elle dépasse le plafond (indicatif) de triangles (`tools/assets/model-list.mjs`),
  puis `tools/assets/catalog.mjs` écrit `assets/models/silhouettes.glb` (une boîte par
  variante par défaut) et `assets/catalog.json`, mesurés sur les fichiers produits.
  Pour un passage ouvert ou un signe d’esquive, une famille peut exporter
  `silhouette(params)` qui renvoie un `Mesh` simplifié. L’atelier borne ce
  maillage à 192 triangles, le recale sur les dimensions finales et ajoute le
  suffixe `.open` à son nom dans le fichier de silhouettes. Un modèle ajouté
  à la liste entre donc au catalogue sans rien écrire à la main ; le test
  `tests/assets/pipeline_tests.cpp` vérifie que le jeu accepte le résultat.
- **Tronçons du monde** (C07) : écrits par lots dans `tools/world/segments/`, dans la
  notation de la fiche C07 ; `just segments` écrit `assets/world/segments.json` (jamais
  à la main) et lance le validateur (aucune alerte, aucune seed bloquée avant un
  commit). **Guide pas à pas : [`docs/GUIDE-TRONCONS.md`](docs/GUIDE-TRONCONS.md)**,
  dont la recette pour ajouter un type d'obstacle (§11, C08).
- **Difficulté** (C09) : `assets/world/difficulty.json`, **écrit à la main** (vitesse,
  paliers en secondes de vol, respirations), lu par le jeu et par `world-check`, vérifié
  à la lecture (`world::read_difficulty`, erreurs lisibles) ; après une retouche,
  `just world-check` (rapport de progression ; essai rapide `just world-check --pairs 0
  --seconds 1 --difficulty <essai>`). **Que changer pour quel effet :
  [`docs/GUIDE-DIFFICULTE.md`](docs/GUIDE-DIFFICULTE.md)** ; clés et bornes : fiche
  [C09](docs/chantiers/C09-difficulte.md), « Interfaces », « En bref ».
- **Biomes et ambiances** (C16, C24) : `assets/world/biomes.json` (liste, décors d’essai séparés), `assets/world/biomes/<nom>.json` (le biome : ses
  ambiances et leurs poids) et `assets/world/ambiances/<nom>.json` (une ambiance :
  lumière, ciel, brumes, ombres, contour, courbure ; couleurs en sRGB `#RRGGBB`),
  **écrits à la main**, lus au
  démarrage et vérifiés (`world::read_biomes`, `world::read_biome`, `world::read_ambiance`) ; une ambiance du
  biome est tirée de la seed au début de chaque partie, `--ambiance=` en force une.
  `assets::Library::keep_biomes` garde les modèles des deux décors utiles,
  `audio::SoundBank::keep_music` leurs pistes de course. `models` est indépendant
  de `segments` et `music` référence le catalogue sonore.
  `pieces` attribue des modèles aux rôles de la grille. `layers` et `departure`
  décrivent les rangées de décor en vol et avant le départ. Le champ
  facultatif `edge` ferme leur bord exposé au passage vers les tours
  et au retour.
  Le champ `runway` désigne la piste, `runwayLift` la surélève avec le hangar.
  Le champ `segments` permet de réutiliser un autre jeu
  de tronçons. `--biome=essai --biome-every=5` (web `?biome=essai&biome-every=5`)
  permet de voir rapidement les transitions. Un décor peut désigner son premier
  tronçon par `opening` (`Biome::opening_segment` vérifie son appartenance).
  Le mode `--segment=` et les scripts restent prioritaires. Voir [C24](docs/chantiers/C24-socle-decors.md).
  Format et bornes : fiche [C16](docs/chantiers/C16-direction-artistique.md),
  « Interfaces », « En bref ». **Faire un biome, régler une ambiance (symptôme → clé) :
  [`docs/GUIDE-BIOMES.md`](docs/GUIDE-BIOMES.md).** Chaque modèle de `tools/assets/models.mjs` dit ses biomes (`biomes:
  ["cimes"]` ou `["*"]`), écrits dans le catalogue.
- **Interface** (C12) : la charte (couleurs, tailles, police, animations) est
  `tools/ui/style.mjs`, copiée dans `game/view/include/g2t/view/ui_style.hpp`, et
  celle des menus `tools/ui/menu-style.mjs`, copiée dans `menu_style.hpp` (C13)
  (modifier le `.mjs` d'abord ; `just test` compare les copies) ; atlas de la police par
  `just font-atlas`. **Charte, et ajouter un écran ou un bouton :
  [`docs/GUIDE-INTERFACE.md`](docs/GUIDE-INTERFACE.md).**
- Sur le web, les assets sont chargés par `fetch` (pas embarqués dans le `.wasm`) ; en
  natif, lus sur disque (`platform::FileLoader`). Le jeu ne lit les modèles que par
  `assets::Library` et des `AssetId` : catalogue, silhouettes et modèles indispensables
  avant le premier écran, les autres en arrière-plan par priorité. Un modèle absent ou
  en échec est remplacé par sa silhouette. Pour les appareils à la demande, le jeu
  conserve le corps précédent avec ses points d’attache et dessine chaque pièce
  dès sa disponibilité. Les collisions viennent du catalogue, indépendamment
  du chargement des modèles.
- Les modèles du jeu sont inventés, à l’exception des repères locaux de
  [Mons et Bruxelles](docs/MONS-BRUXELLES.md), recréés et simplifiés dans
  `tools/assets/families/`. Aucune marque ni compagnie réelle.
- L'avion est généré procéduralement (`tools/assets/plane-model.mjs`) avec une livrée
  paramétrable. **Livrées inventées uniquement** : jamais de vraie compagnie aérienne.
- **Appareils du hangar** (C33) : `tools/assets/crafts.mjs` (appareils, livrées, prix,
  points d'attache), familles `craft-*` ; `just assets` en tire leurs modèles (à la
  demande) et `assets/crafts.json` (format : fiche
  [C33](docs/chantiers/C33-appareils.md), « Interfaces ») ; planche `/appareils.html`.

---

## 8. Coque web (`web/`) et pont JS

- `web/` est un projet **Vite + TypeScript indépendant du jeu** : page d'accueil,
  `<canvas>`, écran de chargement, styles, manifest. Le jeu reste jouable en
  natif sans lui.
- Emscripten produit `g2t-webgpu.{mjs,wasm}` et `g2t-webgl2.{mjs,wasm}`
  (`MODULARIZE`, `EXPORT_ES6`, fabrique `createGame({ canvas })`) dans
  `build/<preset>/app/`. Après édition des liens, `g2t_publish_web_files`
  remplace chaque fichier modifié dans `web/src/generated/` par renommage,
  le JavaScript en dernier. Même règle pour `g2t-audio.wasm`. Vite ne doit
  jamais servir le Wasm intermédiaire qui importe encore `env` pendant
  l’optimisation du jeu. `web/src/main.ts` détecte WebGPU
  (`navigator.gpu.requestAdapter()`) et importe la bonne variante. Le canvas a l'id
  `canvas` (sélecteur par défaut de sokol_app).
- Paramètres d'URL de la coque (outils de développement) : `?webgl2` force le build
  WebGL2 ; `?start_km=100` est passé à `main()` comme l'option native
  `--start-km=100` (`arguments` d'Emscripten, lu par `app/main.cpp`), `?invincible`
  comme `--invincible` (C06 : l'avion traverse tout, contacts au journal), `?seed=0x2a`
comme `--seed=0x2a` (C07 : rejouer un monde ; décimal ou hexadécimal), `?start_time=180` comme
`--start-time=180` (C09 : partir à 180 s de vol) ; outils de
debug (C19) : `?perf=1` comme `--perf` (compteur de performance), `?debug=1` comme
`--debug` (touches de debug), `?segment=gate-carrier` comme `--segment=gate-carrier`
(ce tronçon en boucle) ; `?ambiance=cimes-golden` comme `--ambiance=cimes-golden` (C16 :
une autre ambiance) ; `?shadows=1024` comme `--shadows=1024` (C16 : qualité des ombres) ; `?mute` comme `--mute` (C17 : aucun son, la sortie audio n'est pas ouverte) ; `?engine=0.1` comme `--engine=0.1` (C17 : le moteur de l'avion, retiré par l'utilisateur, 0 par défaut ; pour un essai, 0 à 2 × son volume prévu) ; `?music=0.5` comme `--music=0.5` (C17 : niveau du bus Musique, 0 à 1,5, 0,65 par défaut) ; `?audio_buffer=2048` comme `--audio-buffer=2048` (tampon du périphérique audio en trames, multiple de 128 : la latence ; 1 024 par défaut, C20 T6) ; `?audio=worklet` comme `--audio=worklet` (C20 T6, **essai** : le mélangeur dans un AudioWorklet, sur le fil audio du navigateur, au lieu du ScriptProcessorNode de la page ; la coque donne au jeu les adresses du processeur `web/src/audio-worklet.js` et de `g2t-audio.wasm`) ; `?save=memory` comme `--save=memory` (C30 : sauvegarde en mémoire seulement, rien d'écrit dans le navigateur) ; `?save_dump` comme `--save-dump` (C30 : la sauvegarde telle qu'elle est, dans la console) ; `?craft=biplane` comme `--craft=biplane` et `?livery=mimosa` comme `--livery=mimosa` (C33 : voler avec cet appareil, cette livrée, sans l'acheter ni rien écrire ; `?livery=` seul trouve son appareil) ; `?coins=50000` comme `--coins=50000` (C33 T5, outil d'essai : solde fixé au lancement pour acheter au hangar sans jouer ; la sauvegarde reste alors en mémoire, rien d'écrit dans le navigateur) ; `?curve=260,500` comme `--curve=260,500`
(C16 T7 : courbure du monde) ; `?moves=updown` comme `--moves=updown` (C20 T2 : haut et bas
sans fin, sans doigt sur l'écran ; aussi `?moves=left@2,up@3.5`) ; `?quality=low` (`medium`, `high`) comme
`--quality=low` (C20 T3 : profil de qualité forcé, jamais baissé ; il l'emporte sur le choix des Réglages sans l'écraser, C32) ; `?day=2026-12-25` comme `--day=2026-12-25` (C31 : le défi de ce jour au lieu d'aujourd'hui, sauvegarde gardée en mémoire). `--draw=` et `--screenshot=`
n'ont pas d'équivalent web (C19, décisions 14 et 15).
- Le JS reste **minimal** (chargement, détection, progression). Aucune logique de jeu
  en TypeScript.
- **Rapport de pixels plafonné** (C01, décision 13) : `platform::WindowConfig::max_pixel_ratio`
  (2 par défaut ; 3 pour la pleine résolution des téléphones) est le seul réglage ; depuis
  C20 T3, `app/main.cpp` y met celui du profil de qualité (2, 1,5 ou 1,25), et
  `platform::change_max_pixel_ratio` le baisse en cours de route.
  `engine/platform/src/web/pixel_ratio.js` (bibliothèque JS liée par `--js-library`)
  remplace `emscripten_get_device_pixel_ratio()`, que sokol_app utilise pour tout
  (framebuffer, pointeurs, `sapp_dpi_scale()`, zone sûre).
- Tous les échanges C++ ↔ JS passent par **`engine/platform/src/web/bridge.cpp`**
  (`EM_JS` / `EMSCRIPTEN_KEEPALIVE`) : zone sûre, sauvegarde, vibration, visibilité de l'onglet,
  partage… **Pas d'Embind.**
- **Hors ligne par défaut** (C30, J6). Sans service configuré, seuls le jeu,
  ses assets et son `version.json` sont téléchargés. Le client facultatif
  `G2T_ONLINE_URL` contacte le serveur à l'initiative du joueur puis pour
  son compte lié. La sauvegarde reste disponible sur l'appareil. Les réglages
  et les clés privées restent locaux. Voir [le guide J6](docs/EN-LIGNE.md).
- Pas de multithreading Wasm pour l'instant (évite d'exiger les en-têtes COOP/COEP chez
  l'hébergeur).
- Le site est servi sous la base **`/greg/`** par défaut. Elle se change par
  commande (`just build /jeu/`, `just web /jeu/`) ou avec la variable
  d'environnement `G2T_WEB_BASE` ; `just` la passe à Vite et à CMake
  (`G2T_WEB_BASE`, chemin des assets compilé dans le Wasm), et reconfigure le build
  web quand elle change. Elle doit commencer et finir par `/`. Le site publié est
  sous `/Gregoire2Tours/` (C34, `docs/PUBLIER.md`).
- Pour les recettes web, le second argument est l'origine facultative du
  serveur, par exemple `just build /greg2/ https://api.example.org`. Sans
  cet argument, `just` lit `G2T_ONLINE_URL`. Une valeur vide désactive le
  service. Les deux variantes Wasm sont reconfigurées si l'adresse change.
  Une empreinte de l'adresse complète le nom du build web connecté pour
  différencier les caches du navigateur à commit identique.
- Les **assets du jeu** (`assets/` du dépôt) et `CHANGELOG.md` sont servis sous
  `/greg/assets/` et `/greg/CHANGELOG.md` par le greffon `g2t-game-assets` de
  `web/vite.config.ts` en dev. **Une adresse par version** (C34, décision 6) :
  `just build` nomme la version par `git describe` (`0.24.0`, ou
  `0.24.0-3-g1a2b3c4` après l'étiquette ; variable `G2T_WEB_BUILD` de Vite) et copie
  ces données dans `dist/v/<build>/` ; les deux builds Wasm sont configurés avec
  `<base>v/<build>/` comme `G2T_WEB_BASE` (reconfigurés à chaque commit, quelques
  secondes). Un téléphone ne mélange donc jamais le catalogue d'une version et le
  programme d'une autre ; le reste (`.mjs`, `.wasm`, JS, CSS) porte déjà l'empreinte
  de son contenu (Vite, `dist/assets/`). Un fichier absent répond un vrai 404, jamais
  la page HTML (le jeu la prendrait pour un modèle).
- **Jeu sans réseau et mise à jour au démarrage** (C34, décision 7), build de
  publication seulement (`just build`, rien en dev) : la page porte sa version
  (`<meta name="g2t-build">`), `dist/version.json` celle publiée, et
  `dist/sw.js` (le *service worker*, `web/src/service-worker.js` précédé de la version
  et de la liste des fichiers du site avec leur taille, écrit par le greffon
  `g2t-publication`) garde la version installée entière dans le cache
  `g2t-<build>`. Au démarrage, **avant de charger le jeu**, `main.ts`
  (`updateAtStartUp`) demande `version.json` au réseau sans cache (`no-store` et
  `?t=`, jamais servi par le service worker) : même version, ou pas de réponse en
  3 s (`VERSION_TIMEOUT_MS`, hors ligne, réseau lent) → la version gardée se lance ;
  autre version → le service worker de la nouvelle version télécharge **tous** ses
  fichiers (barre « Mise à jour… »), s'active (`skipWaiting`, `clients.claim`) et la
  page se recharge dedans ; pas de `version.json` (404 : une version d'avant C34
  republiée) → service worker et caches oubliés, la page se recharge depuis le site.
  Jamais de changement pendant une partie. Le service worker garde le cache de la
  version précédente (une page qui la joue encore peut y lire un fichier) et efface
  les plus anciens ; un échec de téléchargement laisse la version gardée. En dev,
  `main.ts` désinscrit tout service worker laissé sur l'adresse.
- **Écran de chargement** : le jeu le pilote par trois événements de `window`, émis
  par `bridge.cpp` (`platform::LoadingScreen`) et écoutés par `main.ts` :
  `g2t:loading` (`detail.progress` dans [0, 1]), `g2t:ready` (fondu puis retrait),
  `g2t:error` (`detail.message`, affiché en petit sous « Impossible de charger le
  jeu. »). La barre compte aussi le `.wasm` (C20 T4) : `main.ts` le télécharge lui-même
  (`instantiateWasm` d'Emscripten, compilé pendant le téléchargement), ses octets
  font les premiers 60 % de la barre (`WASM_SHARE`), les assets indispensables le reste.
- **Build web optimisé pour la taille** (C20 T4) : `-Os -flto` en Release
  (`CMakeLists.txt`), `.wasm` de 600 à 501 Ko gzip, recompilation plus rapide.
- La page ne doit **jamais voler un geste au jeu** : `touch-action: none`,
  `overscroll-behavior: none`, pas de sélection de texte (`style.css`), pas de menu
  contextuel sur le canvas ni de pincement iOS (`main.ts`). Les touches de jeu sont
  captées par sokol_app ; l'onglet masqué, la page quittée (`visibilitychange`,
  `pagehide`, `pageshow`, `bridge.cpp`) entrent dans le **cycle de vie** du jeu
  (`platform::Lifecycle`, C30), comme les événements de fenêtre en natif.
- **Cycle de vie** (C30, décision 13) : un seul signal, `Application::lifecycle`
  (actif, sans le focus, en arrière-plan, fermeture prochaine), appelé tout de suite,
  même quand plus aucune image ne tourne ; la pause le suit par l'événement
  `FocusLost` / `FocusGained` de l'image suivante, le son (`audio::Output::hold`) et
  la sauvegarde (`save::Saves::flush`) dans `lifecycle()` de l'app. Ne pas ajouter
  d'autre écouteur de visibilité : brancher sur ce signal.
- **Bord à bord** (fiche [C21](docs/chantiers/C21-bord-a-bord.md)) : le canvas couvre
  tout l'écran, sous les barres du navigateur (`viewport-fit=cover`) ; le fond de la
  page et `theme-color` sont la couleur du ciel, pour qu'une bande qui resterait se
  confonde avec le décor. Le jeu dessine partout et range lui-même texte et boutons
  dans la **zone sûre** (`platform::safe_rect()`), que `bridge.cpp` mesure par CSS
  (`env(safe-area-inset-*)` plus la partie du canvas hors de `visualViewport`, comme
  sous la barre d'outils flottante de Safari iOS).
- **Aucun élément `position: fixed` sur iOS** : dès qu'un élément fixe touche un bord
  voisin d'une barre, Safari 26 recouvre la barre d'une couleur unie (bug WebKit
  301756). Sur iOS, canvas, écran de chargement, crédits et sonde de zone sûre sont en
  `absolute`, et l'écran de chargement est retiré du DOM après son fondu.
- Les règles propres à iOS sont dans le bloc
  `@supports (-webkit-touch-callout: none)`, qui doit rester **en fin de
  `style.css`** : placé avant, les règles générales l'écrasent (déjà arrivé).
- **Images lentes pendant un toucher sur iPhone : ne pas rechercher de nouveau** (C20
  T2b, accepté par l'utilisateur le 2026-12-15). Un doigt posé, même immobile, fait
  passer les images de 17 à ~45 ms sur Safari iOS (WebGPU comme WebGL2) : bug connu
  de WebKit, non corrigé ([149578](https://bugs.webkit.org/show_bug.cgi?id=149578),
  [273336](https://bugs.webkit.org/show_bug.cgi?id=273336)) ; les jeux natifs iOS
  le subissent aussi. Déjà essayé sans effet : écouteurs tactiles passifs (touch et
  pointer, C20), `preventDefault` sur toute la page, `position: fixed`, hauteur du
  canvas (C19 T3), `touch-action: none` ; d'après le bug, aussi le rapport de pixels
  et `OffscreenCanvas` dans un worker. Le CSS anti-loupe (`user-select`,
  `-webkit-touch-callout`, `-webkit-tap-highlight-color` sur la page et le canvas)
  ne fait que retirer la loupe et le menu d'appui long. Le jeu reste juste (pas
  fixe) ; ne pas bloquer le rendu à 30 images/s pendant un toucher. Détail : fiche
  C20, « Toucher sur iPhone ».
- Diagnostic de la coque sur téléphone : `kLogViewport` dans
  `engine/platform/src/display.cpp` (lignes `viewport:` dans la console).
- **App installée** (écran d'accueil, `display: standalone`) : `main.ts` met la classe
  `standalone` sur `<html>` ; sans barre Safari, le canvas y fait la hauteur de
  l'écran, sans les 4 rem du portrait (C19 T3). Sur iPhone, la meta
  `apple-mobile-web-app-status-bar-style` = `black-translucent` (`index.html`, C20 T5)
  fait passer le canvas sous la barre d'état (texte blanc sur le ciel du jeu) ; la
  zone sûre du haut la couvre. Sans effet dans un onglet. iOS ouvre l'app installée
  à l'adresse utilisée à l'installation, paramètres compris (`?perf=1`…) : pour
  essayer une option dans l'app installée, l'installer depuis cette adresse.
- **Ouvrir le jeu sur téléphone** (C20 T1) : `just web` (ou `just web-https`) sur
  l'ordinateur, puis ouvrir sur le téléphone, branché au même réseau Wi-Fi, l'adresse
  que Vite affiche en `Network:` (ex. `http://192.168.0.243:5173/greg/`), options en
  paramètres d'URL (`?perf=1`). En `http://`, beaucoup de navigateurs n'ont pas
  WebGPU (il exige un contexte sécurisé) : la page charge alors la version WebGL2, que
  `just web` construit et surveille aussi. L'iPhone de l'utilisateur, lui, lance
  WebGPU même en `http://` sur le réseau local (constaté en C20, 2026-12-15). Pour essayer WebGPU : `just web-https` et l'adresse en
  `https://` ; le certificat est auto-signé (greffon `@vitejs/plugin-basic-ssl`,
  gardé dans `web/node_modules/.vite/basic-ssl/`) : sur iPhone, Safari dit « Cette
  connexion n'est pas privée » → « Afficher les détails » → « visiter ce site web »,
  une fois par certificat. La page dit laquelle tourne dans la console, et le
  rapport de `?perf=1` la nomme (C20 T2). `?webgl2` force WebGL2 même en HTTPS.
  Chaque changement de C++ recompile les deux versions l'une après l'autre (WebGPU
  d'abord, environ deux fois le temps d'une seule).
- **Crédits CC-BY** : dans le jeu, sur l'écran Crédits ouvert par le bouton « Crédits »
  des Réglages (C32, `view::CreditsScreen`) ; la coque web n'a plus de pied de page
  (retiré le 2026-12-14).

---

## 9. Commandes

| Commande | Effet |
|---|---|
| `just dev [options]` | build `native-debug` (sanitizers ASan + UBSan, en `-O1` depuis C23) et lance le jeu dans une fenêtre ; options du jeu, ex. `just dev --start-km=100` (vol parti à 100 km, provisoire C01), `just dev --invincible` (C06 : l'avion traverse tout, contacts au journal), `just dev --seed=0x2a` (C07 : rejouer le monde d'une seed ; sans option, seed au hasard, écrite au journal), `just dev --quality=medium` (C20 T3 : profil de qualité forcé, `low`, `medium` ou `high`, qui l'emporte sur le choix des Réglages sans l'écraser (C32) ; sans l'option, celui des Réglages, ou en Auto choisi pour l'appareil au démarrage et baissé d'un cran si les images restent lentes 10 s ; il règle le rapport de pixels du navigateur, les ombres et le budget de particules), `just dev --shadows=1024` (C16 : ombres du soleil, `2048` par défaut (celles du profil de qualité sans l'option), `1024`, `512`, `4096`, `blob` = tache sous l'avion sans passe, `off`), `just dev --curve=260,500` (C16 T7 : courbure du monde, remplace celle du fichier d'ambiance : mètres plus bas 1 km après le départ, puis départ en mètres devant l'avion ; `--curve=0,0` : monde droit), `just dev --ambiance=cimes-golden` (C16 : toujours `assets/world/ambiances/cimes-golden.json`, au lieu de l'ambiance tirée de la seed parmi celles du biome ; avec `--debug`, une ligne dit le biome et l'ambiance), `just dev --mute` (C17 : sans son), `just dev --engine=0.1` (C17 : essayer le moteur de l'avion, retiré par l'utilisateur : 0 par défaut), `just dev --music=0.5` (C17 : niveau de la musique, 0,65 par défaut), `just dev --audio-buffer=512` (tampon audio, le bloc que mélange le fil du son : 1024 par défaut en natif comme sur le web ; la latence, C20 T6 ; sous 512 le son de CoreAudio grésille), `just dev --coins=50000 --save-dir=build/save-essai` (C33 T5, outil d'essai : solde fixé à 50 000 pièces au lancement pour tout acheter au hangar sans jouer ; comme les options qui faussent une partie, la sauvegarde reste en mémoire, ou dans le dossier d'essai donné par `--save-dir=`, où les achats se gardent d'un lancement à l'autre — jamais la vraie), `just dev --day=2026-12-25` (C31 : le défi du jour de cette date au lieu d'aujourd'hui ; sauvegarde en mémoire comme les options qui faussent une partie), `just dev --craft=helicopter` et `just dev --craft=biplane --livery=vermeil` (C33 : voler avec cet appareil, cette livrée, sans l'acheter ni rien écrire, la partie compte ; `--livery=` seul trouve son appareil ; identifiants dans `assets/crafts.json`), `just dev --save-dir=build/save` (C30 : la sauvegarde dans ce dossier plutôt que dans le dossier de données du système), `just dev --save=memory` (C30 : rien d'écrit sur l'appareil, pour essayer sans toucher à sa vraie sauvegarde), `just dev --save-dump` (C30 : affiche au journal, au démarrage, la sauvegarde telle qu'elle est sur l'appareil : chaque document et son secours, avec leur emplacement), `just dev --version` (C36 : écrit la version et d'où viennent les données, lit deux fichiers du jeu comme lui, puis quitte sans ouvrir de fenêtre ; sert à vérifier un programme de distribution sans écran). **Options qui faussent une partie** (`--start-km`, `--start-time`, `--segment`, `--bonus`, `--invincible`, `--coins`, `--bump-at`, `--crash-at`, `--moves`, `--debug`, `--screenshot`, et leurs équivalents web) : la sauvegarde reste en mémoire, sauf avec `--save-dir=` (natif) ; leurs parties ne comptent jamais dans la vraie progression (C14 T5), une ligne du journal le dit au lancement. **Outils de debug (C19)**, tous éteints sans option : `--perf` (compteur de performance et mesures des touchers ; tap à trois doigts pour le cacher ; C20 T2 : chaque partie est enregistrée, du décollage à la fin du crash ou à l'abandon, et son rapport s'affiche en bas à gauche jusqu'à la partie suivante et s'écrit au journal, lignes `perf:` ; lecture : fiche C20, « Mesure de performance »), `--moves=updown` ou `--moves=updown@0.5` (C20 T2 : haut, bas, haut… toutes les 0,8 s ou 0,5 s de vol, sans fin ; avec `--invincible`), `--debug` (touches de debug, ci-dessous), `--segment=gate-carrier` (ce tronçon en boucle), `--start-time=180` (C09 : chaque partie part à 180 s de vol, vitesse et paliers compris ; avec `--debug`, une ligne dit le temps de vol, la vitesse, le palier et le tronçon en cours), `--draw=collision,lanes,segments` (dessins de debug dès le départ : boîtes de collision, couloirs, tronçons), `--screenshot=build/shot.png --after=3` (Metal : après 3 s de vol, écrit l'image rendue en PNG puis ferme le jeu ; la partie démarre seule et ignore les entrées ; ajouter `--invincible` pour une capture tardive ; un agent la regarde ensuite ). Touches de debug (avec `--debug`) : `F` pause, `N` image suivante en pause, `[` / `]` ralentir / accélérer (×1, ×0,5, ×0,25 ; `^` / `$` sur AZERTY), `C` boîtes de collision, `L` couloirs, `T` tronçons (mêmes touches en AZERTY). En jeu : flèches ou WASD, Espace, Entrée ou tap pour lancer et relancer une partie (en vol, toucher une offre pour acheter avec C47, double toucher ou double clic sur la piste, ou touche E pour déployer un Hoverboard avec C46), Échap, P ou le bouton en haut à gauche pour la pause, toute touche ou un toucher pour reprendre ; F11 (⌃⌘F sur Mac) : plein écran et retour, sur ordinateur (C36) |
| `just run [preset] [options]` | lance un build natif donné, avec les mêmes options |
| `just compile <preset>` | configure (la première fois) et compile un preset |
| `just web [base] [backend]` | builds `web-webgpu` puis `web-webgl2` en surveillance (watchexec : les deux, l'un après l'autre, à chaque changement, C20 T1) + `vite dev` (accessible depuis le mobile sur le réseau local, `/greg/` ; voir §8, « Ouvrir le jeu sur téléphone ») ; options du jeu en paramètres d'URL : `?invincible`, `?start_km=100`, `?seed=0x2a`, `?perf=1`, `?debug=1` (touches de debug, dont `C`, `L`, `T`), `?segment=gate-carrier`, `?start_time=180` (C09), `?ambiance=cimes-golden` (C16), `?shadows=1024` (C16), `?curve=260,500` (C16 T7), `?mute`, `?engine=0.1`, `?music=0.5`, `?audio_buffer=2048` (C17), `?audio=worklet` (C20 T6, essai), `?save=memory`, `?save_dump` (C30), `?craft=biplane`, `?livery=mimosa`, `?coins=50000` (C33), `?moves=updown`, `?quality=medium` (C20), `?webgl2` ; pas d'équivalent web à `--draw=` ni `--screenshot=` |
| `just web-https [base] [backend]` | comme `just web`, servi en HTTPS avec un certificat auto-signé (C20 T1) : contexte sécurisé, donc WebGPU sur un téléphone qui l'a ; avertissement de certificat à accepter une fois |
| `just build [base] [backend]` | builds web release (WebGPU + WebGL2) puis `vite build` → `dist/`, sous la base (`/greg/` par défaut ; site publié : `just build /Gregoire2Tours/`) ; données du jeu dans `dist/v/<build>/`, `version.json` et service worker (C34, §8) |
| `just test` | **vérification rapide**, avant chaque commit (< 15 s après un petit changement, C23) : `fmt-check`, compilation native-debug et native-release, `just test-assets` (`bun test` dans `tools/assets/`, `tools/world/`, `tools/ui/` et `tools/audio/`), tests doctest en parallèle (`ctest -j`, un test ctest par cas des fichiers lents, des groupes de 24 pour les autres), puis `world-check --seeds 20 --pairs 0` (chaque tronçon seul, 20 seeds) |
| `just test-threads` | les tests des fils du son (`SpscQueue`, `LiveMixer` nourri depuis un autre fil) sous **ThreadSanitizer**, dans leur propre build `native-tsan` (≈ 30 s la première fois) ; à lancer quand on touche au passage d'ordres entre fils (C20 T6) |
| `just check [kinds]` | **fin de tâche**, porte obligatoire pour cocher une tâche (C23) : `just test`, `just world-check --seeds 100` (paires comprises), `just lint` complet, `just compile web-webgpu` ; `kinds` selon ce que la tâche a touché : `world` (le `just world-check` complet au lieu des 100 seeds), `render` (`just smoke` + `web-webgl2`), `web` (`just build`), `all` ; ex. `just check world render` (≈ 1 min 40 sans option) |
| `just smoke` | lance le jeu quelques secondes en `native-debug` (validation sokol active) pour chaque ambiance de `assets/world/ambiances/` et chaque `--shadows=` (4096 à `off`), par une capture sur le tronçon `gate-carrier` en boucle (ses pièces sont en vue à 3 s : leur rendu est vérifié dans chaque réglage, C11) ; échoue sur toute erreur `[sg]` ou une capture absente ; journaux et images dans `build/smoke/` (≈ 1 min 40, Metal) |
| `just fmt` / `just fmt-check` | clang-format / vérification du formatage (fichiers `*.cpp`, `*.hpp` et Objective-C++ `*.mm`) |
| `just lint [fichiers]` / `just lint-changed [base]` | clang-tidy sur tous les cœurs (`run-clang-tidy`) : toutes nos sources (≈ 17 s) ou les fichiers donnés / les sources modifiées depuis `base` (défaut `HEAD`, fichiers non committés compris) et celles qui incluent un en-tête modifié ; chaque avertissement une fois, copie dans `build/lint.log`, dernière ligne `lint: N files, K warnings` (le lint ne fait pas échouer : la lire) |
| `just assets` | régénère les modèles de `assets/models/`, les silhouettes et `assets/catalog.json` via `tools/assets/` |
| `just world-check [options]` | **vérification complète du monde** (C23 : à lancer quand une tâche touche aux tronçons, à la difficulté ou à la génération ; `just check world` la lance) : build `native-release` puis le validateur du monde : chaque tronçon de `assets/world/segments.json` à 150 et 275 m/s, au tempo le plus serré qu'il peut rencontrer à chaque vitesse et au plus lâche (C09), puis chaque paire de tronçons au raccord le plus serré (classe mesurée avec préavis, difficulté estimée, fenêtres des changements de couloir, alertes), puis 2 000 seeds × 3 min de jeu (≈ 3 min), puis le rapport de progression (C09 : les mêmes seeds sur 8 min, minute par minute, sans recherche, et l'empreinte des mondes) ; écrit `build/world/segments-report.json` ; options `--seeds N`, `--seconds S`, `--start-time S` (les seeds partent à S s de vol : le tempo du plateau), `--progress-seconds S`, `--segments chemin`, `--difficulty chemin` (par défaut `assets/world/difficulty.json`, celui du jeu), `--threads T`, `--pairs 0` (sans la vérification des paires : essais rapides, C09 T7) ; échoue si un tronçon ou une seed est infranchissable |
| `just segments [options]` | construit `assets/world/segments.json` depuis les lots de `tools/world/segments/` (variantes comprises), puis `just world-check` (mêmes options, ex. `--seeds 100` pour aller vite) ; la planche de la galerie (`/segments.html`) montre le rapport ; voir [`docs/GUIDE-TRONCONS.md`](docs/GUIDE-TRONCONS.md) |
| `just plane …` | génère un avion avec une autre livrée (inventée) |
| `just gallery` | galerie des modèles dans le navigateur (ordinateur et téléphone du réseau local, URL affichée) ; régénère les modèles quand on modifie `tools/assets/` ; planche des tronçons sur `/segments.html` (relance `just segments` quand on modifie `tools/world/`) ; maquette du HUD sur `/interface.html` (C12 : police de la charte, portrait / paysage, zone sûre, ambiances ; `?device=landscape&ambiance=pale&paused` ; écrans des menus `?screen=…`, dont les réglages de C32 : `?screen=settings&music=3&effects=0&quality=medium` (niveaux 0 à 5, `auto`, `high`, `medium`, `low`) et un doigt tenu `&held=music` (`effects`, `quality-prev`, `quality-next`, `back`) ; appareil `?device=small-landscape` (petit téléphone en paysage) ; progression de C14 : `?screen=over&record=kept`) ; sons et musiques sur `/sons.html` (C17 : écoute, boucles, poids ; refait les sons quand on modifie `tools/audio/`) |
| `just sounds [ids]` | fabrique les sons de `tools/audio/sounds.mjs` et encode les musiques de l'utilisateur (`assets-src/audio/*.wav`) (tous, ou ceux nommés : `just sounds sfx.coin`) : WAV dans `build/audio/`, OGG Vorbis dans `assets/sounds/` (sox), vérifiés une fois décodés (longueur exacte en trames, coutures, niveau des musiques), mêmes octets à chaque fois ; écrit le catalogue `assets/sounds.json` ; affiche durées, poids et total (cible < 1 Mo) (C17) |
| `just font-atlas` | écrit les atlas SDF des polices de `tools/ui/fonts.mjs` dans `assets/fonts/` (`<police>.png` + `.json`, mêmes octets à chaque fois ; C12) |
| `just dist` | l'appli macOS telle que la reçoivent les joueurs (C36) : préconfiguration `dist-macos` (Clang d'Apple `/usr/bin/clang`, universelle arm64 + x86_64, macOS 13.3+, données dans le programme, `.app` avec icône et signature ad hoc) puis `build/dist/Gregoire2Tours-<version>-macos.zip` (`tools/desktop/package.sh`) ; Windows et Linux : GitHub seulement (ci-dessous) |
| `just desktop-icons` | régénère les icônes des programmes ordinateur (`app/desktop/Gregoire2Tours.icns` par `sips`/`iconutil`, `.ico` par `tools/desktop/make-ico.py`) depuis `web/public/android-chrome-512x512.png` ; committées, à relancer seulement si l'icône change (macOS) |
| `just clean` | supprime `build/`, `dist/` et les builds web générés |

`just --list` fait foi. Toute nouvelle tâche récurrente doit y être ajoutée.

**Publier le site** (C34) : pas de commande `just`, c'est GitHub qui construit et
publie (`.github/workflows/publish.yml`) sur
`https://theking90000.github.io/Gregoire2Tours/`. Après l'envoi de `main` et
avec l'accord de l’utilisateur, le chat principal publie la version choisie avec
`git push origin refs/tags/v0.N.0`. Pour republier une version autorisée,
utiliser par exemple `gh workflow run publish.yml -f ref=v0.24.0`, puis
`gh run watch`. Voir [`docs/PUBLIER.md`](docs/PUBLIER.md).

**Appli Android** (C35). **Règle de l'utilisateur : rien d'Android sur son
ordinateur** : n'installer ni lancer aucun outil Android (SDK, NDK, Gradle,
émulateur, `sdkmanager`, `adb`, `bundletool`, Android Studio…), ne rien compiler pour
Android en local. Tout passe par GitHub Actions : écrire les fichiers, pousser (avec
l'accord de l'utilisateur), puis `gh workflow run android.yml -f ref=main`,
`gh run watch`, `gh run view --log-failed` ; l'APK du run se télécharge par
`gh run download` et s'inspecte par `unzip -l` seulement. Pas d'émulateur dans les
workflows (refusé par l'utilisateur) : la preuve est la construction verte, le contenu
de l'APK, sa signature et la relecture du code ; l'essai réel se fait sur le téléphone
de l'utilisateur. Le workflow « Android » (`.github/workflows/android.yml`) construit
`libg2t.so` (preset `android-arm64`, NDK figé) puis l'APK signé (Gradle, `android/`) ;
`-f release=draft` en fait aussi une Release brouillon d'essai (à supprimer ensuite,
`gh release delete <étiquette> --yes`). Sur une étiquette `v*`, « Publier » l'appelle
dans un job à part et attache l'APK à la Release GitHub de la version. La clé de
signature est dans les secrets du dépôt (`ANDROID_KEYSTORE_BASE64`…), jamais dans le
dépôt. Le C++ commun reste compilable sans warning en natif et sur le web : le code
propre à Android est sous `#ifdef __ANDROID__` (`engine/platform/src/android/`,
`engine/core/src/log.cpp`) ; le journal va dans logcat (étiquette `g2t`).

**Versions ordinateur** (C36). **Règle de l'utilisateur : rien de Windows ni de
Linux sur son ordinateur** (ni mingw, ni Docker, ni compilateur croisé) : ces deux
versions se construisent **uniquement** sur GitHub, par le workflow « Ordinateur »
(`.github/workflows/desktop.yml`) : `gh workflow run desktop.yml -f ref=main`
(`-f only=windows` pour un seul système, `-f release=draft` pour une Release
brouillon d'essai avec l'APK, à supprimer ensuite), `gh run watch`,
`gh run view --log-failed`, archives par `gh run download -n desktop-<système>`. La
version macOS se construit aussi en local (`just dist`). Les préconfigurations
`dist-*` (option CMake `G2T_DISTRIBUTION`) copient `assets/` et `CHANGELOG.md` dans
le programme (`cmake/EmbedFiles.cmake`, `g2t/platform/embedded_files.hpp`) : un seul
fichier à donner ; `just dev`, les tests et les autres préconfigurations lisent
toujours le disque. Le programme distribué s'appelle `Gregoire2Tours`, écrit son
journal dans `log.txt` du dossier de sauvegarde quand aucun terminal ne le montre,
et `--version` le vérifie sans fenêtre. Le C++ commun doit compiler sans warning
avec la bibliothèque C++ de Microsoft (Clang de Visual Studio) et avec libstdc++ 14
(Clang 19) : pas de `std::from_range` (GCC 15), pas de `std::from_chars` sur des
décimaux (macOS 26 seulement), chemins de fichiers ouverts par `open_file`
(`_wfopen` sous Windows). Sur étiquette, « Publier » les attache à la Release
après l'APK. Mode d'emploi : [`docs/PUBLIER.md`](docs/PUBLIER.md) ; détails : fiche
`docs/chantiers/C36-ordinateur.md`.

Outils requis : CMake ≥ 3.28, Ninja, Clang (Homebrew LLVM ; `dist-macos` prend le
Clang d'Apple des Command Line Tools), clang-format, clang-tidy et
`run-clang-tidy` (fournis avec LLVM),
Emscripten (version de `.emsdk-version`, via emsdk ou Homebrew), just, watchexec, bun,
sox avec libvorbis (`brew install sox`, pour `just sounds` seulement).
Les presets web trouvent la toolchain via `EMSCRIPTEN_ROOT`, que le `justfile` déduit
de `em-config` ; hors `just`, l'exporter soi-même. Les sources des dépendances CPM sont
mises en cache dans `build/_deps/`.

---

## 10. Tests

- Tout ce qui est dans `sim/`, `world/`, `rules/`, `progress/` et `core/` est **testable sans GPU**
  et doit l'être : collisions, génération (même seed ⇒ même monde), règles de score.
- Les tests vivent dans `tests/<module>/`, avec doctest, et tournent via `just test`.
  Aides partagées dans `tests/support/` (`near()` pour les types mathématiques,
  `allocation_count()` pour prouver qu'un bloc n'alloue pas).
- Un bug corrigé dans la logique ⇒ un test qui le reproduit.
- Les tests doctest tournent en `native-debug` (ASan + UBSan + LeakSanitizer, `-O1`),
  découpés en plusieurs tests `ctest` lancés en parallèle (`cmake/DoctestCases.cmake`,
  C23) : un nouveau cas est pris tout seul ; un fichier dont les cas prennent des
  secondes s'ajoute à `g2t_test_slow_files` (`tests/CMakeLists.txt`), sinon
  `just test` attend le groupe qui le contient. Un test ne doit pas dépendre d'un
  autre (chaque morceau tourne dans son propre processus) ; un fichier temporaire
  porte un nom propre au test.

### Quoi lancer, quand (C23)

Trois niveaux : **même exigence, sans tout relancer à chaque commit**.

| Quand | Quoi | Temps |
|---|---|---|
| **Chaque commit** | `just test` (formatage, tests C++ et JS, chaque tronçon seul + 20 seeds) ; native-debug compile sans warning | < 15 s après un petit changement |
| Commit qui touche aux fils du son (`SpscQueue`, `LiveMixer`, `Output`) | en plus, `just test-threads` (ThreadSanitizer) | ≈ 30 s la première fois |
| Commit de code C++ | en plus, `just lint-changed` (lint des fichiers modifiés) : ne pas ajouter d'avertissement | quelques secondes |
| Tâche qui touche aux tronçons, à la difficulté ou à la génération du monde | `just world-check` (complet) ; pour itérer, `just world-check --seeds 100` ou `--pairs 0` | ≈ 2 min (50 s avec `--seeds 100`, quelques s avec `--pairs 0`) |
| Tâche qui touche au rendu, aux shaders ou aux ambiances | `just compile web-webgpu` + `web-webgl2` si shaders ; **pas de `just smoke`** (voir « Lancer le jeu le moins possible » ci-dessous) | ≈ 30 s |
| Tâche qui ne touche qu'aux modèles, à la palette, aux polices, aux sons ou à la galerie (`tools/assets`, `tools/ui`, `tools/audio`, `tools/gallery`) | `just assets` (ou `just font-atlas`, `just sounds`) deux fois (mêmes octets) ; **pas** de `smoke` ni de kind `render`/`web` : le smoke ouvre une vingtaine de fenêtres du jeu chez l'utilisateur, à ne lancer que si le rendu du jeu change | quelques secondes |
| Tâche qui touche à la coque web ou au pont JS | `just build` (`just web` ou `just web-https` : réservés à l'utilisateur, §10 « Lancer le jeu le moins possible ») | ≈ 20 s |
| **Fin de tâche, avant de la cocher** | `just check` avec les `kinds` de ce que la tâche a touché (`world`, `web` ; aucun kind si seulement modèles ou outils ; **jamais `render` ni `all`** pour un sous-agent, qui lanceraient le smoke) : tout, lint complet compris. **Une tâche n'est jamais cochée sans un `just check` qui passe** | ≈ 1 min 40 sans option |

- **Lancer le jeu le moins possible** (règle de l'utilisateur, 2026-12-12) : c'est
  l'utilisateur qui joue et juge ; chaque lancement ouvre une fenêtre chez lui et
  allonge les tâches. Un sous-agent ne fait **pas de captures pour l'utilisateur** et
  ne lance ni `just dev` ni `just web`. Une capture `--screenshot … --after=N`
  (lancement unique qui se ferme seul) n'est permise que si elle est **nécessaire au
  sous-agent** pour ajuster ou vérifier son propre travail, et en nombre minimal.
  Jamais de `just smoke` ni de `just check render`/`all` : le smoke est lancé par le
  chef de projet, avec l'accord de l'utilisateur, une fois par chantier qui touche au
  rendu, avant la clôture.
- **Rendu** : les captures en `native-release` ne suffisent pas, la validation de
  sokol n'y tourne pas, et une erreur de pipeline n'apparaît qu'en `native-debug`
  (C16 T4 : passe d'ombre « profondeur seule » refusée, `just dev` plantait au
  lancement) : d'où le smoke avant la clôture d'un chantier de rendu.
- Le lint ne fait pas échouer : lire sa dernière ligne (`lint: N files, K warnings`)
  et ne pas laisser d'avertissement nouveau dans les fichiers touchés.

---

## 11. Git et façon de travailler

### Worktrees et branches

- **Chat principal.** Garder le dossier principal sur `main`. Sur demande de
  l’utilisateur, attribuer à chaque chantier son propre chat, son worktree et une
  branche courte et descriptive issue de `main`, sans préfixe `codex/`.
  Plusieurs chantiers peuvent avancer en parallèle avec un seul sous-agent
  actif par chantier. Voir [MANAGER.md](docs/MANAGER.md) pour la coordination.
- **Chat de chantier et sous-agent.** Avant d'écrire, vérifier `git worktree list`,
  `git status -sb` et le chemin du dépôt. Si la branche attendue manque ou que
  `HEAD` est détachée, retrouver le worktree attribué avec le chat principal.
  Rester dans ce dossier pour les modifications, les builds et les tests.
  Préserver les changements locaux. Utiliser des ports distincts pour les
  serveurs locaux autorisés qui tournent simultanément.
- Tenir à jour la fiche du chantier et la documentation technique associée
  (dont le tableau du §5). Signaler les fichiers partagés et les changements
  de règles générales au chat principal. Lui réserver `docs/ROADMAP.md`,
  `docs/MANAGER.md`, `CHANGELOG.md` et les étiquettes.

### Commits et intégration

- Commits petits et cohérents, **messages en anglais** à l'impératif
  (`Add chunk recycling to world generator`).
- Un chat de chantier crée ses commits sur sa branche. En local, il la pousse si
  l’utilisateur le demande. En session cloud, il pousse la branche imposée après
  chaque commit. Ne jamais forcer un envoi.
- Avancer une étape à la fois et **faire valider** les grandes étapes (nouveau module,
  changement d'architecture ou de mécanique) avant d'enchaîner.
- Avant chaque commit : le code compile sans warning sur au moins `native-debug` et
  `just test` passe (formatage compris) ; avant de cocher une tâche : `just check`
  avec les options de ce qu'elle a touché (§10, « Quoi lancer, quand »). Ne pas
  relancer les vérifications lourdes à chaque commit intermédiaire.
- Pour la remise, indiquer la branche, le commit, les contrôles réalisés et
  les réserves dans le rapport. Le chat principal fusionne une branche à la
  fois sur demande de l’utilisateur, vérifie le résultat et garde l'exclusivité des
  envois sur `main` avec `git push --no-follow-tags origin HEAD:refs/heads/main`.
- Le chat principal clôture après validation. Il peut réunir plusieurs chantiers
  dans une version. La publication nécessite un accord distinct (§1 de la roadmap).
- Ce fichier fait référence : s'il devient faux, le corriger dans le même commit que le
  changement qui le rend faux.
