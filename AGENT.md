# AGENT.md — Grégoire2Tours

Ce fichier décrit les conventions et la logique du dépôt. Tout agent (ou humain) qui
reprend le travail doit le lire en entier avant de toucher au code, et le tenir à jour
quand une convention change.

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

Le jeu a d'abord été un prototype TypeScript/Three.js (`src/`, `styles/`, `index.html`,
`vite.config.js`). **Ce code est obsolète** : il est remplacé de zéro par le moteur C++
décrit ici. Ne pas l'étendre, ne pas le corriger, ne rien en reprendre. Il disparaît au
fur et à mesure que la nouvelle structure se met en place.

---

## 2. Stack technique

| Rôle | Choix |
|---|---|
| Langage | **C++23** (Clang), compilé en natif et en Wasm via **Emscripten** (emsdk, version figée dans `.emsdk-version`) |
| Fenêtre / entrées / boucle | `sokol_app` |
| Rendu | `sokol_gfx` — backend **WebGPU** (prioritaire) et **WebGL2** (secours) sur le web ; Metal / D3D11 / GL en natif |
| Shaders | GLSL annoté, écrit **une seule fois**, cross-compilé par **`sokol-shdc`** (WGSL, GLSL ES, MSL, HLSL) |
| Modèles 3D | glTF binaire (`.glb`), chargé par **cgltf**, géométrie compressée **meshopt** |
| Audio | `sokol_audio` / miniaudio |
| Debug UI | Dear ImGui (builds de debug uniquement) |
| Tests | doctest |
| Build | **CMake + Ninja**, `CMakePresets.json`, dépendances via **CPM.cmake** à des commits figés |
| Lanceur de tâches | **just** (`justfile`) |
| Coque web | **Vite + TypeScript** dans `web/`, indépendante du jeu |
| Outils assets | scripts **bun** + gltf-transform dans `tools/assets/` |

---

## 3. Arborescence

```
CMakeLists.txt            racine : standard, options, add_subdirectory()
CMakePresets.json         native-debug · native-release · web-webgpu · web-webgl2
justfile                  toutes les commandes du quotidien (`just --list`)
.clang-format .clang-tidy .clangd .editorconfig
.emsdk-version            version d'Emscripten figée

cmake/                    CPM.cmake, Dependencies.cmake, Warnings.cmake,
                          Emscripten.cmake, Shaders.cmake (g2t_add_shaders)

engine/                   moteur générique — ne connaît RIEN du jeu (ni avion, ni tours)
  core/                   types, assert, log, handles, pools, arènes, maths, temps
  platform/               boucle sokol_app, entrées unifiées clavier/souris/tactile,
                          fichiers, pont web (src/web/bridge.cpp)
  gfx/                    device, pipelines, meshes, instancing, caméra, passes
  assets/                 chargement glTF, cache de ressources
  audio/

game/                     le jeu
  sim/                    logique pure : entités, mouvement, collisions — AUCUN rendu
  world/                  génération procédurale par tronçons (chunks), seedée
  rules/                  machine à états (menu/partie/pause/game over), score, difficulté
  view/                   traduit l'état de la sim en commandes de rendu
  ui/                     HUD et menus en jeu

app/main.cpp              sokol_main() : assemble les modules, rien d'autre
shaders/                  *.glsl annotés sokol-shdc
assets/                   assets prêts à charger (générés, versionnés)
assets-src/               sources brutes des assets
tools/assets/             scripts bun de génération/optimisation des modèles
web/                      coque web Vite (voir §8)
tests/                    tests doctest (sim, world, core…)
docs/                     ARCHITECTURE.md et notes de conception
```

---

## 4. Modules et dépendances

Chaque dossier de `engine/` et `game/` est **une bibliothèque CMake statique**
(`g2t_core`, `g2t_gfx`, `g2t_sim`…) avec cette structure :

```
engine/gfx/
  CMakeLists.txt                  add_library(g2t_gfx) ; target_link_libraries(g2t_gfx PUBLIC g2t_core …)
  include/g2t/gfx/renderer.hpp    API publique (seule chose visible des autres modules)
  src/renderer.cpp                implémentation
  src/pipeline_cache.hpp          en-tête privé
```

Graphe de dépendances autorisé (une flèche = « peut dépendre de ») :

```
platform → core          gfx, audio → platform, core
assets   → core
sim      → core          world → sim          rules → world, sim
view     → sim, gfx, assets
ui       → rules, gfx
app      → tout
```

Règles **non négociables** :

1. **`sim/`, `world/`, `rules/` n'incluent jamais `gfx/`, `platform/` ni `audio/`.**
   La logique du jeu doit compiler et se tester sans GPU ni fenêtre.
2. **`engine/` ne dépend jamais de `game/`.**
3. Les dépendances passent **uniquement** par `target_link_libraries` : un module ne
   voit que les en-têtes publics (`include/g2t/<module>/`) des modules qu'il lie.
4. **Aucun code de plateforme web hors de `engine/platform/src/web/`.** Le jeu ignore
   s'il tourne dans un navigateur.

