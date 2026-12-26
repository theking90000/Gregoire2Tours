# Grégoire2Tours

*Infinite runner* 3D : un avion vole dans un monde généré à l'infini.
Moteur en **C++23** (sokol), compilé en natif et en WebAssembly (WebGPU, WebGL2 en secours).

Les conventions, l'architecture et les règles du dépôt sont dans **[AGENT.md](AGENT.md)** :
à lire avant de toucher au code.

## Démarrer

Outils : CMake ≥ 3.28, Ninja, Clang (Homebrew LLVM), clang-format, clang-tidy,
Emscripten (version de `.emsdk-version`), just, watchexec, bun.

```sh
just            # liste des commandes
just dev        # build natif debug (ASan + UBSan) et lance le jeu
just test       # tests doctest
just web        # build web en surveillance + serveur Vite (http://localhost:5173/greg/)
just build      # build web de production (WebGPU + WebGL2) → dist/
```

Les dépendances C++ (sokol, doctest, sokol-shdc) sont téléchargées par CMake à des
commits figés au premier `cmake --preset`.

Le jeu reste hors ligne par défaut. Pour tester un compte sur deux appareils,
voir le [guide du mode en ligne](docs/EN-LIGNE.md) et le [serveur local](server/README.md).

## Modèles 3D

Les modèles de `assets/models/` sont générés depuis `assets-src/` par les scripts de
`tools/assets/` : ne pas les modifier à la main.

```sh
just assets                                   # régénère les modèles, silhouettes.glb et catalog.json
just plane --text "Nordwind" --color "#7B2CBF" \
  [--accent "#F2A900"] [--monogram "NW"] [--body "#C8CCD2"] [--out autre.glb]
```

- **Avion** : reconstruit en low-poly (~5,6k triangles, couleurs par sommet) à partir de
  mesures du modèle source, avec une livrée **inventée** et paramétrable (`LIVERY` dans
  `tools/assets/plane-model.mjs`).
- **Immeubles, obstacles, décor** : inventés et construits par programme
  (`tools/assets/families/`, bibliothèque `tools/assets/modeling/`) ; `just gallery`
  les montre tous dans le navigateur. Pour en ajouter ou en modifier un :
  [`docs/GUIDE-MODELES.md`](docs/GUIDE-MODELES.md).
- Tous les modèles sont en mètres, base centrée à l'origine, avant vers +z ;
  `assets/catalog.json` les décrit et `assets/models/silhouettes.glb` contient une boîte
  par modèle.

## Crédits

- *boeing 767* par [1883](https://sketchfab.com/1883) —
  [Sketchfab](https://sketchfab.com/3d-models/boeing-767-5c79b4502bb9415a9ce5aa30d93767af),
  licence [CC-BY-4.0](http://creativecommons.org/licenses/by/4.0/) ;
  `plane.glb` en est une version modifiée (reconstruite en low-poly, livrée différente)
- Police Fixel (MacPaw)