---

## 5. Conventions C++

### Langage et compilation

- C++23. `-fno-exceptions -fno-rtti`. Warnings stricts (`-Wall -Wextra -Wpedantic
  -Wconversion -Wshadow`), **`-Werror`** sur notre code (jamais sur les dépendances).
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
| Valeurs d'enum | `PascalCase` | `ObstacleKind::Tower` |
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
- Mobile d'abord : résolution de rendu, ombres et distance d'affichage ajustables
  selon un **profil de qualité** choisi au démarrage.
- Mesurer avant d'optimiser ; toute optimisation non triviale est justifiée en commentaire.

---

## 7. Shaders et assets

- Un shader = un fichier `shaders/<nom>.glsl` annoté pour sokol-shdc, déclaré via
  `g2t_add_shaders()`. Les en-têtes générés vont dans `build/<preset>/gen/` — **jamais
  versionnés**. Les uniforms sont manipulés via les structs C++ générées.
- Chaque shader doit fonctionner sur **les deux backends web** (WebGPU et WebGL2).
- Assets : sources dans `assets-src/`, générés par `tools/assets/` (bun + gltf-transform),
  résultat versionné dans `assets/`. Les modèles sont low-poly, en **couleurs de sommets**
  autant que possible (peu de textures).
- Sur le web, les assets sont chargés par `fetch` au démarrage (pas embarqués dans le
  `.wasm`) ; en natif, lus sur disque. L'accès passe par une seule API dans `engine/assets`.
- L'avion est généré procéduralement (`tools/assets/plane-model.mjs`) avec une livrée
  paramétrable. **Livrées inventées uniquement** : jamais de vraie compagnie aérienne.

---

## 8. Coque web (`web/`) et pont JS

- `web/` est un projet **Vite + TypeScript indépendant du jeu** : page d'accueil,
  `<canvas>`, écran de chargement, styles, manifest, crédits. Le jeu reste jouable en
  natif sans lui.
- Emscripten produit `g2t-webgpu.{mjs,wasm}` et `g2t-webgl2.{mjs,wasm}`
  (`MODULARIZE`, `EXPORT_ES6`) dans `web/src/generated/` (ignoré par git).
  `web/src/main.ts` détecte WebGPU (`navigator.gpu.requestAdapter()`) et importe la
  bonne variante.
- Le JS reste **minimal** (chargement, détection, progression). Aucune logique de jeu
  en TypeScript.
- Tous les échanges C++ ↔ JS passent par **`engine/platform/src/web/bridge.cpp`**
  (`EM_JS` / `EMSCRIPTEN_KEEPALIVE`) : sauvegarde, vibration, visibilité de l'onglet,
  partage… **Pas d'Embind.**
- Pas de multithreading Wasm pour l'instant (évite d'exiger les en-têtes COOP/COEP chez
  l'hébergeur).
- Le site est servi sous la base **`/greg/`**.
- **Crédits CC-BY** : en tout petit, gris, en bas de page (dans la coque web).

---

## 9. Commandes

| Commande | Effet |
|---|---|
| `just dev` | build `native-debug` (sanitizers) et lance le jeu dans une fenêtre |
| `just run [preset]` | lance un build natif donné |
| `just web` | build `web-webgpu` en surveillance (watchexec) + `vite dev` (accessible depuis le mobile sur le réseau local) |
| `just build` | builds web release (WebGPU + WebGL2) puis `vite build` → `dist/` |
| `just test` | tests doctest |
| `just fmt` / `just lint` | clang-format / clang-tidy |
| `just assets` | régénère les assets via `tools/assets/` |

`just --list` fait foi. Toute nouvelle tâche récurrente doit y être ajoutée.

Outils requis : CMake ≥ 3.28, Ninja, Clang (Homebrew LLVM), clang-format, clang-tidy,
emsdk (version de `.emsdk-version`), just, watchexec, bun.

---

## 10. Tests

- Tout ce qui est dans `sim/`, `world/`, `rules/` et `core/` est **testable sans GPU**
  et doit l'être : collisions, génération (même seed ⇒ même monde), règles de score.
- Les tests vivent dans `tests/<module>/`, avec doctest, et tournent via `just test`.
- Un bug corrigé dans la logique ⇒ un test qui le reproduit.

---

## 11. Git et façon de travailler

- **On travaille directement sur `main`.** Pas de branches de fonctionnalité sauf demande
  explicite.
- Commits petits et cohérents, **messages en anglais** à l'impératif
  (`Add chunk recycling to world generator`).
- Ne **pas pousser** sur le remote sans demande explicite.
- Avancer une étape à la fois et **faire valider** les grandes étapes (nouveau module,
  changement d'architecture ou de mécanique) avant d'enchaîner.
- Avant chaque commit : le code compile sans warning sur au moins `native-debug`,
  `just test` passe, le code est formaté.
- Ce fichier fait référence : s'il devient faux, le corriger dans le même commit que le
  changement qui le rend faux.
